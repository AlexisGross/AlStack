#pragma once

// 1. Standard Library Includes
#include <map>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/IBenchmarkStep.h"
#include "Benchmark/BenchmarkMetric.h"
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
				/// Measures how long it takes to replace, insert and delete a line near the start of the document. It makes one edit per frame and leaves the document as it was.
				/// </summary>
				class EditStep final : public IBenchmarkStep
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Number of edits made, counting the three kinds. The remainder of dividing it by 3 gives the next kind: replace, insert or delete.
					/// </summary>
					int _edits = 0;

					/// <summary>
					/// Time since the last edit started.
					/// </summary>
					Stopwatch _editTime;

					/// <summary>
					/// Times, in milliseconds, of all the repetitions, grouped by measurement. Their medians become the results.
					/// </summary>
					std::map<BenchmarkMetric, std::vector<double>> _samples;

#pragma endregion // 3. Fields

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns which localized text describes the edit on screen while it runs.
					/// </summary>
					/// <returns>A key of <c>Resources.resw</c>.</returns>
					const wchar_t* OperationKey() const override;

					/// <summary>
					/// Stores the time the previous edit took to reach this frame and makes the next one.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <returns>True once every kind of edit was repeated <c>ITextBoxAdapter::EditRepeats</c> times.</returns>
					bool Advance(BenchmarkCaseContext& context) override;

#pragma endregion // 6. Public Methods

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:
					/// <summary>
					/// Makes the next edit on <c>Settings::EditedLine</c>. Replacing alternates between a filler of the same length and the original content, and each inserted line is deleted by the following edit.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					void ApplyEdit(const BenchmarkCaseContext& context) const;

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}