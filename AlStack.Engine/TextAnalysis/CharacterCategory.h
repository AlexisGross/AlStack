#pragma once

namespace AlStack
{
	namespace Engine
	{
		namespace TextAnalysis
		{
			/// <summary>
			/// Specifies the fundamental category of a character, utilized primarily for word boundary detection (e.g., Ctrl+Left/Right).
			/// </summary>
			enum class CharacterCategory
			{
				/// <summary>
				/// Represents alphanumeric characters, including letters, digits, and underscores.
				/// Typically denotes the core constituent of a word.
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