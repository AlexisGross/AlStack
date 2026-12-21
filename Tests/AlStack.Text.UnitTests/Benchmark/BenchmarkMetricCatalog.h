#pragma once

// 1. Standard Library Includes
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkMetricInfo.h"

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
				/// Single list of the existing measurements, in the order they are shown. The report and the results file are built from it, so a new measurement only needs its value in <c>BenchmarkMetric</c>, an entry here and its localized label.
				/// </summary>
				class BenchmarkMetricCatalog final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Static class: cannot be instantiated.
					/// </summary>
					BenchmarkMetricCatalog() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns the description of every measurement, in display order.
					/// </summary>
					/// <returns>A reference to the list. It stays valid until the process ends.</returns>
					/// <remarks>Time complexity: O(1), except for the first call, which builds the list. Thread-safe.</remarks>
					static const std::vector<BenchmarkMetricInfo>& All();

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}