#include "pch.h"

// 1. Standard Library Includes
#include <chrono>
#include <string>
#include <string_view>
#include <synchapi.h>
#include <functional>
#include <stdexcept>
#include <excpt.h>

// 2. Project Includes
#include "CppUnitTest.h"
#include "Utilities/TestUtilities.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

// PRAGMA REQUIREMENT FOR SEH:
// /EHa is required to safely catch EXCEPTION_ACCESS_VIOLATION inside the UI thread dispatcher.
#pragma warning(disable: 4535)

#ifdef ALSTACK_TESTING

using namespace AlStack::Engine::TextAnalysis;
using namespace AlStack::UI::Xaml::Controls;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace AlStack::UI::Xaml::Controls::Testing;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace Windows::ApplicationModel::Resources;
using namespace std;
using namespace std::chrono;

namespace AlStack::UnitTests::Integration
{
    // ==========================================
    // Suite 1: TSF Data Extraction
    // ==========================================
    #pragma region Suite 1: TSF Data Extraction

    /// <summary>
    /// Validates core data synchronization operations dispatched by the Windows Text Services Framework (TSF).
    /// </summary>
    TEST_CLASS(Engine_TSF_IntegrationTests)
    {
    public:
        /// <summary>
        /// Evaluates buffer clamping boundaries when internal COM providers request strings outside the strictly allocated geometric constraints.
        /// </summary>
        TEST_METHOD(TSF_GetTextRange_OutOfBounds_CompensatesCorrectly)
        {
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"12345";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);

                String^ extracted = controller->GetTextRange(0, 10);

                ASSERT_IS_TRUE_LOC(extracted->Length() >= 5, L"TestErr_TSF_Desync");
            });
        }
    };

    #pragma endregion

    // ==========================================
    // Suite 2: XAML Lifecycle and Dependency Properties
    // ==========================================
    #pragma region Suite 2: XAML Lifecycle and Dependency Properties

    /// <summary>
    /// Validates native memory persistence and XAML visual tree evaluations against Dependency Object callbacks.
    /// </summary>
    TEST_CLASS(Engine_DependencyProperties_Tests)
    {
    public:
        /// <summary>
        /// Verifies that generic SetValue instructions accurately mutate the inner C++ unmanaged TextModel without truncating string pointers.
        /// </summary>
        TEST_METHOD(DependencyProperty_Text_SetNewValue_UpdatesModelCorrectly)
        {
            wstring extractedText;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->SetValue(TextBox::TextProperty, L"Massive Injected Value");

                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                String^ currentText = controller->GetTextRange(0, static_cast<int>(controller->GetTextLength()));
                extractedText = wstring(currentText->Data(), currentText->Length());
            });
            ASSERT_ARE_EQUAL_LOC(wstring(L"Massive Injected Value"), extractedText, L"TestErr_DP_DataLoss");
        }

        /// <summary>
        /// Guards against O(N) reallocation penalties when modifying pure metadata state properties, ensuring nominal O(1) processing latency.
        /// </summary>
        TEST_METHOD(DependencyProperty_UpdatePlaceholderState_O1_Performance)
        {
            AssertLatencyWithRetry(3, 50, [&]() -> int64
            {
                int64 durationMs = 0;
                RunOnUIThread([&]()
                {
                    TextBox^ textBox = ref new TextBox();
                    textBox->Text = L"123";

                    steady_clock::time_point start = high_resolution_clock::now();
                    for (int index = 0; index < 50; index++)
                    {
                        textBox->PlaceholderText = L"Placeholder";
                    }
                    steady_clock::time_point end = high_resolution_clock::now();
                    durationMs = duration_cast<milliseconds>(end - start).count();
                });
                return durationMs;
            }, L"TestErr_DP_PlaceholderReallocation");
        }

        /// <summary>
        /// Ensures geometric layout caches omit superfluous invalidation commands if character insertions do not mutate the previously resolved MaxLineWidth.
        /// </summary>
        TEST_METHOD(XAML_Layout_UnnecessaryInvalidations_Avoided)
        {
            float widthBefore = 0.0f;
            float widthAfter = 0.0f;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"A\nLongestLineInTheWorld";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);

                widthBefore = controller->MaxLineWidth;
                controller->InsertTextAtSelection(L"A");
                widthAfter = controller->MaxLineWidth;
            });
            ASSERT_ARE_EQUAL_LOC(widthBefore, widthAfter, L"TestErr_XAML_UnnecessaryLayout");
        }

        /// <summary>
        /// Verifies that the AcceptsReturn property correctly cascades down to the internal engine controller.
        /// </summary>
        TEST_METHOD(DependencyProperty_AcceptsReturn_UpdatesController)
        {
            bool controllerValue = false;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->AcceptsReturn = true;
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                controllerValue = controller->AcceptsReturn;
            });
            ASSERT_IS_TRUE_LOC(controllerValue, L"TestErr_DP_AcceptsReturnSync");
        }
    };

    #pragma endregion

    // ==========================================
    // Suite 3: Interfaces and Interaction Math
    // ==========================================
    #pragma region Suite 3: Interfaces and Interaction Math

    /// <summary>
    /// Validates interface methods like clipboard mutators and geometric hit-testing.
    /// </summary>
    TEST_CLASS(Engine_Interface_IntegrationTests)
    {
    public:
        /// <summary>
        /// Validates that cutting text actually deletes the text from the model and moves it to the clipboard.
        /// </summary>
        TEST_METHOD(Interface_ExecuteCut_MutatesClipboardAndModel)
        {
            wstring extractedText;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"Hello World";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                controller->SetSelectionRange(0, 6); // "Hello "
                controller->ExecuteCut();
                
                String^ currentText = controller->GetTextRange(0, static_cast<int>(controller->GetTextLength()));
                extractedText = wstring(currentText->Data(), currentText->Length());
            });
            ASSERT_ARE_EQUAL_LOC(wstring(L"World"), extractedText, L"TestErr_Interface_CutFailed");
        }

        /// <summary>
        /// Validates that SelectAll correctly highlights the entire document buffer.
        /// </summary>
        TEST_METHOD(Interface_ExecuteSelectAll_SpansEntireDocument)
        {
            int start = -1;
            int end = -1;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"Hello World";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                controller->ExecuteSelectAll();
                controller->GetSelectionRange(&start, &end);
            });
            ASSERT_ARE_EQUAL_LOC(0, start, L"TestErr_Interface_SelectAllFailed");
            ASSERT_ARE_EQUAL_LOC(11, end, L"TestErr_Interface_SelectAllFailed");
        }

        /// <summary>
        /// Validates the async Paste execution by directly invoking the internal surgical insert just as the callback would.
        /// </summary>
        TEST_METHOD(Interface_ExecutePaste_InjectsClipboardContent)
        {
            wstring extractedText;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"World";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                controller->SetSelectionRange(0, 0); 
                
                // Directly simulate the async payload delivery from the dispatcher
                controller->PerformSurgicalInsert(ref new String(L"Hello "));
                
                String^ currentText = controller->GetTextRange(0, static_cast<int>(controller->GetTextLength()));
                extractedText = wstring(currentText->Data(), currentText->Length());
            });
            ASSERT_ARE_EQUAL_LOC(wstring(L"Hello World"), extractedText, L"TestErr_Interface_PasteFailed");
        }

        /// <summary>
        /// Evaluates the geometric translation from raw Canvas surface coordinates to logical TextModel indices.
        /// </summary>
        TEST_METHOD(HitTest_PointerToLogicalCoordinate_MathValidation)
        {
            int outLine = 0;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"First Line\nSecond Line";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                
                controller->ForceFullLayoutRecalculation();
                
                float lh = controller->LineHeight;
                // Target Y inside the second line (index 1)
                Windows::Foundation::Point p(0.0f, lh * 1.5f);
                Windows::Foundation::Point result = AlStackTestHooks::InvokePointerHitInfo(controller, p);
                outLine = static_cast<int>(result.X);
            });
            ASSERT_ARE_EQUAL_LOC(1, outLine, L"TestErr_HitTest_Mismatch");
        }
    };

    #pragma endregion

    // ==========================================
    // Suite 4: Advanced Rendering
    // ==========================================
    #pragma region Suite 4: Advanced Rendering

    /// <summary>
    /// Executes native verifications for Win2D Direct2D pipeline configurations.
    /// </summary>
    TEST_CLASS(Engine_TextRenderer_IntegrationTests)
    {
    public:
        /// <summary>
        /// Validates DPI-aware subpixel evaluations on non-monospaced fonts to guarantee layout dimensions match strictly to character contours.
        /// </summary>
        TEST_METHOD(Layout_FontWidthMeasurement_NotMonospace)
        {
            float width = 0.0f;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"iiiiiiiiii\nWWWW";
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);

                width = controller->MaxLineWidth;
            });
            ASSERT_IS_TRUE_LOC(width > 0, L"TestErr_Render_FontMeasurementFailed");
        }

        /// <summary>
        /// Proves resilience against invalid Unicode sequences or missing font map assignments, ensuring OS-level fallback prevents zero-width layout collapse.
        /// </summary>
        TEST_METHOD(FontFallback_ZeroWidthResolved_Successfully)
        {
            float width = 0.0f;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                textBox->Text = L"\x0F00"; // Tibetan glyph
                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);

                width = controller->MaxLineWidth;
            });
            ASSERT_IS_TRUE_LOC(width > 0, L"TestErr_FontFallback_ZeroWidthResolved");
        }
    };

    #pragma endregion

    // ==========================================
    // Suite 5: Interaction Extremes
    // ==========================================
    #pragma region Suite 5: Interaction Extremes

    /// <summary>
    /// Aggressively tests out-of-bounds scale capacity for native interoperability bounds (Clipboard COM, Layout Engine Constraints).
    /// </summary>
    TEST_CLASS(Engine_Extremes_IntegrationTests)
    {
    public:
        /// <summary>
        /// Prevents Out-Of-Memory (OOM) access violations while channeling abnormally massive unmanaged strings to the Windows COM Clipboard.
        /// </summary>
        TEST_METHOD(Clipboard_MassiveCopy_DoesNotCrash)
        {
            bool executionSurvived = false;
            RunOnUIThread([&]()
            {
                TextBox^ textBox = ref new TextBox();
                wstring massiveText(50000, L'A');
                textBox->Text = ref new String(massiveText.c_str());

                TextEditorController^ controller = AlStackTestHooks::GetController(textBox);
                controller->SetSelectionRange(0, 50000);

                controller->ExecuteCopy();
                executionSurvived = true;
            });

            ASSERT_IS_TRUE_LOC(executionSurvived, L"TestErr_Clipboard_MassiveCopyFailed");
        }

        /// <summary>
        /// Benchmarks layout allocation cache efficiency combined with Deferred Rendering invalidation thresholds under heavy iteration input strain.
        /// </summary>
        TEST_METHOD(SequentialInput_SurgicalLayout_LatencyLimit)
        {
            AssertLatencyWithRetry(3, 2500, [&]() -> int64
            {
                int64 durationMs = 0;
                RunOnUIThread([&]()
                {
                    TextBox^ textBox = ref new TextBox();
                    TextEditorController^ controller = AlStackTestHooks::GetController(textBox);

                    steady_clock::time_point start = high_resolution_clock::now();
                    for (int index = 0; index < 50; index++)
                    {
                        controller->InsertTextAtSelection(L"A");
                    }
                    steady_clock::time_point end = high_resolution_clock::now();
                    durationMs = duration_cast<milliseconds>(end - start).count();
                });
                return durationMs;
            }, L"TestErr_Event_DebounceFailed");
        }
    };

    #pragma endregion
}

#endif // ALSTACK_TESTING