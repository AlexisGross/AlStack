#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/IBenchmarkStep.h"
#include "Benchmark/MemorySample.h"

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
				/// Waits until the memory of the process stops changing and stores a sample of it. This way the sample does not include work left over from the previous test.
				/// </summary>
				class SettleStep final : public IBenchmarkStep
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// Which sample of the context this step fills: <c>emptyMemory</c> or <c>loadedMemory</c>.
					/// </summary>
					MemorySample BenchmarkCaseContext::* _destination;

					/// <summary>
					/// Number of frames since the step started.
					/// </summary>
					int _frames = 0;

					/// <summary>
					/// Number of consecutive samples that were almost equal to the one before. It goes back to 0 when the memory changes.
					/// </summary>
					int _stableSamples = 0;

					/// <summary>
					/// Last sample read, in mebibytes, to compare the next one with.
					/// </summary>
					MemorySample _previous;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Creates the step and decides where it stores the sample.
					/// </summary>
					/// <param name="destination">Pointer to the member of the context to fill: <c>&amp;BenchmarkCaseContext::emptyMemory</c> or <c>&amp;BenchmarkCaseContext::loadedMemory</c>.</param>
					explicit SettleStep(MemorySample BenchmarkCaseContext::* destination);

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Returns which localized text describes the settling on screen while it runs.
					/// </summary>
					/// <returns>A key of <c>Resources.resw</c>.</returns>
					const wchar_t* OperationKey() const override;

					/// <summary>
					/// Every few frames, releases the unused heap and compares the memory with the previous sample.
					/// </summary>
					/// <param name="context">State shared by every step of the case: the control under test, the document, the memory samples and the results. Must outlive the call.</param>
					/// <returns>True once several consecutive samples were almost equal, or after the maximum wait if the memory never settles.</returns>
					bool Advance(BenchmarkCaseContext& context) override;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}