#pragma once

// 1. Standard Library Includes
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
				/// Grows and shrinks a selection at constant speed and measures how many frames per second the UI thread keeps.
				/// </summary>
				class SelectionStep final : public IBenchmarkStep
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Number of frames since the step started. The first one only starts the timers.
					/// </summary>
					int _frames = 0;

					/// <summary>
					/// Number of passes finished. Even ones grow the selection and odd ones shrink it.
					/// </summary>
					int _pass = 0;

					/// <summary>
					/// Time since the current pass started. It decides how much text to select.
					/// </summary>
					Stopwatch _passTime;

					/// <summary>
					/// Time since the previous frame started.
					/// </summary>
					Stopwatch _frameTime;

					/// <summary>
					/// Time since the test started. It is used to calculate the frames per second.
					/// </summary>
					Stopwatch _testTime;

					/// <summary>
					/// Duration of each frame, in milliseconds.
					/// </summary>
					std::vector<double> _frameIntervals;

#pragma endregion // 3. Fields

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns which localized text describes the selection on screen while it runs.
					/// </summary>
					/// <returns>A key of <c>Resources.resw</c>.</returns>
					const wchar_t* OperationKey() const override;

					/// <summary>
					/// Records how long the previous frame took and selects the range that corresponds to the time elapsed.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <returns>True once the selection grew and shrank <c>Settings::SelectionCycles</c> times.</returns>
					bool Advance(BenchmarkCaseContext& context) override;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}