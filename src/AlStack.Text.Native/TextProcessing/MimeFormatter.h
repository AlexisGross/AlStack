#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			/// <summary>
			/// Provides formatted chunking routines to partition contiguous text streams
			/// into fixed-width lines separated by standard MIME (RFC 2045) newline delimiters.
			/// </summary>
			class MimeFormatter
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				MimeFormatter() = delete;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Splits an input wide-string view into discrete chunks of a specified maximum size,
				/// concatenating each block with standard CRLF sequences without leaving a trailing newline at the end.
				/// </summary>
				/// <param name="text">The source wide-string slice to partition.</param>
				/// <param name="chunkSize">The maximum character length for each line chunk. If 0 or greater than string length, returns the original text unmodified.</param>
				/// <returns>A wide string containing the chunked text formatted with CRLF line breaks.</returns>
				[[nodiscard]] static std::wstring SplitInChunks(std::wstring_view text, size_t chunkSize);

#pragma endregion // 6. Public Methods
			};
		}
	}
}