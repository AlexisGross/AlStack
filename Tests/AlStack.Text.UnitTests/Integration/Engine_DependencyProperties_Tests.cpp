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
using namespace std::chrono;
using namespace Windows::ApplicationModel::Resources;

namespace AlStack::Text::UnitTests::Integration
{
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

#pragma endregion // Suite 2: XAML Lifecycle and Dependency Properties
}
#endif // TESTING