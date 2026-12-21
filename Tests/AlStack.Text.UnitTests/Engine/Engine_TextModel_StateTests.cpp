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
		/// <summary>Number of characters in each generated line.</summary>
		constexpr size_t StressTestLineLength = 100;

		/// <summary>Number of lines inserted by the state stress tests.</summary>
		constexpr int StressTestLineCount = 500;
	}

	// ==========================================
	// Suite 2: TextModel StateTests
	// ==========================================
#pragma region Suite 2: TextModel StateTests

	/// <summary>
	/// Verifies the editing state of the text model: selection normalization, multi-line deletion and replacement,
	/// and storage after range erasures.
	/// </summary>
	TEST_CLASS(Engine_TextModel_StateTests)
	{
	public:
		/// <summary>
		/// Checks Start/End coordinate normalization for LTR operations on reversed selections.
		/// </summary>
		TEST_METHOD(Selection_Inverted_NormalizesCorrectly)
		{
			TestEngine model;
			model.InsertText(L"Alpha\nBeta\nGamma");

			model.SetSelectionStart(2, 5);
			model.SetSelectionEnd(0, 1);

			size_t startL, startC, endL, endC;
			model.GetNormalizedSelection(startL, startC, endL, endC);

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), startL, L"TestErr_Norm_StartLine");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), startC, L"TestErr_Norm_StartChar");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), endL, L"TestErr_Norm_EndLine");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(5), endC, L"TestErr_Norm_EndChar");
		}

		/// <summary>
		/// Validates complete vector re-initialization and memory release post-deletion.
		/// </summary>
		TEST_METHOD(SelectAll_And_Delete_CleansMassiveState)
		{
			TestEngine model;
			wstring chunk(StressTestLineLength, L'X');
			for (int index = 0; index < StressTestLineCount; ++index)
			{
				model.InsertText(chunk + L"\n");
			}

			model.SelectAll();
			model.DeleteSelection();

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), model.GetLineCount(), L"TestErr_State_MassiveClearLineCount");
			ASSERT_ARE_EQUAL_LOC(wstring(L""), model.GetLine(0), L"TestErr_State_MassiveClearContent");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), model.GetCaretLine(), L"TestErr_State_MassiveClearCaretLine");
			ASSERT_IS_FALSE_LOC(model.HasSelection(), L"TestErr_State_MassiveClearSelectionState");
		}

		/// <summary>
		/// Verifies correct string splicing of bounding lines when spanning multiple rows.
		/// </summary>
		TEST_METHOD(DeleteSelection_MultilineCrossBoundary_SplicesStringsCorrectly)
		{
			TestEngine model;
			model.InsertText(L"Line0\nLine1\nLine2\nLine3");

			model.SetSelectionStart(1, 4);
			model.SetSelectionEnd(2, 2);
			model.DeleteSelection();

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(3), model.GetLineCount(), L"TestErr_Delete_MultiCrossLineCount");
			ASSERT_ARE_EQUAL_LOC(wstring(L"Linene2"), model.GetLine(1), L"TestErr_Delete_MultiCrossContent");
		}

		/// <summary>
		/// Evaluates iterator validity and memory contiguity after vector range erasures.
		/// </summary>
		TEST_METHOD(DeleteSelection_ContiguousLineSplicing_PreservesMemory)
		{
			TestEngine model;
			model.InsertText(L"FirstLine\nSecondLine\nThirdLine");

			model.SetSelectionStart(0, 5);
			model.SetSelectionEnd(1, 6);
			model.DeleteSelection();

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), model.GetLineCount(), L"TestErr_Delete_LineReallocation");
			ASSERT_ARE_EQUAL_LOC(wstring(L"FirstLine"), model.GetLine(0), L"TestErr_Delete_ContiguousSplicing");
			ASSERT_ARE_EQUAL_LOC(wstring(L"ThirdLine"), model.GetLine(1), L"TestErr_Delete_ContiguousSplicing");
		}

		/// <summary>
		/// Tests line splitting and downward shifting logic during multi-line string ingestion.
		/// </summary>
		TEST_METHOD(InsertText_MultilineInMiddle_SplitsAndMovesIteratorsCorrectly)
		{
			TestEngine model;
			model.InsertText(L"StartEnd");
			model.MoveCaretToLineStart(false);
			model.MoveCaret(0, 5, false);

			model.InsertText(L"-\nMiddle\n-");

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(3), model.GetLineCount(), L"TestErr_Insert_MultiMidLineCount");
			ASSERT_ARE_EQUAL_LOC(wstring(L"Start-"), model.GetLine(0), L"TestErr_Insert_MultiMidContent0");
			ASSERT_ARE_EQUAL_LOC(wstring(L"Middle"), model.GetLine(1), L"TestErr_Insert_MultiMidContent1");
			ASSERT_ARE_EQUAL_LOC(wstring(L"-End"), model.GetLine(2), L"TestErr_Insert_MultiMidContent2");
		}
	};

#pragma endregion // Suite 2: TextModel StateTests
}