#pragma once

// 1. Standard Library Includes
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "TextEncoding.h"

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
				/// Provides low-level text encoding and transcoding facilities between wide-character strings (UTF-16)
				/// and discrete binary byte streams across standard character encoding formats.
				/// </summary>
				/// <remarks>
				/// <para>This type is a stateless utility class and cannot be instantiated.</para>
				/// <para>All operations are synchronous and allocate an output buffer sized to the converted payload.</para>
				/// </remarks>
				class StringConverter
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Deleted default constructor. The type exposes only static operations.
					/// </summary>
					StringConverter() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:

					/// <summary>
					/// Converts an immutable wide-character string slice into a contiguous byte sequence according to the specified text encoding.
					/// </summary>
					/// <param name="str">The wide-character source view. The view must remain valid for the duration of the call and must not alias the returned buffer.</param>
					/// <param name="encoding">The target character encoding format.</param>
					/// <returns>A byte vector containing the encoded binary representation. The vector is empty when <paramref name="str"/> is empty.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the source contains an unpaired or invalid UTF-16 surrogate sequence, or when the requested encoding cannot represent the input.</exception>
					/// <exception cref="std::system_error">Thrown with <c>std::errc::not_supported</c> if <paramref name="encoding"/> is not supported by this converter.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output buffer cannot be allocated.</exception>
					/// <remarks>
					/// <para>Precondition: <paramref name="encoding"/> must be a value defined by <see cref="TextEncoding"/>.</para>
					/// <para>Postcondition: the returned bytes decode back to the original text with the same encoding.</para>
					/// <para>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N), where N is the source length in code units.</para>
					/// </remarks>
					[[nodiscard]] static std::vector<uint8_t> StringToBytes(std::wstring_view str, AlStack::Data::Encoding::Native::TextEncoding encoding);

					/// <summary>
					/// Decodes a contiguous byte buffer into a wide-character string (UTF-16) according to the specified text encoding.
					/// </summary>
					/// <param name="bytes">The raw byte vector to decode. The vector must remain valid for the duration of the call.</param>
					/// <param name="encoding">The character encoding format representing the byte stream.</param>
					/// <returns>A wide-character string containing the decoded text. The string is empty when <paramref name="bytes"/> is empty.</returns>
					/// <exception cref="std::invalid_argument">Thrown when the byte stream contains invalid sequences, truncated code units, or an unrepresentable code point.</exception>
					/// <exception cref="std::system_error">Thrown with <c>std::errc::not_supported</c> if <paramref name="encoding"/> is not supported by this converter.</exception>
					/// <exception cref="std::bad_alloc">Thrown when the output string cannot be allocated.</exception>
					/// <remarks>
					/// <para>Precondition: <paramref name="encoding"/> must be a value defined by <see cref="TextEncoding"/>.</para>
					/// <para>Postcondition: the returned wide string is a valid UTF-16 sequence.</para>
					/// <para>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N), where N is the input length in bytes.</para>
					/// </remarks>
					[[nodiscard]] static std::wstring BytesToString(const std::vector<uint8_t>& bytes, AlStack::Data::Encoding::Native::TextEncoding encoding);

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}