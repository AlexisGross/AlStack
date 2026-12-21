#include "pch.h"

// 1. Related Header
#include "TextProcessing/Internal/FormattedArg.h"

// 2. Standard Library Includes
#include <cstdio>
#include <cwchar>
#include <type_traits>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Text::Native::Internal;
using namespace std;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

template <typename CharT>
FormattedArg<CharT>::FormattedArg(const CharT* value) noexcept
{
	if (value != nullptr)
	{
		view = value;
	}
	else
	{
		if constexpr (is_same_v<CharT, char>)
		{
			view = "null";
		}
		else
		{
			view = L"null";
		}
	}
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(basic_string_view<CharT> value) noexcept
	: view(value)
{
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(const basic_string<CharT>& value) noexcept
	: view(value)
{
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(int value) noexcept
{
	FormatInt(value, "%d", L"%d");
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(unsigned int value) noexcept
{
	FormatInt(value, "%u", L"%u");
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(long long value) noexcept
{
	FormatInt(value, "%lld", L"%lld");
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(unsigned long long value) noexcept
{
	FormatInt(value, "%llu", L"%llu");
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(double value) noexcept
{
	if constexpr (is_same_v<CharT, char>)
	{
		int formattedLength = snprintf(stack_buffer, 64, "%g", value);
		if (formattedLength > 0)
		{
			view = string_view(stack_buffer, static_cast<size_t>(formattedLength));
		}
	}
	else
	{
		int formattedLength = swprintf(stack_buffer, 64, L"%g", value);
		if (formattedLength > 0)
		{
			view = wstring_view(stack_buffer, static_cast<size_t>(formattedLength));
		}
	}
}

template <typename CharT>
FormattedArg<CharT>::FormattedArg(bool value) noexcept
{
	if constexpr (is_same_v<CharT, char>)
	{
		view = value ? "true" : "false";
	}
	else
	{
		view = value ? L"true" : L"false";
	}
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

template <typename CharT>
template <typename T>
void FormattedArg<CharT>::FormatInt(T value, const char* narrowFormat, const wchar_t* wideFormat) noexcept
{
	if constexpr (is_same_v<CharT, char>)
	{
		int formattedLength = snprintf(stack_buffer, 64, narrowFormat, value);
		if (formattedLength > 0)
		{
			view = string_view(stack_buffer, static_cast<size_t>(formattedLength));
		}
	}
	else
	{
		int formattedLength = swprintf(stack_buffer, 64, wideFormat, value);
		if (formattedLength > 0)
		{
			view = wstring_view(stack_buffer, static_cast<size_t>(formattedLength));
		}
	}
}

#pragma endregion // 11. Private Methods

template struct FormattedArg<char>;
template struct FormattedArg<wchar_t>;