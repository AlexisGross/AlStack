#pragma once

// 1. Standard Library Includes
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Encoding/BaseNType.h"
#include "Encoding/ComputeMode.h"
#include "Encoding/ConstSpan.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			namespace Native
			{
				/// <summary>
				/// Reports the progress of a long-running encoding or decoding operation.
				/// </summary>
				/// <param name="processed">The number of source units processed so far.</param>
				/// <param name="total">The total number of source units to process.</param>
				/// <remarks>The callback is invoked synchronously on the calling thread. It must not throw; any exception propagates to the engine caller.</remarks>
				using ProgressCallback = std::function<void(size_t processed, size_t total)>;

				/// <summary>
				/// Canonical, extensible configuration for encoding operations (Open/Closed principle).
				/// </summary>
				struct EncodeOptions
				{
					/// <summary>The target mathematical positional base and alphabet.</summary>
					BaseNType baseType = BaseNType::Base64;
					/// <summary>If true, uses the URL- and Filename-safe alphabet variant where the format defines one.</summary>
					bool urlSafe = false;
					/// <summary>If true, appends the standard '=' padding characters where the format defines them.</summary>
					bool padding = true;
					/// <summary>The custom alphabet used when <see cref="baseType"/> is <see cref="BaseNType::Custom"/>; ignored otherwise.</summary>
					std::string_view customAlphabet;
					/// <summary>The target execution backend.</summary>
					ComputeMode computeMode = ComputeMode::Scalar;
					/// <summary>Optional progress callback; <c>nullptr</c> disables progress reporting.</summary>
					ProgressCallback progress = nullptr;
				};

				/// <summary>
				/// Canonical, extensible configuration for decoding operations (Open/Closed principle).
				/// </summary>
				struct DecodeOptions
				{
					/// <summary>The mathematical base and alphabet of the input.</summary>
					BaseNType baseType = BaseNType::Base64;
					/// <summary>If true, parses the URL- and Filename-safe alphabet variant where the format defines one.</summary>
					bool urlSafe = false;
					/// <summary>The custom alphabet used when <see cref="baseType"/> is <see cref="BaseNType::Custom"/>; ignored otherwise.</summary>
					std::string_view customAlphabet;
					/// <summary>The target execution backend.</summary>
					ComputeMode computeMode = ComputeMode::Scalar;
					/// <summary>Optional progress callback; <c>nullptr</c> disables progress reporting.</summary>
					ProgressCallback progress = nullptr;
				};

				/// <summary>
				/// Provides high-performance, OS-agnostic, zero-allocation-aware algorithms for BaseN encoding and decoding.
				/// Supports Base2, Base8, Base16, Base32, Base32Hex, Crockford Base32, z-base-32, Geohash, Base36, Base45,
				/// Base58 (Bitcoin, Ripple, Flickr), Base62, Base64, Base85 (RFC 1924, Ascii85, Z85), Base91, and Custom alphabets.
				/// </summary>
				/// <remarks>
				/// <para>The engine is stateless: every public operation is a static function and no configuration is stored globally.</para>
				/// <para>Explicitly requested SIMD backends fail fast when the hardware does not support them; only <see cref="ComputeMode::AutoSelectCpu"/> and <see cref="ComputeMode::AutoSelect"/> route automatically.</para>
				/// </remarks>
				class BaseNEngine
				{
					// ==========================================
					// 2. Constants and Static Fields
					// ==========================================
#pragma region 2. Constants and Static Fields
				private:

					/// <summary>Standard Base64 alphabet (RFC 4648 Section 4).</summary>
					static constexpr const char* Base64EncodingTable = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
					/// <summary>URL- and Filename-safe Base64 alphabet (RFC 4648 Section 5).</summary>
					static constexpr const char* Base64EncodingTableUrlSafe = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
					/// <summary>Standard Base32 alphabet (RFC 4648 Section 6).</summary>
					static constexpr const char* Base32EncodingTable = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
					/// <summary>Extended hexadecimal Base32 alphabet (RFC 4648 Section 7).</summary>
					static constexpr const char* Base32HexEncodingTable = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
					/// <summary>Crockford Base32 ambiguity-reduced alphabet.</summary>
					static constexpr const char* Base32CrockfordEncodingTable = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
					/// <summary>z-base-32 human-oriented alphabet.</summary>
					static constexpr const char* Base32ZBaseEncodingTable = "ybndrfg8ejkmcpqxot1uwisza345h769";
					/// <summary>Geohash Base32 geospatial alphabet.</summary>
					static constexpr const char* Base32GeohashEncodingTable = "0123456789bcdefghjkmnpqrstuvwxyz";
					/// <summary>Base36 alphanumeric alphabet.</summary>
					static constexpr const char* Base36EncodingTable = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
					/// <summary>Base45 alphabet (RFC 9285).</summary>
					static constexpr const char* Base45EncodingTable = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
					/// <summary>Base58 Bitcoin alphabet.</summary>
					static constexpr const char* Base58EncodingTable = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";
					/// <summary>Base58 Ripple alphabet.</summary>
					static constexpr const char* Base58RippleEncodingTable = "rpshnaf39wBUDNEGHJKLM4PQRST7VWXYZ2bcdeCg65jkm8oFqi1tuvAxz";
					/// <summary>Base58 Flickr alphabet.</summary>
					static constexpr const char* Base58FlickrEncodingTable = "123456789abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ";
					/// <summary>Base62 alphanumeric alphabet.</summary>
					static constexpr const char* Base62EncodingTable = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
					/// <summary>Base85 RFC 1924 IPv6 alphabet.</summary>
					static constexpr const char* Base85EncodingTable = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&()*+-;<=>?@^_`{|}~";
					/// <summary>ZeroMQ Z85 alphabet.</summary>
					static constexpr const char* Base85Z85EncodingTable = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#";
					/// <summary>basE91 alphabet.</summary>
					static constexpr const char* Base91EncodingTable = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!#$%&()*+,./:;<=>?@[]^_`{|}~\"";
					/// <summary>Uppercase Base16 alphabet.</summary>
					static constexpr const char* Base16EncodingTable = "0123456789ABCDEF";
					/// <summary>Lowercase Base16 alphabet.</summary>
					static constexpr const char* Base16LowerEncodingTable = "0123456789abcdef";
					/// <summary>Base8 alphabet.</summary>
					static constexpr const char* Base8EncodingTable = "01234567";
					/// <summary>Base2 alphabet.</summary>
					static constexpr const char* Base2EncodingTable = "01";

					/// <summary>
					/// Reverse lookup table for standard Base64 decoding: index is the ASCII code unit, value is the 6-bit symbol or -1 when invalid.
					/// </summary>
					static constexpr int Base64DecodingTable[256] = {
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, 62, -1, 63,
						52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1,
						-1,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,
						15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, 63,
						-1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
						41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
						-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
					};

#pragma endregion // 2. Constants and Static Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Deleted default constructor. The engine exposes only static operations.
					/// </summary>
					BaseNEngine() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:

					/// <summary>
					/// Encodes a raw binary byte vector into a formatted BaseN ASCII string.
					/// </summary>
					/// <param name="data">The contiguous binary byte sequence to encode.</param>
					/// <param name="baseType">The target mathematical positional base and alphabet.</param>
					/// <param name="isUrlSafe">If true, uses URL- and Filename-safe alphabet variants where applicable (e.g. Base64 RFC 4648 Section 5).</param>
					/// <param name="insertPadding">If true, appends standard '=' padding characters where specified by the format.</param>
					/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
					/// <param name="computeMode">The target hardware execution backend (Scalar, SIMD, GPU).</param>
					/// <param name="progress">Optional callback invoked with (processedBytes, totalBytes) during encoding.</param>
					/// <returns>A standard ASCII string containing the encoded payload.</returns>
					/// <exception cref="std::invalid_argument">Thrown when a custom alphabet is required but missing or invalid, or when the requested base is unsupported.</exception>
					/// <exception cref="std::system_error">Thrown when an explicitly requested SIMD backend is not supported by the current hardware.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output buffer cannot be allocated.</exception>
					/// <remarks>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N), where N is the input length in bytes.</remarks>
					[[nodiscard]] static std::string Encode(
						const std::vector<uint8_t>& data,
						AlStack::Data::Encoding::Native::BaseNType baseType,
						bool isUrlSafe = false,
						bool insertPadding = true,
						std::string_view customAlphabet = "",
						AlStack::Data::Encoding::Native::ComputeMode computeMode = AlStack::Data::Encoding::Native::ComputeMode::Scalar,
						const ProgressCallback& progress = nullptr);

					/// <summary>
					/// Decodes a BaseN formatted wide-string into a raw binary byte vector.
					/// </summary>
					/// <param name="input">The BaseN string to decode. Accepts wide strings, parsing ASCII code points.</param>
					/// <param name="baseType">The mathematical base and alphabet of the input.</param>
					/// <param name="isUrlSafe">If true, parses using URL-safe alphabet substitution.</param>
					/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
					/// <param name="computeMode">The target hardware execution backend (Scalar, SIMD, GPU).</param>
					/// <returns>A byte vector containing the decoded binary payload.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the input contains characters outside the valid alphabet for the specified base, or when the input is truncated.</exception>
					/// <exception cref="std::system_error">Thrown when an explicitly requested SIMD backend is not supported by the current hardware.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output buffer cannot be allocated.</exception>
					/// <remarks>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N), where N is the input length in code units.</remarks>
					[[nodiscard]] static std::vector<uint8_t> Decode(
						std::wstring_view input,
						AlStack::Data::Encoding::Native::BaseNType baseType,
						bool isUrlSafe = false,
						std::string_view customAlphabet = "",
						AlStack::Data::Encoding::Native::ComputeMode computeMode = AlStack::Data::Encoding::Native::ComputeMode::Scalar);

					/// <summary>
					/// Encodes a raw binary byte span into a formatted BaseN ASCII string using an options struct.
					/// </summary>
					/// <param name="data">The contiguous binary byte sequence to encode. The span is consumed without copying.</param>
					/// <param name="opts">The full execution configuration for this operation.</param>
					/// <returns>A standard ASCII string containing the encoded payload.</returns>
					/// <exception cref="std::invalid_argument">Thrown when a custom alphabet is required but missing or invalid, or when the requested base is unsupported.</exception>
					/// <exception cref="std::system_error">Thrown when an explicitly requested SIMD backend is not supported by the current hardware.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output buffer cannot be allocated.</exception>
					/// <remarks>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N).</remarks>
					[[nodiscard]] static std::string Encode(span<const uint8_t> data, const EncodeOptions& opts);

					/// <summary>
					/// Decodes a BaseN formatted wide-string into a raw binary byte vector using an options struct.
					/// </summary>
					/// <param name="input">The BaseN string to decode. Accepts wide strings, parsing ASCII code points.</param>
					/// <param name="opts">The full execution configuration for this operation.</param>
					/// <returns>A byte vector containing the decoded binary payload.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the input contains characters outside the valid alphabet for the specified base, or when the input is truncated.</exception>
					/// <exception cref="std::system_error">Thrown when an explicitly requested SIMD backend is not supported by the current hardware.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output buffer cannot be allocated.</exception>
					/// <remarks>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N).</remarks>
					[[nodiscard]] static std::vector<uint8_t> Decode(std::wstring_view input, const DecodeOptions& opts);

					/// <summary>
					/// Validates whether the provided string consists exclusively of valid alphabet characters for the specified BaseN format without allocating memory.
					/// </summary>
					/// <param name="input">The string view to validate.</param>
					/// <param name="baseType">The target mathematical base to validate against.</param>
					/// <param name="isUrlSafe">If true, validates against the URL-Safe alphabet variant.</param>
					/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
					/// <returns>True if the string contains only valid characters; otherwise, false.</returns>
					/// <exception cref="std::invalid_argument">Thrown when a custom alphabet is required but missing or invalid.</exception>
					/// <remarks>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(1).</remarks>
					[[nodiscard]] static bool IsValidBaseN(
						std::wstring_view input,
						AlStack::Data::Encoding::Native::BaseNType baseType,
						bool isUrlSafe = false,
						std::string_view customAlphabet = "");

#pragma endregion // 6. Public Methods

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods
				private:

					/// <summary>Encodes a byte sequence using the Base2 (binary) alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base2 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase2(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Base2 string into bytes.</summary>
					/// <param name="input">The Base2 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The decoded bytes.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase2(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base2 string without allocating.</summary>
					/// <param name="input">The Base2 input.</param>
					/// <returns>True when every character belongs to the Base2 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase2(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the Base8 (octal) alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base8 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase8(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Base8 string into bytes.</summary>
					/// <param name="input">The Base8 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The decoded bytes.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase8(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base8 string without allocating.</summary>
					/// <param name="input">The Base8 input.</param>
					/// <returns>True when every character belongs to the Base8 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase8(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the Base16 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="lowercase">If true, emits lowercase hexadecimal digits.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base16 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase16(const std::vector<uint8_t>& data, bool lowercase, const ProgressCallback& progress);
					/// <summary>Decodes a Base16 string into bytes.</summary>
					/// <param name="input">The Base16 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The decoded bytes.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters or an odd number of digits.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase16(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base16 string without allocating.</summary>
					/// <param name="input">The Base16 input.</param>
					/// <returns>True when every character is a hexadecimal digit and the length is even.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase16(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the standard Base32 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="isUrlSafe">If true, uses the URL-safe alphabet variant.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base32 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase32(const std::vector<uint8_t>& data, bool isUrlSafe, const ProgressCallback& progress);
					/// <summary>Decodes a standard Base32 string into bytes.</summary>
					/// <param name="input">The Base32 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase32(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a standard Base32 string without allocating.</summary>
					/// <param name="input">The Base32 input.</param>
					/// <returns>True when every character belongs to the Base32 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase32(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the extended hexadecimal Base32 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="isUrlSafe">If true, uses the URL-safe alphabet variant.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base32Hex ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase32Hex(const std::vector<uint8_t>& data, bool isUrlSafe, const ProgressCallback& progress);
					/// <summary>Decodes a Base32Hex string into bytes.</summary>
					/// <param name="input">The Base32Hex input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase32Hex(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base32Hex string without allocating.</summary>
					/// <param name="input">The Base32Hex input.</param>
					/// <returns>True when every character belongs to the Base32Hex alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase32Hex(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the Crockford Base32 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Crockford Base32 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase32Crockford(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Crockford Base32 string into bytes.</summary>
					/// <param name="input">The Crockford Base32 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase32Crockford(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Crockford Base32 string without allocating.</summary>
					/// <param name="input">The Crockford Base32 input.</param>
					/// <returns>True when every character belongs to the Crockford Base32 alphabet or an accepted alias.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase32Crockford(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the z-base-32 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The z-base-32 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase32ZBase(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a z-base-32 string into bytes.</summary>
					/// <param name="input">The z-base-32 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase32ZBase(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a z-base-32 string without allocating.</summary>
					/// <param name="input">The z-base-32 input.</param>
					/// <returns>True when every character belongs to the z-base-32 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase32ZBase(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the Geohash Base32 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Geohash Base32 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase32Geohash(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Geohash Base32 string into bytes.</summary>
					/// <param name="input">The Geohash Base32 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase32Geohash(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Geohash Base32 string without allocating.</summary>
					/// <param name="input">The Geohash Base32 input.</param>
					/// <returns>True when every character belongs to the Geohash Base32 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase32Geohash(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the Base36 alphanumeric alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base36 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase36(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Base36 string into bytes.</summary>
					/// <param name="input">The Base36 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase36(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base36 string without allocating.</summary>
					/// <param name="input">The Base36 input.</param>
					/// <returns>True when every character belongs to the Base36 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase36(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the Base45 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base45 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase45(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Base45 string into bytes.</summary>
					/// <param name="input">The Base45 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters or an invalid trailing group.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase45(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base45 string without allocating.</summary>
					/// <param name="input">The Base45 input.</param>
					/// <returns>True when every character belongs to the Base45 alphabet and the trailing group is well formed.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase45(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the specified Base58 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="alphabet">The 58-character alphabet to use.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base58 ASCII representation.</returns>
					/// <exception cref="std::invalid_argument">Thrown when <paramref name="alphabet"/> is null or not exactly 58 unique characters.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N²) in the arbitrary-precision path; space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase58(const std::vector<uint8_t>& data, const char* alphabet, const ProgressCallback& progress);
					/// <summary>Decodes a Base58 string using the specified alphabet.</summary>
					/// <param name="input">The Base58 input.</param>
					/// <param name="alphabet">The 58-character alphabet to use.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The decoded bytes.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the alphabet is invalid or the input contains invalid characters.</exception>
					/// <remarks>Time O(N²); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase58(std::wstring_view input, const char* alphabet, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base58 string without allocating.</summary>
					/// <param name="input">The Base58 input.</param>
					/// <param name="alphabet">The 58-character alphabet to validate against.</param>
					/// <returns>True when every character belongs to the alphabet.</returns>
					/// <exception cref="std::invalid_argument">Thrown when <paramref name="alphabet"/> is null or invalid.</exception>
					/// <remarks>Time O(N); space O(1). Not <c>noexcept</c>.</remarks>
					static bool IsValidBase58(std::wstring_view input, const char* alphabet);

					/// <summary>Encodes a byte sequence using the Base62 alphanumeric alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base62 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N²); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase62(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a Base62 string into bytes.</summary>
					/// <param name="input">The Base62 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N²); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase62(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a Base62 string without allocating.</summary>
					/// <param name="input">The Base62 input.</param>
					/// <returns>True when every character belongs to the Base62 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase62(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the standard or URL-safe Base64 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="isUrlSafe">If true, uses the RFC 4648 Section 5 URL-safe alphabet.</param>
					/// <param name="insertPadding">If true, appends '=' padding.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base64 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase64(const std::vector<uint8_t>& data, bool isUrlSafe, bool insertPadding, const ProgressCallback& progress);
					/// <summary>Decodes a standard or URL-safe Base64 string into bytes.</summary>
					/// <param name="input">The Base64 input.</param>
					/// <param name="isUrlSafe">If true, parses the RFC 4648 Section 5 URL-safe alphabet.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters or invalid padding.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase64(std::wstring_view input, bool isUrlSafe, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a standard or URL-safe Base64 string without allocating.</summary>
					/// <param name="input">The Base64 input.</param>
					/// <param name="isUrlSafe">If true, validates the URL-safe alphabet.</param>
					/// <returns>True when every character and padding position is valid.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase64(std::wstring_view input, bool isUrlSafe);

					/// <summary>Encodes a byte sequence using the RFC 1924 Base85 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Base85 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase85Rfc1924(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes an RFC 1924 Base85 string into bytes.</summary>
					/// <param name="input">The Base85 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters, an invalid trailing group, or a group that overflows 32 bits.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase85Rfc1924(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates an RFC 1924 Base85 string without allocating.</summary>
					/// <param name="input">The Base85 input.</param>
					/// <returns>True when every character and group boundary is valid.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase85Rfc1924(std::wstring_view input);

					/// <summary>Encodes a byte sequence using Adobe Ascii85.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Ascii85 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase85Ascii85(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes an Adobe Ascii85 string into bytes.</summary>
					/// <param name="input">The Ascii85 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters or an invalid group.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase85Ascii85(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates an Adobe Ascii85 string without allocating.</summary>
					/// <param name="input">The Ascii85 input.</param>
					/// <returns>True when every character and group boundary is valid.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase85Ascii85(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the ZeroMQ Z85 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The Z85 ASCII representation.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the input length is not a multiple of 4.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase85Z85(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a ZeroMQ Z85 string into bytes.</summary>
					/// <param name="input">The Z85 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters or an invalid length.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase85Z85(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a ZeroMQ Z85 string without allocating.</summary>
					/// <param name="input">The Z85 input.</param>
					/// <returns>True when every character is valid and the length is a multiple of 5.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase85Z85(std::wstring_view input);

					/// <summary>Encodes a byte sequence using the basE91 alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The basE91 ASCII representation.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeBase91(const std::vector<uint8_t>& data, const ProgressCallback& progress);
					/// <summary>Decodes a basE91 string into bytes.</summary>
					/// <param name="input">The basE91 input.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <exception cref="std::invalid_argument">Thrown when the input contains invalid characters.</exception>
					/// <remarks>Time O(N); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeBase91(std::wstring_view input, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a basE91 string without allocating.</summary>
					/// <param name="input">The basE91 input.</param>
					/// <returns>True when every character belongs to the basE91 alphabet.</returns>
					/// <remarks>Time O(N); space O(1). <c>noexcept</c>.</remarks>
					static bool IsValidBase91(std::wstring_view input);

					/// <summary>Encodes a byte sequence using a caller-provided alphabet.</summary>
					/// <param name="data">The source bytes.</param>
					/// <param name="customAlphabet">The unique alphabet characters. Its length defines the radix.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The encoded ASCII representation.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the alphabet is empty, contains duplicates, or is otherwise invalid.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output cannot be allocated.</exception>
					/// <remarks>Time O(N²); space O(N). Not <c>noexcept</c>.</remarks>
					static std::string EncodeCustom(const std::vector<uint8_t>& data, std::string_view customAlphabet, const ProgressCallback& progress);
					/// <summary>Decodes a string using a caller-provided alphabet.</summary>
					/// <param name="input">The encoded input.</param>
					/// <param name="customAlphabet">The unique alphabet characters. Its length defines the radix.</param>
					/// <param name="progress">Optional progress callback.</param>
					/// <returns>The decoded bytes.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the alphabet is invalid or the input contains characters outside it.</exception>
					/// <remarks>Time O(N²); space O(N). Not <c>noexcept</c>.</remarks>
					static std::vector<uint8_t> DecodeCustom(std::wstring_view input, std::string_view customAlphabet, const ProgressCallback& progress = nullptr);
					/// <summary>Validates a string against a caller-provided alphabet without allocating.</summary>
					/// <param name="input">The encoded input.</param>
					/// <param name="customAlphabet">The unique alphabet characters to validate against.</param>
					/// <returns>True when every character belongs to the alphabet.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the alphabet is empty or contains duplicates.</exception>
					/// <remarks>Time O(N); space O(1). Not <c>noexcept</c>.</remarks>
					static bool IsValidCustom(std::wstring_view input, std::string_view customAlphabet);

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}