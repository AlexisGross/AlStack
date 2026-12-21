#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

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
				/// Parameters of the visual benchmark of the test page. Changing any of them requires compiling again.
				/// </summary>
				namespace Settings
				{
					/// <summary>
					/// True to start the benchmark as soon as the app opens, with both controls empty. False to load a text in each control, to try them by hand, and wait for the benchmark button.
					/// </summary>
					constexpr bool AutoStart = false;

					/// <summary>
					/// Number of times the whole set of tests is repeated on each control. The results are the medians of all the runs. Must be at least 1.
					/// </summary>
					constexpr int Runs = 2;

					/// <summary>
					/// Number of lines of the document assigned to both controls. Must be at least <c>ScrollLastLine</c>.
					/// </summary>
					constexpr int Lines = 20000;

					/// <summary>
					/// Number of the line the scroll test goes down to. Past line 12,109 the native text box stops drawing text, which would make it look faster than it is.
					/// </summary>
					constexpr int ScrollLastLine = 12000;

					/// <summary>
					/// Duration, in seconds, of each scroll pass, down or up.
					/// </summary>
					constexpr double ScrollPassSeconds = 2.0;

					/// <summary>
					/// Number of times the scroll test goes down and back up.
					/// </summary>
					constexpr int ScrollCycles = 3;

					/// <summary>
					/// Number of the line where the selection test starts selecting. The first line is 1.
					/// </summary>
					constexpr int SelectionFirstLine = 4;

					/// <summary>
					/// Number of the last line the selection test selects. It should be visible without scrolling.
					/// </summary>
					constexpr int SelectionLastLine = 32;

					/// <summary>
					/// Duration, in seconds, of each selection pass, growing or shrinking.
					/// </summary>
					constexpr double SelectionPassSeconds = 1.5;

					/// <summary>
					/// Number of times the selection grows and shrinks.
					/// </summary>
					constexpr int SelectionCycles = 3;

					/// <summary>
					/// Number of the line the edit test replaces. The inserted line goes right before it. The first line is 1.
					/// </summary>
					constexpr int EditedLine = 10;

					/// <summary>
					/// Number of times each kind of edit is repeated on the native control. It is low because each insertion or deletion takes seconds. Must be even, so the document ends as it started.
					/// </summary>
					constexpr int NativeEditRepeats = 4;

					/// <summary>
					/// Number of times each kind of edit is repeated on the AlStack control. Must be even, so the document ends as it started.
					/// </summary>
					constexpr int AlStackEditRepeats = 10;

					/// <summary>
					/// Fraction of the frames that are faster than the one reported as the slow frame: 0.95 reports the 95th percentile.
					/// </summary>
					constexpr double SlowFrameFraction = 0.95;
				}
			}
		}
	}
}
