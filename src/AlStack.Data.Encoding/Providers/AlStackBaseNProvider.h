#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Providers/IBaseNProvider.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			/// <summary>
			/// High-performance BaseN encoding provider powered by the native AlStack C++17 engine.
			/// Exposes hardware-accelerated vectorization, customizable alphabets, and zero-allocation validations.
			/// </summary>
			[Windows::Foundation::Metadata::WebHostHidden]
			public ref class AlStackBaseNProvider sealed : public AlStack::Data::Encoding::IBaseNProvider
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>
				/// Initializes a new instance of the AlStackBaseNProvider class.
				/// </summary>
				AlStackBaseNProvider();

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Encodes plain text to BaseN using the native C++ engine.
				/// </summary>
				/// <param name="plainText">The plain text to encode.</param>
				/// <param name="baseType">The target mathematical positional base.</param>
				/// <param name="encoding">The character encoding for binary conversion.</param>
				/// <param name="useUrlSafeEncoding">Whether to use URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <returns>The encoded BaseN string.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::String^ Encode(
					Platform::String^ plainText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Encodes plain text to BaseN using the native C++ engine, reporting progress.
				/// </summary>
				/// <param name="plainText">The plain text to encode.</param>
				/// <param name="baseType">The target mathematical positional base.</param>
				/// <param name="encoding">The character encoding for binary conversion.</param>
				/// <param name="useUrlSafeEncoding">Whether to use URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>The encoded BaseN string.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::String^ Encode(
					Platform::String^ plainText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

				/// <summary>
				/// Decodes BaseN text back to plain text using the native C++ engine.
				/// </summary>
				/// <param name="baseText">The BaseN string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded text.</param>
				/// <param name="encoding">The character encoding for binary reconstruction.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse with URL-safe substitutions.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <returns>The decoded plain text string.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::String^ Decode(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Decodes BaseN text back to plain text using the native C++ engine, reporting progress.
				/// </summary>
				/// <param name="baseText">The BaseN string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded text.</param>
				/// <param name="encoding">The character encoding for binary reconstruction.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse with URL-safe substitutions.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>The decoded plain text string.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::String^ Decode(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

				/// <summary>
				/// Validates whether the given text conforms strictly to the specified BaseN alphabet.
				/// </summary>
				/// <param name="baseText">The string to validate.</param>
				/// <param name="baseType">The target mathematical base to validate against.</param>
				/// <param name="useUrlSafeEncoding">Whether to validate against URL-safe alphabet.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <returns>True if the string contains only valid characters; otherwise, false.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if an enumeration value is unknown or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				virtual bool IsValid(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet);

				/// <summary>
				/// Encodes a raw binary byte sequence directly into a BaseN formatted ASCII string using the native C++ engine.
				/// This overload bypasses any text encoding layer, enabling lossless encoding of arbitrary binary payloads.
				/// </summary>
				/// <param name="data">The raw binary byte sequence to encode.</param>
				/// <param name="baseType">The target mathematical positional base.</param>
				/// <param name="useUrlSafeEncoding">Whether to use URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::String^ EncodeBytes(
					const Platform::Array<::byte>^ data,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Encodes a raw binary byte sequence into a BaseN formatted ASCII string using the native C++ engine,
				/// reporting progress through the provided handler.
				/// </summary>
				/// <param name="data">The raw binary byte sequence to encode.</param>
				/// <param name="baseType">The target mathematical positional base.</param>
				/// <param name="useUrlSafeEncoding">Whether to use URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::String^ EncodeBytes(
					const Platform::Array<::byte>^ data,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

				/// <summary>
				/// Decodes a BaseN formatted string directly into a raw binary byte sequence using the native C++ engine.
				/// This overload bypasses any text decoding layer, enabling lossless round-tripping of arbitrary binary payloads.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded input.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse using URL-safe substitutions.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <returns>A byte array containing the decoded binary payload.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::Array<::byte>^ DecodeStringToBytes(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Decodes a BaseN formatted string directly into a raw binary byte sequence using the native C++ engine,
				/// reporting progress through the provided handler.
				/// This overload bypasses any text decoding layer, enabling lossless round-tripping of arbitrary binary payloads.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded input.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse using URL-safe substitutions.</param>
				/// <param name="customAlphabet">The custom alphabet (for BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution hardware (Scalar, SIMD, GPU).</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>A byte array containing the decoded binary payload.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if the input is malformed for the requested format, if an enumeration value is unknown, or if <paramref name="customAlphabet"/> contains a non-ASCII character.</exception>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> requests a hardware backend that is unsupported or not yet implemented.</exception>
				virtual Platform::Array<::byte>^ DecodeStringToBytes(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

#pragma endregion // 6. Public Methods
			};
		}
	}
}