#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/MemorySample.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Benchmark
			{
				/// <summary>
				/// Reads and trims the memory used by the current process. It has no state; every member can be called from any thread.
				/// </summary>
				class ProcessMemory final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Static class: cannot be instantiated.
					/// </summary>
					ProcessMemory() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Asks Windows to return the free pages of every heap of the process (<c>HeapOptimizeResources</c>).
					/// Without it, memory left over by one document would be reused by the next one and hide its cost.
					/// </summary>
					/// <exception cref="Platform::COMException">Thrown if Windows rejects the request.</exception>
					static void ReleaseUnusedHeap();

					/// <summary>
					/// Reads the memory in use at this moment.
					/// </summary>
					/// <returns>The total memory of the app and the bytes allocated in its heap, both in mebibytes.</returns>
					/// <exception cref="Platform::COMException">Thrown if Windows cannot summarize the heap.</exception>
					/// <remarks>Time complexity: O(h), where h is the number of heap segments. It locks the heap while it runs.</remarks>
					static MemorySample Sample();

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}