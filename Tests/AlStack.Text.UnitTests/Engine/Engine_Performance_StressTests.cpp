#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes
#include <chrono>
#include <csignal>
#include <random>
#include <stdexcept>
#include <stdlib.h>
#include <string>
#include <string_view>
#include <vector>

// 3. Platform Includes
#include "CppUnitTest.h"
#include <crtdbg.h>
#include <excpt.h>

// 4. Project Includes
#include "Document/EditorState.h"
#include "Document/Internal/LineOffsetIndexer.h"
#include "Document/TextModel.h"
#include "TestEngine.h"
#include "TestUtilities.h"
#include "TextAnalysis/IGraphemeProvider.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

// PRAGMA REQUIREMENT FOR SEH:
// To safely catch EXCEPTION_ACCESS_VIOLATION and properly unwind C++ destructors
// (std::vector, std::wstring) inside __try blocks, this test project MUST be
// compiled with Asynchronous Exception Handling (/EHa).
#pragma warning(disable: 4535)

using namespace AlStack;
using namespace AlStack::Text::Native;
using namespace AlStack::Text::Native::Internal;
using namespace AlStack::UnitTests::Utilities;
using namespace AlStack::UnitTests::Utilities::Hardening;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;
using namespace std::chrono;
using namespace Windows::ApplicationModel::Resources;

namespace AlStack::Text::UnitTests::Engine
{
	namespace
	{
		/// <summary>Number of characters in the payload used by the latency tests.</summary>
		constexpr size_t PerformancePayloadLength = 50000;

		/// <summary>Inclusive latency budget, in milliseconds, for a single measured operation.</summary>
		constexpr int64_t MaxAllowedLatencyMilliseconds = 350;
	}

	// ==========================================
	// Suite 8: Performance StressTests
	// ==========================================
#pragma region Suite 8: Performance StressTests

	/// <summary>
	/// Verifies latency budgets for very large single insertions and very long lines.
	/// </summary>
	TEST_CLASS(Engine_Performance_StressTests)
	{
	public:
		/// <summary>
		/// Evaluates reallocation overhead during massive single-block ingestion.
		/// </summary>
		TEST_METHOD(InsertText_InPlace_LatencyLimit)
		{
			TestEngine model;
			model.InsertText(L"Header\nFooter");
			model.MoveCaret(-1, 0, false);

			wstring massivePayload(PerformancePayloadLength, L'X');

			steady_clock::time_point start = high_resolution_clock::now();
			model.InsertText(massivePayload);
			steady_clock::time_point end = high_resolution_clock::now();
			int64 durationMs = duration_cast<milliseconds>(end - start).count();

			ASSERT_IS_TRUE_LOC(durationMs < MaxAllowedLatencyMilliseconds, L"TestErr_Perf_InsertLatencyExceeded");
		}

		/// <summary>
		/// Guards against O(N^2) memory move operations on oversized single rows.
		/// </summary>
		TEST_METHOD(InsertText_PathologicalSingleLine_LatencyLimit)
		{
			TestEngine model;
			wstring massiveSingleLine(PerformancePayloadLength, L'A');

			steady_clock::time_point start = high_resolution_clock::now();
			model.InsertText(massiveSingleLine);
			steady_clock::time_point end = high_resolution_clock::now();
			int64 durationMs = duration_cast<milliseconds>(end - start).count();

			ASSERT_IS_TRUE_LOC(durationMs < MaxAllowedLatencyMilliseconds, L"TestErr_Perf_SingleLinePathology");
		}
	};

#pragma endregion // Suite 8: Performance StressTests
}