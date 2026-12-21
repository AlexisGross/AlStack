#include "pch.h"

// 1. Related Header
#include "Benchmark/ScrollStep.h"

// 2. Standard Library Includes
#include <algorithm>
#include <cmath>

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkSettings.h"
#include "Benchmark/SampleStatistics.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace Windows::UI::Core;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Media;

namespace
{
	/// <summary>Pixels of difference below which two offsets are the same.</summary>
	constexpr double OffsetTolerance = 0.5;
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wchar_t* ScrollStep::OperationKey() const
{
	return L"Benchmark_Operation_Scrolling";
}

bool ScrollStep::Advance(BenchmarkCaseContext& context)
{
	if (_scrollViewer == nullptr)
	{
		Prepare(context);
	}

	const double offset = _scrollViewer->VerticalOffset;
	if (std::abs(offset - _lastOffset) >= OffsetTolerance)
	{
		_changeIntervals.push_back(_sinceLastChange.ElapsedMs());
		_sinceLastChange.Restart();
		_lastOffset = offset;
	}

	// Each pass ends on its exact end point, and the next one only starts once the control got there.
	const bool goingDown = _pass % 2 == 0;
	const double progress = (std::min)(_passTime.ElapsedMs() / (Settings::ScrollPassSeconds * 1000.0), 1.0);
	const double target = _bottomOffset * (goingDown ? progress : 1.0 - progress);
	if (progress >= 1.0 && std::abs(offset - target) < OffsetTolerance)
	{
		if (++_pass >= 2 * Settings::ScrollCycles)
		{
			context.result.values[BenchmarkMetric::ScrollRate] = static_cast<double>(_changeIntervals.size()) * 1000.0 / _testTime.ElapsedMs();
			context.result.values[BenchmarkMetric::ScrollSlowFrame] = SampleStatistics::Percentile(_changeIntervals, Settings::SlowFrameFraction);
			return true;
		}
		_passTime.Restart();
		return false;
	}

	RequestOffset(target);
	return false;
}

#pragma endregion // 6. Public Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void ScrollStep::Prepare(const BenchmarkCaseContext& context)
{
	_scrollViewer = FindScrollViewer(context.textBox.Element());
	if (_scrollViewer == nullptr)
	{
		throw ref new Platform::FailureException();
	}

	const double lineHeight = _scrollViewer->ExtentHeight / context.document.LineCount();
	_bottomOffset = (std::min)(lineHeight * Settings::ScrollLastLine, _scrollViewer->ScrollableHeight);
	_lastOffset = _scrollViewer->VerticalOffset;
	_passTime.Restart();
	_sinceLastChange.Restart();
	_testTime.Restart();
}

void ScrollStep::RequestOffset(double offset)
{
	if (*_requestPending)
	{
		return;
	}

	*_requestPending = true;
	ScrollViewer^ scrollViewer = _scrollViewer;
	const std::shared_ptr<bool> requestPending = _requestPending;
	scrollViewer->Dispatcher->RunAsync(CoreDispatcherPriority::Normal, ref new DispatchedHandler([scrollViewer, requestPending, offset]()
	{
		*requestPending = false;
		scrollViewer->ChangeView(nullptr, offset, nullptr, true);
	}));
}

ScrollViewer^ ScrollStep::FindScrollViewer(DependencyObject^ root)
{
	ScrollViewer^ scrollViewer = dynamic_cast<ScrollViewer^>(root);
	const int childCount = scrollViewer == nullptr ? VisualTreeHelper::GetChildrenCount(root) : 0;
	for (int index = 0; index < childCount && scrollViewer == nullptr; ++index)
	{
		scrollViewer = FindScrollViewer(VisualTreeHelper::GetChild(root, index));
	}
	return scrollViewer;
}

#pragma endregion // 11. Private Methods
