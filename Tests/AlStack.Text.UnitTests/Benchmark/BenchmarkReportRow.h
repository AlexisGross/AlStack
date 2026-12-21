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
				/// One row of the results table, with its texts already localized and formatted.
				/// </summary>
				struct BenchmarkReportRow
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// Localized name of the measurement.
					/// </summary>
					Platform::String^ label;

					/// <summary>
					/// Median of the native control, with its unit (for example "2.37 s"), or a dash when there is no data.
					/// </summary>
					Platform::String^ nativeValue;

					/// <summary>
					/// Median of the AlStack control, with its unit (for example "5.85 ms"), or a dash when there is no data.
					/// </summary>
					Platform::String^ alStackValue;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}