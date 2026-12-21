#pragma once

// 1. Standard Library Includes
#include <vector>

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
				/// Summarizes a set of samples in a single value.
				/// </summary>
				class SampleStatistics final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Static class: cannot be instantiated.
					/// </summary>
					SampleStatistics() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns the value below which the given fraction of the samples falls. Between two samples, it interpolates linearly.
					/// </summary>
					/// <param name="samples">The samples, in any order and unit. They are sorted in a copy.</param>
					/// <param name="fraction">Fraction of the samples, from 0 (the lowest one) to 1 (the highest one). For example, 0.95 gives the 95th percentile.</param>
					/// <returns>The percentile, in the unit of the samples, or NaN when there are none.</returns>
					/// <remarks>Time complexity: O(n log n).</remarks>
					static double Percentile(std::vector<double> samples, double fraction);

					/// <summary>
					/// Returns the value that splits the samples in two halves. Unlike the mean, an isolated slow sample barely changes it.
					/// </summary>
					/// <param name="samples">The samples, in any order and unit. They are sorted in a copy.</param>
					/// <returns>The median, in the unit of the samples, or NaN when there are none.</returns>
					/// <remarks>Time complexity: O(n log n).</remarks>
					static double Median(std::vector<double> samples);

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}