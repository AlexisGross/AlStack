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
	// ==========================================
	// Suite 9: Internationalization Tests
	// ==========================================
#pragma region Suite 9: Internationalization Tests

	/// <summary>
	/// Verifies caret offsets and text storage for CJK, right-to-left, and other non-Latin scripts.
	/// </summary>
	TEST_CLASS(Engine_Internationalization_Tests)
	{
	public:
		/// <summary>
		/// Verifies offset widths for CJK character maps.
		/// </summary>
		TEST_METHOD(InsertText_CJK_CalculatesLengthCorrectly)
		{
			TestEngine model;
			wstring cjkPayload = L"\u3053\u3093\u306B\u3061\u306F\u4E16\u754C";

			model.InsertText(cjkPayload);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(7), model.GetLine(0).length(), L"TestErr_CJK_Length");

			model.MoveCaret(0, -3, false);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), model.GetCaretChar(), L"TestErr_CJK_CaretNavigation");
		}

		/// <summary>
		/// Validates LTR memory persistence over RTL scripts (Arabic/Hebrew).
		/// </summary>
		TEST_METHOD(InsertText_RTL_Arabic_LogicalOrderMaintained)
		{
			TestEngine model;
			wstring arabicPayload = L"\u0645\u0631\u062D\u0628\u0627\u0020\u0628\u0627\u0644\u0639\u0627\u0644\u0645";

			model.InsertText(arabicPayload);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(13), model.GetLine(0).length(), L"TestErr_RTL_Length");

			model.SetSelectionStart(0, 6);
			model.SetSelectionEnd(0, 13);
			model.DeleteSelection();

			ASSERT_ARE_EQUAL_LOC(wstring(L"\u0645\u0631\u062D\u0628\u0627\u0020"), model.GetLine(0), L"TestErr_RTL_LogicalDeletion");
		}
	};

#pragma endregion // Suite 9: Internationalization Tests
}