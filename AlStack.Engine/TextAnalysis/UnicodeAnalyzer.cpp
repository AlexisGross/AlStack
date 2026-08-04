#include "pch.h"

// 1. Standard Library Includes
#include <algorithm>
#include <cwctype>
#include <cassert>

#ifdef _WIN32
#include <winnt.h>
#endif

// 2. Project Includes
#include "UnicodeAnalyzer.h"

using namespace AlStack::Engine::TextAnalysis;
using namespace std;

// ==========================================
// 3. Static Analysis Methods
// ==========================================
#pragma region 3. Static Analysis Methods

bool UnicodeAnalyzer::IsHighSurrogate(wchar_t character) noexcept 
{ 
#ifdef _WIN32
    return IS_HIGH_SURROGATE(character);
#else
    return character >= HighSurrogateStart && character <= HighSurrogateEnd; 
#endif
}

bool UnicodeAnalyzer::IsLowSurrogate(wchar_t character) noexcept 
{ 
#ifdef _WIN32
    return IS_LOW_SURROGATE(character);
#else
    return character >= LowSurrogateStart && character <= LowSurrogateEnd; 
#endif
}

bool UnicodeAnalyzer::IsZeroWidthJoiner(wchar_t character) noexcept 
{ 
    return character == ZeroWidthJoiner; 
}

bool UnicodeAnalyzer::IsVariationSelector(wchar_t character) noexcept 
{ 
    return character >= VariationSelectorStart && character <= VariationSelectorEnd; 
}

bool UnicodeAnalyzer::IsEmojiModifier(wchar_t highSurrogate, wchar_t lowSurrogate) noexcept
{
    return highSurrogate == SharedModifierHighSurrogate && 
           (lowSurrogate >= EmojiModifierLowStart && lowSurrogate <= EmojiModifierLowEnd);
}

bool UnicodeAnalyzer::IsRegionalIndicator(wchar_t highSurrogate, wchar_t lowSurrogate) noexcept
{
    return highSurrogate == SharedModifierHighSurrogate && 
           (lowSurrogate >= RegionalIndicatorLowStart && lowSurrogate <= RegionalIndicatorLowEnd);
}

bool UnicodeAnalyzer::IsComplexScript(wstring_view text) noexcept
{
    // Scan the text for characters belonging to known complex script blocks.
    for (const wchar_t character : text)
    {
        if ((character >= ArabicRangeStart && character <= ArabicRangeEnd) ||
            (character >= SyriacRangeStart && character <= SyriacRangeEnd) ||
            (character >= IndicRangeStart && character <= IndicRangeEnd) ||
            (character >= ThaiRangeStart && character <= ThaiRangeEnd) ||
            (character >= HangulJamoStart && character <= HangulJamoEnd) ||
            (character >= HebrewRangeStart && character <= HebrewRangeEnd))
        {
            return true;
        }
    }
    return false;
}

bool UnicodeAnalyzer::IsValidGraphemeBoundary(wstring_view text, size_t index) noexcept
{
    const size_t length = text.length();
    
    // The absolute beginning and end of the string are unconditionally valid boundaries.
    if (index == 0 || index >= length) return true;

    // 1. Ensure UTF-16 surrogate pairs (High + Low) are kept intact.
    if (IsLowSurrogate(text[index]) && IsHighSurrogate(text[index - 1]))
    {
        return false;
    }

    // 2. Prevent splitting a Variation Selector from its preceding base character.
    if (IsVariationSelector(text[index]))
    {
        return false;
    }

    // 3. Avoid placing boundaries adjacent to a Zero-Width Joiner (ZWJ), preserving ligatures.
    if (IsZeroWidthJoiner(text[index - 1]) || IsZeroWidthJoiner(text[index]))
    {
        return false;
    }

    // 4. Preserve skin tone modifiers by ensuring they remain attached to their base emoji.
    if (index + 1 < length && IsEmojiModifier(text[index], text[index + 1]))
    {
        return false;
    }

    // 5. Enforce boundaries on Regional Indicator pairs to accurately represent flag emojis.
    if (index + 1 < length && IsRegionalIndicator(text[index], text[index + 1]))
    {
        size_t regionalCount = 0;
        size_t scanIndex = index;
        
        // Count consecutive preceding regional indicators.
        while (scanIndex >= 2 && IsRegionalIndicator(text[scanIndex - 2], text[scanIndex - 1]))
        {
            regionalCount++;
            scanIndex -= 2;
        }
        
        // If the count is odd, we are in the middle of a pair.
        if (regionalCount % 2 != 0)
        {
            return false;
        }
    }

    return true;
}

size_t UnicodeAnalyzer::SnapToValidGraphemeBoundary(wstring_view text, size_t index) noexcept
{
    const size_t length = text.length();
    if (index == 0) return 0;
    if (index >= length) return length;

    if (IsValidGraphemeBoundary(text, index))
    {
        return index;
    }

    // If the boundary is invalid, fallback to the nearest preceding valid boundary.
    return GetPreviousGraphemeBoundary(text, index);
}

size_t UnicodeAnalyzer::GetPreviousGraphemeBoundary(wstring_view text, size_t currentIndex) noexcept
{
    const size_t length = text.length();
    if (currentIndex == 0) return 0;
    size_t boundaryIndex = min(currentIndex, length);

    // Provide a defensive alignment if the starting index points directly inside a surrogate pair.
    if (boundaryIndex < length && IsLowSurrogate(text[boundaryIndex]) && boundaryIndex > 0 && IsHighSurrogate(text[boundaryIndex - 1]))
    {
        boundaryIndex--;
    }

    // Retreat incrementally, evaluating complex Unicode sequences.
    while (boundaryIndex > 0)
    {
        size_t stepSize = 1;
        bool isTailRegional = false;
        
        // Step over standard surrogate pairs.
        if (boundaryIndex >= 2 && IsLowSurrogate(text[boundaryIndex - 1]) && IsHighSurrogate(text[boundaryIndex - 2]))
        {
            stepSize = 2;
            isTailRegional = IsRegionalIndicator(text[boundaryIndex - 2], text[boundaryIndex - 1]);
        }
        boundaryIndex -= stepSize;

        // Skip preceding regional indicators in pairs to maintain flag emoji integrity.
        if (isTailRegional && boundaryIndex >= 2 && IsRegionalIndicator(text[boundaryIndex - 2], text[boundaryIndex - 1]))
        {
            size_t regionalCount = 1;
            size_t scanIndex = boundaryIndex;
            while (scanIndex >= 2 && IsRegionalIndicator(text[scanIndex - 2], text[scanIndex - 1]))
            {
                regionalCount++;
                scanIndex -= 2;
            }
            if (regionalCount % 2 == 0)
            {
                boundaryIndex -= 2;
            }
        }

        // Keep retreating if the preceding character is a ZWJ.
        if (boundaryIndex > 0 && IsZeroWidthJoiner(text[boundaryIndex - 1]))
        {
            boundaryIndex--;
            continue;
        }
        
        // Keep retreating over emoji modifiers.
        if (stepSize == 2 && boundaryIndex + 1 < length && IsEmojiModifier(text[boundaryIndex], text[boundaryIndex + 1]))
        {
            continue;
        }
        
        // Keep retreating over variation selectors.
        if (stepSize == 1 && boundaryIndex < length && IsVariationSelector(text[boundaryIndex]))
        {
            continue;
        }
        
        // A valid boundary has been found.
        break;
    }
    return boundaryIndex;
}

size_t UnicodeAnalyzer::GetNextGraphemeBoundary(wstring_view text, size_t currentIndex) noexcept
{
    const size_t length = text.length();
    if (currentIndex >= length) return length;
    size_t boundaryIndex = currentIndex;

    // Provide a defensive alignment if the starting index points directly inside a surrogate pair.
    if (boundaryIndex > 0 && boundaryIndex < length && IsLowSurrogate(text[boundaryIndex]) && IsHighSurrogate(text[boundaryIndex - 1]))
    {
        boundaryIndex--;
    }

    // Advance incrementally, evaluating complex Unicode sequences.
    while (boundaryIndex < length)
    {
        bool isBaseRegional = false;
        
        // Step over standard surrogate pairs.
        if (boundaryIndex + 1 < length && IsHighSurrogate(text[boundaryIndex]) && IsLowSurrogate(text[boundaryIndex + 1]))
        {
            isBaseRegional = IsRegionalIndicator(text[boundaryIndex], text[boundaryIndex + 1]);
            boundaryIndex += 2;
        }
        else
        {
            boundaryIndex++;
        }

        // Advance over a paired regional indicator.
        if (isBaseRegional && boundaryIndex + 1 < length && IsRegionalIndicator(text[boundaryIndex], text[boundaryIndex + 1]))
        {
            boundaryIndex += 2;
            break;
        }
        
        // Advance over emoji modifiers.
        if (boundaryIndex + 1 < length && IsEmojiModifier(text[boundaryIndex], text[boundaryIndex + 1]))
        {
            boundaryIndex += 2;
        }
        // Advance over variation selectors.
        else if (boundaryIndex < length && IsVariationSelector(text[boundaryIndex]))
        {
            boundaryIndex++;
        }
        
        // Keep advancing if the current character is a ZWJ.
        if (boundaryIndex < length && IsZeroWidthJoiner(text[boundaryIndex]))
        {
            boundaryIndex++;
            continue;
        }
        
        // A valid boundary has been found.
        break;
    }
    return min(length, boundaryIndex);
}

CharacterCategory UnicodeAnalyzer::GetCharacterClass(wchar_t character, const WordNavigationOptions& options) noexcept
{
    if (iswspace(character)) return CharacterCategory::Whitespace;
    if (iswalnum(character)) return CharacterCategory::Alphanumeric;
    
    // Treat underscore as Alphanumeric if requested (vital for CodeEditBox variable names).
    if (options.TreatUnderscoreAsAlphanumeric && character == L'_') return CharacterCategory::Alphanumeric;
    
    if (iswpunct(character)) return CharacterCategory::Punctuation;
    return CharacterCategory::Other;
}

size_t UnicodeAnalyzer::GetNextWordBoundary(wstring_view text, size_t currentIndex, const WordNavigationOptions& options) noexcept
{
    const size_t length = text.length();
    if (currentIndex >= length) return length;

    currentIndex = SnapToValidGraphemeBoundary(text, currentIndex);
    if (currentIndex >= length) return length;

    CharacterCategory startClass = GetCharacterClass(text[currentIndex], options);
    size_t scanIndex = currentIndex;

    // Traverse forward through characters belonging to the same category.
    while (scanIndex < length)
    {
        size_t nextGrapheme = GetNextGraphemeBoundary(text, scanIndex);
        if (nextGrapheme == scanIndex) break;

        CharacterCategory currentClass = GetCharacterClass(text[scanIndex], options);
        if (currentClass != startClass) break;
        scanIndex = nextGrapheme;
        
        // Prevent merging of independent symbols and emojis if explicitly requested.
        if (!options.MergeSymbolsAndEmojis && startClass == CharacterCategory::Other) break;
    }

    // Absorb trailing whitespace into the word boundary for a natural text selection feel, if enabled.
    if (options.AbsorbTrailingWhitespace && startClass != CharacterCategory::Whitespace && scanIndex < length)
    {
        while (scanIndex < length)
        {
            CharacterCategory currentClass = GetCharacterClass(text[scanIndex], options);
            if (currentClass != CharacterCategory::Whitespace) break;
            
            size_t nextGrapheme = GetNextGraphemeBoundary(text, scanIndex);
            if (nextGrapheme == scanIndex) break;
            scanIndex = nextGrapheme;
        }
    }

    return scanIndex;
}

size_t UnicodeAnalyzer::GetPreviousWordBoundary(wstring_view text, size_t currentIndex, const WordNavigationOptions& options) noexcept
{
    if (currentIndex == 0) return 0;
    
    currentIndex = SnapToValidGraphemeBoundary(text, currentIndex);
    if (currentIndex == 0) return 0;

    size_t scanIndex = currentIndex;

    // Skip any immediate preceding whitespace, if enabled.
    if (options.SkipPrecedingWhitespace)
    {
        while (scanIndex > 0)
        {
            size_t prevGrapheme = GetPreviousGraphemeBoundary(text, scanIndex);
            if (prevGrapheme == scanIndex) break;

            CharacterCategory currentClass = GetCharacterClass(text[prevGrapheme], options);
            if (currentClass != CharacterCategory::Whitespace) break;
            scanIndex = prevGrapheme;
        }
    }

    if (scanIndex == 0) return 0;

    size_t firstPrev = GetPreviousGraphemeBoundary(text, scanIndex);
    CharacterCategory startClass = GetCharacterClass(text[firstPrev], options);
    
    while (scanIndex > 0)
    {
        size_t prevGrapheme = GetPreviousGraphemeBoundary(text, scanIndex);
        if (prevGrapheme == scanIndex) break;

        CharacterCategory currentClass = GetCharacterClass(text[prevGrapheme], options);
        if (currentClass != startClass) break;
        scanIndex = prevGrapheme;
        
        // Prevent merging of independent symbols and emojis if explicitly requested.
        if (!options.MergeSymbolsAndEmojis && startClass == CharacterCategory::Other) break;
    }

    return scanIndex;
}

#pragma endregion