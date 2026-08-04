#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>

// 2. Project Includes
#include "CharacterCategory.h"
#include "WordNavigationOptions.h"

namespace AlStack
{
	namespace Engine
	{
		namespace TextAnalysis
		{
			/// <summary>
			/// Exposes a static utility suite dedicated to low-level Unicode text analysis and classification.
			/// Encapsulates detection algorithms for surrogate pairs, complex scripts, emojis, variation selectors, and logical boundaries.
			/// </summary>
			class UnicodeAnalyzer
			{
			public:
				// ==========================================
				// 1. Surrogate and Unicode Ranges
				// ==========================================
#pragma region 1. Surrogate and Unicode Ranges
				
#ifndef _WIN32
				/// <summary>The starting character code for UTF-16 High Surrogates.</summary>
				static constexpr wchar_t HighSurrogateStart = 0xD800;
				/// <summary>The ending character code for UTF-16 High Surrogates.</summary>
				static constexpr wchar_t HighSurrogateEnd = 0xDBFF;
				
				/// <summary>The starting character code for UTF-16 Low Surrogates.</summary>
				static constexpr wchar_t LowSurrogateStart = 0xDC00;
				/// <summary>The ending character code for UTF-16 Low Surrogates.</summary>
				static constexpr wchar_t LowSurrogateEnd = 0xDFFF;
#endif
				
				/// <summary>The invisible character (ZWJ) used to join distinct emojis into a single glyph.</summary>
				static constexpr wchar_t ZeroWidthJoiner = 0x200D;
				
				/// <summary>The starting character code for Unicode Variation Selectors.</summary>
				static constexpr wchar_t VariationSelectorStart = 0xFE00;
				/// <summary>The ending character code for Unicode Variation Selectors.</summary>
				static constexpr wchar_t VariationSelectorEnd = 0xFE0F;

				/// <summary>The high surrogate prefix shared by many emoji modifiers.</summary>
				static constexpr wchar_t SharedModifierHighSurrogate = 0xD83C;
				/// <summary>The starting character code for emoji modifier low surrogates (e.g., skin tones).</summary>
				static constexpr wchar_t EmojiModifierLowStart = 0xDFFB;
				/// <summary>The ending character code for emoji modifier low surrogates.</summary>
				static constexpr wchar_t EmojiModifierLowEnd = 0xDFFF;
				
				/// <summary>The starting character code for regional indicator symbol low surrogates (used in flag emojis).</summary>
				static constexpr wchar_t RegionalIndicatorLowStart = 0xDDE6;
				/// <summary>The ending character code for regional indicator symbol low surrogates.</summary>
				static constexpr wchar_t RegionalIndicatorLowEnd = 0xDDFF;

#pragma endregion

				// ==========================================
				// 2. Complex Script Ranges
				// ==========================================
#pragma region 2. Complex Script Ranges
				
				/// <summary>Start of the Arabic Unicode block.</summary>
				static constexpr wchar_t ArabicRangeStart = 0x0600;
				/// <summary>End of the Arabic Unicode block.</summary>
				static constexpr wchar_t ArabicRangeEnd = 0x06FF;
				/// <summary>Start of the Syriac Unicode block.</summary>
				static constexpr wchar_t SyriacRangeStart = 0x0700;
				/// <summary>End of the Syriac Unicode block.</summary>
				static constexpr wchar_t SyriacRangeEnd = 0x074F;
				/// <summary>Start of the Indic Unicode block (Devanagari, Bengali, etc.).</summary>
				static constexpr wchar_t IndicRangeStart = 0x0900;
				/// <summary>End of the Indic Unicode block.</summary>
				static constexpr wchar_t IndicRangeEnd = 0x0DFF;
				/// <summary>Start of the Thai Unicode block.</summary>
				static constexpr wchar_t ThaiRangeStart = 0x0E00;
				/// <summary>End of the Thai Unicode block.</summary>
				static constexpr wchar_t ThaiRangeEnd = 0x0E7F;
				/// <summary>Start of the Hangul Jamo Unicode block (Korean).</summary>
				static constexpr wchar_t HangulJamoStart = 0x1100;
				/// <summary>End of the Hangul Jamo Unicode block.</summary>
				static constexpr wchar_t HangulJamoEnd = 0x11FF;
				/// <summary>Start of the Hebrew Unicode block.</summary>
				static constexpr wchar_t HebrewRangeStart = 0x0590;
				/// <summary>End of the Hebrew Unicode block.</summary>
				static constexpr wchar_t HebrewRangeEnd = 0x05FF;

#pragma endregion

				// ==========================================
				// 3. Static Analysis Methods
				// ==========================================
#pragma region 3. Static Analysis Methods

				/// <summary>
				/// Determines whether a specific wide character constitutes the high surrogate portion of a UTF-16 surrogate pair.
				/// </summary>
				/// <param name="character">The wide character to evaluate.</param>
				/// <returns>True if it is a high surrogate; otherwise, false.</returns>
				static bool IsHighSurrogate(wchar_t character) noexcept;

				/// <summary>
				/// Determines whether a specific wide character constitutes the low surrogate portion of a UTF-16 surrogate pair.
				/// </summary>
				/// <param name="character">The wide character to evaluate.</param>
				/// <returns>True if it is a low surrogate; otherwise, false.</returns>
				static bool IsLowSurrogate(wchar_t character) noexcept;

				/// <summary>
				/// Determines whether a character is the Zero-Width Joiner (ZWJ), utilized to concatenate independent emoji code points into a single composite glyph.
				/// </summary>
				/// <param name="character">The wide character to evaluate.</param>
				/// <returns>True if it is a ZWJ; otherwise, false.</returns>
				static bool IsZeroWidthJoiner(wchar_t character) noexcept;

				/// <summary>
				/// Determines whether a character operates as an invisible Variation Selector, altering the visual presentation of the preceding character.
				/// </summary>
				/// <param name="character">The wide character to evaluate.</param>
				/// <returns>True if it is a variation selector; otherwise, false.</returns>
				static bool IsVariationSelector(wchar_t character) noexcept;

				/// <summary>
				/// Evaluates whether a specified surrogate pair constitutes a skin tone or stylistic emoji modifier according to the Unicode standard.
				/// </summary>
				/// <param name="highSurrogate">The leading surrogate.</param>
				/// <param name="lowSurrogate">The trailing surrogate.</param>
				/// <returns>True if the pair is an emoji modifier; otherwise, false.</returns>
				static bool IsEmojiModifier(wchar_t highSurrogate, wchar_t lowSurrogate) noexcept;

				/// <summary>
				/// Evaluates whether a surrogate pair represents a regional indicator symbol, utilized in sequence to construct flag emojis.
				/// </summary>
				/// <param name="highSurrogate">The leading surrogate.</param>
				/// <param name="lowSurrogate">The trailing surrogate.</param>
				/// <returns>True if the pair is a regional indicator; otherwise, false.</returns>
				static bool IsRegionalIndicator(wchar_t highSurrogate, wchar_t lowSurrogate) noexcept;

				/// <summary>
				/// Scans the provided text slice to detect the presence of complex scripts (e.g., Arabic, Thai, Indic) that mandate operating-system-level text shaping engines.
				/// </summary>
				/// <param name="text">The string to analyze.</param>
				/// <returns>True if a complex script character is found; otherwise, false.</returns>
				static bool IsComplexScript(std::wstring_view text) noexcept;

				/// <summary>
				/// Verifies whether the specified absolute character index represents a safe grapheme boundary, guaranteeing it does not bisect a surrogate pair or composite sequence.
				/// </summary>
				/// <param name="text">The string context.</param>
				/// <param name="index">The candidate boundary index.</param>
				/// <returns>True if the boundary is valid; otherwise, false.</returns>
				static bool IsValidGraphemeBoundary(std::wstring_view text, size_t index) noexcept;

				/// <summary>
				/// Resolves a potentially invalid character index to the nearest mathematically safe grapheme boundary offset.
				/// </summary>
				/// <param name="text">The string context.</param>
				/// <param name="index">The initial, potentially invalid, index.</param>
				/// <returns>The nearest valid boundary index.</returns>
				static size_t SnapToValidGraphemeBoundary(std::wstring_view text, size_t index) noexcept;

				/// <summary>
				/// Retreats to the closest valid grapheme boundary preceding the given index.
				/// </summary>
				/// <param name="text">The string context.</param>
				/// <param name="currentIndex">The starting index.</param>
				/// <returns>The preceding boundary index.</returns>
				static size_t GetPreviousGraphemeBoundary(std::wstring_view text, size_t currentIndex) noexcept;

				/// <summary>
				/// Advances to the closest valid grapheme boundary following the given index.
				/// </summary>
				/// <param name="text">The string context.</param>
				/// <param name="currentIndex">The starting index.</param>
				/// <returns>The succeeding boundary index.</returns>
				static size_t GetNextGraphemeBoundary(std::wstring_view text, size_t currentIndex) noexcept;

				/// <summary>
				/// Classifies a character into its functional category (Whitespace, Punctuation, Alphanumeric).
				/// </summary>
				/// <param name="character">The character to evaluate.</param>
				/// <param name="options">The semantic rules used to modify standard character classification (e.g., treating underscores as alphanumeric).</param>
				/// <returns>The evaluated character category.</returns>
				static CharacterCategory GetCharacterClass(wchar_t character, const WordNavigationOptions& options = WordNavigationOptions::Standard()) noexcept;

				/// <summary>
				/// Calculates the character index of the next word boundary, leaping over character clusters of the same class.
				/// </summary>
				/// <param name="text">The string context.</param>
				/// <param name="currentIndex">The starting index.</param>
				/// <param name="options">The specific navigation options (e.g., whitespace absorption, symbol merging).</param>
				/// <returns>The index corresponding to the next word boundary.</returns>
				static size_t GetNextWordBoundary(std::wstring_view text, size_t currentIndex, const WordNavigationOptions& options = WordNavigationOptions::Standard()) noexcept;

				/// <summary>
				/// Calculates the character index of the previous word boundary, leaping backward over characters of the same class.
				/// </summary>
				/// <param name="text">The string context.</param>
				/// <param name="currentIndex">The starting index.</param>
				/// <param name="options">The specific navigation options (e.g., preceding whitespace skipping).</param>
				/// <returns>The index corresponding to the previous word boundary.</returns>
				static size_t GetPreviousWordBoundary(std::wstring_view text, size_t currentIndex, const WordNavigationOptions& options = WordNavigationOptions::Standard()) noexcept;
				
#pragma endregion

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle

			private:
				
				/// <summary>
				/// UnicodeAnalyzer is a static utility class and cannot be instantiated.
				/// </summary>
				UnicodeAnalyzer() = delete;

#pragma endregion
			};
		}
	}
}