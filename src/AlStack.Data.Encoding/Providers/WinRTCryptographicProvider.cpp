#include "pch.h"

// 1. Related Header
#include "WinRTCryptographicProvider.h"

// 2. Standard Library Includes

// 3. Platform Includes
#include <robuffer.h>
#include <wrl/client.h>

// 4. Project Includes
#include "Adapters/UwpEncodingAdapter.h"
#include "Localization/LocalizationHelper.h"
#include "Engine/BaseNEngine.h"
#include "TextProcessing/UrlSafeConverter.h"

using namespace AlStack::Data::Encoding;
using namespace AlStack::Shared;
using namespace Microsoft::WRL;
using namespace Platform;
using namespace std;
using namespace Windows::Security::Cryptography;
using namespace Windows::Storage::Streams;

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
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

WinRTCryptographicProvider::WinRTCryptographicProvider()
{

}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

String^ WinRTCryptographicProvider::Encode(
	String^ plainText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	if (computeMode != ComputeMode::Scalar)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoComputeModeUnsupported/Text"));
	}

	if (baseType != BaseNType::Base64 && baseType != BaseNType::Base16)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoBaseNTypeUnsupported/Text"));
	}

	if (plainText == nullptr) return nullptr;
	if (plainText->IsEmpty()) return ref new String(L"");

	wstring_view cppPlainText(plainText->Data(), plainText->Length());

	Native::TextEncoding nativeEncoding = UwpEncodingAdapter::MapTextEncoding(encoding);
	vector<uint8_t> bytes = UwpEncodingAdapter::StringToBytes(cppPlainText, nativeEncoding);

	Buffer^ buffer = ref new Buffer((unsigned int)bytes.size());
	if (!bytes.empty())
	{
		ComPtr<IInspectable> inspectableBuffer(reinterpret_cast<IInspectable*>(buffer));
		ComPtr<IBufferByteAccess> bufferByteAccess;
		inspectableBuffer.As(&bufferByteAccess);
		unsigned char* rawBuffer = nullptr;
		bufferByteAccess->Buffer(&rawBuffer);
		memcpy(rawBuffer, bytes.data(), bytes.size());
		buffer->Length = static_cast<unsigned int>(bytes.size());
	}

	String^ resultStr;
	if (baseType == BaseNType::Base64)
	{
		resultStr = CryptographicBuffer::EncodeToBase64String(buffer);
		if (useUrlSafeEncoding)
		{
			wstring wBase64(resultStr->Data(), resultStr->Length());
			wBase64 = ::Native::UrlSafeConverter::ToUrlSafeBase64(wBase64);
			resultStr = ref new String(wBase64.c_str());
		}
	}
	else if (baseType == BaseNType::Base16)
	{
		resultStr = CryptographicBuffer::EncodeToHexString(buffer);
	}

	return resultStr;
}

String^ WinRTCryptographicProvider::Encode(
	String^ plainText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (progress != nullptr && plainText != nullptr)
	{
		progress(0, static_cast<long long>(plainText->Length()));
	}

	String^ result = Encode(plainText, baseType, encoding, useUrlSafeEncoding, customAlphabet, computeMode);

	if (progress != nullptr && plainText != nullptr)
	{
		progress(static_cast<long long>(plainText->Length()), static_cast<long long>(plainText->Length()));
	}
	return result;
}

String^ WinRTCryptographicProvider::Decode(
	String^ baseText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	if (computeMode != ComputeMode::Scalar)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoComputeModeUnsupported/Text"));
	}

	if (baseType != BaseNType::Base64 && baseType != BaseNType::Base16)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoBaseNTypeUnsupported/Text"));
	}

	if (baseText == nullptr) return nullptr;
	if (baseText->IsEmpty()) return ref new String(L"");

	wstring cppBase64(baseText->Data(), baseText->Length());

	IBuffer^ decodedBuffer;
	if (baseType == BaseNType::Base64)
	{
		if (useUrlSafeEncoding)
		{
			cppBase64 = ::Native::UrlSafeConverter::FromUrlSafeBase64(cppBase64);
		}
		String^ adjustedBase64 = ref new String(cppBase64.c_str(), static_cast<unsigned int>(cppBase64.length()));
		decodedBuffer = CryptographicBuffer::DecodeFromBase64String(adjustedBase64);
	}
	else if (baseType == BaseNType::Base16)
	{
		String^ adjustedHex = ref new String(cppBase64.c_str(), static_cast<unsigned int>(cppBase64.length()));
		decodedBuffer = CryptographicBuffer::DecodeFromHexString(adjustedHex);
	}

	vector<uint8_t> decodedBytes(decodedBuffer->Length);
	if (decodedBuffer->Length > 0)
	{
		DataReader::FromBuffer(decodedBuffer)->ReadBytes(ArrayReference<uint8_t>(decodedBytes.data(), static_cast<unsigned int>(decodedBytes.size())));
	}

	Native::TextEncoding nativeEncoding = UwpEncodingAdapter::MapTextEncoding(encoding);
	return UwpEncodingAdapter::BytesToString(decodedBytes, nativeEncoding);
}

String^ WinRTCryptographicProvider::Decode(
	String^ baseText,
	BaseNType baseType,
	TextEncoding encoding,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (progress != nullptr && baseText != nullptr)
	{
		progress(0, static_cast<long long>(baseText->Length()));
	}

	String^ result = Decode(baseText, baseType, encoding, useUrlSafeEncoding, customAlphabet, computeMode);

	if (progress != nullptr && baseText != nullptr)
	{
		progress(static_cast<long long>(baseText->Length()), static_cast<long long>(baseText->Length()));
	}
	return result;
}

bool WinRTCryptographicProvider::IsValid(
	String^ baseText,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet)
{
	if (baseType != BaseNType::Base64 && baseType != BaseNType::Base16)
	{
		return false;
	}

	if (baseText == nullptr || baseText->IsEmpty()) return true;

	wstring_view cppBaseText(baseText->Data(), baseText->Length());
	Native::BaseNType nativeBaseType = UwpEncodingAdapter::MapBaseNType(baseType);
	return ::Native::BaseNEngine::IsValidBaseN(cppBaseText, nativeBaseType, useUrlSafeEncoding);
}

String^ WinRTCryptographicProvider::EncodeBytes(
	const Array<::byte>^ data,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	if (computeMode != ComputeMode::Scalar)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoComputeModeUnsupported/Text"));
	}

	if (baseType != BaseNType::Base64 && baseType != BaseNType::Base16)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoBaseNTypeUnsupported/Text"));
	}

	if (data == nullptr) return nullptr;
	if (data->Length == 0) return ref new String(L"");

	Buffer^ buffer = ref new Buffer(data->Length);
	ComPtr<IInspectable> inspectableBuffer(reinterpret_cast<IInspectable*>(buffer));
	ComPtr<IBufferByteAccess> bufferByteAccess;
	inspectableBuffer.As(&bufferByteAccess);
	unsigned char* rawBuffer = nullptr;
	bufferByteAccess->Buffer(&rawBuffer);
	memcpy(rawBuffer, data->Data, data->Length);
	buffer->Length = data->Length;

	String^ resultStr;
	if (baseType == BaseNType::Base64)
	{
		resultStr = CryptographicBuffer::EncodeToBase64String(buffer);
		if (useUrlSafeEncoding)
		{
			wstring wBase64(resultStr->Data(), resultStr->Length());
			wBase64 = ::Native::UrlSafeConverter::ToUrlSafeBase64(wBase64);
			resultStr = ref new String(wBase64.c_str());
		}
	}
	else if (baseType == BaseNType::Base16)
	{
		resultStr = CryptographicBuffer::EncodeToHexString(buffer);
	}

	return resultStr;
}

String^ WinRTCryptographicProvider::EncodeBytes(
	const Array<::byte>^ data,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (progress != nullptr && data != nullptr)
	{
		progress(0, static_cast<long long>(data->Length));
	}
	String^ result = EncodeBytes(data, baseType, useUrlSafeEncoding, customAlphabet, computeMode);
	if (progress != nullptr && data != nullptr)
	{
		progress(static_cast<long long>(data->Length), static_cast<long long>(data->Length));
	}
	return result;
}

Array<::byte>^ WinRTCryptographicProvider::DecodeStringToBytes(
	String^ baseText,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode)
{
	if (computeMode != ComputeMode::Scalar)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoComputeModeUnsupported/Text"));
	}

	if (baseType != BaseNType::Base64 && baseType != BaseNType::Base16)
	{
		throw ref new NotImplementedException(GetErrorMessage(L"ErrCryptoBaseNTypeUnsupported/Text"));
	}

	if (baseText == nullptr) return nullptr;
	if (baseText->IsEmpty()) return ref new Array<::byte>(0);

	wstring cppBase64(baseText->Data(), baseText->Length());

	IBuffer^ decodedBuffer;
	if (baseType == BaseNType::Base64)
	{
		if (useUrlSafeEncoding)
		{
			cppBase64 = ::Native::UrlSafeConverter::FromUrlSafeBase64(cppBase64);
		}
		String^ adjustedBase64 = ref new String(cppBase64.c_str(), static_cast<unsigned int>(cppBase64.length()));
		decodedBuffer = CryptographicBuffer::DecodeFromBase64String(adjustedBase64);
	}
	else if (baseType == BaseNType::Base16)
	{
		String^ adjustedHex = ref new String(cppBase64.c_str(), static_cast<unsigned int>(cppBase64.length()));
		decodedBuffer = CryptographicBuffer::DecodeFromHexString(adjustedHex);
	}

	Array<::byte>^ result = ref new Array<::byte>(decodedBuffer->Length);
	if (decodedBuffer->Length > 0)
	{
		DataReader::FromBuffer(decodedBuffer)->ReadBytes(ArrayReference<uint8_t>(result->Data, decodedBuffer->Length));
	}
	return result;
}

Array<::byte>^ WinRTCryptographicProvider::DecodeStringToBytes(
	String^ baseText,
	BaseNType baseType,
	bool useUrlSafeEncoding,
	String^ customAlphabet,
	ComputeMode computeMode,
	EncodingProgressHandler^ progress)
{
	if (progress != nullptr && baseText != nullptr)
	{
		progress(0, static_cast<long long>(baseText->Length()));
	}

	Array<::byte>^ result = DecodeStringToBytes(baseText, baseType, useUrlSafeEncoding, customAlphabet, computeMode);

	if (progress != nullptr && baseText != nullptr)
	{
		progress(static_cast<long long>(baseText->Length()), static_cast<long long>(baseText->Length()));
	}
	return result;
}

#pragma endregion // 6. Public Methods