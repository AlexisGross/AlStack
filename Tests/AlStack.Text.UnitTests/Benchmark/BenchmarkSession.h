#pragma once

// 1. Standard Library Includes
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkCaseResult.h"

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
				/// Results of a complete benchmark, as saved in the results file.
				/// </summary>
				struct BenchmarkSession
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// Number of lines of the document used in the tests.
					/// </summary>
					int lines = 0;

					/// <summary>
					/// Number of times the whole set of tests was repeated on each control.
					/// </summary>
					int runs = 0;

					/// <summary>
					/// Moment the benchmark finished, in the format of <c>Windows::Foundation::DateTime::UniversalTime</c>: intervals of 100 nanoseconds since January 1, 1601 (UTC).
					/// </summary>
					long long finishedAt = 0;

					/// <summary>
					/// One entry per control and run, in the order they were measured. Empty when there are no results.
					/// </summary>
					std::vector<BenchmarkCaseResult> cases;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}