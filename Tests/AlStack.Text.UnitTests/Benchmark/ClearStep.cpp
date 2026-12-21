#include "pch.h"

// 1. Related Header
#include "Benchmark/ClearStep.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::UnitTests::Benchmark;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wchar_t* ClearStep::OperationKey() const
{
	return L"Benchmark_Operation_Clearing";
}

bool ClearStep::Advance(BenchmarkCaseContext& context)
{
	if (_cleared)
	{
		context.result.values[BenchmarkMetric::Clear] = _stopwatch.ElapsedMs();
		return true;
	}

	_cleared = true;
	_stopwatch.Restart();
	context.textBox.SetText(ref new Platform::String());
	return false;
}

#pragma endregion // 6. Public Methods
