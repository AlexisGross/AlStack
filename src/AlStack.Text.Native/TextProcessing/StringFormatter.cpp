#include "pch.h"

// 1. Related Header
#include "TextProcessing/StringFormatter.h"

// 2. Standard Library Includes
#include <stdexcept>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::Native;
using namespace std;

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

template <typename CharT>
basic_string<CharT> StringFormatter::FormatImpl(basic_string_view<CharT> formatString, const AlStack::Text::Native::Internal::FormattedArg<CharT>* args, size_t argCount)
{
	size_t totalLength = 0;
	size_t index = 0;
	const size_t formatLength = formatString.length();

	// Pass 1: Measure exact output length (zero heap allocations).
	while (index < formatLength)
	{
		if (formatString[index] == CharT('{'))
		{
			if (index + 1 < formatLength && formatString[index + 1] == CharT('{'))
			{
				totalLength++;
				index += 2;
				continue;
			}

			size_t scanIndex = index + 1;
			size_t argIndex = 0;
			bool foundClose = false;
			while (scanIndex < formatLength)
			{
				if (formatString[scanIndex] == CharT('}'))
				{
					foundClose = true;
					break;
				}
				if (formatString[scanIndex] < CharT('0') || formatString[scanIndex] > CharT('9'))
				{
					break;
				}
				argIndex = argIndex * 10 + static_cast<size_t>(formatString[scanIndex] - CharT('0'));
				scanIndex++;
			}

			if (!foundClose)
			{
				throw invalid_argument("Unbalanced '{' brace syntax in format string.");
			}
			if (argIndex >= argCount)
			{
				throw out_of_range("Format placeholder index exceeds the number of supplied arguments.");
			}

			totalLength += args[argIndex].view.length();
			index = scanIndex + 1;
		}
		else if (formatString[index] == CharT('}'))
		{
			if (index + 1 < formatLength && formatString[index + 1] == CharT('}'))
			{
				totalLength++;
				index += 2;
			}
			else
			{
				throw invalid_argument("Unescaped literal '}' brace in format string. Use '}}' instead.");
			}
		}
		else
		{
			totalLength++;
			index++;
		}
	}

	// Pass 2: O(N) assembly with a single pre-reserved allocation.
	basic_string<CharT> result;
	result.reserve(totalLength);

	index = 0;
	while (index < formatLength)
	{
		if (formatString[index] == CharT('{'))
		{
			if (index + 1 < formatLength && formatString[index + 1] == CharT('{'))
			{
				result.push_back(CharT('{'));
				index += 2;
				continue;
			}
			size_t scanIndex = index + 1;
			size_t argIndex = 0;
			while (scanIndex < formatLength && formatString[scanIndex] >= CharT('0') && formatString[scanIndex] <= CharT('9'))
			{
				argIndex = argIndex * 10 + static_cast<size_t>(formatString[scanIndex] - CharT('0'));
				scanIndex++;
			}
			result.append(args[argIndex].view);
			index = scanIndex + 1;
		}
		else if (formatString[index] == CharT('}'))
		{
			result.push_back(CharT('}'));
			index += 2;
		}
		else
		{
			result.push_back(formatString[index]);
			index++;
		}
	}

	return result;
}

#pragma endregion // 11. Private Methods

template basic_string<char> StringFormatter::FormatImpl<char>(basic_string_view<char>, const AlStack::Text::Native::Internal::FormattedArg<char>*, size_t);
template basic_string<wchar_t> StringFormatter::FormatImpl<wchar_t>(basic_string_view<wchar_t>, const AlStack::Text::Native::Internal::FormattedArg<wchar_t>*, size_t);