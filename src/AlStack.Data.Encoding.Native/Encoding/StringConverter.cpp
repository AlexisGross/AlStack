#include "pch.h"

// 1. Related Header
#include "StringConverter.h"

// 2. Standard Library Includes
#include <stdexcept>
#include <system_error>

// 3. Platform Includes

// 4. Project Includes
#include "Utf7Converter.h"

using namespace AlStack::Data::Encoding::Native;
using namespace std;

namespace
{
	/// <summary>Decodes the Unicode code point that starts at <paramref name="index"/>, combining a surrogate pair when present.</summary>
	/// <param name="wideString">The UTF-16 text.</param>
	/// <param name="index">The position of the first code unit; on return, the position of the last code unit consumed.</param>
	/// <returns>The decoded code point.</returns>
	/// <exception cref="std::invalid_argument">Thrown if the text contains an unpaired or malformed surrogate.</exception>
	uint32_t DecodeNextCodePoint(wstring_view wideString, size_t& index)
	{
		uint32_t codeUnit = static_cast<uint16_t>(wideString[index]);
		if (codeUnit >= 0xD800 && codeUnit <= 0xDBFF)
		{
			if (index + 1 >= wideString.size())
			{
				throw invalid_argument("Unpaired high surrogate in UTF-16 input.");
			}
			uint32_t lowSurrogate = static_cast<uint16_t>(wideString[index + 1]);
			if (lowSurrogate < 0xDC00 || lowSurrogate > 0xDFFF)
			{
				throw invalid_argument("Invalid low surrogate in UTF-16 input.");
			}
			++index;
			return 0x10000u + (((codeUnit - 0xD800u) << 10) | (lowSurrogate - 0xDC00u));
		}
		if (codeUnit >= 0xDC00 && codeUnit <= 0xDFFF)
		{
			throw invalid_argument("Unpaired low surrogate in UTF-16 input.");
		}
		return codeUnit;
	}

	/// <summary>Appends a Unicode code point to a UTF-16 string, as a surrogate pair when it lies outside the Basic Multilingual Plane.</summary>
	/// <param name="outWideString">The string that receives the code units.</param>
	/// <param name="codePoint">The code point to append.</param>
	/// <exception cref="std::invalid_argument">Thrown if <paramref name="codePoint"/> exceeds U+10FFFF or is a surrogate code point.</exception>
	void AppendCodePointUtf16(wstring& outWideString, uint32_t codePoint)
	{
		if (codePoint > 0x10FFFFu || (codePoint >= 0xD800u && codePoint <= 0xDFFFu))
		{
			throw invalid_argument("Invalid Unicode code point.");
		}
		if (codePoint <= 0xFFFFu)
		{
			outWideString.push_back(static_cast<wchar_t>(codePoint));
		}
		else
		{
			codePoint -= 0x10000u;
			outWideString.push_back(static_cast<wchar_t>(0xD800u + (codePoint >> 10)));
			outWideString.push_back(static_cast<wchar_t>(0xDC00u + (codePoint & 0x3FFu)));
		}
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

vector<uint8_t> StringConverter::StringToBytes(wstring_view wideString, TextEncoding encoding)
{
	if (wideString.empty())
	{
		if (encoding == TextEncoding::Default || encoding == TextEncoding::Windows1252 || encoding == TextEncoding::ISO_8859_1)
		{
			throw system_error(make_error_code(errc::not_supported), "Requested TextEncoding is not supported.");
		}
		return {};
	}

	vector<uint8_t> byteVector;
	switch (encoding)
	{
	case TextEncoding::ASCII:
	{
		byteVector.reserve(wideString.size());
		for (wchar_t wideCharacter : wideString)
		{
			if (static_cast<uint32_t>(wideCharacter) > 0x7Fu)
			{
				throw invalid_argument("Non-ASCII character encountered during strict ASCII encoding.");
			}
			byteVector.push_back(static_cast<uint8_t>(wideCharacter));
		}
		return byteVector;
	}
	case TextEncoding::UTF7:
	{
		return Utf7Converter::EncodeUTF7(wideString);
	}
	case TextEncoding::UTF8:
	{
		byteVector.reserve(wideString.size());
		for (size_t charIndex = 0; charIndex < wideString.size(); ++charIndex)
		{
			uint32_t codePoint = DecodeNextCodePoint(wideString, charIndex);
			if (codePoint <= 0x7Fu)
			{
				byteVector.push_back(static_cast<uint8_t>(codePoint));
			}
			else if (codePoint <= 0x7FFu)
			{
				byteVector.push_back(static_cast<uint8_t>(0xC0u | (codePoint >> 6)));
				byteVector.push_back(static_cast<uint8_t>(0x80u | (codePoint & 0x3Fu)));
			}
			else if (codePoint <= 0xFFFFu)
			{
				byteVector.push_back(static_cast<uint8_t>(0xE0u | (codePoint >> 12)));
				byteVector.push_back(static_cast<uint8_t>(0x80u | ((codePoint >> 6) & 0x3Fu)));
				byteVector.push_back(static_cast<uint8_t>(0x80u | (codePoint & 0x3Fu)));
			}
			else
			{
				byteVector.push_back(static_cast<uint8_t>(0xF0u | (codePoint >> 18)));
				byteVector.push_back(static_cast<uint8_t>(0x80u | ((codePoint >> 12) & 0x3Fu)));
				byteVector.push_back(static_cast<uint8_t>(0x80u | ((codePoint >> 6) & 0x3Fu)));
				byteVector.push_back(static_cast<uint8_t>(0x80u | (codePoint & 0x3Fu)));
			}
		}
		return byteVector;
	}
	case TextEncoding::UTF16LE:
	{
		byteVector.reserve(wideString.size() * 2);
		for (wchar_t wideChar : wideString)
		{
			uint16_t unit = static_cast<uint16_t>(wideChar);
			byteVector.push_back(static_cast<uint8_t>(unit & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>(unit >> 8));
		}
		return byteVector;
	}
	case TextEncoding::UTF16BE:
	{
		byteVector.reserve(wideString.size() * 2);
		for (wchar_t wideChar : wideString)
		{
			uint16_t unit = static_cast<uint16_t>(wideChar);
			byteVector.push_back(static_cast<uint8_t>(unit >> 8));
			byteVector.push_back(static_cast<uint8_t>(unit & 0xFFu));
		}
		return byteVector;
	}
	case TextEncoding::UTF32LE:
	{
		byteVector.reserve(wideString.size() * 4);
		for (size_t index = 0; index < wideString.length(); ++index)
		{
			uint32_t unicodeValue = DecodeNextCodePoint(wideString, index);
			byteVector.push_back(static_cast<uint8_t>(unicodeValue & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>((unicodeValue >> 8) & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>((unicodeValue >> 16) & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>((unicodeValue >> 24) & 0xFFu));
		}
		return byteVector;
	}
	case TextEncoding::UTF32BE:
	{
		byteVector.reserve(wideString.size() * 4);
		for (size_t index = 0; index < wideString.length(); ++index)
		{
			uint32_t unicodeValue = DecodeNextCodePoint(wideString, index);
			byteVector.push_back(static_cast<uint8_t>((unicodeValue >> 24) & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>((unicodeValue >> 16) & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>((unicodeValue >> 8) & 0xFFu));
			byteVector.push_back(static_cast<uint8_t>(unicodeValue & 0xFFu));
		}
		return byteVector;
	}
	case TextEncoding::Default:
	case TextEncoding::Windows1252:
	case TextEncoding::ISO_8859_1:
		throw system_error(make_error_code(errc::not_supported), "Requested TextEncoding is not supported.");
	default:
		throw invalid_argument("Unknown TextEncoding.");
	}
}

wstring StringConverter::BytesToString(const vector<uint8_t>& bytes, TextEncoding encoding)
{
	if (bytes.empty())
	{
		if (encoding == TextEncoding::Default || encoding == TextEncoding::Windows1252 || encoding == TextEncoding::ISO_8859_1)
		{
			throw system_error(make_error_code(errc::not_supported), "Requested TextEncoding is not supported.");
		}
		return L"";
	}

	switch (encoding)
	{
	case TextEncoding::ASCII:
	{
		wstring wideString;
		wideString.reserve(bytes.size());
		for (uint8_t byteValue : bytes)
		{
			if (byteValue > 0x7Fu)
			{
				throw invalid_argument("Non-ASCII byte encountered during strict ASCII decoding.");
			}
			wideString.push_back(static_cast<wchar_t>(byteValue));
		}
		return wideString;
	}
	case TextEncoding::UTF7:
	{
		return Utf7Converter::DecodeUTF7(bytes);
	}
	case TextEncoding::UTF8:
	{
		wstring wideString;
		wideString.reserve(bytes.size());
		for (size_t byteIndex = 0; byteIndex < bytes.size();)
		{
			uint8_t leadByte = bytes[byteIndex];
			if (leadByte <= 0x7Fu)
			{
				wideString.push_back(static_cast<wchar_t>(leadByte));
				++byteIndex;
			}
			else if ((leadByte & 0xE0u) == 0xC0u)
			{
				if (byteIndex + 1 >= bytes.size()) throw invalid_argument("Truncated 2-byte UTF-8 sequence.");
				uint8_t continuationByte1 = bytes[byteIndex + 1];
				if ((continuationByte1 & 0xC0u) != 0x80u) throw invalid_argument("Invalid UTF-8 continuation byte.");
				uint32_t codePoint = ((leadByte & 0x1Fu) << 6) | (continuationByte1 & 0x3Fu);
				if (codePoint < 0x80u) throw invalid_argument("Overlong 2-byte UTF-8 sequence.");
				AppendCodePointUtf16(wideString, codePoint);
				byteIndex += 2;
			}
			else if ((leadByte & 0xF0u) == 0xE0u)
			{
				if (byteIndex + 2 >= bytes.size()) throw invalid_argument("Truncated 3-byte UTF-8 sequence.");
				uint8_t continuationByte1 = bytes[byteIndex + 1];
				uint8_t continuationByte2 = bytes[byteIndex + 2];
				if ((continuationByte1 & 0xC0u) != 0x80u || (continuationByte2 & 0xC0u) != 0x80u) throw invalid_argument("Invalid UTF-8 continuation byte.");
				uint32_t codePoint = ((leadByte & 0x0Fu) << 12) | ((continuationByte1 & 0x3Fu) << 6) | (continuationByte2 & 0x3Fu);
				if (codePoint < 0x800u) throw invalid_argument("Overlong 3-byte UTF-8 sequence.");
				AppendCodePointUtf16(wideString, codePoint);
				byteIndex += 3;
			}
			else if ((leadByte & 0xF8u) == 0xF0u)
			{
				if (byteIndex + 3 >= bytes.size()) throw invalid_argument("Truncated 4-byte UTF-8 sequence.");
				uint8_t continuationByte1 = bytes[byteIndex + 1];
				uint8_t continuationByte2 = bytes[byteIndex + 2];
				uint8_t continuationByte3 = bytes[byteIndex + 3];
				if ((continuationByte1 & 0xC0u) != 0x80u || (continuationByte2 & 0xC0u) != 0x80u || (continuationByte3 & 0xC0u) != 0x80u) throw invalid_argument("Invalid UTF-8 continuation byte.");
				uint32_t codePoint = ((leadByte & 0x07u) << 18) | ((continuationByte1 & 0x3Fu) << 12) | ((continuationByte2 & 0x3Fu) << 6) | (continuationByte3 & 0x3Fu);
				if (codePoint < 0x10000u) throw invalid_argument("Overlong 4-byte UTF-8 sequence.");
				AppendCodePointUtf16(wideString, codePoint);
				byteIndex += 4;
			}
			else
			{
				throw invalid_argument("Invalid UTF-8 leading byte.");
			}
		}
		return wideString;
	}
	case TextEncoding::UTF16LE:
	{
		if (bytes.size() % 2 != 0) throw invalid_argument("UTF-16LE byte stream must have even length.");
		size_t count = bytes.size() / 2;
		wstring wideString;
		wideString.reserve(count);
		for (size_t index = 0; index < count; ++index)
		{
			wchar_t wideChar = static_cast<wchar_t>(static_cast<uint16_t>(bytes[2 * index]) | (static_cast<uint16_t>(bytes[2 * index + 1]) << 8));
			wideString.push_back(wideChar);
		}
		return wideString;
	}
	case TextEncoding::UTF16BE:
	{
		if (bytes.size() % 2 != 0) throw invalid_argument("UTF-16BE byte stream must have even length.");
		size_t count = bytes.size() / 2;
		wstring wideString;
		wideString.reserve(count);
		for (size_t index = 0; index < count; ++index)
		{
			wchar_t wideChar = static_cast<wchar_t>((static_cast<uint16_t>(bytes[2 * index]) << 8) | static_cast<uint16_t>(bytes[2 * index + 1]));
			wideString.push_back(wideChar);
		}
		return wideString;
	}
	case TextEncoding::UTF32LE:
	{
		if (bytes.size() % 4 != 0) throw invalid_argument("UTF-32LE byte stream length must be a multiple of 4.");
		size_t count = bytes.size() / 4;
		wstring wideString;
		wideString.reserve(count);
		for (size_t index = 0; index < count; ++index)
		{
			uint32_t unicodeValue =
				static_cast<uint32_t>(bytes[4 * index]) |
				(static_cast<uint32_t>(bytes[4 * index + 1]) << 8) |
				(static_cast<uint32_t>(bytes[4 * index + 2]) << 16) |
				(static_cast<uint32_t>(bytes[4 * index + 3]) << 24);
			AppendCodePointUtf16(wideString, unicodeValue);
		}
		return wideString;
	}
	case TextEncoding::UTF32BE:
	{
		if (bytes.size() % 4 != 0) throw invalid_argument("UTF-32BE byte stream length must be a multiple of 4.");
		size_t count = bytes.size() / 4;
		wstring wideString;
		wideString.reserve(count);
		for (size_t index = 0; index < count; ++index)
		{
			uint32_t unicodeValue =
				(static_cast<uint32_t>(bytes[4 * index]) << 24) |
				(static_cast<uint32_t>(bytes[4 * index + 1]) << 16) |
				(static_cast<uint32_t>(bytes[4 * index + 2]) << 8) |
				static_cast<uint32_t>(bytes[4 * index + 3]);
			AppendCodePointUtf16(wideString, unicodeValue);
		}
		return wideString;
	}
	case TextEncoding::Default:
	case TextEncoding::Windows1252:
	case TextEncoding::ISO_8859_1:
		throw system_error(make_error_code(errc::not_supported), "Requested TextEncoding is not supported.");
	default:
		throw invalid_argument("Unknown TextEncoding.");
	}
}

#pragma endregion // 6. Public Methods