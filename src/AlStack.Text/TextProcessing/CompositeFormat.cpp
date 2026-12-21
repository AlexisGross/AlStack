#include "pch.h"

// 1. Related Header
#include "CompositeFormat.h"

// 2. Standard Library Includes
#include <stdexcept>
#include <string>
#include <vector>

// 3. Platform Includes
#include <windows.h>

// 4. Project Includes
#include "Localization/LocalizationHelper.h"
#include "TextProcessing/StringFormatter.h"

using namespace AlStack::Shared;
using namespace AlStack::Text;
using namespace Platform;
using namespace std;

namespace
{
	/// <summary>Fully qualified resource map of this component's localized strings.</summary>
	constexpr const wchar_t* ResourceMapName = L"AlStack.Text/Resources";

	/// <summary>Resolves a localized error message of this component.</summary>
	/// <param name="resourceKey">The resource key (for example, <c>L"ErrFormatNull/Text"</c>).</param>
	/// <returns>The localized message.</returns>
	String^ GetErrorMessage(const wchar_t* resourceKey)
	{
		return ::Internal::LocalizationHelper::GetString(ResourceMapName, resourceKey);
	}

	/// <summary>Rethrows a native formatting failure as a WinRT exception that carries the engine's diagnostic message.</summary>
	/// <param name="nativeException">The exception raised by the native formatter.</param>
	/// <exception cref="Platform::InvalidArgumentException">Always thrown.</exception>
	[[noreturn]] void ThrowFormatException(const exception& nativeException)
	{
		const char* narrowMessage = nativeException.what();
		const int wideLength = MultiByteToWideChar(CP_UTF8, 0, narrowMessage, -1, nullptr, 0);
		wstring wideMessage(wideLength > 0 ? static_cast<size_t>(wideLength) : 0, L'\0');
		if (wideLength > 0)
		{
			MultiByteToWideChar(CP_UTF8, 0, narrowMessage, -1, &wideMessage[0], wideLength);
			wideMessage.pop_back(); // Drop the terminator written by MultiByteToWideChar.
		}
		throw ref new InvalidArgumentException(ref new String(wideMessage.c_str(), static_cast<unsigned int>(wideMessage.length())));
	}

	/// <summary>Creates a non-owning view over a WinRT string.</summary>
	/// <param name="text">The string, or null.</param>
	/// <returns>A view of the characters, or an empty view when <paramref name="text"/> is null.</returns>
	inline wstring_view ToView(String^ text)
	{
		return text ? wstring_view(text->Data(), text->Length()) : wstring_view();
	}

	/// <summary>Gets the null-terminated character buffer of a WinRT string.</summary>
	/// <param name="text">The string, or null.</param>
	/// <returns>The buffer, or null when <paramref name="text"/> is null.</returns>
	inline const wchar_t* ToCStr(String^ text)
	{
		return text ? text->Data() : nullptr;
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

String^ CompositeFormat::Format(String^ format)
{
	if (format == nullptr)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrFormatNull/Text"));
	}

	try
	{
		wstring result = ::Native::StringFormatter::Format(ToView(format));
		return ref new String(result.c_str(), static_cast<unsigned int>(result.length()));
	}
	catch (const exception& nativeException)
	{
		ThrowFormatException(nativeException);
	}
}

String^ CompositeFormat::Format(String^ format, String^ arg0)
{
	if (format == nullptr)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrFormatNull/Text"));
	}

	try
	{
		wstring result = ::Native::StringFormatter::Format(ToView(format), ToCStr(arg0));
		return ref new String(result.c_str(), static_cast<unsigned int>(result.length()));
	}
	catch (const exception& nativeException)
	{
		ThrowFormatException(nativeException);
	}
}

String^ CompositeFormat::Format(String^ format, String^ arg0, String^ arg1)
{
	if (format == nullptr)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrFormatNull/Text"));
	}

	try
	{
		wstring result = ::Native::StringFormatter::Format(ToView(format), ToCStr(arg0), ToCStr(arg1));
		return ref new String(result.c_str(), static_cast<unsigned int>(result.length()));
	}
	catch (const exception& nativeException)
	{
		ThrowFormatException(nativeException);
	}
}

String^ CompositeFormat::Format(String^ format, String^ arg0, String^ arg1, String^ arg2)
{
	if (format == nullptr)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrFormatNull/Text"));
	}

	try
	{
		wstring result = ::Native::StringFormatter::Format(ToView(format), ToCStr(arg0), ToCStr(arg1), ToCStr(arg2));
		return ref new String(result.c_str(), static_cast<unsigned int>(result.length()));
	}
	catch (const exception& nativeException)
	{
		ThrowFormatException(nativeException);
	}
}

String^ CompositeFormat::Format(String^ format, const Array<String^>^ args)
{
	if (format == nullptr)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrFormatNull/Text"));
	}

	try
	{
		if (args == nullptr || args->Length == 0)
		{
			wstring result = ::Native::StringFormatter::Format(ToView(format));
			return ref new String(result.c_str(), static_cast<unsigned int>(result.length()));
		}

		// Build array of const wchar_t* for the native formatter
		vector<const wchar_t*> nativeArgs;
		nativeArgs.reserve(args->Length);
		for (unsigned int argIndex = 0; argIndex < args->Length; ++argIndex)
		{
			nativeArgs.push_back(ToCStr(args[argIndex]));
		}

		// Dispatch based on argument count (up to 10 for practical purposes)
		wstring result;
		switch (args->Length)
		{
		case 1: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0]); break;
		case 2: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1]); break;
		case 3: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2]); break;
		case 4: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3]); break;
		case 5: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3], nativeArgs[4]); break;
		case 6: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3], nativeArgs[4], nativeArgs[5]); break;
		case 7: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3], nativeArgs[4], nativeArgs[5], nativeArgs[6]); break;
		case 8: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3], nativeArgs[4], nativeArgs[5], nativeArgs[6], nativeArgs[7]); break;
		case 9: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3], nativeArgs[4], nativeArgs[5], nativeArgs[6], nativeArgs[7], nativeArgs[8]); break;
		case 10: result = ::Native::StringFormatter::Format(ToView(format), nativeArgs[0], nativeArgs[1], nativeArgs[2], nativeArgs[3], nativeArgs[4], nativeArgs[5], nativeArgs[6], nativeArgs[7], nativeArgs[8], nativeArgs[9]); break;
		default:
			// The native formatter is a variadic template, so the argument count must be dispatched statically.
			throw ref new InvalidArgumentException(GetErrorMessage(L"ErrTooManyFormatArguments/Text"));
		}

		return ref new String(result.c_str(), static_cast<unsigned int>(result.length()));
	}
	catch (const exception& nativeException)
	{
		ThrowFormatException(nativeException);
	}
}

#pragma endregion // 6. Public Methods