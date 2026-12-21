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
	// Suite 3: TextModel CorruptionTests
	// ==========================================
#pragma region Suite 3: TextModel CorruptionTests

	/// <summary>
	/// Verifies that the text model handles embedded null characters and mixed LF, CRLF, and CR newlines without
	/// corruption.
	/// </summary>
	TEST_CLASS(Engine_TextModel_CorruptionTests)
	{
	public:
		/// <summary>
		/// Validates that string_view limits truncation of internal null terminators.
		/// </summary>
		TEST_METHOD(InsertText_EmbeddedNullCharacters_ProcessesFullLength)
		{
			TestEngine model;
			wstring payload(L"Alpha\0Beta", 10);
			wstring_view view(payload.c_str(), 10);

			model.InsertText(view);

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), model.GetLineCount(), L"TestErr_NullChar_LineCount");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(10), model.GetLine(0).length(), L"TestErr_NullChar_Length");
		}

		/// <summary>
		/// Checks regex/parsing logic for heterogeneous LF/CRLF/CR stream normalization.
		/// </summary>
		TEST_METHOD(InsertText_HybridLineEndings_NormalizesCorrectly)
		{
			TestEngine model;
			model.InsertText(L"A\nB\r\nC\rD");

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), model.GetLineCount(), L"TestErr_HybridLine_Count");
			ASSERT_ARE_EQUAL_LOC(wstring(L"A"), model.GetLine(0), L"TestErr_HybridLine_C0");
			ASSERT_ARE_EQUAL_LOC(wstring(L"B"), model.GetLine(1), L"TestErr_HybridLine_C1");
			ASSERT_ARE_EQUAL_LOC(wstring(L"C"), model.GetLine(2), L"TestErr_HybridLine_C2");
			ASSERT_ARE_EQUAL_LOC(wstring(L"D"), model.GetLine(3), L"TestErr_HybridLine_C3");
		}
	};

#pragma endregion // Suite 3: TextModel CorruptionTests
}