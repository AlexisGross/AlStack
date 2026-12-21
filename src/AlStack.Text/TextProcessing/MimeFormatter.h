#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		/// <summary>
		/// Provides Windows Runtime projection utilities for formatting text into fixed-length MIME (RFC 2045) chunks.
		/// </summary>
		[Windows::Foundation::Metadata::WebHostHidden]
		public ref class MimeFormatter sealed
		{
			// ==========================================
			// 4. Lifecycle
			// ==========================================
#pragma region 4. Lifecycle

		private:

			MimeFormatter();

#pragma endregion // 4. Lifecycle

			// ==========================================
			// 6. Public Methods
			// ==========================================
#pragma region 6. Public Methods

		public:

			/// <summary>
			/// Splits a string payload into fixed-width chunks joined by CRLF newline sequences.
			/// </summary>
			/// <param name="text">The source string to partition.</param>
			/// <param name="chunkSize">The maximum character length of each chunk. If non-positive, returns the original text.</param>
			/// <returns>A formatted string containing line chunks separated by CRLF delimiters.</returns>
			static Platform::String^ SplitInChunks(Platform::String^ text, int chunkSize);

#pragma endregion // 6. Public Methods
		};
	}
}