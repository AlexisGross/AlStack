#pragma once

// 1. Standard Library Includes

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
			/// Specifies the newline delimiter sequence format used during text normalization and buffer serialization.
			/// </summary>
			enum class NewLineType
			{
				/// <summary>
				/// Performs no normalization. The text is returned unchanged, with its newline sequences preserved exactly as they appear.
				/// </summary>
				None,

				/// <summary>
				/// Normalizes line endings to the standard Windows carriage return + line feed sequence ("\r\n", 0x0D 0x0A).
				/// </summary>
				CRLF,

				/// <summary>
				/// Normalizes line endings to legacy Macintosh carriage return characters ("\r", 0x0D).
				/// </summary>
				CR,

				/// <summary>
				/// Normalizes line endings to standard Unix / POSIX line feed characters ("\n", 0x0A).
				/// </summary>
				LF,

				/// <summary>
				/// Removes every newline sequence ("\r\n", "\r", or "\n") from the text. The emitted output therefore contains no line breaks.
				/// </summary>
				Remove
			};
		}
	}
}