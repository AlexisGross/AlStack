#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "TestUtilities.h"
#include "TextProcessing/MimeFormatter.h"
#include "TextProcessing/NewLineNormalizer.h"
#include "TextProcessing/NewLineType.h"

// Global Using Namespaces
using namespace AlStack::Text;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;

namespace AlStack::Text::UnitTests::TextProcessing
{
	/// <summary>
	/// Verifies the native newline normalization and MIME line splitting.
	/// </summary>
	TEST_CLASS(TextProcessingTests)
	{
	public:
		// ==========================================
		// Suite 1: Standard Conversions
		// ==========================================
#pragma region Suite 1: Standard Conversions

		/// <summary>
		/// Verifies that mixed newlines normalize to CRLF, CR, or LF, and that NewLineType::None leaves the text
		/// unchanged.
		/// </summary>
		TEST_METHOD(TestNewLineNormalizer)
		{
			ASSERT_CRASH_PROOF({
				wstring originalString = L"Line 1\nLine 2\rLine 3\r\nLine 4";

				wstring expectedCRLF = L"Line 1\r\nLine 2\r\nLine 3\r\nLine 4";
				wstring normalizedCRLF = ::Native::NewLineNormalizer::NormalizeNewLines(originalString, ::Native::NewLineType::CRLF);
				Assert::AreEqual(expectedCRLF.c_str(), normalizedCRLF.c_str(), GetLoc(L"TestErr_Text_NormCRLF").c_str());

				wstring expectedCR = L"Line 1\rLine 2\rLine 3\rLine 4";
				wstring normalizedCR = ::Native::NewLineNormalizer::NormalizeNewLines(originalString, ::Native::NewLineType::CR);
				Assert::AreEqual(expectedCR.c_str(), normalizedCR.c_str(), GetLoc(L"TestErr_Text_NormCR").c_str());

				wstring expectedLF = L"Line 1\nLine 2\nLine 3\nLine 4";
				wstring normalizedLF = ::Native::NewLineNormalizer::NormalizeNewLines(originalString, ::Native::NewLineType::LF);
				Assert::AreEqual(expectedLF.c_str(), normalizedLF.c_str(), GetLoc(L"TestErr_Text_NormLF").c_str());

				wstring expectedNone = originalString;
				wstring normalizedNone = ::Native::NewLineNormalizer::NormalizeNewLines(originalString, ::Native::NewLineType::None);
				Assert::AreEqual(expectedNone.c_str(), normalizedNone.c_str(), GetLoc(L"TestErr_Text_NormNone").c_str());

			}, "TestNewLineNormalizer");
		}

		/// <summary>
		/// Verifies that text splits into CRLF-separated chunks of the requested size, and that a chunk size of zero or
		/// larger than the text leaves it unchanged.
		/// </summary>
		TEST_METHOD(TestMimeFormatter)
		{
			ASSERT_CRASH_PROOF({
				wstring input = L"abcdefghijklmnopqrstu"; // 21 characters

				// Standard size (e.g. 10 chars per chunk for test)
				wstring expectedStandard = L"abcdefghij\r\nklmnopqrst\r\nu";
				wstring actualStandard = ::Native::MimeFormatter::SplitInChunks(input, 10);
				Assert::AreEqual(expectedStandard.c_str(), actualStandard.c_str(), GetLoc(L"TestErr_MimeFormat_Standard").c_str());

				// No formatting (chunkSize = 0)
				wstring actualNoFormat = ::Native::MimeFormatter::SplitInChunks(input, 0);
				Assert::AreEqual(input.c_str(), actualNoFormat.c_str(), GetLoc(L"TestErr_MimeFormat_Long").c_str());

				// Chunk size larger than string
				wstring actualLargeChunk = ::Native::MimeFormatter::SplitInChunks(input, 100);
				Assert::AreEqual(input.c_str(), actualLargeChunk.c_str(), GetLoc(L"TestErr_MimeFormat_Long").c_str());
			}, "TestMimeFormatter");
		}

		/// <summary>
		/// Verifies splitting at the 76-character MIME line length, with no line break after the last chunk.
		/// </summary>
		TEST_METHOD(TestMimeFormatting)
		{
			ASSERT_CRASH_PROOF({
				wstring input = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

				// Split with CRLF (default MIME is 76 chars); fragments are joined by CRLF without a trailing terminator
				wstring expectedMime = input;
				wstring actualMime = ::Native::MimeFormatter::SplitInChunks(input, 76);
				Assert::AreEqual(expectedMime.c_str(), actualMime.c_str(), GetLoc(L"TestErr_MimeFormat_Standard").c_str());

				wstring longInput = input + input;
				wstring expectedLongMime = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/ABCDEFGHIJKL\r\nMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
				wstring actualLongMime = ::Native::MimeFormatter::SplitInChunks(longInput, 76);
				Assert::AreEqual(expectedLongMime.c_str(), actualLongMime.c_str(), GetLoc(L"TestErr_MimeFormat_Long").c_str());
			}, "TestMimeFormatting");
		}

		/// <summary>
		/// Verifies that NewLineType::Remove joins MIME-split text back into one line.
		/// </summary>
		TEST_METHOD(TestMimeReversal)
		{
			ASSERT_CRASH_PROOF({
				wstring inputMime = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/ABCDEFGHIJKL\r\nMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/\r\n";
				wstring expectedPlain = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

				wstring actualPlain = ::Native::NewLineNormalizer::NormalizeNewLines(inputMime, ::Native::NewLineType::Remove);
				Assert::AreEqual(expectedPlain.c_str(), actualPlain.c_str(), GetLoc(L"TestErr_Text_MimeReversal").c_str());
			}, "TestMimeReversal");
		}

#pragma endregion // Suite 1: Standard Conversions

		// ==========================================
		// Suite 2: Boundaries and Edge Cases
		// ==========================================
#pragma region Suite 2: Boundaries and Edge Cases

		/// <summary>
		/// Verifies that empty text stays empty through newline normalization and MIME splitting.
		/// </summary>
		TEST_METHOD(TestEmptyStringSafety)
		{
			ASSERT_CRASH_PROOF({
				wstring emptyStr = L"";

				wstring normalized = ::Native::NewLineNormalizer::NormalizeNewLines(emptyStr, ::Native::NewLineType::CRLF);
				Assert::AreEqual(emptyStr.c_str(), normalized.c_str(), GetLoc(L"TestErr_Text_NormEmpty").c_str());

				wstring chunked = ::Native::MimeFormatter::SplitInChunks(emptyStr, 10);
				Assert::AreEqual(emptyStr.c_str(), chunked.c_str(), GetLoc(L"TestErr_Text_MimeEmpty").c_str());
			}, "TestEmptyStringSafety");
		}

#pragma endregion // Suite 2: Boundaries and Edge Cases
	};
}