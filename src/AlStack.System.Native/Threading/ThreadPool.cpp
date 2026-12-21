#include "pch.h"

// 1. Related Header
#include "Threading/ThreadPool.h"

// 2. Standard Library Includes
#include <chrono>
#include <exception>
#include <memory>
#include <system_error>
#include <thread>
#include <utility>

// 3. Platform Includes

// 4. Project Includes
#include "Cpu/CpuInformation.h"
#include "Threading/Internal/ParallelBatchState.h"
#include "Threading/Internal/WorkerContext.h"
#include "Threading/WorkStealingQueue.h"

using namespace AlStack::System::Native;
using namespace std;

namespace
{
	/// <summary>Pool membership of the current thread; default-initialized (no pool) on threads that are not pool workers.</summary>
	thread_local ::Internal::WorkerContext t_workerContext;
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

ThreadPool::ThreadPool(uint32_t threadCount)
{
	if (threadCount == 0)
	{
		threadCount = CpuInformation::GetPhysicalCoreCount();
		if (threadCount == 0)
		{
			threadCount = thread::hardware_concurrency();
		}
		if (threadCount == 0)
		{
			threadCount = 1;
		}
	}

	_queues.reserve(threadCount);
	for (uint32_t workerIndex = 0; workerIndex < threadCount; ++workerIndex)
	{
		_queues.push_back(make_unique<WorkStealingQueue>());
	}

	_workers.reserve(threadCount);
	for (uint32_t workerIndex = 0; workerIndex < threadCount; ++workerIndex)
	{
		_workers.emplace_back([this, workerIndex] { WorkerLoop(workerIndex); });
	}
}

ThreadPool::~ThreadPool()
{
	Shutdown();
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

void ThreadPool::Enqueue(function<void()> task)
{
	if (_stop.load(memory_order_acquire))
	{
		throw system_error(make_error_code(errc::operation_canceled), "Cannot enqueue task on a stopped ThreadPool.");
	}

	if (t_workerContext.Pool == this && t_workerContext.WorkerIndex < _queues.size())
	{
		_queues[t_workerContext.WorkerIndex]->Push(move(task));
	}
	else
	{
		const uint32_t queueCount = static_cast<uint32_t>(_queues.size());
		const uint32_t targetQueueIndex = _nextIndex.fetch_add(1, memory_order_relaxed) % queueCount;
		_queues[targetQueueIndex]->Push(move(task));
	}

	{
		lock_guard<mutex> lock(_cvMutex);
	}
	_cv.notify_one();
}

void ThreadPool::ParallelFor(uint32_t chunkCount, const function<void(uint32_t chunkIndex)>& body)
{
	if (chunkCount == 0)
	{
		return;
	}

	if (chunkCount == 1 || _workers.empty() || _stop.load(memory_order_acquire))
	{
		for (uint32_t chunkIndex = 0; chunkIndex < chunkCount; ++chunkIndex)
		{
			body(chunkIndex);
		}
		return;
	}

	auto batchState = make_shared<::Internal::ParallelBatchState>();
	batchState->RemainingChunks.store(chunkCount, memory_order_relaxed);
	batchState->BodyCallback = &body;

	for (uint32_t chunkIndex = 1; chunkIndex < chunkCount; ++chunkIndex)
	{
		Enqueue([chunkIndex, batchState]() {
			try
			{
				(*batchState->BodyCallback)(chunkIndex);
			}
			catch (...)
			{
				lock_guard<mutex> exceptionLock(batchState->ExceptionMutex);
				if (!batchState->FirstException)
				{
					batchState->FirstException = current_exception();
				}
			}

			if (batchState->RemainingChunks.fetch_sub(1, memory_order_acq_rel) == 1)
			{
				lock_guard<mutex> completionLock(batchState->BatchMutex);
				batchState->BatchCondition.notify_all();
			}
			});
	}

	// The invoking thread immediately collaborates by executing chunk 0
	try
	{
		body(0);
	}
	catch (...)
	{
		lock_guard<mutex> exceptionLock(batchState->ExceptionMutex);
		if (!batchState->FirstException)
		{
			batchState->FirstException = current_exception();
		}
	}
	batchState->RemainingChunks.fetch_sub(1, memory_order_acq_rel);

	// Collaboratively execute remaining tasks while awaiting batch completion
	while (batchState->RemainingChunks.load(memory_order_acquire) > 0)
	{
		if (TryExecuteTask())
		{
			continue;
		}

		unique_lock<mutex> waitLock(batchState->BatchMutex);
		batchState->BatchCondition.wait_for(waitLock, chrono::microseconds(50), [&batchState] {
			return batchState->RemainingChunks.load(memory_order_acquire) == 0;
			});
	}

	if (batchState->FirstException)
	{
		rethrow_exception(batchState->FirstException);
	}
}

void ThreadPool::Shutdown()
{
	bool expected = false;
	if (!_stop.compare_exchange_strong(expected, true, memory_order_acq_rel))
	{
		return;
	}

	{
		lock_guard<mutex> lock(_cvMutex);
	}
	_cv.notify_all();

	for (auto& worker : _workers)
	{
		if (worker.joinable())
		{
			worker.join();
		}
	}
	_workers.clear();
}

uint32_t ThreadPool::Size() const noexcept
{
	return static_cast<uint32_t>(_workers.size());
}

#pragma endregion // 6. Public Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void ThreadPool::WorkerLoop(uint32_t index)
{
	t_workerContext = { this, index };
	WorkStealingQueue& own = *_queues[index];

	while (!_stop.load(memory_order_acquire))
	{
		optional<WorkStealingQueue::Task> task = own.TryPop();
		if (!task)
		{
			const uint32_t count = static_cast<uint32_t>(_queues.size());
			const uint32_t start = (index + 1) % count;
			for (uint32_t offset = 0; offset < count - 1; ++offset)
			{
				const uint32_t victim = (start + offset) % count;
				task = _queues[victim]->TrySteal();
				if (task)
				{
					break;
				}
			}
		}

		if (task)
		{
			(*task)();
		}
		else
		{
			unique_lock<mutex> lock(_cvMutex);
			_cv.wait(lock, [this, &own] {
				return _stop.load(memory_order_acquire) || !own.Empty() || HasPendingWork();
			});
		}
	}
}

bool ThreadPool::TryExecuteTask()
{
	if (t_workerContext.Pool == this && t_workerContext.WorkerIndex < _queues.size())
	{
		const uint32_t ownIndex = t_workerContext.WorkerIndex;
		optional<WorkStealingQueue::Task> task = _queues[ownIndex]->TryPop();
		if (!task)
		{
			const uint32_t count = static_cast<uint32_t>(_queues.size());
			const uint32_t start = (ownIndex + 1) % count;
			for (uint32_t offset = 0; offset < count - 1; ++offset)
			{
				const uint32_t victim = (start + offset) % count;
				task = _queues[victim]->TrySteal();
				if (task)
				{
					break;
				}
			}
		}

		if (task)
		{
			(*task)();
			return true;
		}
		return false;
	}

	const uint32_t count = static_cast<uint32_t>(_queues.size());
	for (uint32_t queueIndex = 0; queueIndex < count; ++queueIndex)
	{
		optional<WorkStealingQueue::Task> task = _queues[queueIndex]->TrySteal();
		if (task)
		{
			(*task)();
			return true;
		}
	}
	return false;
}

bool ThreadPool::HasPendingWork() const
{
	for (const auto& queue : _queues)
	{
		if (!queue->Empty())
		{
			return true;
		}
	}
	return false;
}

#pragma endregion // 11. Private Methods