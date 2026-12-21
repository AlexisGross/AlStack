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
using namespace AlStack::Text::UnitTests::Engine;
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
	// Suite 15: WordBoundary Tests
	// ==========================================
#pragma region Suite 15: WordBoundary Tests

	/// <summary>
	/// Verifies word boundary navigation in UnicodeAnalyzer under the Standard and SourceCode profiles, including
	/// emoji sequences, identifiers, and whitespace.
	/// </summary>
	TEST_CLASS(Engine_WordBoundary_Tests)
	{
	public:
		/// <summary>
		/// Verifies the word boundaries of plain text for a word, the next word, and a punctuation block.
		/// </summary>
		TEST_METHOD(WordBoundary_StandardText_MatchesExpectedOffsets)
		{
			// "Hello World! "
			wstring text = L"Hello World! ";

			// "Hello" is indices 0-5
			size_t start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 2);
			size_t end = UnicodeAnalyzer::GetNextWordBoundary(text, start);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), start, L"TestErr_WordBoundary_Standard");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(6), end, L"TestErr_WordBoundary_Standard");

			// "World! " - if we click 'o' (index 7)
			start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 7);
			end = UnicodeAnalyzer::GetNextWordBoundary(text, start);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(6), start, L"TestErr_WordBoundary_Standard");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(11), end, L"TestErr_WordBoundary_Standard");

			// Click on the space after '!' (index 12) to test the '!' punctuation block
			start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 12);
			end = UnicodeAnalyzer::GetNextWordBoundary(text, start);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(11), start, L"TestErr_WordBoundary_Standard");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(13), end, L"TestErr_WordBoundary_Standard");
		}

		/// <summary>
		/// Verifies that the SourceCode profile treats each emoji grapheme as its own word.
		/// </summary>
		TEST_METHOD(WordBoundary_SourceCode_IsolatesEmojis)
		{
			// "█ 👨💻👍🏽"
			// 2: 👨💻 length 5
			// 7: 👍🏽 length 4
			wstring text = L"\x2588 \xD83D\xDC68\x200D\xD83D\xDCBB\xD83D\xDC4D\xD83C\xFFFD";

			// Click right after 👨💻 (index 7)
			size_t start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 7, WordNavigationOptions::SourceCode());
			size_t end = UnicodeAnalyzer::GetNextWordBoundary(text, start, WordNavigationOptions::SourceCode());
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), start, L"TestErr_WordBoundary_Complex");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(7), end, L"TestErr_WordBoundary_Complex"); // Should select exactly the first emoji, length 5.
		}

		/// <summary>
		/// Verifies that the Standard profile merges adjacent emoji graphemes into one word.
		/// </summary>
		TEST_METHOD(WordBoundary_Standard_MergesEmojis)
		{
			wstring text = L"\x2588 \xD83D\xDC68\x200D\xD83D\xDCBB\xD83D\xDC4D\xD83C\xFFFD";

			// Click right after 👨💻 (index 7)
			size_t start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 7, WordNavigationOptions::Standard());
			size_t end = UnicodeAnalyzer::GetNextWordBoundary(text, start, WordNavigationOptions::Standard());
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), start, L"TestErr_WordBoundary_Complex");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(11), end, L"TestErr_WordBoundary_Complex"); // Since both emojis are "Other", they merge in Standard mode!
		}

		/// <summary>
		/// Verifies that the SourceCode profile keeps an identifier with underscores as one word.
		/// </summary>
		TEST_METHOD(WordBoundary_SourceCode_TreatsUnderscoreAsAlphanumeric)
		{
			wstring text = L"int my_variable = 0;";
			// my_variable starts at 4, ends at 15. '_' is at 6.

			size_t start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 7, WordNavigationOptions::SourceCode());
			size_t end = UnicodeAnalyzer::GetNextWordBoundary(text, start, WordNavigationOptions::SourceCode());

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), start, L"TestErr_WordBoundary_Standard");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(15), end, L"TestErr_WordBoundary_Standard");
		}

		/// <summary>
		/// Verifies that the Standard profile absorbs the space after a word and that the SourceCode profile stops before
		/// it.
		/// </summary>
		TEST_METHOD(WordBoundary_SourceCode_DoesNotAbsorbTrailingWhitespace)
		{
			wstring text = L"int var = 0;";
			// "int " starts at 0. 't' is at index 2. The space is at index 3.

			// Standard Profile: the boundary absorbs the trailing space.
			size_t startStd = UnicodeAnalyzer::GetPreviousWordBoundary(text, 2, WordNavigationOptions::Standard());
			size_t endStd = UnicodeAnalyzer::GetNextWordBoundary(text, startStd, WordNavigationOptions::Standard());
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), endStd, L"TestErr_WordBoundary_TrailingWhitespace");

			// SourceCode Profile: the boundary strictly stops before the trailing space.
			size_t startCode = UnicodeAnalyzer::GetPreviousWordBoundary(text, 2, WordNavigationOptions::SourceCode());
			size_t endCode = UnicodeAnalyzer::GetNextWordBoundary(text, startCode, WordNavigationOptions::SourceCode());
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(3), endCode, L"TestErr_WordBoundary_TrailingWhitespace");
		}

		/// <summary>
		/// Verifies that the Standard profile skips leading indentation and that the SourceCode profile treats it as its
		/// own word.
		/// </summary>
		TEST_METHOD(WordBoundary_SourceCode_DoesNotSkipPrecedingWhitespace)
		{
			wstring text = L"    x = 0;";
			// 4 spaces of indentation. 'x' is at index 4.

			// Standard Profile: skips preceding whitespace, so clicking at index 2 will evaluate the word *before* the spaces (index 0).
			size_t startStd = UnicodeAnalyzer::GetPreviousWordBoundary(text, 2, WordNavigationOptions::Standard());
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), startStd, L"TestErr_WordBoundary_PrecedingWhitespace");

			// SourceCode Profile: treats the whitespace block as its own boundary.
			size_t startCode = UnicodeAnalyzer::GetPreviousWordBoundary(text, 2, WordNavigationOptions::SourceCode());
			size_t endCode = UnicodeAnalyzer::GetNextWordBoundary(text, startCode, WordNavigationOptions::SourceCode());

			// Should isolate exactly the 4 spaces.
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), startCode, L"TestErr_WordBoundary_PrecedingWhitespace");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), endCode, L"TestErr_WordBoundary_PrecedingWhitespace");
		}

		/// <summary>
		/// Simulates a double tap on an emoji and verifies that the resulting selection covers exactly that emoji
		/// grapheme.
		/// </summary>
		TEST_METHOD(Selection_DoubleTapped_Emoji_SelectsExactBounds)
		{
			TestEngine engine;
			engine.InsertText(L"\x2588 [Benchmark] \xD83D\xDC68\x200D\xD83D\xDCBB\xD83D\xDC4D\xD83C\xFFFD");

			// Simulate hitting the exact character index 14 (the start of the 👨💻 emoji).
			size_t rawIndex = 14;
			const wstring& lineText = engine.GetLine(0);

			size_t scanIndex = UnicodeAnalyzer::GetNextGraphemeBoundary(lineText, rawIndex);
			// We use SourceCode profile to isolate the exact bounds of the specific emoji
			size_t wordStartIndex = UnicodeAnalyzer::GetPreviousWordBoundary(lineText, scanIndex, WordNavigationOptions::SourceCode());
			size_t wordEndIndex = UnicodeAnalyzer::GetNextWordBoundary(lineText, wordStartIndex, WordNavigationOptions::SourceCode());

			engine.SetSelectionStart(0, wordStartIndex);
			engine.SetSelectionEnd(0, wordEndIndex);

			size_t startL, startC, endL, endC;
			engine.GetNormalizedSelection(startL, startC, endL, endC);
			size_t selectionLength = endC - startC;

			// The exact bounds should encompass ONLY the first emoji, preventing blob merging.
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(14), startC, L"TestErr_Selection_DoubleTapEmoji");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(5), selectionLength, L"TestErr_Selection_DoubleTapEmoji");
		}
	};

#pragma endregion // Suite 15: WordBoundary Tests
}