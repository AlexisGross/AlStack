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
	// Suite 14: Performance BigOTests
	// ==========================================
#pragma region Suite 14: Performance BigOTests

	/// <summary>
	/// Verifies the asymptotic complexity of insertion, deletion, and long caret movements on large buffers.
	/// </summary>
	TEST_CLASS(Engine_Performance_BigOTests)
	{
	public:
		/// <summary>
		/// Text insertion at the end of the buffer should be O(N) or better.
		/// </summary>
		TEST_METHOD(InsertText_AtEnd_BigO)
		{
			AssertBigO(
				ComplexityLevel::O_N,
				100, 1600, 2, 5,
				[](int operationSize)
				{
					TestEngine model;
					wstring chunk(operationSize, L'A');
					model.InsertText(chunk);
				},
				L"TestErr_BigO_ON"
			);
		}

		/// <summary>
		/// Text insertion in the middle of a massive buffer.
		/// </summary>
		TEST_METHOD(InsertText_AtMiddle_BigO)
		{
			AssertBigO(
				ComplexityLevel::O_N,
				100, 1600, 2, 5,
				[](int operationSize)
				{
					TestEngine model;
					model.InsertText(wstring(operationSize, L'X'));
					model.MoveCaretToLineStart(false);
					model.InsertText(wstring(operationSize, L'Y'));
				},
				L"TestErr_BigO_ON"
			);
		}

		/// <summary>
		/// Mass deletion should be strictly O(N) or better.
		/// </summary>
		TEST_METHOD(DeleteSelection_Massive_BigO)
		{
			AssertBigO(
				ComplexityLevel::O_N,
				100, 1600, 2, 5,
				[](int operationSize)
				{
					TestEngine model;
					model.InsertText(wstring(operationSize * 2, L'A'));
					model.SetSelectionStart(0, 0);
					model.SetSelectionEnd(0, operationSize);
					model.DeleteSelection();
				},
				L"TestErr_BigO_ON"
			);
		}

		/// <summary>
		/// Long distance caret jumps invoke the grapheme analyzer which should be O(N)
		/// </summary>
		TEST_METHOD(MoveCaret_LongDistance_BigO)
		{
			AssertBigO(
				ComplexityLevel::O_N,
				1000, 16000, 2, 5,
				[](int operationSize)
				{
					TestEngine model;
					model.InsertText(wstring(operationSize, L'X'));
					model.MoveCaretToLineStart(false);
					model.MoveCaret(0, operationSize, false);
				},
				L"TestErr_BigO_ON"
			);
		}
	};

#pragma endregion // Suite 14: Performance BigOTests
}