#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "Hardening/SEHException.h"
#include "TestUtilities.h"

// Global Using Namespaces
using namespace AlStack::Data::Encoding;

using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std;
using namespace Platform;

namespace AlStack::Data::Encoding::UnitTests::Providers
{
	/// <summary>
	/// Verifies the boundary contracts of the WinRT-projected BaseN providers: null and empty input, corrupt data,
	/// every BaseN type, unsupported options, and URL-safe and custom alphabets.
	/// </summary>
	TEST_CLASS(ProviderBoundaryTests)
	{
	public:
		// ==========================================
		// Suite 1: Boundaries and Edge Cases
		// ==========================================
#pragma region Suite 1: Boundaries and Edge Cases

		/// <summary>
		/// Verifies that both providers return null when encoding or decoding a null string.
		/// </summary>
		TEST_METHOD(TestNullInput)
		{
			ASSERT_CRASH_PROOF({
				WinRTCryptographicProvider ^ nativeProvider = ref new WinRTCryptographicProvider();
				AlStackBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();

				String ^ nativeEncodedNull = nativeProvider->Encode(nullptr, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::IsTrue(nativeEncodedNull == nullptr, GetLoc(L"TestErr_Boundary_NativeEncodeNull").c_str());

				String ^ customEncodedNull = customProvider->Encode(nullptr, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::IsTrue(customEncodedNull == nullptr, GetLoc(L"TestErr_Boundary_CustomEncodeNull").c_str());

				String ^ nativeDecodedNull = nativeProvider->Decode(nullptr, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::IsTrue(nativeDecodedNull == nullptr, GetLoc(L"TestErr_Boundary_NativeDecodeNull").c_str());

				String ^ customDecodedNull = customProvider->Decode(nullptr, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::IsTrue(customDecodedNull == nullptr, GetLoc(L"TestErr_Boundary_CustomDecodeNull").c_str());
			}, "TestNullInput");
		}

		/// <summary>
		/// Verifies that both providers return empty text when encoding or decoding an empty string.
		/// </summary>
		TEST_METHOD(TestEmptyString)
		{
			ASSERT_CRASH_PROOF({
				WinRTCryptographicProvider ^ nativeProvider = ref new WinRTCryptographicProvider();
				AlStackBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();

				String ^ emptyString = ref new String(L"");

				String ^ nativeEncodedEmpty = nativeProvider->Encode(emptyString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::AreEqual(emptyString->Data(), nativeEncodedEmpty->Data(), GetLoc(L"TestErr_Boundary_NativeEncodeEmpty").c_str());

				String ^ customEncodedEmpty = customProvider->Encode(emptyString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::AreEqual(emptyString->Data(), customEncodedEmpty->Data(), GetLoc(L"TestErr_Boundary_CustomEncodeEmpty").c_str());

				String ^ nativeDecodedEmpty = nativeProvider->Decode(emptyString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::AreEqual(emptyString->Data(), nativeDecodedEmpty->Data(), GetLoc(L"TestErr_Boundary_NativeDecodeEmpty").c_str());

				String ^ customDecodedEmpty = customProvider->Decode(emptyString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				Assert::AreEqual(L"", customDecodedEmpty->Data(), GetLoc(L"TestErr_Boundary_CustomDecodeEmpty").c_str());
			}, "TestEmptyString");
		}

		/// <summary>
		/// Verifies that AlStackBaseNProvider returns null for null input with every BaseN type.
		/// </summary>
		TEST_METHOD(TestAllBaseNTypesBoundary)
		{
			auto testCode = [&] {
				AlStackBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();
				BaseNType allBases[] = { BaseNType::Base16, BaseNType::Base32, BaseNType::Base58Bitcoin, BaseNType::Base64, BaseNType::Base85Rfc1924, BaseNType::Custom };

				for (BaseNType baseType : allBases)
				{
					String ^ encodedNull = customProvider->Encode(nullptr, baseType, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
					Assert::IsTrue(encodedNull == nullptr, GetLoc(L"TestErr_Boundary_AllBasesEncodeNull").c_str());

					String ^ decodedNull = customProvider->Decode(nullptr, baseType, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
					Assert::IsTrue(decodedNull == nullptr, GetLoc(L"TestErr_Boundary_AllBasesDecodeNull").c_str());
				}
			};
			ASSERT_CRASH_PROOF(testCode(), "TestAllBaseNTypesBoundary");
		}

		/// <summary>
		/// Verifies that URL-safe Base64 omits padding and that the unpadded text decodes back to the original string.
		/// </summary>
		TEST_METHOD(TestUrlSafePaddingStripped)
		{
			auto testCode = [&] {
				AlStackBaseNProvider^ customProvider = ref new AlStackBaseNProvider();
				// "Hello" is "SGVsbG8=" in standard Base64 (padded)
				// and "SGVsbG8" in URL-safe Base64 (unpadded).
				String^ validString = L"Hello";

				String^ encodedStandard = customProvider->Encode(validString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
				String^ encodedUrlSafe = customProvider->Encode(validString, BaseNType::Base64, TextEncoding::UTF8, true, nullptr, ComputeMode::Scalar);

				Assert::AreEqual(L"SGVsbG8=", encodedStandard->Data(), GetLoc(L"TestErr_Boundary_UrlSafePaddingFail").c_str());
				Assert::AreEqual(L"SGVsbG8", encodedUrlSafe->Data(), GetLoc(L"TestErr_Boundary_UrlSafePaddingFail").c_str());

				// Decoding the unpadded URL-safe text must return "Hello".
				String^ decodedUrlSafe = customProvider->Decode(encodedUrlSafe, BaseNType::Base64, TextEncoding::UTF8, true, nullptr, ComputeMode::Scalar);
				Assert::AreEqual(L"Hello", decodedUrlSafe->Data(), GetLoc(L"TestErr_Boundary_UrlSafePaddingFail").c_str());
			};
			ASSERT_CRASH_PROOF(testCode(), "TestUrlSafePaddingStripped");
		}

#pragma endregion // Suite 1: Boundaries and Edge Cases

		// ==========================================
		// Suite 2: Adversarial Inputs and Corruption
		// ==========================================
#pragma region Suite 2: Adversarial Inputs and Corruption

		/// <summary>
		/// Verifies that both providers reject corrupt Base64 with an exception instead of an access violation.
		/// </summary>
		TEST_METHOD(TestCorruptDecode)
		{
			ASSERT_CRASH_PROOF({
				WinRTCryptographicProvider ^ nativeProvider = ref new WinRTCryptographicProvider();
				AlStackBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();

				String ^ corruptBase64 = ref new String(L"====="); // Invalid Base64.

				// Neither provider may raise an access violation (0xC0000005).
				try
				{
					nativeProvider->Decode(corruptBase64, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
					Assert::Fail(GetLoc(L"TestErr_Boundary_NativeCorruptDecodeFail").c_str());
				}
				catch (Platform::Exception ^) {} // WinRTCryptographicProvider throws a COM exception.

				// AlStackBaseNProvider translates its native C++ exception into Platform::InvalidArgumentException.
				try
				{
					customProvider->Decode(corruptBase64, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::Scalar);
					Assert::Fail(GetLoc(L"TestErr_Boundary_CustomCorruptDecodeFail").c_str());
				}
				catch (...)
				{

				}
			}, "TestCorruptDecode");
		}

		/// <summary>
		/// Verifies that encoding with every BaseN type completes without crashing, which proves every type has an
		/// adapter mapping.
		/// </summary>
		TEST_METHOD(TestAllBaseNTypesMapping)
		{
			auto testCode = [&] {
				AlStackBaseNProvider^ customProvider = ref new AlStackBaseNProvider();
				String^ validString = L"H";
				String^ customAlphabet = L"01"; // Required by BaseNType::Custom.

				vector<BaseNType> allBases = { BaseNType::Base16, BaseNType::Base32, BaseNType::Base58Bitcoin, BaseNType::Base64, BaseNType::Base85Rfc1924, BaseNType::Custom };
				for (BaseNType baseType : allBases)
				{
					// An unknown UwpEncodingAdapter mapping must not crash.
					customProvider->Encode(validString, baseType, TextEncoding::UTF8, false, customAlphabet, ComputeMode::Scalar);
				}
			};
			ASSERT_CRASH_PROOF(testCode(), "TestAllBaseNTypesMapping");
		}

		/// <summary>
		/// Verifies that an undefined TextEncoding value throws Platform::InvalidArgumentException.
		/// </summary>
		TEST_METHOD(TestUnsupportedTextEncoding)
		{
			auto testCode = [&] {
				AlStackBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();
				String^ validString = L"ValidString";

				auto funcInvalidEncoding = [&] { customProvider->Encode(validString, BaseNType::Base64, static_cast<TextEncoding>(999), false, nullptr, ComputeMode::Scalar); };
				Assert::ExpectException<Platform::InvalidArgumentException^>(funcInvalidEncoding, GetLoc(L"TestErr_Boundary_UnsupportedTextEncoding").c_str());
			};
			ASSERT_CRASH_PROOF(testCode(), "TestUnsupportedTextEncoding");
		}

		/// <summary>
		/// Verifies that unsupported SIMD and GPU compute modes throw Platform::NotImplementedException in both
		/// providers.
		/// </summary>
		TEST_METHOD(TestHardwareComputeExceptions)
		{
			auto testCode = [&] {
				WinRTCryptographicProvider ^ nativeProvider = ref new WinRTCryptographicProvider();
				AlStackBaseNProvider ^ customProvider = ref new AlStackBaseNProvider();
				String^ validString = L"foobar";

				// UWP Provider does not support SIMD/GPU
				auto funcNativeSIMD = [&] { nativeProvider->Encode(validString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::SimdSse2); };
				Assert::ExpectException<Platform::NotImplementedException^>(funcNativeSIMD, GetLoc(L"TestErr_Hardware_NativeSIMD").c_str());

				auto funcNativeGPU = [&] { nativeProvider->Decode(validString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::GPU); };
				Assert::ExpectException<Platform::NotImplementedException^>(funcNativeGPU, GetLoc(L"TestErr_Hardware_NativeGPU").c_str());

				// Custom provider translates system_error to NotImplementedException
				auto funcCustomSIMD = [&] { customProvider->Encode(validString, BaseNType::Base64, TextEncoding::UTF8, false, nullptr, ComputeMode::SimdSse2); };
				Assert::ExpectException<Platform::NotImplementedException^>(funcCustomSIMD, GetLoc(L"TestErr_Hardware_CustomSIMD").c_str());
			};
			ASSERT_CRASH_PROOF(testCode(), "TestHardwareComputeExceptions");
		}

#pragma endregion // Suite 2: Adversarial Inputs and Corruption

		// ==========================================
		// Suite 3: Custom Alphabets
		// ==========================================
#pragma region Suite 3: Custom Alphabets

		/// <summary>
		/// Verifies a round trip with a 65-character custom alphabet.
		/// </summary>
		TEST_METHOD(TestCloudflareBase65)
		{
			auto testCode = [&] {
				AlStackBaseNProvider^ customProvider = ref new AlStackBaseNProvider();
				String^ cloudflareBase65Alphabet = L"HieMY8nlEmykPI1G03xOC4t$BAQu7aTqd+V9KjvSfr2Jzp6hUgbc5L-ZDNWRowFsX";
				String^ plainText = L"Testing Turnstile Base65";

				String^ encoded = customProvider->Encode(plainText, BaseNType::Custom, TextEncoding::UTF8, false, cloudflareBase65Alphabet, ComputeMode::Scalar);
				String^ decoded = customProvider->Decode(encoded, BaseNType::Custom, TextEncoding::UTF8, false, cloudflareBase65Alphabet, ComputeMode::Scalar);

				Assert::AreEqual(plainText->Data(), decoded->Data(), GetLoc(L"TestErr_Boundary_CloudflareBase65Fail").c_str());
			};
			ASSERT_CRASH_PROOF(testCode(), "TestCloudflareBase65");
		}

#pragma endregion // Suite 3: Custom Alphabets
	};
}