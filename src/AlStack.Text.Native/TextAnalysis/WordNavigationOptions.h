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
			/// Defines highly customizable rules for word boundary detection, enabling the text engine
			/// to effortlessly adapt to drastically different scenarios like Natural Language TextBoxes or Source Code Editors.
			/// </summary>
			struct WordNavigationOptions
			{
				/// <summary>
				/// If true, contiguous symbols or emojis (Category::Other) are merged into a single boundary.
				/// If false, each symbol or emoji grapheme is treated as an isolated boundary.
				/// (e.g., Standard Text = true, Source Code = false)
				/// </summary>
				bool MergeSymbolsAndEmojis = true;

				/// <summary>
				/// If true, the next word boundary will absorb any trailing whitespace following the word.
				/// If false, the boundary stops strictly at the end of the non-whitespace characters.
				/// (e.g., Standard Text = true, Source Code = false)
				/// </summary>
				bool AbsorbTrailingWhitespace = true;

				/// <summary>
				/// If true, the previous word boundary will skip any preceding whitespace to land on the preceding word.
				/// If false, encountering whitespace will treat the whitespace block itself as the boundary.
				/// (e.g., Caret Navigation (Ctrl+Left) = true, Pointer Selection (Double Click) = false)
				/// </summary>
				bool SkipPrecedingWhitespace = true;

				/// <summary>
				/// If true, underscores ('_') are classified as Alphanumeric characters rather than Punctuation.
				/// This ensures that identifiers like "my_variable" are treated as a single word.
				/// (e.g., Standard Text = false, Source Code = true)
				/// </summary>
				bool TreatUnderscoreAsAlphanumeric = false;

				/// <summary>
				/// Returns a pre-configured set of options tailored for standard UI text input (TextBox).
				/// </summary>
				static WordNavigationOptions Standard() noexcept
				{
					return WordNavigationOptions{ true, true, true, false };
				}

				/// <summary>
				/// Returns a pre-configured set of options tailored for source code editing (CodeEditBox).
				/// </summary>
				static WordNavigationOptions SourceCode() noexcept
				{
					return WordNavigationOptions{ false, false, false, true };
				}
			};
		}
	}
}