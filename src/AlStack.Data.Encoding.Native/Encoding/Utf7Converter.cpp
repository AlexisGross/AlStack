#include "pch.h"

// 1. Related Header
#include "Utf7Converter.h"

// 2. Standard Library Includes
#include <array>
#include <cstdint>
#include <stdexcept>

// 3. Platform Includes

// 4. Project Includes

using namespace std;
using namespace AlStack::Data::Encoding::Native;

namespace
{
	/// <summary>Modified Base64 alphabet used by UTF-7 shifted sequences (RFC 2152).</summary>
	constexpr char Base64Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

	/// <summary>Determines whether a UTF-16 code unit belongs to the RFC 2152 set of directly encoded characters.</summary>
	/// <param name="codeUnit">The code unit to test.</param>
	/// <returns><c>true</c> if the code unit can be written without a shifted sequence; otherwise, <c>false</c>.</returns>
	constexpr bool IsDirectUtf7Char(uint32_t codeUnit) noexcept
	{
		if ((codeUnit >= 'A' && codeUnit <= 'Z') ||
			(codeUnit >= 'a' && codeUnit <= 'z') ||
			(codeUnit >= '0' && codeUnit <= '9'))
		{
			return true;
		}

		switch (codeUnit)
		{
		case '\'':
		case '(':
		case ')':
		case ',':
		case '-':
		case '.':
		case '/':
		case ':':
		case '?':
		case ' ':
		case '\t':
		case '\r':
		case '\n':
			return true;
		default:
			return false;
		}
	}

	/// <summary>Maps a modified Base64 character to its 6-bit value.</summary>
	/// <param name="byte">The character to decode.</param>
	/// <returns>The value in the range 0–63, or -1 if the character is not part of the alphabet.</returns>
	constexpr int8_t DecodeBase64Char(uint8_t byte) noexcept
	{
		if (byte >= 'A' && byte <= 'Z')
		{
			return static_cast<int8_t>(byte - 'A');
		}
		if (byte >= 'a' && byte <= 'z')
		{
			return static_cast<int8_t>(byte - 'a' + 26);
		}
		if (byte >= '0' && byte <= '9')
		{
			return static_cast<int8_t>(byte - '0' + 52);
		}
		if (byte == '+')
		{
			return 62;
		}
		if (byte == '/')
		{
			return 63;
		}
		return -1;
	}

	/// <summary>Writes any pending bits as a final zero-padded sextet and closes the shifted sequence with <c>-</c>.</summary>
	/// <param name="outputBuffer">The UTF-7 output.</param>
	/// <param name="bitBuffer">The pending bits; reset to 0.</param>
	/// <param name="bitCount">The number of pending bits; reset to 0.</param>
	void FlushEncodedShiftBuffer(vector<uint8_t>& outputBuffer, uint32_t& bitBuffer, uint32_t& bitCount)
	{
		if (bitCount > 0)
		{
			const uint32_t paddedBits = (bitBuffer << (6U - bitCount)) & 0x3FU;
			outputBuffer.push_back(static_cast<uint8_t>(Base64Alphabet[paddedBits]));
			bitBuffer = 0;
			bitCount = 0;
		}
		outputBuffer.push_back(static_cast<uint8_t>('-'));
	}

	/// <summary>Adds a UTF-16 code unit to the shifted sequence and writes every complete sextet.</summary>
	/// <param name="outputBuffer">The UTF-7 output.</param>
	/// <param name="codeUnit">The code unit to encode.</param>
	/// <param name="bitBuffer">The pending bits carried between calls.</param>
	/// <param name="bitCount">The number of pending bits carried between calls.</param>
	void AppendUtf16CodeUnitToShift(vector<uint8_t>& outputBuffer, uint16_t codeUnit, uint32_t& bitBuffer, uint32_t& bitCount)
	{
		bitBuffer = (bitBuffer << 16U) | static_cast<uint32_t>(codeUnit);
		bitCount += 16U;
		while (bitCount >= 6U)
		{
			bitCount -= 6U;
			const uint32_t sextet = (bitBuffer >> bitCount) & 0x3FU;
			outputBuffer.push_back(static_cast<uint8_t>(Base64Alphabet[sextet]));
		}
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

vector<uint8_t> Utf7Converter::EncodeUTF7(wstring_view wideString)
{
	vector<uint8_t> outputBuffer;
	outputBuffer.reserve(wideString.size() * 2U);

	bool inShift = false;
	uint32_t bitBuffer = 0;
	uint32_t bitCount = 0;

	for (size_t index = 0; index < wideString.size(); ++index)
	{
		const uint32_t codePoint = static_cast<uint32_t>(wideString[index]);

		if (codePoint == static_cast<uint32_t>('+'))
		{
			if (inShift)
			{
				FlushEncodedShiftBuffer(outputBuffer, bitBuffer, bitCount);
				inShift = false;
			}
			outputBuffer.push_back(static_cast<uint8_t>('+'));
			outputBuffer.push_back(static_cast<uint8_t>('-'));
			continue;
		}

		if (IsDirectUtf7Char(codePoint))
		{
			if (inShift)
			{
				FlushEncodedShiftBuffer(outputBuffer, bitBuffer, bitCount);
				inShift = false;
			}
			outputBuffer.push_back(static_cast<uint8_t>(codePoint));
			continue;
		}

		if (!inShift)
		{
			outputBuffer.push_back(static_cast<uint8_t>('+'));
			inShift = true;
		}

		if constexpr (sizeof(wchar_t) == 2)
		{
			AppendUtf16CodeUnitToShift(outputBuffer, static_cast<uint16_t>(codePoint), bitBuffer, bitCount);
		}
		else
		{
			if (codePoint <= 0xFFFFU)
			{
				AppendUtf16CodeUnitToShift(outputBuffer, static_cast<uint16_t>(codePoint), bitBuffer, bitCount);
			}
			else
			{
				const uint32_t adjusted = codePoint - 0x10000U;
				const uint16_t highSurrogate = static_cast<uint16_t>(0xD800U + (adjusted >> 10U));
				const uint16_t lowSurrogate = static_cast<uint16_t>(0xDC00U + (adjusted & 0x3FFU));
				AppendUtf16CodeUnitToShift(outputBuffer, highSurrogate, bitBuffer, bitCount);
				AppendUtf16CodeUnitToShift(outputBuffer, lowSurrogate, bitBuffer, bitCount);
			}
		}
	}

	if (inShift)
	{
		FlushEncodedShiftBuffer(outputBuffer, bitBuffer, bitCount);
	}

	return outputBuffer;
}

wstring Utf7Converter::DecodeUTF7(const vector<uint8_t>& bytes)
{
	if (bytes.empty())
	{
		return {};
	}

	wstring decodedText;
	decodedText.reserve(bytes.size());

	bool inShift = false;
	uint32_t bitBuffer = 0;
	uint32_t bitCount = 0;

	for (size_t index = 0; index < bytes.size(); ++index)
	{
		const uint8_t currentByte = bytes[index];
		if (currentByte >= 0x80U)
		{
			throw invalid_argument("Invalid UTF-7 sequence.");
		}

		if (!inShift)
		{
			if (currentByte == '+')
			{
				if (index + 1U < bytes.size() && bytes[index + 1U] == '-')
				{
					decodedText.push_back(L'+');
					++index;
				}
				else
				{
					inShift = true;
					bitBuffer = 0;
					bitCount = 0;
				}
			}
			else
			{
				decodedText.push_back(static_cast<wchar_t>(currentByte));
			}
		}
		else
		{
			const int8_t sextet = DecodeBase64Char(currentByte);
			if (sextet >= 0)
			{
				bitBuffer = (bitBuffer << 6U) | static_cast<uint32_t>(sextet);
				bitCount += 6U;
				if (bitCount >= 16U)
				{
					bitCount -= 16U;
					const uint16_t codeUnit = static_cast<uint16_t>((bitBuffer >> bitCount) & 0xFFFFU);
					decodedText.push_back(static_cast<wchar_t>(codeUnit));
				}
			}
			else
			{
				const uint32_t trailingMask = (1U << bitCount) - 1U;
				if (bitCount >= 6U || (bitBuffer & trailingMask) != 0U)
				{
					throw invalid_argument("Invalid UTF-7 sequence.");
				}

				inShift = false;
				bitBuffer = 0;
				bitCount = 0;

				if (currentByte != '-')
				{
					decodedText.push_back(static_cast<wchar_t>(currentByte));
				}
			}
		}
	}

	if (inShift)
	{
		throw invalid_argument("Invalid UTF-7 sequence.");
	}

	return decodedText;
}

#pragma endregion // 6. Public Methods