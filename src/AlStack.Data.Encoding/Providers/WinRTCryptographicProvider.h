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
			/// BaseN encoding provider delegating directly to the native Windows Runtime CryptographicBuffer API.
			/// Restricted to Base16 and standard Base64 encoding without support for custom alphabets or arbitrary bases.
			/// </summary>
			[Windows::Foundation::Metadata::WebHostHidden]
			public ref class WinRTCryptographicProvider sealed : public AlStack::Data::Encoding::IBaseNProvider
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>
				/// Initializes a new instance of the WinRTCryptographicProvider class.
				/// </summary>
				WinRTCryptographicProvider();

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Encodes plain text to BaseN using Windows::Security::Cryptography::CryptographicBuffer.
				/// </summary>
				/// <param name="plainText">The plain text to encode.</param>
				/// <param name="baseType">The target base (Base16 or Base64).</param>
				/// <param name="encoding">The character encoding for binary conversion.</param>
				/// <param name="useUrlSafeEncoding">Whether to apply URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <returns>The encoded BaseN string.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::String^ Encode(
					Platform::String^ plainText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Encodes plain text to BaseN using Windows::Security::Cryptography::CryptographicBuffer,
				/// reporting progress via the handler. The OS API reports 0% then 100%.
				/// </summary>
				/// <param name="plainText">The plain text to encode.</param>
				/// <param name="baseType">The target base (Base16 or Base64).</param>
				/// <param name="encoding">The character encoding for binary conversion.</param>
				/// <param name="useUrlSafeEncoding">Whether to apply URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>The encoded BaseN string.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::String^ Encode(
					Platform::String^ plainText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

				/// <summary>
				/// Decodes BaseN text back to plain text using Windows::Security::Cryptography::CryptographicBuffer.
				/// </summary>
				/// <param name="baseText">The BaseN string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded text.</param>
				/// <param name="encoding">The character encoding for binary reconstruction.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse with URL-safe substitutions.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <returns>The decoded plain text string.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::String^ Decode(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Decodes BaseN text back to plain text using Windows::Security::Cryptography::CryptographicBuffer,
				/// reporting progress via the handler. The OS API reports 0% then 100%.
				/// </summary>
				/// <param name="baseText">The BaseN string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded text.</param>
				/// <param name="encoding">The character encoding for binary reconstruction.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse with URL-safe substitutions.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>The decoded plain text string.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::String^ Decode(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

				/// <summary>
				/// Validates whether the given text is valid BaseN using OS buffer decoding attempts.
				/// </summary>
				/// <param name="baseText">The string to validate.</param>
				/// <param name="baseType">The target mathematical base to validate against.</param>
				/// <param name="useUrlSafeEncoding">Whether to validate against URL-safe alphabet.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <returns>True if the string contains only valid characters; otherwise, false.</returns>
				virtual bool IsValid(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet);

				/// <summary>
				/// Encodes a raw binary byte sequence using Windows::Security::Cryptography::CryptographicBuffer.
				/// Restricted to Base16 and standard Base64.
				/// </summary>
				/// <param name="data">The raw binary byte sequence to encode.</param>
				/// <param name="baseType">The target base (Base16 or Base64).</param>
				/// <param name="useUrlSafeEncoding">Whether to apply URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::String^ EncodeBytes(
					const Platform::Array<::byte>^ data,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Encodes a raw binary byte sequence, reporting start/finish progress via the handler.
				/// The OS CryptographicBuffer API does not expose incremental progress, so this reports 0% then 100%.
				/// </summary>
				/// <param name="data">The raw binary byte sequence to encode.</param>
				/// <param name="baseType">The target base (Base16 or Base64).</param>
				/// <param name="useUrlSafeEncoding">Whether to apply URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::String^ EncodeBytes(
					const Platform::Array<::byte>^ data,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress);

				/// <summary>
				/// Decodes a BaseN string into a raw binary byte sequence using Windows::Security::Cryptography::CryptographicBuffer.
				/// Restricted to Base16 and standard Base64.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded input.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse using URL-safe substitutions.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <returns>A byte array containing the decoded binary payload.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
				virtual Platform::Array<::byte>^ DecodeStringToBytes(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode);

				/// <summary>
				/// Decodes a BaseN string into a raw binary byte sequence, reporting start/finish progress via the handler.
				/// The OS CryptographicBuffer API does not expose incremental progress, so this reports 0% then 100%.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base of the encoded input.</param>
				/// <param name="useUrlSafeEncoding">Whether to parse using URL-safe substitutions.</param>
				/// <param name="customAlphabet">Ignored by the OS provider.</param>
				/// <param name="computeMode">The execution mode. Only <c>ComputeMode::Scalar</c> is supported.</param>
				/// <param name="progress">Optional handler invoked synchronously with the number of processed and total units.</param>
				/// <returns>A byte array containing the decoded binary payload.</returns>
				/// <exception cref="Platform::NotImplementedException">Thrown if <paramref name="computeMode"/> is not <c>ComputeMode::Scalar</c>, or if <paramref name="baseType"/> is neither <c>BaseNType::Base64</c> nor <c>BaseNType::Base16</c>.</exception>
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