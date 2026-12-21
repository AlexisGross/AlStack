#pragma once

// 1. Standard Library Includes
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkReportRow.h"
#include "Benchmark/BenchmarkSession.h"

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
				/// Turns the results into the localized texts of the results dialog.
				/// </summary>
				class BenchmarkReport final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Static class: cannot be instantiated.
					/// </summary>
					BenchmarkReport() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Builds one row per measurement. Each value is the median of all the runs of that control.
					/// </summary>
					/// <param name="session">The results to summarize.</param>
					/// <returns>The rows, in the order of <c>BenchmarkMetricCatalog</c>.</returns>
					/// <remarks>Must be called on the UI thread, because it loads localized resources.</remarks>
					static std::vector<BenchmarkReportRow> Rows(const BenchmarkSession& session);

					/// <summary>
					/// Describes when the benchmark finished and how it was configured.
					/// </summary>
					/// <param name="session">The results to describe.</param>
					/// <returns>The local date and time, the number of lines and the number of runs, in the language of the user.</returns>
					static Platform::String^ Description(const BenchmarkSession& session);

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}