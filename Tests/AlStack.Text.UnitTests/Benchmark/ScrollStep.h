#pragma once

// 1. Standard Library Includes
#include <memory>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/IBenchmarkStep.h"
#include "Benchmark/Stopwatch.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Benchmark
			{
				/// <summary>
				/// Scrolls from the first line to <c>Settings::ScrollLastLine</c> and back at constant speed, and measures how often the control really moves.
				/// </summary>
				class ScrollStep final : public IBenchmarkStep
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// The ScrollViewer inside the template of the control. Null until the first frame of the step.
					/// </summary>
					Windows::UI::Xaml::Controls::ScrollViewer^ _scrollViewer;

					/// <summary>
					/// Vertical offset, in view pixels, where the passes down end.
					/// </summary>
					double _bottomOffset = 0;

					/// <summary>
					/// Vertical offset, in view pixels, on the previous frame. It tells whether the control moved.
					/// </summary>
					double _lastOffset = 0;

					/// <summary>
					/// Number of passes finished. Even ones go down and odd ones go up.
					/// </summary>
					int _pass = 0;

					/// <summary>
					/// Time since the current pass started. It decides which offset to request.
					/// </summary>
					Stopwatch _passTime;

					/// <summary>
					/// Time since the control last moved.
					/// </summary>
					Stopwatch _sinceLastChange;

					/// <summary>
					/// Time since the test started. It is used to calculate the changes per second.
					/// </summary>
					Stopwatch _testTime;

					/// <summary>
					/// Time, in milliseconds, between each offset change and the previous one.
					/// </summary>
					std::vector<double> _changeIntervals;

					/// <summary>
					/// True while the last requested offset is waiting in the queue of the dispatcher. The queued call shares it, because it could run after the step is destroyed.
					/// </summary>
					std::shared_ptr<bool> _requestPending = std::make_shared<bool>(false);

#pragma endregion // 3. Fields

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns which localized text describes the scroll on screen while it runs.
					/// </summary>
					/// <returns>A key of <c>Resources.resw</c>.</returns>
					const wchar_t* OperationKey() const override;

					/// <summary>
					/// Records whether the offset changed since the previous frame and requests the offset that corresponds to the time elapsed. A pass only ends when the control reaches its exact end point.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <returns>True once the control went down and back to the first line <c>Settings::ScrollCycles</c> times.</returns>
					bool Advance(BenchmarkCaseContext& context) override;

#pragma endregion // 6. Public Methods

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:
					/// <summary>
					/// Finds the ScrollViewer of the control, calculates where the passes end and starts all the timers.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <exception cref="Platform::FailureException">Thrown if the template of the control has no ScrollViewer.</exception>
					void Prepare(const BenchmarkCaseContext& context);

					/// <summary>
					/// Queues a scroll to an offset. Does nothing while the previous request is still in the queue, so a slow control does not accumulate requests.
					/// </summary>
					/// <param name="offset">The vertical offset to show, in view pixels.</param>
					/// <remarks>
					/// The change goes through the dispatcher, like real input. Applied directly inside <c>CompositionTarget::Rendering</c>, the frame would
					/// be composed with the new offset before the control had the chance to draw its text there.
					/// </remarks>
					void RequestOffset(double offset);

					/// <summary>
					/// Finds the first ScrollViewer of a visual tree, in depth-first order.
					/// </summary>
					/// <param name="root">Element where the search starts. It can be the ScrollViewer itself.</param>
					/// <returns>The ScrollViewer, or null when there is none.</returns>
					/// <remarks>Time complexity: O(n), where n is the number of elements under <paramref name="root"/>.</remarks>
					static Windows::UI::Xaml::Controls::ScrollViewer^ FindScrollViewer(Windows::UI::Xaml::DependencyObject^ root);

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}