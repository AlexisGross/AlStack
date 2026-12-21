#pragma once

// 1. Standard Library Includes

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
				/// Measures how long the control takes to load the document: the assignment, the layout pass and the wait until the next frame.
				/// </summary>
				class AssignStep final : public IBenchmarkStep
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Time since the assignment started.
					/// </summary>
					Stopwatch _stopwatch;

					/// <summary>
					/// False until the document is assigned, on the first frame of the step.
					/// </summary>
					bool _assigned = false;

#pragma endregion // 3. Fields

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns which localized text describes the assignment on screen while it runs.
					/// </summary>
					/// <returns>A key of <c>Resources.resw</c>.</returns>
					const wchar_t* OperationKey() const override;

					/// <summary>
					/// The first call assigns the document and measures the assignment and the layout. The second one, a frame later, measures the total.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <returns>False on the first call and true on the second one.</returns>
					bool Advance(BenchmarkCaseContext& context) override;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}