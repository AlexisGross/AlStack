#include "pch.h"

// 1. Standard Library Includes
#include <chrono>
#include <string>
#include <string_view>
#include <vector>
#include <random>
#include <excpt.h>
#include <stdlib.h>
#include <crtdbg.h>
#include <csignal>
#include <stdexcept>

// 2. Project Includes
#include "CppUnitTest.h"
#include "Utilities/TestUtilities.h"
#include "Document/TextModel.h"
#include "Document/EditorState.h"
#include "TextAnalysis/IGraphemeProvider.h"
#include "Document/LineOffsetIndexer.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

// PRAGMA REQUIREMENT FOR SEH:
// To safely catch EXCEPTION_ACCESS_VIOLATION and properly unwind C++ destructors 
// (std::vector, std::wstring) inside __try blocks, this test project MUST be 
// compiled with Asynchronous Exception Handling (/EHa).
#pragma warning(disable: 4535) 

using namespace AlStack;
using namespace AlStack::Engine;
using namespace AlStack::Engine::Document;
using namespace AlStack::Engine::Document;
using namespace AlStack::Engine::TextAnalysis;
using namespace AlStack::UnitTests::Utilities;
using namespace AlStack::UnitTests::Utilities::Hardening;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;
using namespace chrono;
using namespace Windows::ApplicationModel::Resources;

namespace AlStack::UnitTests::Engine
{
    class TestEngine : public IGraphemeProvider
    {
    public:
        TextModel model;
        EditorState state;

        TestEngine() { state.SetGraphemeProvider(*this); }

        const wstring& GetLine(size_t index) { return model.GetLine(index); }
        size_t GetLineCount() { return model.GetLineCount(); }
        size_t GetCaretChar() { return state.GetCaretChar(); }
        size_t GetCaretLine() { return state.GetCaretLine(); }
        bool HasSelection() { return state.HasSelection(); }
        void GetNormalizedSelection(size_t& startLine, size_t& startColumn, size_t& endLine, size_t& endColumn) { state.GetNormalizedSelection(startLine, startColumn, endLine, endColumn); }
        void SetSelectionStart(size_t line, size_t column) { state.SetSelectionStart(model, line, column); }
        void SetSelectionEnd(size_t line, size_t column) { state.SetSelectionEnd(model, line, column); }
        void ClearSelection() { state.ClearSelection(); }
        void SelectAll() { state.SetSelectionStart(model, 0, 0); state.SetSelectionEnd(model, model.GetLineCount() - 1, model.GetLine(model.GetLineCount() - 1).length()); }
        void MoveCaretToLineStart(bool shiftPressed) { state.MoveCaretToLineStart(model, shiftPressed); }
        void MoveCaretToLineEnd(bool shiftPressed) { state.MoveCaretToLineEnd(model, shiftPressed); }

        void GetGraphemeBoundaries(wstring_view text, vector<size_t>& outBoundaries) override
        {
            outBoundaries.clear();
            size_t len = text.length();
            outBoundaries.reserve(len + 1);
            outBoundaries.push_back(0);
            size_t idx = 0;
            while (idx < len)
            {
                idx = UnicodeAnalyzer::GetNextGraphemeBoundary(text, idx);
                outBoundaries.push_back(idx);
            }
        }

        void MoveCaret(ptrdiff_t lineDelta, ptrdiff_t charDelta, bool shiftPressed)
        {
            state.MoveCaret(model, lineDelta, charDelta, shiftPressed);
        }

        void DeleteSelection()
        {
            size_t startL, startC, endL, endC;
            if (state.HasSelection())
            {
                state.GetNormalizedSelection(startL, startC, endL, endC);
                model.DeleteText(startL, startC, endL, endC);
                state.SetCaretPosition(startL, startC);
                state.ClearSelection();
            }
        }

        void InsertText(wstring_view newText)
        {
            size_t startL, startC, endL, endC;
            if (state.HasSelection())
            {
                state.GetNormalizedSelection(startL, startC, endL, endC);
                model.DeleteText(startL, startC, endL, endC);
                state.SetCaretPosition(startL, startC);
                state.ClearSelection();
            }
            else
            {
                startL = state.GetCaretLine();
                startC = state.GetCaretChar();
            }
            size_t outEndL, outEndC;
            model.InsertText(startL, startC, newText, outEndL, outEndC);
            state.SetCaretPosition(outEndL, outEndC);
        }

    };
}
namespace AlStack::UnitTests::Engine
{
    static constexpr size_t StressTestLineLength = 100;
    static constexpr int StressTestLineCount = 500;
    static constexpr size_t PerformancePayloadLength = 50000;

    static constexpr uint32_t FuzzRandomSeed = 42;
    static constexpr int FuzzIterationCount = 25000;

    static constexpr int64_t MaxAllowedLatencyMilliseconds = 350;
    
    // ==========================================
    // Suite 1: TextModel BoundaryTests
    // ==========================================
    #pragma region Suite 1: TextModel BoundaryTests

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
    
    // ==========================================
    // Suite 2: TextModel StateTests
    // ==========================================
    #pragma region Suite 2: TextModel StateTests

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
    
    // ==========================================
    // Suite 3: TextModel CorruptionTests
    // ==========================================
    #pragma region Suite 3: TextModel CorruptionTests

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
    
    // ==========================================
    // Suite 4: TextModel CacheDriftTests
    // ==========================================
    #pragma region Suite 4: TextModel CacheDriftTests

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
    
    // ==========================================
    // Suite 5: TextAnalysis UnicodeTests
    // ==========================================
    #pragma region Suite 5: TextAnalysis UnicodeTests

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
    
    // ==========================================
    // Suite 6: Unicode StrictComplianceTests
    // ==========================================
    #pragma region Suite 6: Unicode StrictComplianceTests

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
    
    // ==========================================
    // Suite 7: Stochastic FuzzTests
    // ==========================================
    #pragma region Suite 7: Stochastic FuzzTests

    TEST_CLASS(Engine_Stochastic_FuzzTests)
    {
    public:
        /// <summary>
        /// Executes multi-operation payload injection to verify structural invariants under fuzzing.
        /// </summary>
        TEST_METHOD(TextModel_RandomMutations_DoesNotCrash)
        {
            TestEngine model;
            mt19937 rng(FuzzRandomSeed);
            uniform_int_distribution<int> opDist(0, 3);
            uniform_int_distribution<int> moveDist(-100, 100);
            uniform_int_distribution<int> boolDist(0, 1);

            vector<wstring> fuzzPayloads = {
                L"A", L"\n", L"Test\nString\r\nEnd", L"\xD83D\xDC69\x200D", L"\x2699\xFE0F", L""
            };
            uniform_int_distribution<int> payloadDist(0, static_cast<int>(fuzzPayloads.size() - 1));

            for (int index = 0; index < FuzzIterationCount; ++index)
            {
                int op = opDist(rng);
                switch (op)
                {
                case 0: model.InsertText(fuzzPayloads[payloadDist(rng)]); break;
                case 1: model.DeleteSelection(); break;
                case 2: model.MoveCaret(moveDist(rng), moveDist(rng), boolDist(rng) == 1); break;
                case 3: boolDist(rng) ? model.SelectAll() : model.ClearSelection(); break;
                }
            }

            ASSERT_IS_TRUE_LOC(model.GetLineCount() > 0, L"TestErr_Fuzz_LineCount");
        }
    };
    
    // ==========================================
    // Suite 8: Performance StressTests
    // ==========================================
    #pragma region Suite 8: Performance StressTests

    TEST_CLASS(Engine_Performance_StressTests)
    {
    public:
        /// <summary>
        /// Evaluates reallocation overhead during massive single-block ingestion.
        /// </summary>
        TEST_METHOD(InsertText_InPlace_LatencyLimit)
        {
            TestEngine model;
            model.InsertText(L"Header\nFooter");
            model.MoveCaret(-1, 0, false);

            wstring massivePayload(PerformancePayloadLength, L'X');

            steady_clock::time_point start = high_resolution_clock::now();
            model.InsertText(massivePayload);
            steady_clock::time_point end = high_resolution_clock::now();
            int64 durationMs = duration_cast<milliseconds>(end - start).count();

            ASSERT_IS_TRUE_LOC(durationMs < MaxAllowedLatencyMilliseconds, L"TestErr_Perf_InsertLatencyExceeded");
        }

        /// <summary>
        /// Guards against O(N^2) memory move operations on oversized single rows.
        /// </summary>
        TEST_METHOD(InsertText_PathologicalSingleLine_LatencyLimit)
        {
            TestEngine model;
            wstring massiveSingleLine(PerformancePayloadLength, L'A');

            steady_clock::time_point start = high_resolution_clock::now();
            model.InsertText(massiveSingleLine);
            steady_clock::time_point end = high_resolution_clock::now();
            int64 durationMs = duration_cast<milliseconds>(end - start).count();

            ASSERT_IS_TRUE_LOC(durationMs < MaxAllowedLatencyMilliseconds, L"TestErr_Perf_SingleLinePathology");
        }
    };
    
    // ==========================================
    // Suite 9: Internationalization Tests
    // ==========================================
    #pragma region Suite 9: Internationalization Tests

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
    
    // ==========================================
    // Suite 10: Hardening CrashProofTests
    // ==========================================
    #pragma region Suite 10: Hardening CrashProofTests

    TEST_CLASS(Engine_Hardening_CrashProofTests)
    {
    public:
        /// <summary>
        /// Ensures that overlapping memory allocations from internal string_views trigger safe copying.
        /// </summary>
        TEST_METHOD(Adversarial_SelfInsertion_DoesNotInvalidateIterators)
        {
            ASSERT_CRASH_PROOF(
            {
                TestEngine model;
                model.InsertText(L"Initial structural seed text for self-injection.");

                const wstring & internalRef = model.GetLine(0);
                wstring_view adversarialView(internalRef.data() + 5, 10);

                model.MoveCaret(0, 2, false);
                model.InsertText(adversarialView);

                ASSERT_IS_TRUE_LOC(model.GetLineCount() > 0, L"TestErr_Adversarial_SelfInsertion");
            }, "Adversarial_SelfInsertion");
        }

        /// <summary>
        /// Stress tests boundary snapping algorithms using coordinate manipulation edge cases.
        /// </summary>
        TEST_METHOD(Adversarial_SurgicalDelete_Outliers_NoAccessViolation)
        {
            TestEngine model;
            model.InsertText(L"Line 1\nLine 2\nLine 3\nLine 4\nLine 5");

            model.MoveCaret(10000, 10000, false);
            model.MoveCaret(-2, -3, true);
            model.DeleteSelection();
            ASSERT_IS_TRUE_LOC(model.GetLineCount() >= 1, L"TestErr_Boundary_ClampUnderflowLine");

            model.MoveCaret(-10000, -10000, false);
            model.MoveCaret(2, 4, true);
            model.DeleteSelection();
            ASSERT_IS_TRUE_LOC(model.GetLineCount() >= 1, L"TestErr_Boundary_ClampUnderflowLine");

            model.SetSelectionStart(static_cast<int>(model.GetLineCount() - 1), 0);
            model.SetSelectionEnd(0, 0);
            model.DeleteSelection();
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), model.GetLineCount(), L"TestErr_Delete_EmptyModelSize");
        }
    };
    
    // ==========================================
    // Suite 11: Hardening WatchdogTests
    // ==========================================
    #pragma region Suite 11: Hardening WatchdogTests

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
    
    // ==========================================
    // Suite 12: Hardening BoundaryIntersections
    // ==========================================
    #pragma region Suite 12: Hardening BoundaryIntersections

    TEST_CLASS(Engine_Hardening_BoundaryIntersections)
    {
    public:
        /// <summary>
        /// Validates safe handling of disjointed surrogates separated by control characters.
        /// </summary>
        TEST_METHOD(SurrogatePair_SplitAcrossLineBreak_MaintainsGeometry)
        {
            ASSERT_CRASH_PROOF(
            {
                TestEngine model;
                model.InsertText(L"Prefix\xD83C\n\xDDE6Suffix");

                ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), model.GetLineCount(), L"TestErr_Surrogate_SplitAcrossLines");

                model.SetSelectionStart(0, 6);
                model.SetSelectionEnd(1, 0);
                model.DeleteSelection();

                ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), model.GetLineCount(), L"TestErr_Surrogate_SplitAcrossLines");
            }, "SurrogatePair_SplitAcrossLineBreak");
        }
    };
    
    // ==========================================
    // Suite 13: LineOffsetIndexer Tests
    // ==========================================
    #pragma region Suite 13: LineOffsetIndexer Tests

    TEST_CLASS(Engine_LineOffsetIndexer_Tests)
    {
    public:
        /// <summary>
        /// Verifies baseline instantiation and node compilation logic for Fenwick Trees.
        /// </summary>
        TEST_METHOD(LineOffsetIndexer_BasicPrefixSum_IsAccurate)
        {
            LineOffsetIndexer indexer;
            vector<size_t> lineLengths = { 10, 5, 20 };
            indexer.RebuildFromLengths(lineLengths, 2);

            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), indexer.GetAbsoluteOffset(0), L"TestErr_LOI_PrefixSum0");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(12), indexer.GetAbsoluteOffset(1), L"TestErr_LOI_PrefixSum1");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(19), indexer.GetAbsoluteOffset(2), L"TestErr_LOI_PrefixSum2");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(39), indexer.GetAbsoluteOffset(3), L"TestErr_LOI_PrefixSum3");
        }

        /// <summary>
        /// Checks geometric binary search bounds when resolving lines from 1D layout positions.
        /// </summary>
        TEST_METHOD(LineOffsetIndexer_OffsetToLineIndex_ResolvesCorrectly)
        {
            LineOffsetIndexer indexer;
            vector<size_t> lineLengths = { 10, 5, 20 };
            indexer.RebuildFromLengths(lineLengths, 2);

            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), indexer.GetLineIndexFromOffset(0), L"TestErr_LOI_IndexLookup_Start");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), indexer.GetLineIndexFromOffset(11), L"TestErr_LOI_IndexLookup_Line0End");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), indexer.GetLineIndexFromOffset(12), L"TestErr_LOI_IndexLookup_Line1Start");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(1), indexer.GetLineIndexFromOffset(18), L"TestErr_LOI_IndexLookup_Line1End");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), indexer.GetLineIndexFromOffset(19), L"TestErr_LOI_IndexLookup_Line2Start");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), indexer.GetLineIndexFromOffset(38), L"TestErr_LOI_IndexLookup_Line2End");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), indexer.GetLineIndexFromOffset(9999), L"TestErr_LOI_IndexLookup_OOB");
        }

        /// <summary>
        /// Ensures localized node mutation dynamically cascades prefix offsets correctly.
        /// </summary>
        TEST_METHOD(LineOffsetIndexer_AddLengthDelta_UpdatesTreeCorrectly)
        {
            LineOffsetIndexer indexer;
            vector<size_t> lineLengths = { 10, 10, 10 };
            indexer.RebuildFromLengths(lineLengths, 2);

            indexer.AddLengthDelta(1, 5);

            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(0), indexer.GetAbsoluteOffset(0), L"TestErr_LOI_DeltaSum0");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(12), indexer.GetAbsoluteOffset(1), L"TestErr_LOI_DeltaSum1");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(29), indexer.GetAbsoluteOffset(2), L"TestErr_LOI_DeltaSum2");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(39), indexer.GetAbsoluteOffset(3), L"TestErr_LOI_DeltaSum3");
        }
    };
    
    // ==========================================
    // Suite 14: Performance BigOTests
    // ==========================================
    #pragma region Suite 14: Performance BigOTests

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
    
    // ==========================================
    // Suite 15: WordBoundary Tests
    // ==========================================
    #pragma region Suite 15: WordBoundary Tests

    TEST_CLASS(Engine_WordBoundary_Tests)
    {
    public:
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

        TEST_METHOD(WordBoundary_Standard_MergesEmojis)
        {
            wstring text = L"\x2588 \xD83D\xDC68\x200D\xD83D\xDCBB\xD83D\xDC4D\xD83C\xFFFD";
            
            // Click right after 👨💻 (index 7)
            size_t start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 7, WordNavigationOptions::Standard());
            size_t end = UnicodeAnalyzer::GetNextWordBoundary(text, start, WordNavigationOptions::Standard());
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(2), start, L"TestErr_WordBoundary_Complex");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(11), end, L"TestErr_WordBoundary_Complex"); // Since both emojis are "Other", they merge in Standard mode!
        }
        
        TEST_METHOD(WordBoundary_SourceCode_TreatsUnderscoreAsAlphanumeric)
        {
            wstring text = L"int my_variable = 0;";
            // my_variable starts at 4, ends at 15. '_' is at 6.
            
            size_t start = UnicodeAnalyzer::GetPreviousWordBoundary(text, 7, WordNavigationOptions::SourceCode());
            size_t end = UnicodeAnalyzer::GetNextWordBoundary(text, start, WordNavigationOptions::SourceCode());
            
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(4), start, L"TestErr_WordBoundary_Standard");
            ASSERT_ARE_EQUAL_LOC(static_cast<size_t>(15), end, L"TestErr_WordBoundary_Standard");
        }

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

    #pragma endregion
}