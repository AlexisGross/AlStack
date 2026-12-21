#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkCaseContext.h"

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
				/// One test of a case. The runner calls it once per frame, so a test can last many frames without blocking the page. A new instance is created for every case.
				/// </summary>
				class IBenchmarkStep
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Destroys the step.
					/// </summary>
					virtual ~IBenchmarkStep() = default;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns which localized text describes the test on screen while it runs.
					/// </summary>
					/// <returns>A key of <c>Resources.resw</c>. It is a literal, so it never needs to be freed.</returns>
					virtual const wchar_t* OperationKey() const = 0;

					/// <summary>
					/// Does the part of the test that corresponds to one frame. The runner calls it on the UI thread, at the start of each frame.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <returns>False to be called again on the next frame. True when the test ended and its measurements are in the results.</returns>
					virtual bool Advance(BenchmarkCaseContext& context) = 0;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}