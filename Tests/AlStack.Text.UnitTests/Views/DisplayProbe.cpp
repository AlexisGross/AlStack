#include "pch.h"

// 1. Related Header
#include "Views/DisplayProbe.h"

// 2. Standard Library Includes
#include <cmath>
#include <vector>

// 3. Platform Includes
#include <dxgi1_4.h>
#include <wrl/client.h>

// 4. Project Includes
#include "Benchmark/SampleStatistics.h"
#include "Benchmark/Stopwatch.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::Text::UnitTests::Views;
using namespace concurrency;
using namespace Microsoft::WRL;

namespace
{
	/// <summary>Vertical blanks timed.</summary>
	constexpr int TimedBlanks = 60;

	/// <summary>Prefix of the device names DXGI returns, before the number of the screen.</summary>
	constexpr wchar_t DevicePrefix[] = L"\\\\.\\DISPLAY";

	/// <summary>Times the vertical blanks of a screen. Blocks the calling thread.</summary>
	/// <param name="output">The screen.</param>
	/// <returns>The refresh rate, or 0 when the screen does not report vertical blanks.</returns>
	int MeasureRefreshRate(IDXGIOutput* output)
	{
		std::vector<double> intervals;
		if (FAILED(output->WaitForVBlank()))
		{
			return 0;
		}
		Stopwatch stopwatch;
		for (int blank = 0; blank < TimedBlanks; ++blank)
		{
			stopwatch.Restart();
			if (FAILED(output->WaitForVBlank()))
			{
				return 0;
			}
			intervals.push_back(stopwatch.ElapsedMs());
		}

		// A late wake-up can skip blanks: each interval counts as the whole number of periods it holds.
		const double period = SampleStatistics::Median(intervals);
		double elapsed = 0;
		double periods = 0;
		for (const double interval : intervals)
		{
			elapsed += interval;
			periods += std::round(interval / period);
		}
		return static_cast<int>(std::round(periods * 1000.0 / elapsed));
	}

	/// <summary>Finds and describes the screen that contains a point. Blocks the calling thread.</summary>
	/// <param name="x">Horizontal position in physical desktop pixels.</param>
	/// <param name="y">Vertical position in physical desktop pixels.</param>
	/// <returns>The screen; with number 0 when no screen contains the point.</returns>
	DisplayDetails Describe(long x, long y)
	{
		DisplayDetails details;
		ComPtr<IDXGIFactory1> factory;
		if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
		{
			return details;
		}

		ComPtr<IDXGIAdapter1> adapter;
		for (UINT adapterIndex = 0; SUCCEEDED(factory->EnumAdapters1(adapterIndex, adapter.ReleaseAndGetAddressOf())); ++adapterIndex)
		{
			ComPtr<IDXGIOutput> output;
			for (UINT outputIndex = 0; SUCCEEDED(adapter->EnumOutputs(outputIndex, output.ReleaseAndGetAddressOf())); ++outputIndex)
			{
				DXGI_OUTPUT_DESC description = {};
				if (FAILED(output->GetDesc(&description)))
				{
					continue;
				}
				const RECT& area = description.DesktopCoordinates;
				if (x < area.left || x >= area.right || y < area.top || y >= area.bottom)
				{
					continue;
				}

				const size_t prefixLength = wcslen(DevicePrefix);
				if (wcsncmp(description.DeviceName, DevicePrefix, prefixLength) == 0)
				{
					details.number = _wtoi(description.DeviceName + prefixLength);
				}
				details.width = area.right - area.left;
				details.height = area.bottom - area.top;
				details.refreshRate = MeasureRefreshRate(output.Get());
				return details;
			}
		}
		return details;
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

task<DisplayDetails> DisplayProbe::DescribeAsync(long x, long y)
{
	return create_task([x, y]() { return Describe(x, y); });
}

#pragma endregion // 6. Public Methods