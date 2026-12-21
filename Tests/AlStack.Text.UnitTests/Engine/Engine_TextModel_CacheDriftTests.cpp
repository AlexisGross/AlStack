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
	// Suite 4: TextModel CacheDriftTests
	// ==========================================
#pragma region Suite 4: TextModel CacheDriftTests

	/// <summary>
	/// Verifies that the cached lengths and line offsets of the text model stay equal to the actual text after
	/// sequences of edits.
	/// </summary>
	TEST_CLASS(Engine_TextModel_CacheDriftTests)
	{
	public:
		/// <summary>
		/// Ensures that aggregate length caching matches raw sequential memory length after complex mutations.
		/// </summary>
		TEST_METHOD(CacheDrift_SequentialMutations_MaintainsAbsoluteLength)
		{
			TestEngine model;
			model.InsertText(L"Initial Block");

			model.MoveCaret(0, -5, false);
			model.InsertText(L"\nSplitLine\n");
			model.MoveCaret(1, 0, false);
			model.InsertText(L"Payload");
			model.SelectAll();
			model.DeleteSelection();
			model.InsertText(L"Line1\nLine2\nLine3");
			model.SetSelectionStart(0, 2);
			model.SetSelectionEnd(2, 2);
			model.DeleteSelection();

			size_t actualEngineBytes = 0;
			for (size_t index = 0; index < model.GetLineCount(); ++index)
			{
				actualEngineBytes += model.GetLine(index).length();
				if (index < model.GetLineCount() - 1) actualEngineBytes += 2;
			}

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(5), actualEngineBytes, L"TestErr_Drift_Validation");
		}

		/// <summary>
		/// Validates line indexer update routines when interpolating text within an existing row.
		/// </summary>
		TEST_METHOD(CacheDrift_SurgicalInsertions_MaintainSynchronizedLineLengths)
		{
			TestEngine model;
			model.InsertText(L"Header\nBody\nFooter");
			model.SetSelectionStart(1, 2);
			model.SetSelectionEnd(1, 2);
			model.InsertText(L"INJECTED");

			ASSERT_ARE_EQUAL_LOC(wstring(L"BoINJECTEDdy"), model.GetLine(1), L"TestErr_CacheDrift_SurgicalInsert");
		}
	};

#pragma endregion // Suite 4: TextModel CacheDriftTests
}