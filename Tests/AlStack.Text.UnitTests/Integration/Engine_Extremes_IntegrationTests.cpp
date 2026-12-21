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

#pragma endregion // Suite 5: Interaction Extremes
}
#endif // TESTING