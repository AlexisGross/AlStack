#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "Encoding/StringConverter.h"
#include "Encoding/TextEncoding.h"
#include "Encoding/Utf7Converter.h"
#include "TestUtilities.h"

// Global Using Namespaces
using namespace AlStack::Data::Encoding;
using namespace AlStack::Data::Encoding::Native;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std;
using namespace Platform;

namespace AlStack::Data::Encoding::UnitTests
{
	/// <summary>
	/// Verifies text round trips through the native StringConverter and Utf7Converter.
	/// </summary>
	TEST_CLASS(EncodingTests)
	{
	public:
		// ==========================================
		// Suite 1: Standard Round Trips
		// ==========================================
#pragma region Suite 1: Standard Round Trips

		/// <summary>
		/// Verifies a UTF-8 round trip of text that contains a character outside the Basic Multilingual Plane.
		/// </summary>
		TEST_METHOD(TestStringConverter_UTF8)
		{
			ASSERT_CRASH_PROOF({
				wstring testString = L"Hello World \U0001F600"; // Contains an emoji (outside BMP)

				vector<uint8_t> utf8Bytes = StringConverter::StringToBytes(testString, Native::TextEncoding::UTF8);
				wstring recoveredString = StringConverter::BytesToString(utf8Bytes, Native::TextEncoding::UTF8);

				Assert::AreEqual(testString.c_str(), recoveredString.c_str(), L"Failed to encode/decode UTF-8.");
			}, "TestStringConverter_UTF8");
		}

		/// <summary>
		/// Verifies a UTF-16LE round trip of Japanese text.
		/// </summary>
		TEST_METHOD(TestStringConverter_UTF16LE)
		{
			ASSERT_CRASH_PROOF({
				wstring testString = L"Japanese Text: \u30C6\u30B9\u30C8";

				vector<uint8_t> utf16Bytes = StringConverter::StringToBytes(testString, Native::TextEncoding::UTF16LE);
				wstring recoveredString = StringConverter::BytesToString(utf16Bytes, Native::TextEncoding::UTF16LE);

				Assert::AreEqual(testString.c_str(), recoveredString.c_str(), L"Failed to encode/decode UTF-16 LE.");
			}, "TestStringConverter_UTF16LE");
		}

		/// <summary>
		/// Verifies an ASCII round trip of letters, digits, and punctuation.
		/// </summary>
		TEST_METHOD(TestStringConverter_ASCII)
		{
			ASSERT_CRASH_PROOF({
				wstring testString = L"Standard ASCII 123 !@#";

				vector<uint8_t> asciiBytes = StringConverter::StringToBytes(testString, Native::TextEncoding::ASCII);
				wstring recoveredString = StringConverter::BytesToString(asciiBytes, Native::TextEncoding::ASCII);

				Assert::AreEqual(testString.c_str(), recoveredString.c_str(), L"Failed to encode/decode ASCII.");
			}, "TestStringConverter_ASCII");
		}

		/// <summary>
		/// Verifies a UTF-7 round trip of text that contains the plus sign, which UTF-7 must escape.
		/// </summary>
		TEST_METHOD(TestUtf7Converter_Standard)
		{
			ASSERT_CRASH_PROOF({
				wstring testString = L"Hello + World";

				vector<uint8_t> utf7Bytes = Utf7Converter::EncodeUTF7(testString);
				wstring recoveredString = Utf7Converter::DecodeUTF7(utf7Bytes);

				Assert::AreEqual(testString.c_str(), recoveredString.c_str(), L"Failed to encode/decode UTF-7.");
			}, "TestUtf7Converter_Standard");
		}

#pragma endregion // Suite 1: Standard Round Trips

		// ==========================================
		// Suite 2: Boundaries and Edge Cases
		// ==========================================
#pragma region Suite 2: Boundaries and Edge Cases

		/// <summary>
		/// Verifies that UTF-7 round-trips empty text and rejects a malformed shifted sequence with
		/// std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestUtf7Converter_EdgeCases)
		{
			ASSERT_CRASH_PROOF({
				// Empty string
				wstring emptyString = L"";
				vector<uint8_t> emptyBytes = Utf7Converter::EncodeUTF7(emptyString);
				wstring recoveredEmpty = Utf7Converter::DecodeUTF7(emptyBytes);
				Assert::AreEqual(emptyString.c_str(), recoveredEmpty.c_str(), GetLoc(L"TestErr_Engine_Utf7Empty").c_str());

				// Malformed UTF-7 (missing trailing - in shifted sequence, or invalid base64 char)
				string malformedStr = "+A18";
				vector<uint8_t> malformedBytes(malformedStr.begin(), malformedStr.end());

				auto funcMalformed = [&malformedBytes] { (void)Utf7Converter::DecodeUTF7(malformedBytes); };
				Assert::ExpectException<std::invalid_argument>(funcMalformed, GetLoc(L"TestErr_Engine_Utf7Malformed").c_str());
			}, "TestUtf7Converter_EdgeCases");
		}

#pragma endregion // Suite 2: Boundaries and Edge Cases
	};
}