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
	// Suite 10: Hardening CrashProofTests
	// ==========================================
#pragma region Suite 10: Hardening CrashProofTests

	/// <summary>
	/// Verifies, inside crash-proof wrappers, that self-referencing insertions and extreme caret coordinates neither
	/// corrupt memory nor crash the process.
	/// </summary>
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

#pragma endregion // Suite 10: Hardening CrashProofTests
}