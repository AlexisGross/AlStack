#pragma once

// 1. Standard Library Includes
#include <cstddef>
#include <string>
#include <string_view>

// 2. Platform Includes

// 3. Project Includes
#include "TextProcessing/Internal/FormattedArg.h"

// 4. Forward Declarations

namespace AlStack::Text::Native
{
	/// <summary>
	/// High-performance, two-pass composite string formatter with a single heap allocation.
	/// </summary>
	class StringFormatter
	{
		// ==========================================
		// 6. Public Methods
		// ==========================================
		#pragma region 6. Public Methods
	public:

		/// <summary>
		/// Formats a composite format string using the provided arguments in O(N) time with a single heap allocation.
		/// </summary>
		/// <typeparam name="CharT">Character type (<c>char</c> or <c>wchar_t</c>).</typeparam>
		/// <typeparam name="Args">Variadic argument types convertible to <see cref="AlStack::Text::Native::Internal::FormattedArg{CharT}"/>.</typeparam>
		/// <param name="formatString">Composite format string containing indexed placeholders (e.g., <c>"{0}"</c>) and escaped braces (<c>"{{"</c>, <c>"}}"</c>).</param>
		/// <param name="args">Arguments to substitute into the format string.</param>
		/// <returns>The formatted string.</returns>
		/// <exception cref="std::invalid_argument">Thrown when <paramref name="formatString"/> contains unbalanced or unescaped braces.</exception>
		/// <exception cref="std::out_of_range">Thrown when a placeholder index exceeds the number of supplied arguments.</exception>
		template <typename CharT, typename... Args>
		[[nodiscard]] static std::basic_string<CharT> Format(std::basic_string_view<CharT> formatString, const Args&... args)
		{
			if constexpr (sizeof...(args) == 0)
			{
				return FormatImpl<CharT>(formatString, nullptr, 0);
			}
			else
			{
				const AlStack::Text::Native::Internal::FormattedArg<CharT> formattedArgs[] = { AlStack::Text::Native::Internal::FormattedArg<CharT>(args)... };
				return FormatImpl<CharT>(formatString, formattedArgs, sizeof...(args));
			}
		}

		#pragma endregion // 6. Public Methods

		// ==========================================
		// 11. Private Methods
		// ==========================================
		#pragma region 11. Private Methods
	private:

		/// <summary>
		/// Executes the two-pass formatting algorithm: Pass 1 computes exact output length; Pass 2 writes into a pre-reserved buffer.
		/// </summary>
		/// <typeparam name="CharT">Character type (<c>char</c> or <c>wchar_t</c>).</typeparam>
		/// <param name="formatString">Composite format string.</param>
		/// <param name="args">Pointer to an array of stack-allocated formatted arguments, or <c>nullptr</c> when <paramref name="argCount"/> is 0.</param>
		/// <param name="argCount">Number of elements in <paramref name="args"/>.</param>
		/// <returns>The formatted string.</returns>
		/// <exception cref="std::invalid_argument">Thrown on unbalanced or unescaped braces.</exception>
		/// <exception cref="std::out_of_range">Thrown when a placeholder index is out of bounds.</exception>
		template <typename CharT>
		static std::basic_string<CharT> FormatImpl(std::basic_string_view<CharT> formatString, const AlStack::Text::Native::Internal::FormattedArg<CharT>* args, size_t argCount);

		#pragma endregion // 11. Private Methods
	};
}