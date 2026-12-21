#include "pch.h"

// 1. Related Header
#include "Benchmark/AssignStep.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::UnitTests::Benchmark;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wchar_t* AssignStep::OperationKey() const
{
	return L"Benchmark_Operation_Assigning";
}

bool AssignStep::Advance(BenchmarkCaseContext& context)
{
	if (_assigned)
	{
		context.result.values[BenchmarkMetric::AssignFirstFrame] = _stopwatch.ElapsedMs();
		return true;
	}

	_assigned = true;
	_stopwatch.Restart();
	context.textBox.SetText(context.document.Text());
	const double callMs = _stopwatch.ElapsedMs();
	context.textBox.Element()->UpdateLayout();
	context.result.values[BenchmarkMetric::AssignCall] = callMs;
	context.result.values[BenchmarkMetric::AssignLayout] = _stopwatch.ElapsedMs() - callMs;
	return false;
}

#pragma endregion // 6. Public Methods