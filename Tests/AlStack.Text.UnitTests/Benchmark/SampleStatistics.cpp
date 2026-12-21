#include "pch.h"

// 1. Related Header
#include "Benchmark/SampleStatistics.h"

// 2. Standard Library Includes
#include <algorithm>
#include <limits>
#include <utility>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::UnitTests::Benchmark;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

double SampleStatistics::Percentile(std::vector<double> samples, double fraction)
{
	if (samples.empty())
	{
		return std::numeric_limits<double>::quiet_NaN();
	}
	std::sort(samples.begin(), samples.end());
	const double position = fraction * static_cast<double>(samples.size() - 1);
	const size_t lower = static_cast<size_t>(position);
	const size_t upper = (std::min)(lower + 1, samples.size() - 1);
	return samples[lower] + (samples[upper] - samples[lower]) * (position - static_cast<double>(lower));
}

double SampleStatistics::Median(std::vector<double> samples)
{
	return Percentile(std::move(samples), 0.5);
}

#pragma endregion // 6. Public Methods
