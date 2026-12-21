#pragma once

// 1. Standard Library Includes
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Encoding/BaseNType.h"
#include "Encoding/ComputeMode.h"
#include "Encoding/TextEncoding.h"
#include "Enums/BaseNType.h"
#include "Enums/ComputeMode.h"
#include "Enums/TextEncoding.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			/// <summary>
			/// Provides architectural bridging routines between native C++ standard data structures
			/// (std::vector&lt;uint8_t&gt;, std::wstring_view) and Windows Runtime ABI projection types (Platform::String^).
			/// </summary>
			class UwpEncodingAdapter final
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>
				/// Deleted default constructor. The type exposes only static operations.
				/// </summary>
				UwpEncodingAdapter() = delete;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Converts an immutable wide-string slice into a raw byte vector using the specified character encoding scheme.
				/// </summary>
				/// <param name="wideString">The source wide-string slice to convert.</param>
				/// <param name="encoding">The target binary text encoding scheme.</param>
				/// <returns>A byte vector containing the encoded binary representation.</returns>
				/// <exception cref="std::invalid_argument">Thrown if the input contains an invalid UTF-16 sequence (for example, an unpaired surrogate).</exception>
				/// <exception cref="std::system_error">Thrown with <c>std::errc::not_supported</c> if the encoding is not supported.</exception>
				[[nodiscard]] static std::vector<uint8_t> StringToBytes(std::wstring_view wideString, AlStack::Data::Encoding::Native::TextEncoding encoding);

				/// <summary>
				/// Decodes a raw byte vector into a Windows Runtime String instance using the specified character encoding scheme.
				/// </summary>
				/// <param name="bytes">The contiguous byte buffer to decode.</param>
				/// <param name="encoding">The binary text encoding scheme used by the byte buffer.</param>
				/// <returns>A managed Platform::String^ containing the decoded text.</returns>
				/// <exception cref="std::invalid_argument">Thrown if the bytes are not a valid sequence in the specified encoding.</exception>
				/// <exception cref="std::system_error">Thrown with <c>std::errc::not_supported</c> if the encoding is not supported.</exception>
				[[nodiscard]] static Platform::String^ BytesToString(const std::vector<uint8_t>& bytes, AlStack::Data::Encoding::Native::TextEncoding encoding);

				/// <summary>
				/// Maps a WinRT public TextEncoding value to its native C++ engine equivalent.
				/// </summary>
				/// <param name="encoding">The WinRT boundary enum value.</param>
				/// <returns>The corresponding native engine enum value.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="encoding"/> is not a defined enumeration value.</exception>
				[[nodiscard]] static AlStack::Data::Encoding::Native::TextEncoding MapTextEncoding(AlStack::Data::Encoding::TextEncoding encoding);

				/// <summary>
				/// Maps a WinRT public BaseNType value to its native C++ engine equivalent.
				/// </summary>
				/// <param name="baseNType">The WinRT boundary enum value.</param>
				/// <returns>The corresponding native engine enum value.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="baseNType"/> is not a defined enumeration value.</exception>
				[[nodiscard]] static AlStack::Data::Encoding::Native::BaseNType MapBaseNType(AlStack::Data::Encoding::BaseNType baseNType);

				/// <summary>
				/// Maps a WinRT public ComputeMode value to its native C++ engine equivalent.
				/// </summary>
				/// <param name="computeMode">The WinRT boundary enum value.</param>
				/// <returns>The corresponding native engine enum value.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="computeMode"/> is not a defined enumeration value.</exception>
				[[nodiscard]] static AlStack::Data::Encoding::Native::ComputeMode MapComputeMode(AlStack::Data::Encoding::ComputeMode computeMode);

#pragma endregion // 6. Public Methods
			};
		}
	}
}