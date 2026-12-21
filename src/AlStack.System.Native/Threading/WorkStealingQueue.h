#pragma once

// 1. Standard Library Includes
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <utility>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			/// <summary>
			/// Lock-based work-stealing queue designed for individual worker threads within a ThreadPool.
			/// Aligned to a 64-byte boundary to completely eradicate false sharing on modern CPU L1/L2 cache lines.
			/// Supports low-latency LIFO push and pop for the owning thread (maximizing CPU cache locality)
			/// and concurrent FIFO stealing for victim threads.
			/// </summary>
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4324) // Intentional 64-byte cache-line alignment introduces trailing padding.
#endif // _MSC_VER
			class alignas(64) WorkStealingQueue final
			{
				// ==========================================
				// 1. Type Aliases and Nested Types
				// ==========================================
#pragma region 1. Type Aliases and Nested Types
			public:

				/// <summary>Represents an executable asynchronous task functor.</summary>
				using Task = std::function<void()>;

#pragma endregion // 1. Type Aliases and Nested Types

				// ==========================================
				// 3. Fields
				// ==========================================
#pragma region 3. Fields
			private:

				/// <summary>Synchronization primitive guarding concurrent access to the internal task deque.</summary>
				std::mutex _mutex;

				/// <summary>Internal double-ended queue storing pending tasks.</summary>
				std::deque<Task> _queue;

#pragma endregion // 3. Fields

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>Constructs an empty work-stealing queue.</summary>
				WorkStealingQueue() = default;

				/// <summary>Copy construction is prohibited to preserve queue identity and synchronization invariants.</summary>
				WorkStealingQueue(const WorkStealingQueue&) = delete;

				/// <summary>Copy assignment is prohibited to preserve queue identity and synchronization invariants.</summary>
				WorkStealingQueue& operator=(const WorkStealingQueue&) = delete;

				/// <summary>Move construction is prohibited to maintain cache line alignment and fixed references.</summary>
				WorkStealingQueue(WorkStealingQueue&&) = delete;

				/// <summary>Move assignment is prohibited to maintain cache line alignment and fixed references.</summary>
				WorkStealingQueue& operator=(WorkStealingQueue&&) = delete;

				/// <summary>Destroys the queue and releases all internal state.</summary>
				~WorkStealingQueue() = default;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Pushes a task to the front of the queue (LIFO ordering for local worker cache locality).
				/// Thread-safe.
				/// </summary>
				/// <param name="task">The task functor to insert into the queue.</param>
				void Push(Task task)
				{
					std::lock_guard<std::mutex> lock(_mutex);
					_queue.push_front(std::move(task));
				}

				/// <summary>
				/// Pops a task from the front of the queue (LIFO for owner thread).
				/// Thread-safe.
				/// </summary>
				/// <returns>The popped task, or std::nullopt if the queue is empty.</returns>
				[[nodiscard]] std::optional<Task> TryPop()
				{
					std::lock_guard<std::mutex> lock(_mutex);
					if (_queue.empty())
					{
						return std::nullopt;
					}
					Task task = std::move(_queue.front());
					_queue.pop_front();
					return task;
				}

				/// <summary>
				/// Steals a task from the back of the queue (FIFO ordering to minimize contention with owner).
				/// Thread-safe.
				/// </summary>
				/// <returns>The stolen task, or std::nullopt if the queue is empty.</returns>
				[[nodiscard]] std::optional<Task> TrySteal()
				{
					std::lock_guard<std::mutex> lock(_mutex);
					if (_queue.empty())
					{
						return std::nullopt;
					}
					Task task = std::move(_queue.back());
					_queue.pop_back();
					return task;
				}

				/// <summary>
				/// Checks whether the queue contains any pending tasks.
				/// Thread-safe.
				/// </summary>
				/// <returns>True if the queue has no tasks; otherwise, false.</returns>
				[[nodiscard]] bool Empty()
				{
					std::lock_guard<std::mutex> lock(_mutex);
					return _queue.empty();
				}

#pragma endregion // 6. Public Methods
			};
#ifdef _MSC_VER
#pragma warning(pop)
#endif // _MSC_VER
		}
	}
}