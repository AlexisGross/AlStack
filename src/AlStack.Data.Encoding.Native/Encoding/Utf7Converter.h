#pragma once

// 1. Standard Library Includes
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes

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
				/// Provides low-level conversion routines for modified 7-bit Unicode Transformation Format (UTF-7, RFC 2152),
				/// primarily required for legacy mail transport compatibility (IMAP/SMTP).
				/// </summary>
				/// <remarks>
				/// <para>This type is a stateless utility class and cannot be instantiated.</para>
				/// <para>UTF-7 is not a general-purpose encoding; it is intended only for legacy protocol interoperability.</para>
				/// </remarks>
				class Utf7Converter
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Deleted default constructor. The type exposes only static operations.
					/// </summary>
					Utf7Converter() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:

					/// <summary>
					/// Encodes a wide-character string slice (UTF-16) into a UTF-7 byte stream.
					/// </summary>
					/// <param name="wideString">The source wide-character string view. The view must remain valid for the duration of the call.</param>
					/// <returns>A byte vector containing the UTF-7 encoded binary representation. The vector is empty when the input is empty.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the source contains an invalid UTF-16 surrogate sequence.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output buffer cannot be allocated.</exception>
					/// <remarks>
					/// <para>Postcondition: direct-set characters are emitted literally and non-direct characters are emitted as modified Base64 runs.</para>
					/// <para>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N), where N is the source length in code units.</para>
					/// </remarks>
					[[nodiscard]] static std::vector<uint8_t> EncodeUTF7(std::wstring_view wideString);

					/// <summary>
					/// Decodes a UTF-7 byte stream into a native wide-character string (UTF-16).
					/// </summary>
					/// <param name="bytes">The raw byte vector in UTF-7 format. The vector must remain valid for the duration of the call.</param>
					/// <returns>A wide-character string containing the decoded UTF-16 text. The string is empty when the input is empty.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the stream contains malformed Base64 runs, truncated shifts, or invalid UTF-16 output sequences.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output string cannot be allocated.</exception>
					/// <remarks>
					/// <para>Postcondition: the returned wide string is a valid UTF-16 sequence.</para>
					/// <para>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N), where N is the input length in bytes.</para>
					/// </remarks>
					[[nodiscard]] static std::wstring DecodeUTF7(const std::vector<uint8_t>& bytes);

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}