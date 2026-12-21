#include "pch.h"

// 1. Related Header
#include "Benchmark/BenchmarkMetricCatalog.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace std;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const vector<BenchmarkMetricInfo>& BenchmarkMetricCatalog::All()
{
	static const vector<BenchmarkMetricInfo> catalog =
	{
		{ BenchmarkMetric::AssignCall, L"AssignCall", L"Benchmark_Metric_AssignCall", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::AssignLayout, L"AssignLayout", L"Benchmark_Metric_AssignLayout", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::AssignFirstFrame, L"AssignFirstFrame", L"Benchmark_Metric_AssignFirstFrame", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::Clear, L"Clear", L"Benchmark_Metric_Clear", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::ScrollRate, L"ScrollRate", L"Benchmark_Metric_ScrollRate", BenchmarkUnit::FramesPerSecond },
		{ BenchmarkMetric::ScrollSlowFrame, L"ScrollSlowFrame", L"Benchmark_Metric_ScrollSlowFrame", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::SelectionRate, L"SelectionRate", L"Benchmark_Metric_SelectionRate", BenchmarkUnit::FramesPerSecond },
		{ BenchmarkMetric::SelectionSlowFrame, L"SelectionSlowFrame", L"Benchmark_Metric_SelectionSlowFrame", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::ReplaceCall, L"ReplaceCall", L"Benchmark_Metric_ReplaceCall", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::ReplaceTotal, L"ReplaceTotal", L"Benchmark_Metric_ReplaceTotal", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::InsertCall, L"InsertCall", L"Benchmark_Metric_InsertCall", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::InsertTotal, L"InsertTotal", L"Benchmark_Metric_InsertTotal", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::DeleteCall, L"DeleteCall", L"Benchmark_Metric_DeleteCall", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::DeleteTotal, L"DeleteTotal", L"Benchmark_Metric_DeleteTotal", BenchmarkUnit::Milliseconds },
		{ BenchmarkMetric::HeapMemory, L"HeapMemory", L"Benchmark_Metric_HeapMemory", BenchmarkUnit::Megabytes },
		{ BenchmarkMetric::AppMemoryPeak, L"AppMemoryPeak", L"Benchmark_Metric_AppMemoryPeak", BenchmarkUnit::Megabytes }
	};
	return catalog;
}

#pragma endregion // 6. Public Methods