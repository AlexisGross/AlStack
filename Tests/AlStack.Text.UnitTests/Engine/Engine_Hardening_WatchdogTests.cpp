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
	// ==========================================
	// Suite 11: Hardening WatchdogTests
	// ==========================================
#pragma region Suite 11: Hardening WatchdogTests

	/// <summary>
	/// Verifies, with watchdog step counters, that grapheme traversal always advances and never loops forever.
	/// </summary>
	TEST_CLASS(Engine_Hardening_WatchdogTests)
	{
	public:
		/// <summary>
		/// Fails test immediately if grapheme pointer arithmetic results in stagnant progression.
		/// </summary>
		TEST_METHOD(Watchdog_GraphemeTraversal_PreventsInfiniteLoops)
		{
			ASSERT_CRASH_PROOF(
			{
				wstring pathologicalPayload;
				for (int index = 0; index < 500; ++index) pathologicalPayload += L"\xFE0F\xD83D\x200D";

				size_t currentIndex = 0;
				const size_t length = pathologicalPayload.length();
				int stepCounter = 0;
				const int maxAllowedSteps = static_cast<int>(length) * 2;

				while (currentIndex < length)
				{
					size_t nextIndex = UnicodeAnalyzer::GetNextGraphemeBoundary(pathologicalPayload, currentIndex);

					if (nextIndex <= currentIndex || stepCounter > maxAllowedSteps)
					{
						Assert::Fail(GetLoc(L"TestErr_Watchdog_InfiniteLoop").c_str());
					}

					currentIndex = nextIndex;
					stepCounter++;
				}
			}, "Watchdog_GraphemeTraversal");
		}
	};

#pragma endregion // Suite 11: Hardening WatchdogTests
}