#include "pch.h"

// 1. Related Header
#include "BaseNEngine.h"

// 2. Standard Library Includes
#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <system_error>

// 3. Platform Includes

// 4. Project Includes
#include "Cpu/CpuInformation.h"

using namespace AlStack::Data::Encoding::Native;
using namespace AlStack::System::Native;
using namespace std;

namespace
{
	/// <summary>Verifies that the host can run the requested compute mode with an implemented backend.</summary>
	/// <param name="computeMode">The requested compute mode.</param>
	/// <exception cref="std::invalid_argument">Thrown if <paramref name="computeMode"/> is not a defined value.</exception>
	/// <exception cref="std::system_error">Thrown with <c>std::errc::not_supported</c> if the CPU lacks the required feature or the backend is not implemented yet.</exception>
	void ValidateComputeMode(ComputeMode computeMode)
	{
		if (computeMode == ComputeMode::Scalar ||
			computeMode == ComputeMode::AutoSelect ||
			computeMode == ComputeMode::AutoSelectCpu)
		{
			return;
		}

		bool hardwareSupported = false;
		switch (computeMode)
		{
		case ComputeMode::ScalarBitManipulation:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Bmi1) || CpuInformation::IsSupported(CpuFeature::X86Bmi2);
			break;
		case ComputeMode::SimdSse2:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Sse2);
			break;
		case ComputeMode::SimdSse3:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Sse3);
			break;
		case ComputeMode::SimdSsse3:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Ssse3);
			break;
		case ComputeMode::SimdSse41:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Sse41);
			break;
		case ComputeMode::SimdSse42:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Sse42);
			break;
		case ComputeMode::SimdAvx:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Avx);
			break;
		case ComputeMode::SimdAvx2:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Avx2);
			break;
		case ComputeMode::SimdAvx512:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::X86Avx512F);
			break;
		case ComputeMode::SimdNeon:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::ArmNeon);
			break;
		case ComputeMode::SimdSve:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::ArmSve);
			break;
		case ComputeMode::SimdSve2:
			hardwareSupported = CpuInformation::IsSupported(CpuFeature::ArmSve2);
			break;
		case ComputeMode::GPU:
			hardwareSupported = false;
			break;
		default:
			throw invalid_argument("Unknown ComputeMode.");
		}

		if (!hardwareSupported)
		{
			throw system_error(make_error_code(errc::not_supported), "Requested compute mode is not supported by the current hardware.");
		}

		throw system_error(make_error_code(errc::not_supported), "Requested hardware compute mode is supported by CPU, but its SIMD/GPU backend is not implemented yet.");
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

string BaseNEngine::Encode(const vector<uint8_t>& data, BaseNType baseType, bool isUrlSafe, bool insertPadding, string_view customAlphabet, ComputeMode computeMode, const ProgressCallback& progress)
{
	ValidateComputeMode(computeMode);

	if (data.empty())
	{
		if (progress) progress(0, 0);
		return "";
	}

	switch (baseType)
	{
	case BaseNType::Base2: return EncodeBase2(data, progress);
	case BaseNType::Base8: return EncodeBase8(data, progress);
	case BaseNType::Base16: return EncodeBase16(data, false, progress);
	case BaseNType::Base16Lower: return EncodeBase16(data, true, progress);
	case BaseNType::Base32: return EncodeBase32(data, isUrlSafe, progress);
	case BaseNType::Base32Hex: return EncodeBase32Hex(data, isUrlSafe, progress);
	case BaseNType::Base32Crockford: return EncodeBase32Crockford(data, progress);
	case BaseNType::Base32ZBase: return EncodeBase32ZBase(data, progress);
	case BaseNType::Base32Geohash: return EncodeBase32Geohash(data, progress);
	case BaseNType::Base36: return EncodeBase36(data, progress);
	case BaseNType::Base45: return EncodeBase45(data, progress);
	case BaseNType::Base58Bitcoin: return EncodeBase58(data, Base58EncodingTable, progress);
	case BaseNType::Base58Ripple: return EncodeBase58(data, Base58RippleEncodingTable, progress);
	case BaseNType::Base58Flickr: return EncodeBase58(data, Base58FlickrEncodingTable, progress);
	case BaseNType::Base62: return EncodeBase62(data, progress);
	case BaseNType::Base64: return EncodeBase64(data, isUrlSafe, insertPadding, progress);
	case BaseNType::Base85Rfc1924: return EncodeBase85Rfc1924(data, progress);
	case BaseNType::Base85Ascii85: return EncodeBase85Ascii85(data, progress);
	case BaseNType::Base85Z85: return EncodeBase85Z85(data, progress);
	case BaseNType::Base91: return EncodeBase91(data, progress);
	case BaseNType::Custom: return EncodeCustom(data, customAlphabet, progress);
	default: throw invalid_argument("Unsupported BaseN type.");
	}
}

vector<uint8_t> BaseNEngine::Decode(wstring_view input, BaseNType baseType, bool isUrlSafe, string_view customAlphabet, ComputeMode computeMode)
{
	return Decode(input, DecodeOptions{ baseType, isUrlSafe, customAlphabet, computeMode, nullptr });
}

string BaseNEngine::Encode(span<const uint8_t> data, const EncodeOptions& opts)
{
	ValidateComputeMode(opts.computeMode);

	if (data.empty())
	{
		if (opts.progress) opts.progress(0, 0);
		return "";
	}

	const vector<uint8_t> bytes(data.begin(), data.end());
	switch (opts.baseType)
	{
	case BaseNType::Base2: return EncodeBase2(bytes, opts.progress);
	case BaseNType::Base8: return EncodeBase8(bytes, opts.progress);
	case BaseNType::Base16: return EncodeBase16(bytes, false, opts.progress);
	case BaseNType::Base16Lower: return EncodeBase16(bytes, true, opts.progress);
	case BaseNType::Base32: return EncodeBase32(bytes, opts.urlSafe, opts.progress);
	case BaseNType::Base32Hex: return EncodeBase32Hex(bytes, opts.urlSafe, opts.progress);
	case BaseNType::Base32Crockford: return EncodeBase32Crockford(bytes, opts.progress);
	case BaseNType::Base32ZBase: return EncodeBase32ZBase(bytes, opts.progress);
	case BaseNType::Base32Geohash: return EncodeBase32Geohash(bytes, opts.progress);
	case BaseNType::Base36: return EncodeBase36(bytes, opts.progress);
	case BaseNType::Base45: return EncodeBase45(bytes, opts.progress);
	case BaseNType::Base58Bitcoin: return EncodeBase58(bytes, Base58EncodingTable, opts.progress);
	case BaseNType::Base58Ripple: return EncodeBase58(bytes, Base58RippleEncodingTable, opts.progress);
	case BaseNType::Base58Flickr: return EncodeBase58(bytes, Base58FlickrEncodingTable, opts.progress);
	case BaseNType::Base62: return EncodeBase62(bytes, opts.progress);
	case BaseNType::Base64: return EncodeBase64(bytes, opts.urlSafe, opts.padding, opts.progress);
	case BaseNType::Base85Rfc1924: return EncodeBase85Rfc1924(bytes, opts.progress);
	case BaseNType::Base85Ascii85: return EncodeBase85Ascii85(bytes, opts.progress);
	case BaseNType::Base85Z85: return EncodeBase85Z85(bytes, opts.progress);
	case BaseNType::Base91: return EncodeBase91(bytes, opts.progress);
	case BaseNType::Custom: return EncodeCustom(bytes, opts.customAlphabet, opts.progress);
	default: throw invalid_argument("Unsupported BaseN type.");
	}
}

vector<uint8_t> BaseNEngine::Decode(wstring_view input, const DecodeOptions& opts)
{
	ValidateComputeMode(opts.computeMode);

	if (input.empty())
	{
		if (opts.progress) opts.progress(0, 0);
		return {};
	}

	switch (opts.baseType)
	{
	case BaseNType::Base2: return DecodeBase2(input, opts.progress);
	case BaseNType::Base8: return DecodeBase8(input, opts.progress);
	case BaseNType::Base16:
	case BaseNType::Base16Lower: return DecodeBase16(input, opts.progress);
	case BaseNType::Base32: return DecodeBase32(input, opts.progress);
	case BaseNType::Base32Hex: return DecodeBase32Hex(input, opts.progress);
	case BaseNType::Base32Crockford: return DecodeBase32Crockford(input, opts.progress);
	case BaseNType::Base32ZBase: return DecodeBase32ZBase(input, opts.progress);
	case BaseNType::Base32Geohash: return DecodeBase32Geohash(input, opts.progress);
	case BaseNType::Base36: return DecodeBase36(input, opts.progress);
	case BaseNType::Base45: return DecodeBase45(input, opts.progress);
	case BaseNType::Base58Bitcoin: return DecodeBase58(input, Base58EncodingTable, opts.progress);
	case BaseNType::Base58Ripple: return DecodeBase58(input, Base58RippleEncodingTable, opts.progress);
	case BaseNType::Base58Flickr: return DecodeBase58(input, Base58FlickrEncodingTable, opts.progress);
	case BaseNType::Base62: return DecodeBase62(input, opts.progress);
	case BaseNType::Base64: return DecodeBase64(input, opts.urlSafe, opts.progress);
	case BaseNType::Base85Rfc1924: return DecodeBase85Rfc1924(input, opts.progress);
	case BaseNType::Base85Ascii85: return DecodeBase85Ascii85(input, opts.progress);
	case BaseNType::Base85Z85: return DecodeBase85Z85(input, opts.progress);
	case BaseNType::Base91: return DecodeBase91(input, opts.progress);
	case BaseNType::Custom: return DecodeCustom(input, opts.customAlphabet, opts.progress);
	default: throw invalid_argument("Unsupported BaseN type.");
	}
}

bool BaseNEngine::IsValidBaseN(wstring_view input, BaseNType baseType, bool isUrlSafe, string_view customAlphabet)
{
	if (input.empty()) return true;

	switch (baseType)
	{
	case BaseNType::Base2: return IsValidBase2(input);
	case BaseNType::Base8: return IsValidBase8(input);
	case BaseNType::Base16:
	case BaseNType::Base16Lower: return IsValidBase16(input);
	case BaseNType::Base32: return IsValidBase32(input);
	case BaseNType::Base32Hex: return IsValidBase32Hex(input);
	case BaseNType::Base32Crockford: return IsValidBase32Crockford(input);
	case BaseNType::Base32ZBase: return IsValidBase32ZBase(input);
	case BaseNType::Base32Geohash: return IsValidBase32Geohash(input);
	case BaseNType::Base36: return IsValidBase36(input);
	case BaseNType::Base45: return IsValidBase45(input);
	case BaseNType::Base58Bitcoin: return IsValidBase58(input, Base58EncodingTable);
	case BaseNType::Base58Ripple: return IsValidBase58(input, Base58RippleEncodingTable);
	case BaseNType::Base58Flickr: return IsValidBase58(input, Base58FlickrEncodingTable);
	case BaseNType::Base62: return IsValidBase62(input);
	case BaseNType::Base64: return IsValidBase64(input, isUrlSafe);
	case BaseNType::Base85Rfc1924: return IsValidBase85Rfc1924(input);
	case BaseNType::Base85Ascii85: return IsValidBase85Ascii85(input);
	case BaseNType::Base85Z85: return IsValidBase85Z85(input);
	case BaseNType::Base91: return IsValidBase91(input);
	case BaseNType::Custom: return IsValidCustom(input, customAlphabet);
	default: throw invalid_argument("Unsupported BaseN type.");
	}
}

#pragma endregion // 6. Public Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

string BaseNEngine::EncodeBase2(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve(data.size() * 8);

	for (size_t i = 0; i < data.size(); ++i)
	{
		uint8_t byteVal = data[i];
		for (int bitIndex = 7; bitIndex >= 0; --bitIndex)
		{
			encoded.push_back(((byteVal >> bitIndex) & 1) ? '1' : '0');
		}
		if (progress && (i % 16384 == 0 || i + 1 == data.size())) progress(i + 1, data.size());
	}
	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase2(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve(input.size() / 8);

	uint8_t currentByte = 0;
	int bitsCount = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter != L'0' && inputCharacter != L'1') throw invalid_argument("Invalid character in Base2 binary string.");

		currentByte = (currentByte << 1) | (inputCharacter == L'1' ? 1 : 0);
		++bitsCount;
		if (bitsCount == 8)
		{
			output.push_back(currentByte);
			currentByte = 0;
			bitsCount = 0;
		}
		if (progress && (processed % 32768 == 0)) progress(processed, input.size());
	}

	if (bitsCount != 0) throw invalid_argument("Invalid Base2 length: input bits are not a multiple of 8.");
	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase2(wstring_view input)
{
	size_t bitCount = 0;
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter != L'0' && inputCharacter != L'1') return false;
		++bitCount;
	}
	return (bitCount % 8 == 0);
}

string BaseNEngine::EncodeBase8(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve((data.size() * 8 + 2) / 3);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t total = data.size();

	for (size_t i = 0; i < total; ++i)
	{
		buffer = (buffer << 8) | data[i];
		bitsLeft += 8;
		while (bitsLeft >= 3)
		{
			bitsLeft -= 3;
			encoded.push_back(Base8EncodingTable[(buffer >> bitsLeft) & 0x07]);
		}
		if (progress && (i % 16384 == 0 || i + 1 == total)) progress(i + 1, total);
	}

	if (bitsLeft > 0)
	{
		encoded.push_back(Base8EncodingTable[(buffer << (3 - bitsLeft)) & 0x07]);
	}

	if (progress) progress(total, total);
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase8(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 3) / 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter < L'0' || inputCharacter > L'7') throw invalid_argument("Invalid octal digit in Base8 string.");

		buffer = (buffer << 3) | static_cast<uint32_t>(inputCharacter - L'0');
		bitsLeft += 3;
		if (bitsLeft >= 8)
		{
			bitsLeft -= 8;
			output.push_back(static_cast<uint8_t>((buffer >> bitsLeft) & 0xFF));
		}
		if (progress && (processed % 32768 == 0)) progress(processed, input.size());
	}

	if (bitsLeft > 0)
	{
		uint32_t unusedMask = (1 << bitsLeft) - 1;
		if ((buffer & unusedMask) != 0) throw invalid_argument("Non-zero pad bits in Base8 octal stream.");
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase8(wstring_view input)
{
	size_t digitCount = 0;
	uint32_t buffer = 0;
	int bitsLeft = 0;

	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter < L'0' || inputCharacter > L'7') return false;
		buffer = (buffer << 3) | static_cast<uint32_t>(inputCharacter - L'0');
		bitsLeft += 3;
		if (bitsLeft >= 8) bitsLeft -= 8;
		++digitCount;
	}

	if (bitsLeft > 0 && (buffer & ((1 << bitsLeft) - 1)) != 0) return false;
	return true;
}

string BaseNEngine::EncodeBase16(const vector<uint8_t>& data, bool lowercase, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	const char* table = lowercase ? Base16LowerEncodingTable : Base16EncodingTable;
	string encoded;
	encoded.resize(data.size() * 2);

	for (size_t i = 0; i < data.size(); ++i)
	{
		encoded[i * 2] = table[(data[i] >> 4) & 0x0F];
		encoded[i * 2 + 1] = table[data[i] & 0x0F];
		if (progress && (i % 32768 == 0 || i + 1 == data.size())) progress(i + 1, data.size());
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase16(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve(input.size() / 2);

	int highNibble = -1;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;

		int nibble = -1;
		if (inputCharacter >= L'0' && inputCharacter <= L'9') nibble = inputCharacter - L'0';
		else if (inputCharacter >= L'A' && inputCharacter <= L'F') nibble = inputCharacter - L'A' + 10;
		else if (inputCharacter >= L'a' && inputCharacter <= L'f') nibble = inputCharacter - L'a' + 10;
		else throw invalid_argument("Invalid character in Base16 string.");

		if (highNibble == -1)
		{
			highNibble = nibble;
		}
		else
		{
			output.push_back(static_cast<uint8_t>((highNibble << 4) | nibble));
			highNibble = -1;
		}

		if (progress && (processed % 32768 == 0)) progress(processed, input.size());
	}

	if (highNibble != -1) throw invalid_argument("Base16 input length must be even.");
	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase16(wstring_view input)
{
	size_t count = 0;
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if ((inputCharacter >= L'0' && inputCharacter <= L'9') || (inputCharacter >= L'A' && inputCharacter <= L'F') || (inputCharacter >= L'a' && inputCharacter <= L'f'))
		{
			++count;
		}
		else return false;
	}
	return (count % 2 == 0);
}

string BaseNEngine::EncodeBase32(const vector<uint8_t>& data, bool isUrlSafe, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve(((data.size() + 4) / 5) * 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t total = data.size();

	for (size_t j = 0; j < total; ++j)
	{
		buffer = (buffer << 8) | data[j];
		bitsLeft += 8;
		while (bitsLeft >= 5)
		{
			bitsLeft -= 5;
			encoded.push_back(Base32EncodingTable[(buffer >> bitsLeft) & 0x1F]);
		}
		if (progress && (j % 8192 == 0 || j + 1 == total)) progress(j + 1, total);
	}

	if (bitsLeft > 0)
	{
		encoded.push_back(Base32EncodingTable[(buffer << (5 - bitsLeft)) & 0x1F]);
	}

	if (!isUrlSafe)
	{
		while (encoded.size() % 8 != 0) encoded.push_back('=');
	}

	if (progress) progress(total, total);
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase32(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 5) / 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t processed = 0;
	int padCount = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;

		if (inputCharacter == L'=')
		{
			padCount++;
			continue;
		}
		else if (padCount > 0)
		{
			throw invalid_argument("Character found after padding in Base32.");
		}

		int digitValue = -1;
		if (inputCharacter >= L'A' && inputCharacter <= L'Z') digitValue = inputCharacter - L'A';
		else if (inputCharacter >= L'a' && inputCharacter <= L'z') digitValue = inputCharacter - L'a';
		else if (inputCharacter >= L'2' && inputCharacter <= L'7') digitValue = inputCharacter - L'2' + 26;
		else throw invalid_argument("Invalid character in Base32 string.");

		buffer = (buffer << 5) | digitValue;
		bitsLeft += 5;
		if (bitsLeft >= 8)
		{
			bitsLeft -= 8;
			output.push_back(static_cast<uint8_t>((buffer >> bitsLeft) & 0xFF));
		}

		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (bitsLeft > 0)
	{
		uint32_t unusedMask = (1 << bitsLeft) - 1;
		if ((buffer & unusedMask) != 0) throw invalid_argument("Non-zero pad bits in Base32.");
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase32(wstring_view input)
{
	size_t count = 0;
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L'=' || inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if ((inputCharacter >= L'A' && inputCharacter <= L'Z') || (inputCharacter >= L'a' && inputCharacter <= L'z') || (inputCharacter >= L'2' && inputCharacter <= L'7'))
		{
			++count;
		}
		else return false;
	}
	return true;
}

string BaseNEngine::EncodeBase32Hex(const vector<uint8_t>& data, bool isUrlSafe, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve(((data.size() + 4) / 5) * 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t total = data.size();

	for (size_t j = 0; j < total; ++j)
	{
		buffer = (buffer << 8) | data[j];
		bitsLeft += 8;
		while (bitsLeft >= 5)
		{
			bitsLeft -= 5;
			encoded.push_back(Base32HexEncodingTable[(buffer >> bitsLeft) & 0x1F]);
		}
		if (progress && (j % 8192 == 0 || j + 1 == total)) progress(j + 1, total);
	}

	if (bitsLeft > 0)
	{
		encoded.push_back(Base32HexEncodingTable[(buffer << (5 - bitsLeft)) & 0x1F]);
	}

	if (!isUrlSafe)
	{
		while (encoded.size() % 8 != 0) encoded.push_back('=');
	}

	if (progress) progress(total, total);
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase32Hex(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 5) / 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		processed++;
		if (inputCharacter == L'=' || inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;

		int digitValue = -1;
		if (inputCharacter >= L'0' && inputCharacter <= L'9') digitValue = inputCharacter - L'0';
		else if (inputCharacter >= L'A' && inputCharacter <= L'V') digitValue = inputCharacter - L'A' + 10;
		else if (inputCharacter >= L'a' && inputCharacter <= L'v') digitValue = inputCharacter - L'a' + 10;
		else throw invalid_argument("Invalid character in Base32Hex string.");

		buffer = (buffer << 5) | digitValue;
		bitsLeft += 5;
		if (bitsLeft >= 8)
		{
			bitsLeft -= 8;
			output.push_back(static_cast<uint8_t>((buffer >> bitsLeft) & 0xFF));
		}

		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (bitsLeft > 0)
	{
		uint32_t unusedMask = (1 << bitsLeft) - 1;
		if ((buffer & unusedMask) != 0) throw invalid_argument("Non-zero pad bits in Base32Hex.");
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase32Hex(wstring_view input)
{
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L'=' || inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter >= L'0' && inputCharacter <= L'9') continue;
		if (inputCharacter >= L'A' && inputCharacter <= L'V') continue;
		if (inputCharacter >= L'a' && inputCharacter <= L'v') continue;
		return false;
	}
	return true;
}

string BaseNEngine::EncodeBase32Crockford(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve((data.size() * 8 + 4) / 5);

	uint32_t buffer = 0;
	int bitsLeft = 0;

	for (size_t index = 0; index < data.size(); ++index)
	{
		buffer = (buffer << 8) | data[index];
		bitsLeft += 8;
		while (bitsLeft >= 5)
		{
			bitsLeft -= 5;
			encoded.push_back(Base32CrockfordEncodingTable[(buffer >> bitsLeft) & 0x1F]);
		}
		if (progress && (index % 8192 == 0 || index + 1 == data.size())) progress(index + 1, data.size());
	}

	if (bitsLeft > 0)
	{
		encoded.push_back(Base32CrockfordEncodingTable[(buffer << (5 - bitsLeft)) & 0x1F]);
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase32Crockford(wstring_view input, const ProgressCallback& progress)
{
	if (!IsValidBase32Crockford(input)) throw invalid_argument("Invalid Crockford Base32 input.");
	vector<uint8_t> output;
	output.reserve((input.size() * 5) / 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t processed = 0;

	if (progress) progress(0, input.size());
	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L'-' || inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;

		if (inputCharacter >= L'a' && inputCharacter <= L'z') inputCharacter -= (L'a' - L'A');
		if (inputCharacter == L'O') inputCharacter = L'0';
		if (inputCharacter == L'I' || inputCharacter == L'L') inputCharacter = L'1';

		int value = -1;
		if (inputCharacter >= L'0' && inputCharacter <= L'9') value = static_cast<int>(inputCharacter - L'0');
		else
		{
			static constexpr wchar_t alphabet[] = L"ABCDEFGHJKMNPQRSTVWXYZ";
			const size_t position = wstring_view(alphabet).find(inputCharacter);
			value = 10 + static_cast<int>(position);
		}

		buffer = (buffer << 5) | static_cast<uint32_t>(value);
		bitsLeft += 5;
		if (bitsLeft >= 8)
		{
			bitsLeft -= 8;
			output.push_back(static_cast<uint8_t>((buffer >> bitsLeft) & 0xFF));
		}
		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase32Crockford(wstring_view input)
{
	size_t symbolCount = 0;
	int lastValue = 0;

	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L'-' || inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter >= L'a' && inputCharacter <= L'z') inputCharacter -= (L'a' - L'A');
		if (inputCharacter == L'O') inputCharacter = L'0';
		if (inputCharacter == L'I' || inputCharacter == L'L') inputCharacter = L'1';

		if (inputCharacter >= L'0' && inputCharacter <= L'9') lastValue = static_cast<int>(inputCharacter - L'0');
		else
		{
			static constexpr wchar_t alphabet[] = L"ABCDEFGHJKMNPQRSTVWXYZ";
			const size_t position = wstring_view(alphabet).find(inputCharacter);
			if (position == wstring_view::npos) return false;
			lastValue = 10 + static_cast<int>(position);
		}
		++symbolCount;
	}

	const size_t remainder = symbolCount % 8;
	if (remainder == 1 || remainder == 3 || remainder == 6) return false;
	if (remainder == 2 && (lastValue & 0x03) != 0) return false;
	if (remainder == 4 && (lastValue & 0x0F) != 0) return false;
	if (remainder == 5 && (lastValue & 0x01) != 0) return false;
	if (remainder == 7 && (lastValue & 0x07) != 0) return false;
	return true;
}

string BaseNEngine::EncodeBase32ZBase(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve((data.size() * 8 + 4) / 5);

	uint32_t buffer = 0;
	int bitsLeft = 0;

	for (size_t i = 0; i < data.size(); ++i)
	{
		buffer = (buffer << 8) | data[i];
		bitsLeft += 8;
		while (bitsLeft >= 5)
		{
			bitsLeft -= 5;
			encoded.push_back(Base32ZBaseEncodingTable[(buffer >> bitsLeft) & 0x1F]);
		}
		if (progress && (i % 8192 == 0 || i + 1 == data.size())) progress(i + 1, data.size());
	}

	if (bitsLeft > 0)
	{
		encoded.push_back(Base32ZBaseEncodingTable[(buffer << (5 - bitsLeft)) & 0x1F]);
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase32ZBase(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 5) / 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) throw invalid_argument("Invalid character in z-base-32 string.");

		const char* alphabetMatch = strchr(Base32ZBaseEncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) throw invalid_argument("Invalid z-base-32 character.");
		int digitValue = static_cast<int>(alphabetMatch - Base32ZBaseEncodingTable);

		buffer = (buffer << 5) | digitValue;
		bitsLeft += 5;
		if (bitsLeft >= 8)
		{
			bitsLeft -= 8;
			output.push_back(static_cast<uint8_t>((buffer >> bitsLeft) & 0xFF));
		}
		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase32ZBase(wstring_view input)
{
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) return false;
		if (!strchr(Base32ZBaseEncodingTable, static_cast<char>(inputCharacter))) return false;
	}
	return true;
}

string BaseNEngine::EncodeBase32Geohash(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve((data.size() * 8 + 4) / 5);

	uint32_t buffer = 0;
	int bitsLeft = 0;

	for (size_t i = 0; i < data.size(); ++i)
	{
		buffer = (buffer << 8) | data[i];
		bitsLeft += 8;
		while (bitsLeft >= 5)
		{
			bitsLeft -= 5;
			encoded.push_back(Base32GeohashEncodingTable[(buffer >> bitsLeft) & 0x1F]);
		}
		if (progress && (i % 8192 == 0 || i + 1 == data.size())) progress(i + 1, data.size());
	}

	if (bitsLeft > 0)
	{
		encoded.push_back(Base32GeohashEncodingTable[(buffer << (5 - bitsLeft)) & 0x1F]);
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase32Geohash(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 5) / 8);

	uint32_t buffer = 0;
	int bitsLeft = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) throw invalid_argument("Invalid character in Geohash Base32 string.");

		const char* alphabetMatch = strchr(Base32GeohashEncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) throw invalid_argument("Invalid Geohash Base32 character.");
		int digitValue = static_cast<int>(alphabetMatch - Base32GeohashEncodingTable);

		buffer = (buffer << 5) | digitValue;
		bitsLeft += 5;
		if (bitsLeft >= 8)
		{
			bitsLeft -= 8;
			output.push_back(static_cast<uint8_t>((buffer >> bitsLeft) & 0xFF));
		}
		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase32Geohash(wstring_view input)
{
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) return false;
		if (!strchr(Base32GeohashEncodingTable, static_cast<char>(inputCharacter))) return false;
	}
	return true;
}

string BaseNEngine::EncodeBase36(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	return EncodeCustom(data, Base36EncodingTable, progress);
}

vector<uint8_t> BaseNEngine::DecodeBase36(wstring_view input, const ProgressCallback& progress)
{
	// Normalizing case-insensitive input to uppercase
	wstring upperInput;
	upperInput.reserve(input.size());
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter >= L'a' && inputCharacter <= L'z') upperInput.push_back(inputCharacter - L'a' + L'A');
		else upperInput.push_back(inputCharacter);
	}
	return DecodeCustom(upperInput, Base36EncodingTable, progress);
}

bool BaseNEngine::IsValidBase36(wstring_view input)
{
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if ((inputCharacter >= L'0' && inputCharacter <= L'9') || (inputCharacter >= L'A' && inputCharacter <= L'Z') || (inputCharacter >= L'a' && inputCharacter <= L'z')) continue;
		return false;
	}
	return true;
}

string BaseNEngine::EncodeBase45(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve(((data.size() + 1) / 2) * 3);

	size_t i = 0;
	while (i + 1 < data.size())
	{
		uint32_t chunkValue = (static_cast<uint32_t>(data[i]) << 8) | static_cast<uint32_t>(data[i + 1]);
		encoded.push_back(Base45EncodingTable[chunkValue % 45]);
		chunkValue /= 45;
		encoded.push_back(Base45EncodingTable[chunkValue % 45]);
		chunkValue /= 45;
		encoded.push_back(Base45EncodingTable[chunkValue % 45]);
		i += 2;
		if (progress && (i % 8192 == 0 || i >= data.size())) progress(i, data.size());
	}

	if (i < data.size())
	{
		uint32_t chunkValue = static_cast<uint32_t>(data[i]);
		encoded.push_back(Base45EncodingTable[chunkValue % 45]);
		chunkValue /= 45;
		encoded.push_back(Base45EncodingTable[chunkValue % 45]);
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase45(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 2) / 3);

	vector<uint32_t> digitValues;
	digitValues.reserve(input.size());

	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) throw invalid_argument("Invalid non-ASCII character in Base45.");
		const char* alphabetMatch = strchr(Base45EncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) throw invalid_argument("Invalid character in Base45 string.");
		digitValues.push_back(static_cast<uint32_t>(alphabetMatch - Base45EncodingTable));
	}

	size_t i = 0;
	while (i + 2 < digitValues.size())
	{
		uint32_t tripletValue = digitValues[i] + digitValues[i + 1] * 45 + digitValues[i + 2] * 45 * 45;
		if (tripletValue > 65535) throw invalid_argument("Base45 16-bit overflow detected.");
		output.push_back(static_cast<uint8_t>((tripletValue >> 8) & 0xFF));
		output.push_back(static_cast<uint8_t>(tripletValue & 0xFF));
		i += 3;
	}

	if (i + 1 < digitValues.size())
	{
		uint32_t tripletValue = digitValues[i] + digitValues[i + 1] * 45;
		if (tripletValue > 255) throw invalid_argument("Base45 8-bit overflow detected.");
		output.push_back(static_cast<uint8_t>(tripletValue & 0xFF));
		i += 2;
	}
	else if (i < digitValues.size())
	{
		throw invalid_argument("Invalid Base45 trailing character count.");
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase45(wstring_view input)
{
	size_t count = 0;
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) return false;
		if (!strchr(Base45EncodingTable, static_cast<char>(inputCharacter))) return false;
		++count;
	}
	return (count % 3 != 1);
}

string BaseNEngine::EncodeBase58(const vector<uint8_t>& data, const char* alphabet, const ProgressCallback& progress)
{
	return EncodeCustom(data, alphabet, progress);
}

vector<uint8_t> BaseNEngine::DecodeBase58(wstring_view input, const char* alphabet, const ProgressCallback& progress)
{
	return DecodeCustom(input, alphabet, progress);
}

bool BaseNEngine::IsValidBase58(wstring_view input, const char* alphabet)
{
	return IsValidCustom(input, alphabet);
}

string BaseNEngine::EncodeBase62(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	return EncodeCustom(data, Base62EncodingTable, progress);
}

vector<uint8_t> BaseNEngine::DecodeBase62(wstring_view input, const ProgressCallback& progress)
{
	return DecodeCustom(input, Base62EncodingTable, progress);
}

bool BaseNEngine::IsValidBase62(wstring_view input)
{
	return IsValidCustom(input, Base62EncodingTable);
}

string BaseNEngine::EncodeBase64(const vector<uint8_t>& data, bool isUrlSafe, bool insertPadding, const ProgressCallback& progress)
{
	static constexpr int ModTable[3] = { 0, 2, 1 };
	const char* encTable = isUrlSafe ? Base64EncodingTableUrlSafe : Base64EncodingTable;
	size_t inputLength = data.size();
	size_t outputLength = 4 * ((inputLength + 2) / 3);

	string encoded;
	encoded.resize(outputLength, '=');

	for (size_t readIndex = 0, writeIndex = 0; readIndex < inputLength;)
	{
		uint32_t octetA = readIndex < inputLength ? (unsigned char)data[readIndex++] : 0;
		uint32_t octetB = readIndex < inputLength ? (unsigned char)data[readIndex++] : 0;
		uint32_t octetC = readIndex < inputLength ? (unsigned char)data[readIndex++] : 0;

		uint32_t triple = (octetA << 0x10) + (octetB << 0x08) + octetC;

		encoded[writeIndex++] = encTable[(triple >> 3 * 6) & 0x3F];
		encoded[writeIndex++] = encTable[(triple >> 2 * 6) & 0x3F];
		encoded[writeIndex++] = encTable[(triple >> 1 * 6) & 0x3F];
		encoded[writeIndex++] = encTable[(triple >> 0 * 6) & 0x3F];

		if (progress && (readIndex % 16384 == 0 || readIndex == inputLength))
		{
			progress(readIndex, inputLength);
		}
	}

	if (insertPadding)
	{
		size_t padCount = ModTable[inputLength % 3];
		for (size_t i = 0; i < padCount; i++)
		{
			encoded[outputLength - 1 - i] = '=';
		}
	}
	else
	{
		size_t padCount = ModTable[inputLength % 3];
		encoded.resize(outputLength - padCount);
	}

	if (progress) progress(inputLength, inputLength);
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase64(wstring_view input, bool isUrlSafe, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 3) / 4);

	uint32_t bitBuffer = 0;
	int bufferedBitCount = -8;
	int charCount = 0;
	int padCount = 0;

	size_t processed = 0;
	for (wchar_t character : input)
	{
		processed++;
		if (character > 255) throw invalid_argument("Invalid non-ASCII character in Base64 string.");
		if (character == L' ' || character == L'\t' || character == L'\r' || character == L'\n') continue;

		charCount++;

		if (character == L'=')
		{
			padCount++;
			continue;
		}
		else if (padCount > 0)
		{
			throw invalid_argument("Invalid character after padding in Base64 string.");
		}

		int decoded = Base64DecodingTable[static_cast<uint8_t>(character)];
		if (decoded == -1)
		{
			throw invalid_argument("Invalid character in Base64 string.");
		}

		if (isUrlSafe && (character == L'+' || character == L'/')) throw invalid_argument("Invalid character found in URL-Safe Base64 mode.");
		if (!isUrlSafe && (character == L'-' || character == L'_')) throw invalid_argument("Invalid character found in Standard Base64 mode.");

		bitBuffer = (bitBuffer << 6) | static_cast<uint32_t>(decoded);
		bufferedBitCount += 6;
		if (bufferedBitCount >= 0)
		{
			output.push_back(static_cast<uint8_t>((bitBuffer >> bufferedBitCount) & 0xFF));
			bitBuffer &= (1u << bufferedBitCount) - 1u;
			bufferedBitCount -= 8;
		}

		if (progress && (processed % 16384 == 0))
		{
			progress(processed, input.size());
		}
	}

	if (progress) progress(input.size(), input.size());
	if (!isUrlSafe && charCount % 4 != 0) throw invalid_argument("Invalid Base64 length or padding.");
	if (isUrlSafe && charCount % 4 == 1) throw invalid_argument("Invalid Base64 length or padding.");
	if (padCount > 2) throw invalid_argument("Invalid Base64 padding count.");

	int leftoverBits = bufferedBitCount + 8;
	if (leftoverBits > 0 && leftoverBits < 8)
	{
		int padBitMask = (1 << leftoverBits) - 1;
		if ((bitBuffer & padBitMask) != 0)
		{
			throw invalid_argument("Engine must reject non-zero pad bits in Base64.");
		}
	}

	return output;
}

bool BaseNEngine::IsValidBase64(wstring_view input, bool isUrlSafe)
{
	int padCount = 0;
	int chars = 0;
	for (wchar_t character : input)
	{
		if (character == L' ' || character == L'\t' || character == L'\r' || character == L'\n') continue;
		if (character == L'=') { padCount++; continue; }
		if (padCount > 0) return false;
		if (character > 255) return false;

		int decoded = Base64DecodingTable[static_cast<uint8_t>(character)];
		if (decoded == -1) return false;
		if (isUrlSafe && (character == L'+' || character == L'/')) return false;
		if (!isUrlSafe && (character == L'-' || character == L'_')) return false;
		chars++;
	}
	if (!isUrlSafe && (chars + padCount) % 4 != 0) return false;
	if (isUrlSafe && chars % 4 == 1) return false;
	if (padCount > 2) return false;
	return true;
}

string BaseNEngine::EncodeBase85Rfc1924(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }

	string encoded;
	encoded.reserve(((data.size() + 3) / 4) * 5);

	size_t i = 0;
	while (i + 3 < data.size())
	{
		uint32_t blockValue = (static_cast<uint32_t>(data[i]) << 24) |
					   (static_cast<uint32_t>(data[i + 1]) << 16) |
					   (static_cast<uint32_t>(data[i + 2]) << 8) |
					   static_cast<uint32_t>(data[i + 3]);

		char block[5];
		for (int k = 4; k >= 0; --k)
		{
			block[k] = Base85EncodingTable[blockValue % 85];
			blockValue /= 85;
		}
		encoded.append(block, 5);

		i += 4;
		if (progress && (i % 8192 == 0 || i >= data.size())) progress(i, data.size());
	}

	if (i < data.size())
	{
		const size_t remainder = data.size() - i;
		uint32_t blockValue = 0;
		for (size_t k = 0; k < 4; ++k)
		{
			blockValue <<= 8;
			if (i + k < data.size()) blockValue |= data[i + k];
		}

		char block[5];
		for (int k = 4; k >= 0; --k)
		{
			block[k] = Base85EncodingTable[blockValue % 85];
			blockValue /= 85;
		}
		encoded.append(block, remainder + 1);
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase85Rfc1924(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());

	vector<uint8_t> output;
	output.reserve((input.size() * 4) / 5);

	uint64_t blockAccumulator = 0;
	int chars = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) throw invalid_argument("Invalid non-ASCII character in RFC 1924 Base85 string.");

		const char* alphabetMatch = strchr(Base85EncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) throw invalid_argument("Invalid character in RFC 1924 Base85 string.");

		blockAccumulator = blockAccumulator * 85 + static_cast<uint64_t>(alphabetMatch - Base85EncodingTable);
		++chars;

		if (chars == 5)
		{
			if (blockAccumulator > 0xFFFFFFFFull) throw invalid_argument("RFC 1924 Base85 group exceeds the 32-bit value boundary.");
			output.push_back((blockAccumulator >> 24) & 0xFF);
			output.push_back((blockAccumulator >> 16) & 0xFF);
			output.push_back((blockAccumulator >> 8) & 0xFF);
			output.push_back(blockAccumulator & 0xFF);
			blockAccumulator = 0;
			chars = 0;
		}
		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (chars > 0)
	{
		if (chars == 1) throw invalid_argument("Invalid RFC 1924 Base85 trailing single character.");
		for (int k = chars; k < 5; ++k)
		{
			blockAccumulator = blockAccumulator * 85 + 84;
		}
		if (blockAccumulator > 0xFFFFFFFFull) throw invalid_argument("RFC 1924 Base85 group exceeds the 32-bit value boundary.");
		for (int k = 0; k < chars - 1; ++k)
		{
			output.push_back((blockAccumulator >> (24 - k * 8)) & 0xFF);
		}
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase85Rfc1924(wstring_view input)
{
	uint64_t blockAccumulator = 0;
	int chars = 0;

	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) return false;

		const char* alphabetMatch = strchr(Base85EncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) return false;

		blockAccumulator = blockAccumulator * 85 + static_cast<uint64_t>(alphabetMatch - Base85EncodingTable);
		if (++chars == 5)
		{
			if (blockAccumulator > 0xFFFFFFFFull) return false;
			blockAccumulator = 0;
			chars = 0;
		}
	}

	return chars != 1;
}

string BaseNEngine::EncodeBase85Ascii85(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve(((data.size() + 3) / 4) * 5);

	size_t i = 0;
	while (i + 3 < data.size())
	{
		uint32_t blockValue = (static_cast<uint32_t>(data[i]) << 24) |
					   (static_cast<uint32_t>(data[i + 1]) << 16) |
					   (static_cast<uint32_t>(data[i + 2]) << 8) |
					   static_cast<uint32_t>(data[i + 3]);
		if (blockValue == 0)
		{
			encoded.push_back('z');
		}
		else
		{
			char block[5];
			for (int k = 4; k >= 0; --k)
			{
				block[k] = static_cast<char>('!' + (blockValue % 85));
				blockValue /= 85;
			}
			encoded.append(block, 5);
		}
		i += 4;
		if (progress && (i % 8192 == 0 || i >= data.size())) progress(i, data.size());
	}

	if (i < data.size())
	{
		size_t remainder = data.size() - i;
		uint32_t blockValue = 0;
		for (size_t k = 0; k < 4; ++k)
		{
			blockValue <<= 8;
			if (i + k < data.size()) blockValue |= data[i + k];
		}

		char block[5];
		for (int k = 4; k >= 0; --k)
		{
			block[k] = static_cast<char>('!' + (blockValue % 85));
			blockValue /= 85;
		}
		encoded.append(block, remainder + 1);
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase85Ascii85(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 4) / 5);

	// Strip optional <~ ~> delimiters
	wstring_view clean = input;
	if (clean.size() >= 4 && clean.substr(0, 2) == L"<~" && clean.substr(clean.size() - 2) == L"~>")
	{
		clean = clean.substr(2, clean.size() - 4);
	}

	uint64_t blockAccumulator = 0;
	int chars = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : clean)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;

		if (inputCharacter == L'z' && chars == 0)
		{
			output.push_back(0); output.push_back(0); output.push_back(0); output.push_back(0);
			continue;
		}
		if (inputCharacter == L'y' && chars == 0)
		{
			output.push_back(0x20); output.push_back(0x20); output.push_back(0x20); output.push_back(0x20);
			continue;
		}

		if (inputCharacter < L'!' || inputCharacter > L'u') throw invalid_argument("Invalid character in Ascii85 string.");

		blockAccumulator = blockAccumulator * 85 + static_cast<uint64_t>(inputCharacter - L'!');
		++chars;

		if (chars == 5)
		{
			if (blockAccumulator > 0xFFFFFFFF) throw invalid_argument("Engine must reject Base85 decoding that overflows 32-bit boundaries.");
			output.push_back((blockAccumulator >> 24) & 0xFF);
			output.push_back((blockAccumulator >> 16) & 0xFF);
			output.push_back((blockAccumulator >> 8) & 0xFF);
			output.push_back(blockAccumulator & 0xFF);
			blockAccumulator = 0;
			chars = 0;
		}
		if (progress && (processed % 16384 == 0)) progress(processed, clean.size());
	}

	if (chars > 0)
	{
		if (chars == 1) throw invalid_argument("Invalid Ascii85 trailing single character.");
		for (int k = chars; k < 5; ++k)
		{
			blockAccumulator = blockAccumulator * 85 + 84; // Pad with 'u' (84)
		}
		if (blockAccumulator > 0xFFFFFFFF) throw invalid_argument("Engine must reject Base85 decoding that overflows 32-bit boundaries.");
		for (int k = 0; k < chars - 1; ++k)
		{
			output.push_back((blockAccumulator >> (24 - k * 8)) & 0xFF);
		}
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase85Ascii85(wstring_view input)
{
	wstring_view clean = input;
	if (clean.size() >= 4 && clean.substr(0, 2) == L"<~" && clean.substr(clean.size() - 2) == L"~>")
	{
		clean = clean.substr(2, clean.size() - 4);
	}
	int chars = 0;
	for (wchar_t inputCharacter : clean)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter == L'z' || inputCharacter == L'y')
		{
			if (chars != 0) return false;
			continue;
		}
		if (inputCharacter < L'!' || inputCharacter > L'u') return false;
		++chars;
		if (chars == 5) chars = 0;
	}
	return (chars != 1);
}

string BaseNEngine::EncodeBase85Z85(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.size() % 4 != 0) throw invalid_argument("Z85 input data length must be a multiple of 4.");
	if (data.empty()) { if (progress) progress(0, 0); return ""; }

	string encoded;
	encoded.reserve((data.size() / 4) * 5);

	for (size_t i = 0; i < data.size(); i += 4)
	{
		uint32_t blockValue = (static_cast<uint32_t>(data[i]) << 24) |
					   (static_cast<uint32_t>(data[i + 1]) << 16) |
					   (static_cast<uint32_t>(data[i + 2]) << 8) |
					   static_cast<uint32_t>(data[i + 3]);
		char block[5];
		for (int k = 4; k >= 0; --k)
		{
			block[k] = Base85Z85EncodingTable[blockValue % 85];
			blockValue /= 85;
		}
		encoded.append(block, 5);
		if (progress && (i % 8192 == 0 || i + 4 == data.size())) progress(i + 4, data.size());
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase85Z85(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve((input.size() * 4) / 5);

	uint64_t blockAccumulator = 0;
	int chars = 0;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) throw invalid_argument("Invalid non-ASCII character in Z85 string.");

		const char* alphabetMatch = strchr(Base85Z85EncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) throw invalid_argument("Invalid character in Z85 string.");

		blockAccumulator = blockAccumulator * 85 + static_cast<uint64_t>(alphabetMatch - Base85Z85EncodingTable);
		++chars;

		if (chars == 5)
		{
			if (blockAccumulator > 0xFFFFFFFF) throw invalid_argument("Z85 arithmetic overflow.");
			output.push_back((blockAccumulator >> 24) & 0xFF);
			output.push_back((blockAccumulator >> 16) & 0xFF);
			output.push_back((blockAccumulator >> 8) & 0xFF);
			output.push_back(blockAccumulator & 0xFF);
			blockAccumulator = 0;
			chars = 0;
		}
		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (chars != 0) throw invalid_argument("Z85 input length must be a multiple of 5 characters.");
	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase85Z85(wstring_view input)
{
	size_t count = 0;
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) return false;
		if (!strchr(Base85Z85EncodingTable, static_cast<char>(inputCharacter))) return false;
		++count;
	}
	return (count % 5 == 0);
}

string BaseNEngine::EncodeBase91(const vector<uint8_t>& data, const ProgressCallback& progress)
{
	if (data.empty()) { if (progress) progress(0, 0); return ""; }
	string encoded;
	encoded.reserve(static_cast<size_t>(data.size() * 1.3));

	uint32_t queue = 0;
	int queuedBitCount = 0;

	for (size_t i = 0; i < data.size(); ++i)
	{
		queue |= (static_cast<uint32_t>(data[i]) << queuedBitCount);
		queuedBitCount += 8;

		if (queuedBitCount > 13)
		{
			uint32_t chunkValue = queue & 8191;
			if (chunkValue > 88)
			{
				queue >>= 13;
				queuedBitCount -= 13;
			}
			else
			{
				chunkValue = queue & 16383;
				queue >>= 14;
				queuedBitCount -= 14;
			}
			encoded.push_back(Base91EncodingTable[chunkValue % 91]);
			encoded.push_back(Base91EncodingTable[chunkValue / 91]);
		}
		if (progress && (i % 8192 == 0 || i + 1 == data.size())) progress(i + 1, data.size());
	}

	if (queuedBitCount > 0)
	{
		encoded.push_back(Base91EncodingTable[queue % 91]);
		if (queuedBitCount > 7 || queue > 90)
		{
			encoded.push_back(Base91EncodingTable[queue / 91]);
		}
	}

	if (progress) progress(data.size(), data.size());
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeBase91(wstring_view input, const ProgressCallback& progress)
{
	if (progress) progress(0, input.size());
	vector<uint8_t> output;
	output.reserve(input.size());

	uint32_t queue = 0;
	int queuedBitCount = 0;
	int pendingDigitPair = -1;
	size_t processed = 0;

	for (wchar_t inputCharacter : input)
	{
		++processed;
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) throw invalid_argument("Invalid non-ASCII character in Base91 string.");

		const char* alphabetMatch = strchr(Base91EncodingTable, static_cast<char>(inputCharacter));
		if (!alphabetMatch) throw invalid_argument("Invalid character in Base91 string.");
		int digitValue = static_cast<int>(alphabetMatch - Base91EncodingTable);

		if (pendingDigitPair == -1)
		{
			pendingDigitPair = digitValue;
		}
		else
		{
			pendingDigitPair += digitValue * 91;
			queue |= (pendingDigitPair << queuedBitCount);
			queuedBitCount += (pendingDigitPair & 8191) > 88 ? 13 : 14;
			do
			{
				output.push_back(static_cast<uint8_t>(queue & 0xFF));
				queue >>= 8;
				queuedBitCount -= 8;
			} while (queuedBitCount > 7);
			pendingDigitPair = -1;
		}
		if (progress && (processed % 16384 == 0)) progress(processed, input.size());
	}

	if (pendingDigitPair != -1)
	{
		output.push_back(static_cast<uint8_t>((queue | (pendingDigitPair << queuedBitCount)) & 0xFF));
	}

	if (progress) progress(input.size(), input.size());
	return output;
}

bool BaseNEngine::IsValidBase91(wstring_view input)
{
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 127) return false;
		if (!strchr(Base91EncodingTable, static_cast<char>(inputCharacter))) return false;
	}
	return true;
}

string BaseNEngine::EncodeCustom(const vector<uint8_t>& data, string_view customAlphabet, const ProgressCallback& progress)
{
	if (data.empty())
	{
		if (progress) progress(0, 0);
		return "";
	}

	uint32_t radix = static_cast<uint32_t>(customAlphabet.size());
	if (radix < 2) throw invalid_argument("Custom alphabet must have at least 2 characters.");

	bool isCharacterSeen[256] = { false };
	for (char alphabetCharacter : customAlphabet)
	{
		if (isCharacterSeen[static_cast<unsigned char>(alphabetCharacter)]) throw invalid_argument("Engine must reject Custom alphabets with duplicate characters.");
		isCharacterSeen[static_cast<unsigned char>(alphabetCharacter)] = true;
	}

	size_t zeros = 0;
	while (zeros < data.size() && data[zeros] == 0) zeros++;

	vector<uint8_t> baseNDigits(data.size() * 8 + 1, 0);
	size_t length = 0;
	size_t total = data.size();

	for (size_t i = zeros; i < total; i++)
	{
		uint32_t carry = data[i];
		size_t j = 0;
		for (auto digitIterator = baseNDigits.rbegin(); (carry != 0 || j < length) && (digitIterator != baseNDigits.rend()); ++digitIterator, ++j)
		{
			carry += 256 * (*digitIterator);
			*digitIterator = static_cast<uint8_t>(carry % radix);
			carry /= radix;
		}
		length = j;

		if (progress && (i % 4096 == 0 || i + 1 == total))
		{
			progress(i + 1, total);
		}
	}

	auto digitIterator = baseNDigits.begin() + (baseNDigits.size() - length);
	string encoded;
	encoded.reserve(zeros + (baseNDigits.end() - digitIterator));
	encoded.assign(zeros, customAlphabet[0]);
	while (digitIterator != baseNDigits.end())
	{
		encoded.push_back(customAlphabet[*digitIterator++]);
	}

	if (progress) progress(total, total);
	return encoded;
}

vector<uint8_t> BaseNEngine::DecodeCustom(wstring_view input, string_view customAlphabet, const ProgressCallback& progress)
{
	if (input.empty()) return {};
	if (progress) progress(0, input.size());
	size_t radix = customAlphabet.size();
	if (radix < 2) throw invalid_argument("Custom alphabet must have at least 2 characters.");

	bool isCharacterSeen[256] = { false };
	for (char alphabetCharacter : customAlphabet)
	{
		if (isCharacterSeen[static_cast<unsigned char>(alphabetCharacter)]) throw invalid_argument("Engine must reject Custom alphabets with duplicate characters.");
		isCharacterSeen[static_cast<unsigned char>(alphabetCharacter)] = true;
	}

	size_t zeros = 0;
	size_t i = 0;
	while (i < input.size() && (input[i] == L' ' || input[i] == L'\t' || input[i] == L'\r' || input[i] == L'\n'))
	{
		i++;
	}
	while (i < input.size() && input[i] == static_cast<wchar_t>(customAlphabet[0]))
	{
		zeros++;
		i++;
	}

	vector<uint8_t> byteDigits(input.size() + 1, 0);
	size_t length = 0;

	for (; i < input.size(); i++)
	{
		wchar_t inputCharacter = input[i];
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;

		if (inputCharacter > 255) throw invalid_argument("Invalid non-ASCII character in custom Base string.");
		size_t digitValue = customAlphabet.find(static_cast<char>(inputCharacter));
		if (digitValue == string_view::npos) throw invalid_argument("Invalid character in custom Base string.");

		uint32_t carry = static_cast<uint32_t>(digitValue);
		size_t j = 0;
		for (auto digitIterator = byteDigits.rbegin(); (carry != 0 || j < length) && (digitIterator != byteDigits.rend()); ++digitIterator, ++j)
		{
			carry += static_cast<uint32_t>(radix) * (*digitIterator);
			*digitIterator = carry % 256;
			carry /= 256;
		}
		length = j;

		if (progress && (i % 4096 == 0))
		{
			progress(i, input.size());
		}
	}

	auto digitIterator = byteDigits.begin() + (byteDigits.size() - length);
	vector<uint8_t> result;
	result.reserve(zeros + (byteDigits.end() - digitIterator));
	result.assign(zeros, 0);
	while (digitIterator != byteDigits.end())
	{
		result.push_back(*digitIterator++);
	}

	if (progress) progress(input.size(), input.size());
	return result;
}

bool BaseNEngine::IsValidCustom(wstring_view input, string_view customAlphabet)
{
	if (customAlphabet.size() < 2) return false;
	for (wchar_t inputCharacter : input)
	{
		if (inputCharacter == L' ' || inputCharacter == L'\t' || inputCharacter == L'\r' || inputCharacter == L'\n') continue;
		if (inputCharacter > 255) return false;
		if (customAlphabet.find(static_cast<char>(inputCharacter)) == string_view::npos) return false;
	}
	return true;
}

#pragma endregion // 11. Private Methods