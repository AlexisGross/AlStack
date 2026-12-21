#include "pch.h"

// 1. Related Header
#include "NewLineNormalizer.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::Native;
using namespace std;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

wstring NewLineNormalizer::NormalizeNewLines(wstring_view input, NewLineType targetNewLineType)
{
	if (input.empty()) return L"";
	if (targetNewLineType == NewLineType::None) return wstring(input);

	wstring result;
	// Pre-calculate capacity to avoid reallocations. Worst case CRLF: 2x.
	result.reserve(input.size() * (targetNewLineType == NewLineType::CRLF ? 2 : 1));

	for (size_t index = 0; index < input.size(); ++index)
	{
		wchar_t currentChar = input[index];
		bool isNewline = false;

		if (currentChar == L'\r')
		{
			isNewline = true;
			if (index + 1 < input.size() && input[index + 1] == L'\n')
			{
				++index; // Skip the \n part of \r\n
			}
		}
		else if (currentChar == L'\n')
		{
			isNewline = true;
		}

		if (isNewline)
		{
			switch (targetNewLineType)
			{
			case NewLineType::CRLF:
				result.push_back(L'\r');
				result.push_back(L'\n');
				break;
			case NewLineType::CR:
				result.push_back(L'\r');
				break;
			case NewLineType::LF:
				result.push_back(L'\n');
				break;
			case NewLineType::Remove:
			case NewLineType::None:
				// Remove appends no newline; None never reaches this point (early return above).
				break;
			}
		}
		else
		{
			result.push_back(currentChar);
		}
	}

	return result;
}

#pragma endregion // 6. Public Methods