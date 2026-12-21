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
				/// Identifies each value measured in a case. <c>BenchmarkMetricCatalog</c> gives its unit, its name in the results file and its label.
				/// </summary>
				enum class BenchmarkMetric
				{
					/// <summary>
					/// Duration, in milliseconds, of the call that assigns the whole document to the control. The UI thread is blocked meanwhile.
					/// </summary>
					AssignCall,

					/// <summary>
					/// Duration, in milliseconds, of <c>UpdateLayout</c> right after assigning the document: measuring and arranging the control with the new text.
					/// </summary>
					AssignLayout,

					/// <summary>
					/// Time, in milliseconds, from the start of the assignment until the UI thread begins the next frame. It includes <c>AssignCall</c> and <c>AssignLayout</c>.
					/// </summary>
					AssignFirstFrame,

					/// <summary>
					/// Time, in milliseconds, from assigning an empty text to the loaded control until the UI thread begins the next frame.
					/// </summary>
					Clear,

					/// <summary>
					/// Times per second the vertical offset really changed during the scroll test. Frames that repeat the previous offset are not counted.
					/// </summary>
					ScrollRate,

					/// <summary>
					/// 95th percentile of the time, in milliseconds, between two consecutive offset changes: only 5% of the changes took longer.
					/// </summary>
					ScrollSlowFrame,

					/// <summary>
					/// Frames per second of the UI thread while the selection changes on every frame.
					/// </summary>
					SelectionRate,

					/// <summary>
					/// 95th percentile of the duration, in milliseconds, of the frames of the selection test: only 5% of them took longer.
					/// </summary>
					SelectionSlowFrame,

					/// <summary>
					/// Duration, in milliseconds, of the call that replaces the content of one line. It is the median of all the repetitions.
					/// </summary>
					ReplaceCall,

					/// <summary>
					/// Time, in milliseconds, from the start of the call that replaces the content of one line until the UI thread begins the next frame. It is the median of all the repetitions and includes <c>ReplaceCall</c>.
					/// </summary>
					ReplaceTotal,

					/// <summary>
					/// Duration, in milliseconds, of the call that inserts one line. It is the median of all the repetitions.
					/// </summary>
					InsertCall,

					/// <summary>
					/// Time, in milliseconds, from the start of the call that inserts one line until the UI thread begins the next frame. It is the median of all the repetitions and includes <c>InsertCall</c>.
					/// </summary>
					InsertTotal,

					/// <summary>
					/// Duration, in milliseconds, of the call that deletes one line. It is the median of all the repetitions.
					/// </summary>
					DeleteCall,

					/// <summary>
					/// Time, in milliseconds, from the start of the call that deletes one line until the UI thread begins the next frame. It is the median of all the repetitions and includes <c>DeleteCall</c>.
					/// </summary>
					DeleteTotal,

					/// <summary>
					/// Mebibytes the loaded document adds to the process heap, compared to the same app with both controls empty.
					/// </summary>
					HeapMemory,

					/// <summary>
					/// Highest increase of the total app memory, in mebibytes, compared to the same app with both controls empty.
					/// It is read at the end of each test, so a shorter peak inside a test is not seen.
					/// </summary>
					AppMemoryPeak
				};
			}
		}
	}
}