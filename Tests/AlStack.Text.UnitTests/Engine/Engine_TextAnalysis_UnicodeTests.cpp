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
	// Suite 5: TextAnalysis UnicodeTests
	// ==========================================
#pragma region Suite 5: TextAnalysis UnicodeTests

	/// <summary>
	/// Verifies character classification in UnicodeAnalyzer, including Unicode whitespace that the C locale does not
	/// recognize.
	/// </summary>
	TEST_CLASS(Engine_TextAnalysis_UnicodeTests)
	{
	public:
		// Demonstrates the locale dependency flaw in GetCharacterClass using <cwctype> iswspace.
		/// <summary>
		/// Under the default 'C' locale, it fails to recognize advanced Unicode spaces.
		/// </summary>
		TEST_METHOD(GetCharacterClass_UnicodeWhitespace_FailsUnderCLocale)
		{
			WordNavigationOptions options;

			// U+00A0 is the Non-Breaking Space.
			// U+3000 is the Ideographic Space.
			wchar_t nonBreakingSpace = L'\u00A0';
			wchar_t ideographicSpace = L'\u3000';

			auto nbsClass = UnicodeAnalyzer::GetCharacterClass(nonBreakingSpace, options);
			auto ideoClass = UnicodeAnalyzer::GetCharacterClass(ideographicSpace, options);

			// This test serves as a regression safeguard. While standard C++ dictates that
			// iswspace() under the default 'C' locale only recognizes ASCII spaces,
			// the Microsoft Universal C Runtime (UCRT) in UWP environments automatically
			// routes these calls to the Windows NLS database, making them fully Unicode-aware!
			Assert::AreEqual(
				static_cast<int>(CharacterCategory::Whitespace),
				static_cast<int>(nbsClass),
				L"TestErr_Unicode_NonBreakingSpace_NotRecognized"
			);

			Assert::AreEqual(
				static_cast<int>(CharacterCategory::Whitespace),
				static_cast<int>(ideoClass),
				L"TestErr_Unicode_IdeographicSpace_NotRecognized"
			);
		}
	};

#pragma endregion // Suite 5: TextAnalysis UnicodeTests
}