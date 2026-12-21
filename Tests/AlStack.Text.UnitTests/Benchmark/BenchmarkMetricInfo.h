#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkMetric.h"
#include "Benchmark/BenchmarkUnit.h"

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
				/// Describes one measurement: how it is stored in the results file and how it is shown.
				/// </summary>
				struct BenchmarkMetricInfo
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// The measurement this entry describes.
					/// </summary>
					BenchmarkMetric metric;

					/// <summary>
					/// Name of the measurement in the results file. Renaming it makes the files saved before lose that value.
					/// </summary>
					const wchar_t* name;

					/// <summary>
					/// Key, in <c>Resources.resw</c>, of the localized text that names the measurement in the results dialog.
					/// </summary>
					const wchar_t* labelKey;

					/// <summary>
					/// Unit of the stored value. It also decides how the value is formatted.
					/// </summary>
					BenchmarkUnit unit;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}