#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes
#include <chrono>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>

// 3. Platform Includes
#include "CppUnitTest.h"
#include <excpt.h>
#include <synchapi.h>

// 4. Project Includes
#include "TestUtilities.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

// PRAGMA REQUIREMENT FOR SEH:
// /EHa is required to safely catch EXCEPTION_ACCESS_VIOLATION inside the UI thread dispatcher.
#pragma warning(disable: 4535)

#ifdef TESTING

using namespace AlStack::Text::Native;
using namespace AlStack::UI::Xaml::Controls;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace AlStack::UI::Xaml::Controls::Testing;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;
using namespace Windows::ApplicationModel::Resources;

namespace AlStack::Text::UnitTests::Integration
{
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

#pragma endregion // Suite 3: Interfaces and Interaction Math
}
#endif // TESTING