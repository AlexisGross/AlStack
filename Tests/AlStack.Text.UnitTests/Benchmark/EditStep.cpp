#include "pch.h"

// 1. Related Header
#include "Benchmark/EditStep.h"

// 2. Standard Library Includes
#include <string>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkSettings.h"
#include "Benchmark/SampleStatistics.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace Platform;

namespace
{
	/// <summary>Kinds of edit: replace, insert and delete a line.</summary>
	constexpr int EditKinds = 3;

	/// <summary>Measurement of the synchronous call of each kind of edit.</summary>
	constexpr BenchmarkMetric CallMetrics[EditKinds] = { BenchmarkMetric::ReplaceCall, BenchmarkMetric::InsertCall, BenchmarkMetric::DeleteCall };

	/// <summary>Measurement up to the next frame of each kind of edit.</summary>
	constexpr BenchmarkMetric TotalMetrics[EditKinds] = { BenchmarkMetric::ReplaceTotal, BenchmarkMetric::InsertTotal, BenchmarkMetric::DeleteTotal };

	/// <summary>Line inserted and then deleted, with its line break.</summary>
	constexpr wchar_t InsertedLine[] = L"[Benchmark] 👍🏽 日本語\n";
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wchar_t* EditStep::OperationKey() const
{
	return L"Benchmark_Operation_Editing";
}

bool EditStep::Advance(BenchmarkCaseContext& context)
{
	if (_edits > 0)
	{
		_samples[TotalMetrics[(_edits - 1) % EditKinds]].push_back(_editTime.ElapsedMs());
	}
	if (_edits == EditKinds * context.textBox.EditRepeats())
	{
		for (const auto& entry : _samples)
		{
			context.result.values[entry.first] = SampleStatistics::Median(entry.second);
		}
		return true;
	}

	_editTime.Restart();
	ApplyEdit(context);
	_samples[CallMetrics[_edits % EditKinds]].push_back(_editTime.ElapsedMs());
	++_edits;
	return false;
}

#pragma endregion // 6. Public Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void EditStep::ApplyEdit(const BenchmarkCaseContext& context) const
{
	const int start = context.document.LineStart(Settings::EditedLine);
	const int insertedLength = static_cast<int>(wcslen(InsertedLine));
	switch (_edits % EditKinds)
	{
	case 0:
	{
		// Two contents of the same length alternate, so the offsets stay valid and an even number of turns restores the line.
		const int end = context.document.LineEnd(Settings::EditedLine);
		const bool restore = (_edits / EditKinds) % 2 != 0;
		const std::wstring filler(static_cast<size_t>(end) - start, L'x');
		context.textBox.Replace(start, end, restore ? context.document.LineContent(Settings::EditedLine) : ref new String(filler.c_str()));
		break;
	}
	case 1:
		context.textBox.Replace(start, start, ref new String(InsertedLine));
		break;
	default:
		context.textBox.Replace(start, start + insertedLength, ref new String());
		break;
	}
}

#pragma endregion // 11. Private Methods
