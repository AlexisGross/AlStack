#include "pch.h"

// 1. Related Header

// 2. Standard Library Includes

// 3. Platform Includes
#include "CppUnitTest.h"

// 4. Project Includes
#include "TestUtilities.h"
#include "TextProcessing/UrlSafeConverter.h"

// Global Using Namespaces
using namespace AlStack::Data::Encoding;
using namespace AlStack::Data::Encoding::Native;
using namespace AlStack::UnitTests::Utilities;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std;
using namespace Platform;

namespace AlStack::Data::Encoding::UnitTests::TextProcessing
{
	/// <summary>
	/// Verifies the native conversion between standard and URL-safe Base64 text.
	/// </summary>
	TEST_CLASS(TextProcessingTests)
	{
	public:
		// ==========================================
		// Suite 1: Standard Conversions
		// ==========================================
#pragma region Suite 1: Standard Conversions

		/// <summary>
		/// Verifies that standard Base64 converts to URL-safe Base64 without padding and back to the original text.
		/// </summary>
		TEST_METHOD(TestUrlSafeConverter)
		{
			ASSERT_CRASH_PROOF({
				wstring standardBase64 = L"a+b/cQ==";
				wstring expectedUrlSafe = L"a-b_cQ";

				wstring actualUrlSafe = Native::UrlSafeConverter::ToUrlSafeBase64(standardBase64);
				Assert::AreEqual(expectedUrlSafe.c_str(), actualUrlSafe.c_str(), GetLoc(L"TestErr_Text_UrlSafeConvert").c_str());

				wstring revertedStandardBase64 = Native::UrlSafeConverter::FromUrlSafeBase64(actualUrlSafe);
				Assert::AreEqual(standardBase64.c_str(), revertedStandardBase64.c_str(), GetLoc(L"TestErr_Text_UrlSafeRevert").c_str());
			}, "TestUrlSafeConverter");
		}

#pragma endregion // Suite 1: Standard Conversions

		// ==========================================
		// Suite 2: Boundaries and Edge Cases
		// ==========================================
#pragma region Suite 2: Boundaries and Edge Cases

		/// <summary>
		/// Verifies that empty text converts to empty text in both directions.
		/// </summary>
		TEST_METHOD(TestEmptyStringSafety)
		{
			ASSERT_CRASH_PROOF({
				wstring emptyStr = L"";

				wstring safeBase64 = Native::UrlSafeConverter::ToUrlSafeBase64(emptyStr);
				Assert::AreEqual(emptyStr.c_str(), safeBase64.c_str(), GetLoc(L"TestErr_Text_UrlSafeToEmpty").c_str());

				wstring stdBase64 = Native::UrlSafeConverter::FromUrlSafeBase64(emptyStr);
				Assert::AreEqual(emptyStr.c_str(), stdBase64.c_str(), GetLoc(L"TestErr_Text_UrlSafeFromEmpty").c_str());
			}, "TestEmptyStringSafety");
		}

#pragma endregion // Suite 2: Boundaries and Edge Cases
	};
}