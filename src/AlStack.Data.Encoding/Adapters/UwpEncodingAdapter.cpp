#include "pch.h"

// 1. Related Header
#include "UwpEncodingAdapter.h"

// 2. Standard Library Includes
#include <stdexcept>

// 3. Platform Includes

// 4. Project Includes
#include "Encoding/StringConverter.h"
#include "Localization/LocalizationHelper.h"

using namespace AlStack;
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
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

vector<uint8_t> UwpEncodingAdapter::StringToBytes(wstring_view wideString, ::Native::TextEncoding encoding)
{
	return ::Native::StringConverter::StringToBytes(wideString, encoding);
}

String^ UwpEncodingAdapter::BytesToString(const vector<uint8_t>& bytes, ::Native::TextEncoding encoding)
{
	wstring nativeString = ::Native::StringConverter::BytesToString(bytes, encoding);
	return ref new String(nativeString.c_str(), static_cast<unsigned int>(nativeString.length()));
}

::Native::TextEncoding UwpEncodingAdapter::MapTextEncoding(TextEncoding encoding)
{
	static_assert(static_cast<int>(TextEncoding::Default) == static_cast<int>(::Native::TextEncoding::Default), "TextEncoding::Default mismatch");
	static_assert(static_cast<int>(TextEncoding::UTF8) == static_cast<int>(::Native::TextEncoding::UTF8), "TextEncoding::UTF8 mismatch");
	static_assert(static_cast<int>(TextEncoding::UTF16LE) == static_cast<int>(::Native::TextEncoding::UTF16LE), "TextEncoding::UTF16LE mismatch");
	static_assert(static_cast<int>(TextEncoding::UTF16BE) == static_cast<int>(::Native::TextEncoding::UTF16BE), "TextEncoding::UTF16BE mismatch");
	static_assert(static_cast<int>(TextEncoding::UTF32LE) == static_cast<int>(::Native::TextEncoding::UTF32LE), "TextEncoding::UTF32LE mismatch");
	static_assert(static_cast<int>(TextEncoding::UTF32BE) == static_cast<int>(::Native::TextEncoding::UTF32BE), "TextEncoding::UTF32BE mismatch");
	static_assert(static_cast<int>(TextEncoding::ASCII) == static_cast<int>(::Native::TextEncoding::ASCII), "TextEncoding::ASCII mismatch");
	static_assert(static_cast<int>(TextEncoding::UTF7) == static_cast<int>(::Native::TextEncoding::UTF7), "TextEncoding::UTF7 mismatch");
	static_assert(static_cast<int>(TextEncoding::Windows1252) == static_cast<int>(::Native::TextEncoding::Windows1252), "TextEncoding::Windows1252 mismatch");
	static_assert(static_cast<int>(TextEncoding::ISO_8859_1) == static_cast<int>(::Native::TextEncoding::ISO_8859_1), "TextEncoding::ISO_8859_1 mismatch");

	switch (encoding)
	{
	case TextEncoding::Default:
	case TextEncoding::UTF8:
	case TextEncoding::UTF16LE:
	case TextEncoding::UTF16BE:
	case TextEncoding::UTF32LE:
	case TextEncoding::UTF32BE:
	case TextEncoding::ASCII:
	case TextEncoding::UTF7:
	case TextEncoding::Windows1252:
	case TextEncoding::ISO_8859_1:
		return static_cast<::Native::TextEncoding>(static_cast<int>(encoding));
	default:
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrUnknownTextEncoding/Text"));
	}
}

::Native::BaseNType UwpEncodingAdapter::MapBaseNType(BaseNType baseNType)
{
	static_assert(static_cast<int>(BaseNType::AutoDetect) == static_cast<int>(::Native::BaseNType::AutoDetect), "BaseNType::AutoDetect mismatch");
	static_assert(static_cast<int>(BaseNType::Custom) == static_cast<int>(::Native::BaseNType::Custom), "BaseNType::Custom mismatch");

	const int underlyingValue = static_cast<int>(baseNType);
	if (underlyingValue < static_cast<int>(BaseNType::AutoDetect) || underlyingValue > static_cast<int>(BaseNType::Custom))
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrUnknownBaseNType/Text"));
	}
	return static_cast<::Native::BaseNType>(underlyingValue);
}

::Native::ComputeMode UwpEncodingAdapter::MapComputeMode(ComputeMode computeMode)
{
	static_assert(static_cast<int>(ComputeMode::Scalar) == static_cast<int>(::Native::ComputeMode::Scalar), "ComputeMode::Scalar mismatch");
	static_assert(static_cast<int>(ComputeMode::AutoSelect) == static_cast<int>(::Native::ComputeMode::AutoSelect), "ComputeMode::AutoSelect mismatch");

	const int underlyingValue = static_cast<int>(computeMode);
	if (underlyingValue < static_cast<int>(ComputeMode::Scalar) || underlyingValue > static_cast<int>(ComputeMode::AutoSelect))
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrUnknownComputeMode/Text"));
	}
	return static_cast<::Native::ComputeMode>(underlyingValue);
}

#pragma endregion // 6. Public Methods