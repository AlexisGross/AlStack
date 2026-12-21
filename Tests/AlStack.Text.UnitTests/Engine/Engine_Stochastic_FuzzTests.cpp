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
	namespace
	{
		/// <summary>Fixed seed of the pseudo-random generator, so every fuzzing run replays the same operation sequence.</summary>
		constexpr uint32_t FuzzRandomSeed = 42;

		/// <summary>Number of random editing operations applied per fuzzing run.</summary>
		constexpr int FuzzIterationCount = 25000;
	}

	// ==========================================
	// Suite 7: Stochastic FuzzTests
	// ==========================================
#pragma region Suite 7: Stochastic FuzzTests

	/// <summary>
	/// Applies random editing operations from a fixed seed and verifies that the text model keeps its structural
	/// invariants.
	/// </summary>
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

#pragma endregion // Suite 7: Stochastic FuzzTests
}