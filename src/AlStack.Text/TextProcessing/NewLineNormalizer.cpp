// 1. Standard Library Includes
#include "pch.h"

// 1. Related Header
#include "NewLineNormalizer.h"

// 2. Standard Library Includes
#include <TextProcessing/NewLineNormalizer.h>
#include <string>
#include <string_view>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text;
using namespace Platform;
using namespace std;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

NewLineNormalizer::NewLineNormalizer()
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

String^ NewLineNormalizer::Normalize(String^ text, NewLineType destinationNewLine)
{
	if (text == nullptr || text->IsEmpty() || destinationNewLine == NewLineType::None)
	{
		return text;
	}

	::Native::NewLineType nativeType = ::Native::NewLineType::None;
	switch (destinationNewLine)
	{
	case NewLineType::CRLF:
		nativeType = ::Native::NewLineType::CRLF;
		break;
	case NewLineType::CR:
		nativeType = ::Native::NewLineType::CR;
		break;
	case NewLineType::LF:
		nativeType = ::Native::NewLineType::LF;
		break;
	case NewLineType::Remove:
		nativeType = ::Native::NewLineType::Remove;
		break;
	default:
		return text;
	}

	const wstring_view inputView(text->Data(), text->Length());
	const wstring normalized = ::Native::NewLineNormalizer::NormalizeNewLines(inputView, nativeType);
	return ref new String(normalized.data(), static_cast<unsigned int>(normalized.length()));
}

#pragma endregion // 6. Public Methods