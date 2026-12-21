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
	// Suite 1: TextModel BoundaryTests
	// ==========================================
#pragma region Suite 1: TextModel BoundaryTests

	/// <summary>
	/// Verifies that the text model clamps out-of-range caret movements and ignores invalid deletions without
	/// changing state.
	/// </summary>
	TEST_CLASS(Engine_TextModel_BoundaryTests)
	{
	public:
		/// <summary>
		/// Validates index clamping against boundary underflow/overflow during extreme caret translations.
		/// </summary>
		TEST_METHOD(MoveCaret_OutOfBounds_ClampsToSafeLimits)
		{
			TestEngine model;
			model.InsertText(L"Short\nText");

			model.MoveCaret(-1000, -1000, false);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), model.GetCaretLine(), L"TestErr_Boundary_ClampUnderflowLine");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), model.GetCaretChar(), L"TestErr_Boundary_ClampUnderflowChar");

			model.MoveCaret(1000, 1000, false);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), model.GetCaretLine(), L"TestErr_Boundary_ClampOverflowLine");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), model.GetCaretChar(), L"TestErr_Boundary_ClampOverflowChar");
		}

		/// <summary>
		/// Ensures early exit branch is hit during invalid deletion requests, preventing structural mutation.
		/// </summary>
		TEST_METHOD(DeleteSelection_EmptyModel_IgnoresGracefully)
		{
			TestEngine model;
			model.DeleteSelection();

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), model.GetLineCount(), L"TestErr_Delete_EmptyModelSize");
			ASSERT_ARE_EQUAL_LOC(wstring(L""), model.GetLine(0), L"TestErr_Delete_EmptyModelContent");
		}
	};

#pragma endregion // Suite 1: TextModel BoundaryTests
}