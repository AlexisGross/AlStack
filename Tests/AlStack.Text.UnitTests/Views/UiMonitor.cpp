#include "pch.h"

// 1. Related Header
#include "Views/UiMonitor.h"

// 2. Standard Library Includes
#include <cmath>
#include <string>

// 3. Platform Includes
#include <ppltasks.h>

// 4. Project Includes
#include "TestUtilities.h"
#include "Views/DisplayProbe.h"

using namespace AlStack::Text;
using namespace AlStack::Text::UnitTests::Views;
using namespace AlStack::UnitTests::Utilities;
using namespace concurrency;
using namespace Platform;
using namespace std;
using namespace Windows::Foundation;
using namespace Windows::Graphics::Display;
using namespace Windows::Globalization::NumberFormatting;
using namespace Windows::UI::Core;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Media;

namespace
{
	/// <summary>Period over which frames are counted, in milliseconds.</summary>
	constexpr double CountedPeriodMs = 1000.0;

	/// <summary>Time between updates of the frames per second, in milliseconds.</summary>
	constexpr double FramesUpdateMs = 250.0;

	/// <summary>Time between checks of the position of the window, in milliseconds.</summary>
	constexpr double DisplayCheckMs = 1000.0;
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

UiMonitor::UiMonitor(TextBlock^ refreshRateText, TextBlock^ resolutionText, TextBlock^ framesText)
	: _refreshRateText(refreshRateText), _resolutionText(resolutionText), _framesText(framesText)
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

void UiMonitor::Start()
{
	_clock.Restart();
	UpdateDisplay();
	_renderingToken = CompositionTarget::Rendering += ref new EventHandler<Object^>(this, &UiMonitor::OnRendering);
}

#pragma endregion // 10. Internal Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void UiMonitor::OnRendering(Object^ sender, Object^ e)
{
	const double now = _clock.ElapsedMs();
	_frameTimes.push_back(now);
	while (_frameTimes.size() > 2 && now - _frameTimes[1] >= CountedPeriodMs)
	{
		_frameTimes.pop_front();
	}

	if (now - _framesShownAt >= FramesUpdateMs && _frameTimes.size() > 1)
	{
		_framesShownAt = now;
		ShowFrames();
	}
	if (now - _displayCheckedAt >= DisplayCheckMs)
	{
		_displayCheckedAt = now;
		UpdateDisplay();
	}
}

void UiMonitor::ShowFrames()
{
	const double rate = static_cast<double>(_frameTimes.size() - 1) * 1000.0 / (_frameTimes.back() - _frameTimes.front());
	// One decimal below 10 FPS, none above; the decimal separator follows the user's language.
	DecimalFormatter^ formatter = ref new DecimalFormatter();
	formatter->FractionDigits = rate < 10.0 ? 1 : 0;
	IncrementNumberRounder^ rounder = ref new IncrementNumberRounder();
	rounder->Increment = rate < 10.0 ? 0.1 : 1.0;
	formatter->NumberRounder = rounder;
	_framesText->Text = CompositeFormat::Format(ref new String(GetLoc(L"Monitor_Fps").c_str()), formatter->Format(rate));
}

void UiMonitor::UpdateDisplay()
{
	const Rect bounds = CoreWindow::GetForCurrentThread()->Bounds;
	const double scale = DisplayInformation::GetForCurrentView()->RawPixelsPerViewPixel;
	const Point center(
		static_cast<float>((bounds.X + bounds.Width / 2.0) * scale),
		static_cast<float>((bounds.Y + bounds.Height / 2.0) * scale));
	if (_describing || (center.X == _describedCenter.X && center.Y == _describedCenter.Y))
	{
		return;
	}

	_describing = true;
	_describedCenter = center;
	DisplayProbe::DescribeAsync(lround(center.X), lround(center.Y)).then([this](DisplayDetails details)
	{
		_describing = false;
		String^ rate = details.refreshRate > 0 ? details.refreshRate.ToString() : L"—";
		_refreshRateText->Text = CompositeFormat::Format(ref new String(GetLoc(L"Monitor_Hz").c_str()), rate);
		_resolutionText->Text = details.number == 0
			? ref new String()
			: CompositeFormat::Format(ref new String(GetLoc(L"Monitor_Display").c_str()), details.number.ToString(), details.width.ToString(), details.height.ToString());
	}, task_continuation_context::use_current());
}

#pragma endregion // 11. Private Methods