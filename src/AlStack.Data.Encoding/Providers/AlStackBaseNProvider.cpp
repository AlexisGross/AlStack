#include "pch.h"

// 1. Related Header
#include "AlStackBaseNProvider.h"

// 2. Standard Library Includes
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

// 3. Platform Includes

// 4. Project Includes
#include "Adapters/UwpEncodingAdapter.h"
#include "Localization/LocalizationHelper.h"
#include "Engine/BaseNEngine.h"
#include "TextProcessing/UrlSafeConverter.h"

using namespace AlStack::Data::Encoding;
using namespace AlStack::Shared;
using namespace Platform;
using namespace std;

namespace
{
	/// <summary>Fully qualified resource map of this component's localized strings.</summary>
	constexpr const wchar_t* ResourceMapName = L"AlStack.Data.Encoding/Resources";

	/// <summary>Resolves a localized error message of this component.</summary>
	/// <param name="resourceKey">The resource key (for example, <c>L"ErrUnknownBaseNType/Text"</c>).</param>
	/// <returns>The localized message.</returns>
	Platform::String^ GetErrorMessage(const wchar_t* resourceKey)
	{
		return ::Internal::LocalizationHelper::GetString(ResourceMapName, resourceKey);
	}

	/// <summary>Converts a custom Base-N alphabet to the ASCII byte string expected by the native engine.</summary>
	/// <param name="customAlphabet">The custom alphabet, or null when none is supplied.</param>
	/// <returns>The alphabet as ASCII bytes, or an empty string when <paramref name="customAlphabet"/> is null.</returns>
	/// <exception cref="Platform::InvalidArgumentException">Thrown if any character lies outside the ASCII range (U+0000–U+007F).</exception>
	string ToAsciiAlphabet(String^ customAlphabet)
	{
		string asciiAlphabet;
		if (customAlphabet == nullptr)
		{
			return asciiAlphabet;
		}

		asciiAlphabet.reserve(customAlphabet->Length());
		for (const wchar_t alphabetCharacter : wstring_view(customAlphabet->Data(), customAlphabet->Length()))
		{
			if (alphabetCharacter > 0x7F)
			{
				throw ref new InvalidArgumentException(GetErrorMessage(L"ErrCustomAlphabetNotAscii/Text"));
			}
			asciiAlphabet.push_back(static_cast<char>(alphabetCharacter));
		}
		return asciiAlphabet;
	}
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

AlStackBaseNProvider::AlStackBaseNProvider()
{

}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

String^ AlStackBaseNProvider::Encode(
	String^ plainText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	return Encode(plainText, baseType, encoding, useUrlSafeEncoding, customAlphabet, computeMode, nullptr);
}

String^ AlStackBaseNProvider::Encode(
	String^ plainText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (plainText == nullptr) return nullptr;
	if (plainText->IsEmpty()) return ref new String(L"");

	try
	{
		wstring_view cppPlainText(plainText->Data(), plainText->Length());

		::Native::TextEncoding nativeEncoding = UwpEncodingAdapter::MapTextEncoding(encoding);
		vector<uint8_t> plainBytes = UwpEncodingAdapter::StringToBytes(cppPlainText, nativeEncoding);

		::Native::BaseNType nativeBaseType = UwpEncodingAdapter::MapBaseNType(baseType);

		const string narrowCustomAlphabet = ToAsciiAlphabet(customAlphabet);

		::Native::ComputeMode nativeComputeMode = UwpEncodingAdapter::MapComputeMode(computeMode);

		::Native::ProgressCallback nativeProgress = nullptr;
		if (progress != nullptr)
		{
			EncodingProgressHandler^ progressRef = progress;
			nativeProgress = [progressRef](size_t processed, size_t total)
			{
				progressRef(static_cast<long long>(processed), static_cast<long long>(total));
			};
		}

		bool insertPadding = !useUrlSafeEncoding;
		string encoded = ::Native::BaseNEngine::Encode(plainBytes, nativeBaseType, useUrlSafeEncoding, insertPadding, narrowCustomAlphabet, nativeComputeMode, nativeProgress);

		// Convert ASCII string back to String
		wstring wideEncoded(encoded.begin(), encoded.end());
		return ref new String(wideEncoded.c_str(), static_cast<unsigned int>(wideEncoded.length()));
	}
	catch (const invalid_argument& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new InvalidArgumentException(ref new String(wideMessage.c_str()));
	}
	catch (const system_error& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new NotImplementedException(ref new String(wideMessage.c_str()));
	}
}

String^ AlStackBaseNProvider::Decode(
	String^ baseText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	return Decode(baseText, baseType, encoding, useUrlSafeEncoding, customAlphabet, computeMode, nullptr);
}

String^ AlStackBaseNProvider::Decode(
	String^ baseText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (baseText == nullptr) return nullptr;
	if (baseText->IsEmpty()) return ref new String(L"");

	try
	{
		wstring_view cppBaseText(baseText->Data(), baseText->Length());

		::Native::BaseNType nativeBaseType = UwpEncodingAdapter::MapBaseNType(baseType);

		const string narrowCustomAlphabet = ToAsciiAlphabet(customAlphabet);

		::Native::ComputeMode nativeComputeMode = UwpEncodingAdapter::MapComputeMode(computeMode);

		::Native::ProgressCallback nativeProgress = nullptr;
		if (progress != nullptr)
		{
			EncodingProgressHandler^ progressRef = progress;
			nativeProgress = [progressRef](size_t processed, size_t total)
			{
				progressRef(static_cast<long long>(processed), static_cast<long long>(total));
			};
		}

		::Native::DecodeOptions options = {};
		options.baseType = nativeBaseType;
		options.urlSafe = useUrlSafeEncoding;
		options.customAlphabet = narrowCustomAlphabet;
		options.computeMode = nativeComputeMode;
		options.progress = nativeProgress;

		vector<uint8_t> decodedBytes = ::Native::BaseNEngine::Decode(cppBaseText, options);

		::Native::TextEncoding nativeEncoding = UwpEncodingAdapter::MapTextEncoding(encoding);
		return UwpEncodingAdapter::BytesToString(decodedBytes, nativeEncoding);
	}
	catch (const invalid_argument& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new InvalidArgumentException(ref new String(wideMessage.c_str()));
	}
	catch (const system_error& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new NotImplementedException(ref new String(wideMessage.c_str()));
	}
}

bool AlStackBaseNProvider::IsValid(
	String^ baseText,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet)
{
	if (baseText == nullptr || baseText->IsEmpty()) return true;

	try
	{
		wstring_view cppBaseText(baseText->Data(), baseText->Length());
		::Native::BaseNType nativeBaseType = UwpEncodingAdapter::MapBaseNType(baseType);

		const string narrowCustomAlphabet = ToAsciiAlphabet(customAlphabet);

		return ::Native::BaseNEngine::IsValidBaseN(cppBaseText, nativeBaseType, useUrlSafeEncoding, narrowCustomAlphabet);
	}
	catch (const invalid_argument&)
	{
		return false;
	}
}

String^ AlStackBaseNProvider::EncodeBytes(
	const Array<::byte>^ data,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	return EncodeBytes(data, baseType, useUrlSafeEncoding, customAlphabet, computeMode, nullptr);
}

String^ AlStackBaseNProvider::EncodeBytes(
	const Array<::byte>^ data,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (data == nullptr) return nullptr;
	if (data->Length == 0) return ref new String(L"");

	try
	{
		vector<uint8_t> plainBytes(static_cast<size_t>(data->Length));
		memcpy(plainBytes.data(), data->Data, static_cast<size_t>(data->Length));

		::Native::BaseNType nativeBaseType = UwpEncodingAdapter::MapBaseNType(baseType);

		const string narrowCustomAlphabet = ToAsciiAlphabet(customAlphabet);

		::Native::ComputeMode nativeComputeMode = UwpEncodingAdapter::MapComputeMode(computeMode);

		::Native::ProgressCallback nativeProgress = nullptr;
		if (progress != nullptr)
		{
			EncodingProgressHandler^ progressRef = progress;
			nativeProgress = [progressRef](size_t processed, size_t total)
			{
				progressRef(static_cast<long long>(processed), static_cast<long long>(total));
			};
		}

		bool insertPadding = !useUrlSafeEncoding;
		string encoded = ::Native::BaseNEngine::Encode(plainBytes, nativeBaseType, useUrlSafeEncoding, insertPadding, narrowCustomAlphabet, nativeComputeMode, nativeProgress);

		wstring wideEncoded(encoded.begin(), encoded.end());
		return ref new String(wideEncoded.c_str(), static_cast<unsigned int>(wideEncoded.length()));
	}
	catch (const invalid_argument& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new InvalidArgumentException(ref new String(wideMessage.c_str()));
	}
	catch (const system_error& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new NotImplementedException(ref new String(wideMessage.c_str()));
	}
}

Array<::byte>^ AlStackBaseNProvider::DecodeStringToBytes(
	String^ baseText,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	return DecodeStringToBytes(baseText, baseType, useUrlSafeEncoding, customAlphabet, computeMode, nullptr);
}

Array<::byte>^ AlStackBaseNProvider::DecodeStringToBytes(
	String^ baseText,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (baseText == nullptr) return nullptr;
	if (baseText->IsEmpty()) return ref new Array<::byte>(0);

	try
	{
		wstring_view cppBaseText(baseText->Data(), baseText->Length());

		::Native::BaseNType nativeBaseType = UwpEncodingAdapter::MapBaseNType(baseType);

		const string narrowCustomAlphabet = ToAsciiAlphabet(customAlphabet);

		::Native::ComputeMode nativeComputeMode = UwpEncodingAdapter::MapComputeMode(computeMode);

		::Native::ProgressCallback nativeProgress = nullptr;
		if (progress != nullptr)
		{
			EncodingProgressHandler^ progressRef = progress;
			nativeProgress = [progressRef](size_t processed, size_t total)
			{
				progressRef(static_cast<long long>(processed), static_cast<long long>(total));
			};
		}

		::Native::DecodeOptions options = {};
		options.baseType = nativeBaseType;
		options.urlSafe = useUrlSafeEncoding;
		options.customAlphabet = narrowCustomAlphabet;
		options.computeMode = nativeComputeMode;
		options.progress = nativeProgress;

		vector<uint8_t> decodedBytes = ::Native::BaseNEngine::Decode(cppBaseText, options);

		Array<::byte>^ result = ref new Array<::byte>(static_cast<unsigned int>(decodedBytes.size()));
		if (!decodedBytes.empty())
		{
			memcpy(result->Data, decodedBytes.data(), decodedBytes.size());
		}
		return result;
	}
	catch (const invalid_argument& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new InvalidArgumentException(ref new String(wideMessage.c_str()));
	}
	catch (const system_error& ex)
	{
		string narrowMessage = ex.what();
		wstring wideMessage(narrowMessage.begin(), narrowMessage.end());
		throw ref new NotImplementedException(ref new String(wideMessage.c_str()));
	}
}

#pragma endregion // 6. Public Methods