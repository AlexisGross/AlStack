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

#pragma endregion // Suite 1: TSF Data Extraction
}
#endif // TESTING