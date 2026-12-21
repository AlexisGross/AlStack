#include "pch.h"

// 1. Related Header
#include "Benchmark/SelectionStep.h"

// 2. Standard Library Includes
#include <algorithm>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkSettings.h"
#include "Benchmark/SampleStatistics.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::Text::UnitTests::Benchmark::Settings;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wchar_t* SelectionStep::OperationKey() const
{
	return L"Benchmark_Operation_Selecting";
}

bool SelectionStep::Advance(BenchmarkCaseContext& context)
{
	if (_frames++ == 0)
	{
		_passTime.Restart();
		_testTime.Restart();
	}
	else
	{
		_frameIntervals.push_back(_frameTime.ElapsedMs());
	}
	_frameTime.Restart();

	const double progress = (std::min)(_passTime.ElapsedMs() / (SelectionPassSeconds * 1000.0), 1.0);
	const double fraction = _pass % 2 == 0 ? progress : 1.0 - progress;
	const int start = context.document.LineStart(SelectionFirstLine);
	const int end = context.document.LineEnd(SelectionLastLine);
	context.textBox.Select(start, start + static_cast<int>(fraction * (end - start)));
	if (progress < 1.0)
	{
		return false;
	}

	_passTime.Restart();
	if (++_pass < 2 * SelectionCycles)
	{
		return false;
	}
	context.result.values[BenchmarkMetric::SelectionRate] = static_cast<double>(_frameIntervals.size()) * 1000.0 / _testTime.ElapsedMs();
	context.result.values[BenchmarkMetric::SelectionSlowFrame] = SampleStatistics::Percentile(_frameIntervals, Settings::SlowFrameFraction);
	return true;
}

#pragma endregion // 6. Public Methods