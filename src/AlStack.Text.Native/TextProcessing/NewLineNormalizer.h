#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>

// 2. Platform Includes

// 3. Project Includes
#include "NewLineType.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			/// <summary>
			/// Rewrites every newline sequence (CR, LF or CRLF) of a text to a single target convention using one pre-sized output allocation.
			/// </summary>
			class NewLineNormalizer
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				NewLineNormalizer() = delete;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Normalizes all newline sequences within the input wide-string view to the specified newline convention.
				/// The output capacity is reserved up front (twice the input length for CRLF, the input length otherwise), so no reallocation occurs while writing.
				/// </summary>
				/// <param name="input">The immutable wide-string slice to process.</param>
				/// <param name="targetNewLineType">The target newline delimiter format to enforce.</param>
				/// <returns>A new string in which every newline sequence equals the target convention, from which every newline sequence is removed when the target is <see cref="NewLineType::Remove"/>, or an unchanged copy of <paramref name="input"/> when the target is <see cref="NewLineType::None"/>.</returns>
				/// <exception cref="std::bad_alloc">Thrown if the output buffer cannot be allocated.</exception>
				/// <remarks>Time: O(N). Space: O(N).</remarks>
				[[nodiscard]] static std::wstring NormalizeNewLines(std::wstring_view input, AlStack::Text::Native::NewLineType targetNewLineType);

#pragma endregion // 6. Public Methods
			};
		}
	}
}