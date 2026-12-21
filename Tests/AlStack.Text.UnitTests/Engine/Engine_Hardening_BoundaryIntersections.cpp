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
	// Suite 12: Hardening BoundaryIntersections
	// ==========================================
#pragma region Suite 12: Hardening BoundaryIntersections

	/// <summary>
	/// Verifies that the text model handles unpaired surrogates separated by control characters without corrupting
	/// its state.
	/// </summary>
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

#pragma endregion // Suite 12: Hardening BoundaryIntersections
}