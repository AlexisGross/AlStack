#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkCaseResult.h"
#include "Benchmark/BenchmarkDocument.h"
#include "Benchmark/ITextBoxAdapter.h"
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
				/// State the steps of a case share. A case is the complete set of tests on one control in one run.
				/// </summary>
				struct BenchmarkCaseContext
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// The control under test. The runner keeps it alive during the whole case.
					/// </summary>
					ITextBoxAdapter& textBox;

					/// <summary>
					/// The document assigned to the control. It also gives the position of each line for the selection and edit tests.
					/// </summary>
					const BenchmarkDocument& document;

					/// <summary>
					/// Memory, in mebibytes, before assigning the document, with both controls empty. Every memory result is the difference from this sample.
					/// </summary>
					MemorySample emptyMemory;

					/// <summary>
					/// Memory, in mebibytes, once the document is loaded and before scrolling, selecting or editing.
					/// </summary>
					MemorySample loadedMemory;

					/// <summary>
					/// Results of the case. Each step adds its own measurements when it finishes.
					/// </summary>
					BenchmarkCaseResult result;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}