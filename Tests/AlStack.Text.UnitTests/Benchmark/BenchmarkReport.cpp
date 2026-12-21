#include "pch.h"

// 1. Related Header
#include "Benchmark/BenchmarkReport.h"

// 2. Standard Library Includes
#include <cmath>
#include <string>
#include <utility>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkMetricCatalog.h"
#include "Benchmark/SampleStatistics.h"
#include "TestUtilities.h"

using namespace AlStack::Text;
using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::UnitTests::Utilities;
using namespace Platform;
using namespace std;
using namespace Windows::Foundation;
using namespace Windows::Globalization::DateTimeFormatting;
using namespace Windows::Globalization::NumberFormatting;

namespace
{
	/// <summary>Formats a number with the conventions of the user's language.</summary>
	/// <param name="value">The number.</param>
	/// <param name="decimals">Decimals to show.</param>
	/// <returns>The formatted number.</returns>
	wstring FormatNumber(double value, int decimals)
	{
		DecimalFormatter^ formatter = ref new DecimalFormatter();
		IncrementNumberRounder^ rounder = ref new IncrementNumberRounder();
		rounder->Increment = pow(10.0, -decimals);
		formatter->NumberRounder = rounder;
		formatter->FractionDigits = decimals;
		formatter->IsGrouped = true;
		return formatter->Format(value)->Data();
	}

	/// <summary>Formats a measurement with its unit; times of one second or more are shown in seconds.</summary>
	/// <param name="value">The value; NaN when there is no data.</param>
	/// <param name="unit">Its unit.</param>
	/// <returns>The formatted value, or a dash when there is no data.</returns>
	String^ FormatValue(double value, BenchmarkUnit unit)
	{
		String^ text = L"—";
		if (!isnan(value))
		{
			switch (unit)
			{
			case BenchmarkUnit::Milliseconds:
				text = value >= 1000.0
					? CompositeFormat::Format(ref new String(GetLoc(L"Benchmark_Unit_Seconds").c_str()), ref new String(FormatNumber(value / 1000.0, 2).c_str()))
					: CompositeFormat::Format(ref new String(GetLoc(L"Benchmark_Unit_Milliseconds").c_str()), ref new String(FormatNumber(value, value < 10.0 ? 2 : 1).c_str()));
				break;
			case BenchmarkUnit::FramesPerSecond:
				text = ref new String(FormatNumber(value, 1).c_str());
				break;
			case BenchmarkUnit::Megabytes:
				text = CompositeFormat::Format(ref new String(GetLoc(L"Benchmark_Unit_Megabytes").c_str()), ref new String(FormatNumber(value, 1).c_str()));
				break;
			}
		}
		return text;
	}

	/// <summary>Returns the median of a measurement over all runs of a control.</summary>
	/// <param name="session">The results.</param>
	/// <param name="control">The control.</param>
	/// <param name="metric">The measurement.</param>
	/// <returns>The median, or NaN when there is no data.</returns>
	double MedianOfRuns(const BenchmarkSession& session, BenchmarkControl control, BenchmarkMetric metric)
	{
		vector<double> samples;
		for (const BenchmarkCaseResult& result : session.cases)
		{
			const auto value = result.values.find(metric);
			if (result.control == control && value != result.values.end())
			{
				samples.push_back(value->second);
			}
		}
		return SampleStatistics::Median(move(samples));
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

vector<BenchmarkReportRow> BenchmarkReport::Rows(const BenchmarkSession& session)
{
	vector<BenchmarkReportRow> rows;
	for (const BenchmarkMetricInfo& info : BenchmarkMetricCatalog::All())
	{
		rows.push_back({
			ref new String(GetLoc(info.labelKey).c_str()),
			FormatValue(MedianOfRuns(session, BenchmarkControl::Native, info.metric), info.unit),
			FormatValue(MedianOfRuns(session, BenchmarkControl::AlStack, info.metric), info.unit) });
	}
	return rows;
}

String^ BenchmarkReport::Description(const BenchmarkSession& session)
{
	DateTime finishedAt = {};
	finishedAt.UniversalTime = session.finishedAt;
	return CompositeFormat::Format(
		ref new String(GetLoc(L"Benchmark_Results_Description").c_str()),
		(ref new DateTimeFormatter("shortdate shorttime"))->Format(finishedAt),
		ref new String(FormatNumber(session.lines, 0).c_str()),
		ref new String(FormatNumber(session.runs, 0).c_str()));
}

#pragma endregion // 6. Public Methods