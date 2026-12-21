#include "pch.h"

// 1. Related Header
#include "MimeFormatter.h"

// 2. Standard Library Includes
#include <sstream>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::Native;
using namespace std;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

wstring MimeFormatter::SplitInChunks(std::wstring_view text, size_t chunkSize)
{
	if (text.empty() || chunkSize == 0)
	{
		return std::wstring(text);
	}
	wstringstream chunkedStream;
	size_t length = text.length();
	for (size_t index = 0; index < length; index += chunkSize)
	{
		size_t currentChunkSize = (index + chunkSize < length) ? chunkSize : (length - index);
		chunkedStream << text.substr(index, currentChunkSize);
		if (index + chunkSize < length)
		{
			chunkedStream << L"\r\n";
		}
	}
	return chunkedStream.str();
}

#pragma endregion // 6. Public Methods