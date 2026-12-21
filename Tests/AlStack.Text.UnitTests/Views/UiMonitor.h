#pragma once

// 1. Standard Library Includes
#include <deque>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/Stopwatch.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Views
			{
				/// <summary>
				/// Keeps three texts of the page up to date: the refresh rate of the screen, its name and resolution, and the frames per second of the UI thread.
				/// </summary>
				/// <remarks>Both text boxes share the UI thread, so a single counter applies to both. While a call blocks that thread, the texts cannot change. Every member must be called on the UI thread.</remarks>
				ref class UiMonitor sealed
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Text that shows the refresh rate of the screen, in hertz.
					/// </summary>
					Windows::UI::Xaml::Controls::TextBlock^ _refreshRateText;

					/// <summary>
					/// Text that shows the name and the resolution of the screen.
					/// </summary>
					Windows::UI::Xaml::Controls::TextBlock^ _resolutionText;

					/// <summary>
					/// Text that shows the frames per second.
					/// </summary>
					Windows::UI::Xaml::Controls::TextBlock^ _framesText;

					/// <summary>
					/// Time since <c>Start</c>. All the moments stored by this class are measured with it.
					/// </summary>
					Benchmark::Stopwatch _clock;

					/// <summary>
					/// Moments, in milliseconds of <c>_clock</c>, when each frame of the last second started, plus the frame before them.
					/// </summary>
					std::deque<double> _frameTimes;

					/// <summary>
					/// Moment, in milliseconds of <c>_clock</c>, when the frames per second were last shown.
					/// </summary>
					double _framesShownAt = 0;

					/// <summary>
					/// Moment, in milliseconds of <c>_clock</c>, when the position of the window was last checked.
					/// </summary>
					double _displayCheckedAt = 0;

					/// <summary>
					/// Center of the window, in physical pixels of the virtual desktop, when the screen was last described. If it changes, the screen may be another one.
					/// </summary>
					Windows::Foundation::Point _describedCenter;

					/// <summary>
					/// True while the description of a screen is in progress, so that two are never requested at once.
					/// </summary>
					bool _describing = false;

					/// <summary>
					/// Registration in <c>CompositionTarget::Rendering</c>.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _renderingToken;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				internal:
					/// <summary>
					/// Creates the monitor without starting it.
					/// </summary>
					/// <param name="refreshRateText">Text that shows the refresh rate of the screen.</param>
					/// <param name="resolutionText">Text that shows the name and the resolution of the screen.</param>
					/// <param name="framesText">Text that shows the frames per second.</param>
					UiMonitor(
						Windows::UI::Xaml::Controls::TextBlock^ refreshRateText,
						Windows::UI::Xaml::Controls::TextBlock^ resolutionText,
						Windows::UI::Xaml::Controls::TextBlock^ framesText);

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 10. Internal Methods
					// ==========================================
#pragma region 10. Internal Methods
				internal:
					/// <summary>
					/// Describes the screen and starts counting frames. Must be called only once.
					/// </summary>
					void Start();

#pragma endregion // 10. Internal Methods

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:
					/// <summary>
					/// Counts the frame that starts and updates the texts whose turn has come.
					/// </summary>
					/// <param name="sender">Not used.</param>
					/// <param name="e">Not used.</param>
					void OnRendering(Platform::Object^ sender, Platform::Object^ e);

					/// <summary>
					/// Shows the frames per second of the last second. Below 10, it adds one decimal, and when a frame takes longer than a second, it shows a value below 1.
					/// </summary>
					void ShowFrames();

					/// <summary>
					/// Describes the screen again if the window moved or was resized since the last time.
					/// </summary>
					void UpdateDisplay();

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}