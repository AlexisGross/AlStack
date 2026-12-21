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
	// Suite 13: LineOffsetIndexer Tests
	// ==========================================
#pragma region Suite 13: LineOffsetIndexer Tests

	/// <summary>
	/// Verifies LineOffsetIndexer, the Fenwick tree that maps line indices to absolute offsets: construction, offset-
	/// to-line search, and incremental updates.
	/// </summary>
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

#pragma endregion // Suite 13: LineOffsetIndexer Tests
}