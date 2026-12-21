#pragma once

// 1. Standard Library Includes
#include <map>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkControl.h"
#include "Benchmark/BenchmarkMetric.h"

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
				/// Values measured on one control in one run.
				/// </summary>
				struct BenchmarkCaseResult
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// The control that was measured.
					/// </summary>
					BenchmarkControl control = BenchmarkControl::Native;

					/// <summary>
					/// Value of each measurement, in the unit given by <c>BenchmarkMetricCatalog</c>. A measurement that was not taken has no entry.
					/// </summary>
					std::map<BenchmarkMetric, double> values;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}