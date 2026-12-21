#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes
#include <random>
#include <system_error>

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "Benchmarks/BenchmarkRunner.h"
#include "Encoding/StringConverter.h"
#include "Engine/BaseNEngine.h"
#include "TestUtilities.h"

using namespace AlStack::Data::Encoding;
using namespace AlStack::Data::Encoding::Native;
using namespace AlStack::Data::Encoding::UnitTests::Benchmarks;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Platform;
using namespace std;

namespace AlStack::Data::Encoding::UnitTests::Engine
{
	/// <summary>
	/// Verifies the native BaseN engine (BaseNEngine), the native string converter, and their agreement with the
	/// WinRT reference provider: standard test vectors, strict input validation, compute-mode routing, and large
	/// payload round trips.
	/// </summary>
	TEST_CLASS(EngineCoreTests)
	{
	private:
		/// <summary>Copies each character of an ASCII string into a byte vector.</summary>
		/// <param name="asciiText">The ASCII text to copy.</param>
		/// <returns>One byte per character of <paramref name="asciiText"/>.</returns>
		vector<uint8_t> StringToBytes(string_view asciiText)
		{
			return vector<uint8_t>(asciiText.begin(), asciiText.end());
		}

		/// <summary>Widens each character of an ASCII string.</summary>
		/// <param name="asciiText">The ASCII text to widen.</param>
		/// <returns>One wide character per character of <paramref name="asciiText"/>.</returns>
		wstring StringToWString(string_view asciiText)
		{
			return wstring(asciiText.begin(), asciiText.end());
		}

	public:
		// ==========================================
		// Suite 1: Standard Test Vectors
		// ==========================================
#pragma region Suite 1: Standard Test Vectors

		/// <summary>
		/// Verifies that AlStackBaseNProvider produces the same Base64 text as WinRTCryptographicProvider and that both
		/// decode it back to the original string.
		/// </summary>
		TEST_METHOD(TestProvidersExactness)
		{
			ASSERT_CRASH_PROOF({
				wstring localizedTestString = GetLoc(L"TestExactnessInputString");
				String ^ testString = ref new String(localizedTestString.c_str());

				IBaseNProvider ^ nativeProvider = ref new WinRTCryptographicProvider();
				IBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();

				// Encode Test
				String ^ nativeEncoded = nativeProvider->Encode(testString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				String ^ customEncoded = customProvider->Encode(testString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);

				Assert::AreEqual(nativeEncoded->Data(), customEncoded->Data(), L"Base64 Engine encoding differs from WinRT.");

				// 2. Decode verification
				String ^ nativeDecoded = nativeProvider->Decode(nativeEncoded, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				String ^ customDecoded = customProvider->Decode(customEncoded, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);

				ASSERT_ARE_EQUAL_LOC(nativeDecoded->Data(), customDecoded->Data(), L"ErrDecodeMismatch");
				ASSERT_ARE_EQUAL_LOC(testString->Data(), customDecoded->Data(), L"ErrDecodeNotOriginal");
			}, "TestProvidersExactness");
		}

		/// <summary>
		/// Verifies Base16 encoding and decoding against the RFC 4648 test vector for "foobar".
		/// </summary>
		TEST_METHOD(TestRFC4648_Base16)
		{
			vector<uint8_t> input = StringToBytes("foobar");
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Base16);
			Assert::AreEqual("666F6F626172", encoded.c_str(), GetLoc(L"TestErr_Engine_RFC4648_Base16_Encode").c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"666F6F626172", Native::BaseNType::Base16);
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_RFC4648_Base16_Decode").c_str());
		}

		/// <summary>
		/// Verifies Base32 encoding and decoding against the RFC 4648 test vector for "foobar", including padding.
		/// </summary>
		TEST_METHOD(TestRFC4648_Base32)
		{
			vector<uint8_t> input = StringToBytes("foobar");
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Base32);
			Assert::AreEqual("MZXW6YTBOI======", encoded.c_str(), GetLoc(L"TestErr_Engine_RFC4648_Base32_Encode").c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"MZXW6YTBOI======", Native::BaseNType::Base32);
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_RFC4648_Base32_Decode").c_str());
		}

		/// <summary>
		/// Verifies Crockford Base32: the canonical encoding, case-insensitive decoding with hyphens, the O/0 and L/1
		/// aliases, the rejection of U, and the projected provider output.
		/// </summary>
		TEST_METHOD(TestCrockfordBase32)
		{
			vector<uint8_t> input = StringToBytes("foo");
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Base32Crockford);
			Assert::AreEqual("CSQPY", encoded.c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"c-sqpy", Native::BaseNType::Base32Crockford);
			Assert::IsTrue(input == decoded);
			Assert::IsTrue(BaseNEngine::Decode(L"O0", Native::BaseNType::Base32Crockford) == vector<uint8_t>{ 0 });
			Assert::IsTrue(BaseNEngine::Decode(L"l0", Native::BaseNType::Base32Crockford) == vector<uint8_t>{ 8 });
			Assert::IsFalse(BaseNEngine::IsValidBaseN(L"U0", Native::BaseNType::Base32Crockford));
			Assert::IsFalse(BaseNEngine::IsValidBaseN(L"01", Native::BaseNType::Base32Crockford));

			IBaseNProvider^ provider = ref new AlStackBaseNProvider();
			String^ projected = provider->Encode(ref new String(L"foo"), BaseNType::Base32Crockford, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
			Assert::AreEqual(L"CSQPY", projected->Data());
		}

		/// <summary>
		/// Verifies Base64 encoding and decoding against the RFC 4648 test vector for "foobar".
		/// </summary>
		TEST_METHOD(TestRFC4648_Base64)
		{
			vector<uint8_t> input = StringToBytes("foobar");
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Base64);
			Assert::AreEqual("Zm9vYmFy", encoded.c_str(), GetLoc(L"TestErr_Engine_RFC4648_Base64_Encode").c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"Zm9vYmFy", Native::BaseNType::Base64);
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_RFC4648_Base64_Decode").c_str());
		}

		/// <summary>
		/// Verifies Base85 encoding and decoding against the RFC 1924 sample payload.
		/// </summary>
		TEST_METHOD(TestRFC1924_Base85)
		{
			vector<uint8_t> input = { 0x86, 0x4F, 0xD2, 0x6F, 0xB5, 0x59, 0xF7, 0x5B };
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Base85Rfc1924);
			Assert::AreEqual("hELLOwORLD", encoded.c_str(), GetLoc(L"TestErr_Engine_RFC1924_Base85_Encode").c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"hELLOwORLD", Native::BaseNType::Base85Rfc1924);
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_RFC1924_Base85_Decode").c_str());
		}

		/// <summary>
		/// Verifies Bitcoin Base58 encoding and decoding of "Hello World".
		/// </summary>
		TEST_METHOD(TestBase58)
		{
			vector<uint8_t> input = StringToBytes("Hello World");
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Base58Bitcoin);
			Assert::AreEqual("JxF12TrwUP45BMd", encoded.c_str(), GetLoc(L"TestErr_Engine_Base58_Encode").c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"JxF12TrwUP45BMd", Native::BaseNType::Base58Bitcoin);
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_Base58_Decode").c_str());
		}

		/// <summary>
		/// Verifies encoding and decoding with a two-character custom alphabet, which behaves as binary.
		/// </summary>
		TEST_METHOD(TestCustomAlphabet)
		{
			vector<uint8_t> input = { 255 };
			string encoded = BaseNEngine::Encode(input, Native::BaseNType::Custom, false, false, "01");
			Assert::AreEqual("11111111", encoded.c_str(), GetLoc(L"TestErr_Engine_CustomAlphabet_Encode").c_str());

			vector<uint8_t> decoded = BaseNEngine::Decode(L"11111111", Native::BaseNType::Custom, false, "01");
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_CustomAlphabet_Decode").c_str());
		}

#pragma endregion // Suite 1: Standard Test Vectors

		// ==========================================
		// Suite 2: Boundaries and Edge Cases
		// ==========================================
#pragma region Suite 2: Boundaries and Edge Cases

		/// <summary>
		/// Verifies that empty input encodes to empty text and that empty text decodes to no bytes, for Base64 and
		/// Base16.
		/// </summary>
		TEST_METHOD(TestEmptyInput)
		{
			vector<uint8_t> emptyBytes;
			string encodedBase64 = BaseNEngine::Encode(emptyBytes, Native::BaseNType::Base64);
			Assert::AreEqual("", encodedBase64.c_str(), GetLoc(L"TestErr_Engine_EmptyInput_Base64Encode").c_str());

			vector<uint8_t> decodedBase64 = BaseNEngine::Decode(L"", Native::BaseNType::Base64);
			Assert::IsTrue(emptyBytes == decodedBase64, GetLoc(L"TestErr_Engine_EmptyInput_Base64Decode").c_str());

			string encodedBase16 = BaseNEngine::Encode(emptyBytes, Native::BaseNType::Base16);
			Assert::AreEqual("", encodedBase16.c_str(), GetLoc(L"TestErr_Engine_EmptyInput_Base16Encode").c_str());

			vector<uint8_t> decodedBase16 = BaseNEngine::Decode(L"", Native::BaseNType::Base16);
			Assert::IsTrue(emptyBytes == decodedBase16, GetLoc(L"TestErr_Engine_EmptyInput_Base16Decode").c_str());
		}

		/// <summary>
		/// Verifies that the Base64 decoder ignores spaces and line breaks scattered through the input.
		/// </summary>
		TEST_METHOD(TestBase64WhitespaceTolerance)
		{
			vector<uint8_t> input = StringToBytes("foobar");
			// "Zm9vYmFy" scattered with whitespace.
			vector<uint8_t> decoded = BaseNEngine::Decode(L"Z m 9 v Y\r\nm F y", Native::BaseNType::Base64);
			Assert::IsTrue(input == decoded, GetLoc(L"TestErr_Engine_Base64_Whitespace").c_str());
		}

		/// <summary>
		/// Verifies that empty and single-character custom alphabets are rejected with std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestCustomAlphabetEdgeCases)
		{
			vector<uint8_t> data = { 0xFF };

			auto funcEmptyAlphabetEncode = [&] { (void)BaseNEngine::Encode(data, Native::BaseNType::Custom, false, true, ""); };
			Assert::ExpectException<invalid_argument>(funcEmptyAlphabetEncode, GetLoc(L"TestErr_Engine_CustomAlphabet_EmptyEncode").c_str());

			auto funcEmptyAlphabetDecode = [&] { (void)BaseNEngine::Decode(L"A", Native::BaseNType::Custom, false, ""); };
			Assert::ExpectException<invalid_argument>(funcEmptyAlphabetDecode, GetLoc(L"TestErr_Engine_CustomAlphabet_EmptyDecode").c_str());

			auto funcOneCharEncode = [&] { (void)BaseNEngine::Encode(data, Native::BaseNType::Custom, false, true, "A"); };
			Assert::ExpectException<invalid_argument>(funcOneCharEncode, GetLoc(L"TestErr_Engine_CustomAlphabet_OneCharEncode").c_str());
		}

		/// <summary>
		/// Verifies compute-mode routing: Scalar encodes, unsupported SIMD and GPU modes throw std::system_error, and
		/// AutoSelect and AutoSelectCpu match the Scalar output.
		/// </summary>
		TEST_METHOD(TestComputeModes)
		{
			vector<uint8_t> input = StringToBytes("foobar");

			// Scalar should succeed
			string encodedScalar = BaseNEngine::Encode(input, Native::BaseNType::Base64, false, true, "", Native::ComputeMode::Scalar);
			Assert::AreEqual("Zm9vYmFy", encodedScalar.c_str(), GetLoc(L"TestErr_Engine_ComputeMode_Scalar").c_str());

			// SIMD should throw system_error on this environment
			auto funcSIMD = [&] { (void)BaseNEngine::Encode(input, Native::BaseNType::Base64, false, true, "", Native::ComputeMode::SimdSse2); };
			Assert::ExpectException<system_error>(funcSIMD, GetLoc(L"TestErr_Engine_ComputeMode_SIMD").c_str());

			// GPU should throw system_error on this environment
			auto funcGPU = [&] { (void)BaseNEngine::Encode(input, Native::BaseNType::Base64, false, true, "", Native::ComputeMode::GPU); };
			Assert::ExpectException<system_error>(funcGPU, GetLoc(L"TestErr_Engine_ComputeMode_GPU").c_str());

			// AutoSelect and AutoSelectCpu must resolve cleanly and match Scalar output
			string encodedAuto = BaseNEngine::Encode(input, Native::BaseNType::Base64, false, true, "", Native::ComputeMode::AutoSelect);
			ASSERT_ARE_EQUAL_LOC(encodedScalar.c_str(), encodedAuto.c_str(), L"TestErr_Engine_ComputeMode_AutoSelect");

			string encodedAutoCpu = BaseNEngine::Encode(input, Native::BaseNType::Base64, false, true, "", Native::ComputeMode::AutoSelectCpu);
			ASSERT_ARE_EQUAL_LOC(encodedScalar.c_str(), encodedAutoCpu.c_str(), L"TestErr_Engine_ComputeMode_AutoSelectCpu");

			vector<uint8_t> decodedAuto = BaseNEngine::Decode(L"Zm9vYmFy", Native::BaseNType::Base64, false, "", Native::ComputeMode::AutoSelect);
			ASSERT_IS_TRUE_LOC(input == decodedAuto, L"TestErr_Engine_ComputeMode_AutoSelectDecode");
		}

#pragma endregion // Suite 2: Boundaries and Edge Cases

		// ==========================================
		// Suite 3: Adversarial Inputs and Corruption
		// ==========================================
#pragma region Suite 3: Adversarial Inputs and Corruption

		/// <summary>
		/// Verifies that characters outside the alphabet throw std::invalid_argument for Base16 and Base58.
		/// </summary>
		TEST_METHOD(TestInvalidCharactersThrowsException)
		{
			auto funcBase16 = [] { (void)BaseNEngine::Decode(L"666F6F62617G", Native::BaseNType::Base16); };
			Assert::ExpectException<invalid_argument>(funcBase16, GetLoc(L"TestErr_Engine_InvalidChar_Base16").c_str());

			auto funcBase58 = [] { (void)BaseNEngine::Decode(L"0OIl", Native::BaseNType::Base58Bitcoin); };
			Assert::ExpectException<invalid_argument>(funcBase58, GetLoc(L"TestErr_Engine_InvalidChar_Base58").c_str());
		}

		/// <summary>
		/// Verifies that a padding character after a complete Base64 group throws std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestPaddingValidation)
		{
			auto funcInvalidPadding = [] { (void)BaseNEngine::Decode(L"Zm9vYmFy=", Native::BaseNType::Base64); };
			Assert::ExpectException<invalid_argument>(funcInvalidPadding, GetLoc(L"TestErr_Engine_InvalidPadding_Base64").c_str());
		}

		/// <summary>
		/// Verifies that Base64 input missing its required padding throws std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestMissingPadding)
		{
			// Base64 requires padding for certain lengths. "foob" -> "Zm9vYg==", missing padding: "Zm9vYg"
			auto funcMissingPadding = [] { (void)BaseNEngine::Decode(L"Zm9vYg", Native::BaseNType::Base64); };
			Assert::ExpectException<invalid_argument>(funcMissingPadding, GetLoc(L"TestErr_Engine_MissingPadding_Base64").c_str());
		}

		/// <summary>
		/// Verifies that Base64 input whose unused trailing bits are not zero throws std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestBase64NonZeroPadBits)
		{
			// /w== is 255. 'w' = 110000. 'x' = 110001. So /x== has a non-zero pad bit.
			auto func = [] { (void)BaseNEngine::Decode(L"/x==", Native::BaseNType::Base64); };
			Assert::ExpectException<invalid_argument>(func, GetLoc(L"TestErr_Engine_RFC4648_PadBits").c_str());
		}

		/// <summary>
		/// Verifies that Base64 input whose length leaves a single dangling character throws std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestBase64InvalidLength)
		{
			// 5 characters without padding. len % 4 == 1 is invalid.
			auto func = [] { (void)BaseNEngine::Decode(L"Zm9vY", Native::BaseNType::Base64); };
			Assert::ExpectException<invalid_argument>(func, GetLoc(L"TestErr_Engine_RFC4648_InvalidLen").c_str());
		}

		/// <summary>
		/// Verifies that Base16 input with an odd number of digits throws std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestBase16OddLength)
		{
			// 5 hex chars.
			auto func = [] { (void)BaseNEngine::Decode(L"666F6", Native::BaseNType::Base16); };
			Assert::ExpectException<invalid_argument>(func, GetLoc(L"TestErr_Engine_Base16_OddLength").c_str());
		}

		/// <summary>
		/// Verifies that a Base85 group whose value exceeds 32 bits is rejected with an exception.
		/// </summary>
		TEST_METHOD(TestBase85Overflow)
		{
			// Base85 max 32-bit chunk is |NsC0 in RFC1924.
			// |NsC1 explicitly exceeds 32 bits (4294967296).
			auto func = [] { (void)BaseNEngine::Decode(L"|NsC1", Native::BaseNType::Base85Rfc1924); };
			try
			{
				func();
				Assert::Fail(GetLoc(L"TestErr_Engine_Base85_Overflow").c_str());
			} catch (const exception&) {
				// Should catch invalid_argument or overflow_error
			}
		}

		/// <summary>
		/// Verifies that a custom alphabet with repeated characters throws std::invalid_argument.
		/// </summary>
		TEST_METHOD(TestCustomBaseDuplicateCharacters)
		{
			vector<uint8_t> data = { 255 };
			auto func = [&] { (void)BaseNEngine::Encode(data, Native::BaseNType::Custom, false, false, "011"); };
			Assert::ExpectException<invalid_argument>(func, GetLoc(L"TestErr_Engine_CustomDuplicate").c_str());
		}

		/// <summary>
		/// Verifies that StringConverter round-trips valid UTF-8 and rejects malformed UTF-8, unpaired UTF-16 surrogates,
		/// odd-length UTF-16 input, and unsupported legacy encodings.
		/// </summary>
		TEST_METHOD(TestStringConverterStrictValidation)
		{
			ASSERT_CRASH_PROOF({
				// Valid UTF-8 round-trip
				const wstring sample = L"AlStack \u00E1\u00E9\u00ED\u00F3\u00FA \U0001F680";
				vector<uint8_t> utf8Bytes = StringConverter::StringToBytes(sample, Native::TextEncoding::UTF8);
				wstring roundTrip = StringConverter::BytesToString(utf8Bytes, Native::TextEncoding::UTF8);
				ASSERT_ARE_EQUAL_LOC(sample.c_str(), roundTrip.c_str(), L"TestErr_StringConverter_Utf8RoundTrip");

				// Invalid UTF-8 sequences
				Assert::ExpectException<invalid_argument>([] {
					(void)StringConverter::BytesToString(vector<uint8_t>{ 0x80 }, Native::TextEncoding::UTF8);
				}, GetLoc(L"TestErr_StringConverter_InvalidUtf8Lone").c_str());

				Assert::ExpectException<invalid_argument>([] {
					(void)StringConverter::BytesToString(vector<uint8_t>{ 0xC0, 0xAF }, Native::TextEncoding::UTF8);
				}, GetLoc(L"TestErr_StringConverter_InvalidUtf8Overlong").c_str());

				Assert::ExpectException<invalid_argument>([] {
					(void)StringConverter::BytesToString(vector<uint8_t>{ 0xE2, 0x82 }, Native::TextEncoding::UTF8);
				}, GetLoc(L"TestErr_StringConverter_InvalidUtf8Truncated").c_str());

				Assert::ExpectException<invalid_argument>([] {
					(void)StringConverter::BytesToString(vector<uint8_t>{ 0xF4, 0x90, 0x80, 0x80 }, Native::TextEncoding::UTF8);
				}, GetLoc(L"TestErr_StringConverter_InvalidUtf8Range").c_str());

				// Orphan UTF-16 surrogates
				Assert::ExpectException<invalid_argument>([] {
					const wchar_t orphanHigh[] = { static_cast<wchar_t>(0xD800), L'A', L'\0' };
					(void)StringConverter::StringToBytes(orphanHigh, Native::TextEncoding::UTF8);
				}, GetLoc(L"TestErr_StringConverter_OrphanHighSurrogate").c_str());

				Assert::ExpectException<invalid_argument>([] {
					const wchar_t orphanLow[] = { static_cast<wchar_t>(0xDC00), L'\0' };
					(void)StringConverter::StringToBytes(orphanLow, Native::TextEncoding::UTF8);
				}, GetLoc(L"TestErr_StringConverter_OrphanLowSurrogate").c_str());

				// Odd byte length for UTF-16LE / UTF-16BE
				Assert::ExpectException<invalid_argument>([] {
					(void)StringConverter::BytesToString(vector<uint8_t>{ 0x41, 0x00, 0x42 }, Native::TextEncoding::UTF16LE);
				}, GetLoc(L"TestErr_StringConverter_Utf16OddLength").c_str());

				// Unsupported legacy encodings must fail fast with system_error(not_supported)
				Assert::ExpectException<system_error>([] {
					(void)StringConverter::StringToBytes(L"abc", Native::TextEncoding::Windows1252);
				}, GetLoc(L"TestErr_StringConverter_UnsupportedEncoding").c_str());

				Assert::ExpectException<system_error>([] {
					(void)StringConverter::BytesToString(vector<uint8_t>{ 0x61 }, Native::TextEncoding::ISO_8859_1);
				}, GetLoc(L"TestErr_StringConverter_UnsupportedEncoding").c_str());
			}, "TestStringConverterStrictValidation");
		}

#pragma endregion // Suite 3: Adversarial Inputs and Corruption

		// ==========================================
		// Suite 4: Algorithmic Complexity and Latency
		// ==========================================
#pragma region Suite 4: Algorithmic Complexity and Latency

		/// <summary>
		/// Verifies a Base64 round trip of a 100,000-byte payload.
		/// </summary>
		TEST_METHOD(TestLargePayload)
		{
			// Vector of 100,000 bytes
			vector<uint8_t> largeInput(100000, 0xAB);
			string encoded = BaseNEngine::Encode(largeInput, Native::BaseNType::Base64);
			vector<uint8_t> decoded = BaseNEngine::Decode(wstring(encoded.begin(), encoded.end()), Native::BaseNType::Base64);
			Assert::IsTrue(largeInput == decoded, GetLoc(L"TestErr_Engine_LargePayload_Mismatch").c_str());
		}

		/// <summary>
		/// Verifies a Base64 round trip of a pseudo-random payload slightly larger than 1 MB, generated from a fixed
		/// seed.
		/// </summary>
		TEST_METHOD(TestBase64LargeRoundTrip1MB)
		{
			ASSERT_CRASH_PROOF({
				constexpr size_t payloadSize = (1024 * 1024) + 137;
				vector<uint8_t> payload(payloadSize);
				mt19937 rng(20261130u);
				for (size_t index = 0; index < payloadSize; ++index)
				{
					payload[index] = static_cast<uint8_t>(rng() & 0xFFu);
				}

				string encoded = BaseNEngine::Encode(payload, Native::BaseNType::Base64);
				wstring wideEncoded(encoded.begin(), encoded.end());
				vector<uint8_t> decoded = BaseNEngine::Decode(wideEncoded, Native::BaseNType::Base64);

				ASSERT_IS_TRUE_LOC(payload == decoded, L"TestErr_Engine_LargePayload_Mismatch");
			}, "TestBase64LargeRoundTrip1MB");
		}

		/// <summary>
		/// Runs the comparative benchmark between the WinRT and AlStack providers and writes the timings to the test
		/// output. Asserts nothing.
		/// </summary>
		TEST_METHOD(RunBenchmarks)
		{
			// Runs the benchmark, which writes its timings to the unit test output.
			BenchmarkRunner::RunComparisonBenchmark();
		}

#pragma endregion // Suite 4: Algorithmic Complexity and Latency
	};
}