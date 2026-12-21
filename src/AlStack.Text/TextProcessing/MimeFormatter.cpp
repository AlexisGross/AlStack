#include "pch.h"

// 1. Related Header
#include "MimeFormatter.h"

// 2. Standard Library Includes
#include <TextProcessing/MimeFormatter.h>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text;
using namespace Platform;
using namespace std;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

String^ MimeFormatter::SplitInChunks(String^ text, int chunkSize)
{
	if (text == nullptr || text->IsEmpty() || chunkSize <= 0)
	{
		return text;
	}

	wstring_view nativeText(text->Data(), text->Length());
	wstring splitNative = ::Native::MimeFormatter::SplitInChunks(nativeText, chunkSize);

	return ref new String(splitNative.c_str(), (unsigned int)splitNative.length());
}

#pragma endregion // 6. Public Methods