#pragma once

// 1. Standard Library Includes
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			namespace Internal
			{
				/// <summary>
				/// Shared completion state of one <c>ThreadPool::ParallelFor</c> batch.
				/// </summary>
				/// <remarks>
				/// Owned through a <c>std::shared_ptr</c> by the invoking thread and by every enqueued chunk, so it outlives whichever finishes last.
				/// Only the first exception raised by any chunk is retained and rethrown to the caller.
				/// </remarks>
				struct ParallelBatchState
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields

				public:

					/// <summary>The number of chunks that have not finished yet.</summary>
					std::atomic<uint32_t> RemainingChunks{ 0 };

					/// <summary>Mutex paired with <see cref="BatchCondition"/> to wait for batch completion.</summary>
					std::mutex BatchMutex;

					/// <summary>Signaled when the last chunk finishes.</summary>
					std::condition_variable BatchCondition;

					/// <summary>Guards <see cref="FirstException"/>.</summary>
					std::mutex ExceptionMutex;

					/// <summary>The first exception raised by any chunk, or null when every chunk succeeded.</summary>
					std::exception_ptr FirstException;

					/// <summary>Non-owning pointer to the loop body, which lives on the invoking thread's stack for the whole batch.</summary>
					const std::function<void(uint32_t)>* BodyCallback = nullptr;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}