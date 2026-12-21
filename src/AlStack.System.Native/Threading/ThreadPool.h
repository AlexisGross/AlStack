#pragma once

// 1. Standard Library Includes
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Threading/WorkStealingQueue.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			/// <summary>
			/// High-performance work-stealing thread pool featuring per-worker cache-aligned queues,
			/// thread-local owner push affinity, collaborative batch parallel execution, and zero-overhead idle sleeping.
			/// Designed for parallelizing massive SIMD blocks and compute pipelines with minimal latency.
			/// </summary>
			class ThreadPool final
			{
				// ==========================================
				// 3. Fields
				// ==========================================
#pragma region 3. Fields
			private:

				/// <summary>Atomic flag indicating whether the pool has been signaled to shut down.</summary>
				std::atomic<bool> _stop{ false };

				/// <summary>Collection of cache-line-aligned per-worker work-stealing queues.</summary>
				std::vector<std::unique_ptr<WorkStealingQueue>> _queues;

				/// <summary>Collection of active worker threads.</summary>
				std::vector<std::thread> _workers;

				/// <summary>Atomic round-robin index used for distributing tasks from external threads.</summary>
				std::atomic<uint32_t> _nextIndex{ 0 };

				/// <summary>Mutex guarding the condition variable for idle worker thread sleep/wake cycles.</summary>
				std::mutex _cvMutex;

				/// <summary>Condition variable used to awaken idle worker threads upon task arrival or shutdown.</summary>
				std::condition_variable _cv;

#pragma endregion // 3. Fields

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>
				/// Initializes the thread pool and spawns the specified count of worker threads.
				/// If threadCount is 0, the pool is automatically sized to match the physical processor core count.
				/// </summary>
				/// <param name="threadCount">The number of worker threads to instantiate, or 0 for automatic sizing.</param>
				/// <exception cref="std::system_error">Thrown if a worker thread cannot be started.</exception>
				/// <exception cref="std::bad_alloc">Thrown if the queues or threads cannot be allocated.</exception>
				explicit ThreadPool(uint32_t threadCount = 0);

				/// <summary>
				/// Destroys the thread pool, ensuring all pending worker threads are cleanly joined and terminated.
				/// </summary>
				~ThreadPool();

				/// <summary>Copy construction is prohibited.</summary>
				ThreadPool(const ThreadPool&) = delete;

				/// <summary>Copy assignment is prohibited.</summary>
				ThreadPool& operator=(const ThreadPool&) = delete;

				/// <summary>Move construction is prohibited.</summary>
				ThreadPool(ThreadPool&&) = delete;

				/// <summary>Move assignment is prohibited.</summary>
				ThreadPool& operator=(ThreadPool&&) = delete;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Enqueues an asynchronous task for execution across the worker pool.
				/// If invoked from an existing worker thread belonging to this pool, the task is pushed directly
				/// to the worker's local LIFO queue. If invoked externally, a round-robin target queue is selected.
				/// </summary>
				/// <param name="task">The task functor to schedule.</param>
				/// <exception cref="std::system_error">Thrown with <c>std::errc::operation_canceled</c> if the pool has been shut down.</exception>
				void Enqueue(std::function<void()> task);

				/// <summary>
				/// Dispatches a chunked workload partitioned into chunkCount tasks, blocking the calling thread
				/// until every chunk has finished execution. The calling thread actively collaborates in executing
				/// remaining tasks via work stealing while awaiting batch completion.
				/// </summary>
				/// <param name="chunkCount">The total number of discrete chunks to execute.</param>
				/// <param name="body">Functor invoked for each chunk index ranging from 0 to chunkCount - 1.</param>
				/// <exception cref="std::exception">Rethrows the first exception raised by any chunk, after every chunk has finished.</exception>
				/// <remarks>Runs every chunk on the calling thread when <paramref name="chunkCount"/> is 1, the pool has no workers, or the pool has been shut down.</remarks>
				void ParallelFor(uint32_t chunkCount, const std::function<void(uint32_t chunkIndex)>& body);

				/// <summary>
				/// Signals all worker threads to terminate processing and joins them synchronously.
				/// Safe to call multiple times; subsequent invocations are no-ops.
				/// </summary>
				void Shutdown();

				/// <summary>
				/// Obtains the total number of active worker threads managed by the pool.
				/// </summary>
				/// <returns>The thread pool size.</returns>
				[[nodiscard]] uint32_t Size() const noexcept;

#pragma endregion // 6. Public Methods

				// ==========================================
				// 11. Private Methods
				// ==========================================
#pragma region 11. Private Methods
			private:

				/// <summary>
				/// Primary execution loop executed by each worker thread in the pool.
				/// Attempts local LIFO popping, falls back to cross-queue stealing, and sleeps on a condition variable when idle.
				/// </summary>
				/// <param name="workerIndex">The zero-based index of the worker thread.</param>
				void WorkerLoop(uint32_t workerIndex);

				/// <summary>
				/// Attempts to retrieve and execute a single task from either the calling thread's local queue or via stealing.
				/// </summary>
				/// <returns>True if a task was found and executed; otherwise, false.</returns>
				bool TryExecuteTask();

				/// <summary>
				/// Checks whether any worker queue currently holds at least one pending task.
				/// </summary>
				/// <returns>True if at least one queue is non-empty; otherwise, false.</returns>
				[[nodiscard]] bool HasPendingWork() const;

#pragma endregion // 11. Private Methods
			};
		}
	}
}