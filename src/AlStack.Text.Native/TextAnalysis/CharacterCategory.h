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
			/// Specifies the fundamental category of a character, utilized primarily for word boundary detection (e.g., Ctrl+Left/Right).
			/// </summary>
			enum class CharacterCategory
			{
				/// <summary>
				/// Represents letters and digits, the core constituents of a word.
				/// The underscore belongs to this category only when <see cref="WordNavigationOptions::TreatUnderscoreAsAlphanumeric"/> is enabled; otherwise it is <see cref="Punctuation"/>.
				/// </summary>
				Alphanumeric,

				/// <summary>
				/// Represents invisible spacing characters such as spaces, tabs, and line breaks.
				/// </summary>
				Whitespace,

				/// <summary>
				/// Represents symbols used for punctuation and structural formatting, which break words.
				/// </summary>
				Punctuation,

				/// <summary>
				/// A catch-all category for characters that do not neatly fit into other linguistic classifications.
				/// </summary>
				Other
			};
		}
	}
}