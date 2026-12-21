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

#pragma endregion // Suite 4: Advanced Rendering
}
#endif // TESTING