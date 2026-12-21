#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>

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
				/// Provides high-performance string transcoding utilities between standard Base64 (RFC 4648 Section 4)
				/// and URL- and Filename-safe Base64 (RFC 4648 Section 5) alphabet variants.
				/// </summary>
				/// <remarks>
				/// <para>This type is a stateless utility class and cannot be instantiated.</para>
				/// <para>The conversions operate on already-encoded text and do not validate the underlying Base64 payload.</para>
				/// </remarks>
				class UrlSafeConverter final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Deleted default constructor. The type exposes only static operations.
					/// </summary>
					UrlSafeConverter() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:

					/// <summary>
					/// Translates a standard Base64 encoded wide-string into the URL- and Filename-safe alphabet variant (RFC 4648 Section 5).
					/// Substitutes '+' with '-', '/' with '_', and strips all trailing padding '=' characters.
					/// </summary>
					/// <param name="base64">The standard RFC 4648 Section 4 Base64 string to transform. The view must remain valid for the duration of the call.</param>
					/// <returns>A wide string conforming to RFC 4648 Section 5 URL-safe specifications. The result is empty when the input is empty.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output string cannot be allocated.</exception>
					/// <remarks>
					/// <para>Precondition: the input is assumed to be canonical Base64 text; invalid characters are preserved unchanged.</para>
					/// <para>Postcondition: <see cref="FromUrlSafeBase64"/> restores the original payload except for stripped padding, which is reconstructed deterministically.</para>
					/// <para>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N).</para>
					/// </remarks>
					[[nodiscard]] static std::wstring ToUrlSafeBase64(std::wstring_view base64);

					/// <summary>
					/// Restores a URL- and Filename-safe Base64 encoded wide-string back to the standard Base64 alphabet (RFC 4648 Section 4).
					/// Substitutes '-' with '+', '_' with '/', and reconstructs appropriate '=' padding characters for native decoding.
					/// </summary>
					/// <param name="urlSafeBase64">The RFC 4648 Section 5 URL-safe Base64 string to restore. The view must remain valid for the duration of the call.</param>
					/// <returns>A standard Base64 string primed for native decoders. The result is empty when the input is empty.</returns>
					/// <exception cref="std::bad_alloc">Thrown when the output string cannot be allocated.</exception>
					/// <remarks>
					/// <para>Precondition: the input is assumed to be URL-safe Base64 text; invalid characters are preserved unchanged.</para>
					/// <para>Postcondition: the returned string contains the padding required by RFC 4648 Section 4.</para>
					/// <para>Not <c>noexcept</c>. Time complexity: O(N). Space complexity: O(N).</para>
					/// </remarks>
					[[nodiscard]] static std::wstring FromUrlSafeBase64(std::wstring_view urlSafeBase64);

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}