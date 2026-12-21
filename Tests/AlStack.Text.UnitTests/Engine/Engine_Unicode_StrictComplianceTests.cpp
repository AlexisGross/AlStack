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
	// Suite 6: Unicode StrictComplianceTests
	// ==========================================
#pragma region Suite 6: Unicode StrictComplianceTests

	/// <summary>
	/// Verifies grapheme segmentation for variation selectors, skin-tone modifiers, flag sequences, deep ZWJ
	/// sequences, and malformed input.
	/// </summary>
	TEST_CLASS(Engine_Unicode_StrictComplianceTests)
	{
	public:
		/// <summary>
		/// Tests edge-case inputs to grapheme iterators.
		/// </summary>
		TEST_METHOD(GraphemeBoundary_EmptyAndOutOfBounds_ReturnsSafeIndices)
		{
			wstring emptyStr = L"";
			wstring normalStr = L"ABC";

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), UnicodeAnalyzer::GetNextGraphemeBoundary(emptyStr, 0), L"TestErr_UniLimit_EmptyNext");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), UnicodeAnalyzer::GetPreviousGraphemeBoundary(emptyStr, 0), L"TestErr_UniLimit_EmptyPrev");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(3), UnicodeAnalyzer::GetNextGraphemeBoundary(normalStr, 100), L"TestErr_UniLimit_OOBNext");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), UnicodeAnalyzer::GetPreviousGraphemeBoundary(normalStr, 0), L"TestErr_UniLimit_OOBPrev");
		}

		/// <summary>
		/// Validates VS16 binding to base characters.
		/// </summary>
		TEST_METHOD(GraphemeBoundary_GearWithVariationSelector_AbsorbedCorrectly)
		{
			wstring gearEmoji = L"\x2699\xFE0F";
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), gearEmoji.length(), L"TestErr_UniFam_LengthMismatch");

			size_t nextIdx = UnicodeAnalyzer::GetNextGraphemeBoundary(gearEmoji, 0);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), nextIdx, L"TestErr_Uni_VariationSelectorMiddle");

			size_t prevIdx = UnicodeAnalyzer::GetPreviousGraphemeBoundary(gearEmoji, 2);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), prevIdx, L"TestErr_Uni_VariationSelectorMiddle");
		}

		/// <summary>
		/// Checks surrogate pair grouping with Fitzpatrick scale modifiers.
		/// </summary>
		TEST_METHOD(GraphemeBoundary_SkinToneModifiers_TreatedAsAtomic)
		{
			wstring thumbsSkinTone = L"\xD83D\xDC4D\xD83C\xDFFD";
			size_t nextIdx = UnicodeAnalyzer::GetNextGraphemeBoundary(thumbsSkinTone, 0);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), nextIdx, L"TestErr_Uni_SkinToneModifierSplit");

			size_t prevIdx = UnicodeAnalyzer::GetPreviousGraphemeBoundary(thumbsSkinTone, 4);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), prevIdx, L"TestErr_Uni_SkinToneModifierSplit");
		}

		/// <summary>
		/// Validates modulus-2 logic for flag parsing sequences.
		/// </summary>
		TEST_METHOD(GraphemeBoundary_RegionalIndicatorPairs_TreatedAsAtomic)
		{
			wstring flagAr = L"\xD83C\xDDE6\xD83C\xDDF7";
			size_t nextIdx = UnicodeAnalyzer::GetNextGraphemeBoundary(flagAr, 0);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), nextIdx, L"TestErr_Uni_RegionalIndicatorPair");

			size_t prevIdx = UnicodeAnalyzer::GetPreviousGraphemeBoundary(flagAr, 4);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), prevIdx, L"TestErr_Uni_RegionalIndicatorPair");
		}

		/// <summary>
		/// Evaluates deep ZWJ traversal loops.
		/// </summary>
		TEST_METHOD(GraphemeBoundary_FamilyEmoji_ConsecutiveZWJ)
		{
			wstring familyEmoji =
				L"\xD83D\xDC69" L"\x200D" L"\xD83D\xDC69" L"\x200D"
				L"\xD83D\xDC67" L"\x200D" L"\xD83D\xDC66";

			size_t length = familyEmoji.length();
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(11), length, L"TestErr_UniFam_LengthMismatch");

			size_t nextIdx = UnicodeAnalyzer::GetNextGraphemeBoundary(familyEmoji, 0);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(11), nextIdx, L"TestErr_UniFam_AtomicForwardBroken");

			size_t prevIdx = UnicodeAnalyzer::GetPreviousGraphemeBoundary(familyEmoji, length);
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), prevIdx, L"TestErr_UniFam_AtomicBackwardBroken");
		}

		/// <summary>
		/// Proves resilience against invalid text stream encodings.
		/// </summary>
		TEST_METHOD(GraphemeBoundary_MalformedSurrogates_DoNotCrash)
		{
			wstring highOrphan = L"\xD83D";
			wstring lowOrphan = L"\xDC69";
			wstring zwjOrphan = L"\x200D";

			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), UnicodeAnalyzer::GetNextGraphemeBoundary(highOrphan, 0), L"TestErr_UniBroken_HighSurrogate");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), UnicodeAnalyzer::GetNextGraphemeBoundary(lowOrphan, 0), L"TestErr_UniBroken_LowSurrogate");
			ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), UnicodeAnalyzer::GetNextGraphemeBoundary(zwjOrphan, 0), L"TestErr_UniBroken_OrphanZWJ");
		}
	};

#pragma endregion // Suite 6: Unicode StrictComplianceTests
}