#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			namespace Internal
			{
				/// <summary>
				/// Non-owning, stack-allocated view of one composite-format argument. Numeric and Boolean values are rendered into an inline buffer, so no heap allocation occurs.
				/// </summary>
				/// <remarks>
				/// Lifetime: string arguments are referenced, not copied, so the wrapper must not outlive the argument it views. Instances are intended to exist only as
				/// temporaries inside <see cref="AlStack::Text::Native::StringFormatter::Format"/>. Copy and move operations are deleted because a numeric
				/// instance's <see cref="view"/> points into its own <see cref="stack_buffer"/>, so a copy would dangle once the source is destroyed.
				/// C++17 guaranteed copy elision still allows initialization from prvalues (for example, an array of temporaries).
				/// </remarks>
				/// <typeparam name="CharT">Character type (<c>char</c> or <c>wchar_t</c>).</typeparam>
				template <typename CharT>
				struct FormattedArg
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:

					/// <summary>
					/// Non-owning view over the formatted character sequence.
					/// </summary>
					std::basic_string_view<CharT> view;

					/// <summary>
					/// Fixed-size stack buffer used for numeric-to-string conversions without heap allocation.
					/// </summary>
					CharT stack_buffer[64]{};

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a null-terminated C-string.
					/// </summary>
					/// <param name="value">Pointer to a null-terminated string, or <c>nullptr</c> (formatted as <c>"null"</c>).</param>
					FormattedArg(const CharT* value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a string view.
					/// </summary>
					/// <param name="value">Non-owning view of the argument string.</param>
					FormattedArg(std::basic_string_view<CharT> value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a standard string.
					/// </summary>
					/// <param name="value">Reference to the argument string.</param>
					FormattedArg(const std::basic_string<CharT>& value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a signed 32-bit integer.
					/// </summary>
					/// <param name="value">The integer value to format.</param>
					FormattedArg(int value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from an unsigned 32-bit integer.
					/// </summary>
					/// <param name="value">The unsigned integer value to format.</param>
					FormattedArg(unsigned int value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a signed 64-bit integer.
					/// </summary>
					/// <param name="value">The 64-bit integer value to format.</param>
					FormattedArg(long long value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from an unsigned 64-bit integer.
					/// </summary>
					/// <param name="value">The unsigned 64-bit integer value to format.</param>
					FormattedArg(unsigned long long value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a double-precision floating-point value.
					/// </summary>
					/// <param name="value">The floating-point value to format using general format (<c>%g</c>).</param>
					FormattedArg(double value) noexcept;

					/// <summary>
					/// Initializes a <see cref="FormattedArg"/> from a boolean value.
					/// </summary>
					/// <param name="value">The boolean value (<c>"true"</c> or <c>"false"</c>).</param>
					FormattedArg(bool value) noexcept;

					/// <summary>Copying is disabled: the copy's view could point into the source's inline buffer.</summary>
					FormattedArg(const FormattedArg&) = delete;

					/// <summary>Moving is disabled for the same reason as copying.</summary>
					FormattedArg(FormattedArg&&) = delete;

					/// <summary>Copy assignment is disabled: the target's view could point into the source's inline buffer.</summary>
					FormattedArg& operator=(const FormattedArg&) = delete;

					/// <summary>Move assignment is disabled for the same reason as copy assignment.</summary>
					FormattedArg& operator=(FormattedArg&&) = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods

				private:
					/// <summary>
					/// Formats an integral value into <see cref="stack_buffer"/> and updates <see cref="view"/>.
					/// </summary>
					/// <typeparam name="T">Integral type.</typeparam>
					/// <param name="value">The integral value to format.</param>
					/// <param name="narrowFormat">Printf format specifier for <c>char</c>.</param>
					/// <param name="wideFormat">Swprintf format specifier for <c>wchar_t</c>.</param>
					template <typename T>
					void FormatInt(T value, const char* narrowFormat, const wchar_t* wideFormat) noexcept;

#pragma endregion // 11. Private Methods
				};
			}
		}
	}
}