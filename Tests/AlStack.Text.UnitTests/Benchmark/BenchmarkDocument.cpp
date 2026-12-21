#include "pch.h"

// 1. Related Header
#include "Benchmark/BenchmarkDocument.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace Platform;
using namespace std;

namespace
{
	/// <summary>Content of every line, before its number.</summary>
	constexpr wchar_t LinePrefix[] = L"█ [Benchmark] 👨‍💻👍🏽(مرحبا)🛠📦🛡 日本語 💻⚙⚡👨‍👩‍👧‍👦🔌📡 | Line #";

	/// <summary>Characters reserved for each line.</summary>
	constexpr size_t ReservedLineLength = 80;
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

BenchmarkDocument::BenchmarkDocument(int lineCount)
{
	_lineStarts.reserve(static_cast<size_t>(lineCount) + 1);
	_characters.reserve(static_cast<size_t>(lineCount) * ReservedLineLength);
	for (int line = 1; line <= lineCount; ++line)
	{
		_lineStarts.push_back(static_cast<int>(_characters.size()));
		_characters += LinePrefix;
		_characters += to_wstring(line);
		_characters += L'\n';
	}
	_lineStarts.push_back(static_cast<int>(_characters.size()));
	_text = ref new String(_characters.c_str(), static_cast<unsigned int>(_characters.size()));
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

String^ BenchmarkDocument::Text() const
{
	return _text;
}

int BenchmarkDocument::LineCount() const
{
	return static_cast<int>(_lineStarts.size()) - 1;
}

int BenchmarkDocument::LineStart(int line) const
{
	return _lineStarts.at(static_cast<size_t>(line) - 1);
}

int BenchmarkDocument::LineEnd(int line) const
{
	return _lineStarts.at(static_cast<size_t>(line)) - 1;
}

String^ BenchmarkDocument::LineContent(int line) const
{
	const int start = LineStart(line);
	return ref new String(_characters.c_str() + start, static_cast<unsigned int>(LineEnd(line) - start));
}

#pragma endregion // 6. Public Methods