#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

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
				/// Memory used by the whole process at one moment. Every value is in mebibytes (MiB, 1,048,576 bytes).
				/// </summary>
				struct MemorySample
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// Total memory Windows charges to the app, in mebibytes, as reported by <c>Windows::System::MemoryManager::AppMemoryUsage</c>.
					/// It includes heap pages that are already free but kept for reuse, graphics resources and caches, not only the document.
					/// </summary>
					double app = 0;

					/// <summary>
					/// Bytes currently allocated in the process heap (<c>GetProcessHeap</c>), in mebibytes.
					/// Memory already freed is not counted, so it shows what the loaded document really occupies.
					/// </summary>
					double heap = 0;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}