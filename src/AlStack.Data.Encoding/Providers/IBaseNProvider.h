#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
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
			/// Represents a progress callback reported during long-running encoding operations.
			/// </summary>
			/// <param name="processedBytes">The number of source bytes processed so far.</param>
			/// <param name="totalBytes">The total number of source bytes to process.</param>
			public delegate void EncodingProgressHandler(long long processedBytes, long long totalBytes);

			/// <summary>
			/// Defines the public Windows Runtime contract for BaseN binary-to-text encoding, decoding, and validation services.
			/// </summary>
			public interface class IBaseNProvider
			{
				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Encodes a plain text string into a BaseN formatted representation.
				/// </summary>
				/// <param name="plainText">The source plain text string to encode.</param>
				/// <param name="baseType">The target mathematical positional base and alphabet format.</param>
				/// <param name="encoding">The character encoding used to convert plain text into raw binary bytes.</param>
				/// <param name="useUrlSafeEncoding">If true, applies URL- and Filename-safe alphabet substitutions where supported.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				virtual Platform::String^ Encode(
					Platform::String^ plainText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode) = 0;

				/// <summary>
				/// Encodes a plain text string into a BaseN formatted representation, reporting progress
				/// through the provided handler as the operation advances. Pass nullptr for no progress.
				/// </summary>
				/// <param name="plainText">The source plain text string to encode.</param>
				/// <param name="baseType">The target mathematical positional base and alphabet format.</param>
				/// <param name="encoding">The character encoding used to convert plain text into raw binary bytes.</param>
				/// <param name="useUrlSafeEncoding">If true, applies URL- and Filename-safe alphabet substitutions where supported.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <param name="progress">The handler invoked with (processedBytes, totalBytes) during encoding.</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				virtual Platform::String^ Encode(
					Platform::String^ plainText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress) = 0;

				/// <summary>
				/// Decodes a BaseN formatted string back into its original plain text representation.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base and alphabet of the encoded input.</param>
				/// <param name="encoding">The character encoding scheme used to interpret the decoded byte stream.</param>
				/// <param name="useUrlSafeEncoding">If true, parses using URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <returns>A string containing the decoded plain text.</returns>
				virtual Platform::String^ Decode(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode) = 0;

				/// <summary>
				/// Decodes a BaseN formatted string back into its original plain text representation, reporting progress
				/// through the provided handler as the operation advances. Pass nullptr for no progress.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base and alphabet of the encoded input.</param>
				/// <param name="encoding">The character encoding scheme used to interpret the decoded byte stream.</param>
				/// <param name="useUrlSafeEncoding">If true, parses using URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <param name="progress">The handler invoked with (processedBytes, totalBytes) during decoding.</param>
				/// <returns>A string containing the decoded plain text.</returns>
				virtual Platform::String^ Decode(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					AlStack::Data::Encoding::TextEncoding encoding,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress) = 0;

				/// <summary>
				/// Validates whether the given string conforms strictly to the specified BaseN alphabet without allocating intermediate buffers.
				/// </summary>
				/// <param name="baseText">The string to validate.</param>
				/// <param name="baseType">The mathematical base to validate against.</param>
				/// <param name="useUrlSafeEncoding">If true, validates against the URL-safe alphabet variant.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <returns>True if the string contains only valid characters for the specified format; otherwise, false.</returns>
				virtual bool IsValid(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet) = 0;

				/// <summary>
				/// Encodes a raw binary byte sequence directly into a BaseN formatted ASCII string, bypassing any text encoding layer.
				/// </summary>
				/// <param name="data">The contiguous raw binary byte sequence to encode.</param>
				/// <param name="baseType">The target mathematical positional base and alphabet format.</param>
				/// <param name="useUrlSafeEncoding">If true, applies URL- and Filename-safe alphabet substitutions where supported.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				virtual Platform::String^ EncodeBytes(
					const Platform::Array<::byte>^ data,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode) = 0;

				/// <summary>
				/// Decodes a BaseN formatted string directly into a raw binary byte sequence, bypassing any text decoding layer.
				/// This enables lossless round-tripping of arbitrary binary payloads (including non-text files).
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base and alphabet of the encoded input.</param>
				/// <param name="useUrlSafeEncoding">If true, parses using URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <returns>A byte array containing the decoded binary payload.</returns>
				virtual Platform::Array<::byte>^ DecodeStringToBytes(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode) = 0;

				/// <summary>
				/// Encodes a raw binary byte sequence directly into a BaseN formatted ASCII string, reporting progress
				/// through the provided handler as the operation advances. Pass nullptr for no progress.
				/// </summary>
				/// <param name="data">The contiguous raw binary byte sequence to encode.</param>
				/// <param name="baseType">The target mathematical positional base and alphabet format.</param>
				/// <param name="useUrlSafeEncoding">If true, applies URL- and Filename-safe alphabet substitutions where supported.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <param name="progress">The handler invoked with (processedBytes, totalBytes) during encoding.</param>
				/// <returns>A string containing the BaseN encoded payload.</returns>
				virtual Platform::String^ EncodeBytes(
					const Platform::Array<::byte>^ data,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress) = 0;

				/// <summary>
				/// Decodes a BaseN formatted string directly into a raw binary byte sequence, reporting progress
				/// through the provided handler as the operation advances. Pass nullptr for no progress.
				/// This overload bypasses any text decoding layer, enabling lossless round-tripping of arbitrary binary payloads.
				/// </summary>
				/// <param name="baseText">The BaseN encoded string to decode.</param>
				/// <param name="baseType">The mathematical base and alphabet of the encoded input.</param>
				/// <param name="useUrlSafeEncoding">If true, parses using URL-safe alphabet substitution.</param>
				/// <param name="customAlphabet">The custom alphabet string (required when baseType is BaseNType::Custom).</param>
				/// <param name="computeMode">The target execution backend (Scalar, SIMD, GPU).</param>
				/// <param name="progress">The handler invoked with (processedBytes, totalBytes) during decoding.</param>
				/// <returns>A byte array containing the decoded binary payload.</returns>
				virtual Platform::Array<::byte>^ DecodeStringToBytes(
					Platform::String^ baseText,
					AlStack::Data::Encoding::BaseNType baseType,
					bool useUrlSafeEncoding,
					Platform::String^ customAlphabet,
					AlStack::Data::Encoding::ComputeMode computeMode,
					AlStack::Data::Encoding::EncodingProgressHandler^ progress) = 0;

#pragma endregion // 6. Public Methods
			};
		}
	}
}