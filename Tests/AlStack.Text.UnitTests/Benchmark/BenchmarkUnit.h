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
				/// Units in which the measurements are stored and shown.
				/// </summary>
				enum class BenchmarkUnit
				{
					/// <summary>
					/// Duration, in milliseconds. Lower is better.
					/// </summary>
					Milliseconds,

					/// <summary>
					/// Visible changes per second. Higher is better; the refresh rate of the screen is the maximum.
					/// </summary>
					FramesPerSecond,

					/// <summary>
					/// Amount of memory, in mebibytes (MiB, 1,048,576 bytes), shown with the suffix "MB". Lower is better.
					/// </summary>
					Megabytes
				};
			}
		}
	}
}