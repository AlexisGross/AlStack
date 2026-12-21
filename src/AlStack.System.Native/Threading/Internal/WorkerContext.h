#pragma once

// 1. Standard Library Includes
#include <cstdint>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations
namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			class ThreadPool;
		}
	}
}

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			namespace Internal
			{
				/// <summary>
				/// Identifies the thread pool and queue that the current worker thread belongs to.
				/// </summary>
				/// <remarks>Stored in a <c>thread_local</c> variable so that tasks enqueued from a worker go to that worker's own queue.</remarks>
				struct WorkerContext
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields

				public:

					/// <summary>The pool that owns the current worker thread, or null on threads that are not pool workers.</summary>
					const AlStack::System::Native::ThreadPool* Pool = nullptr;

					/// <summary>The zero-based index of the current worker and of its work-stealing queue.</summary>
					uint32_t WorkerIndex = 0;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}