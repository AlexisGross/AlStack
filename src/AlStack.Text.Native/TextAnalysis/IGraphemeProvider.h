#pragma once

// 1. Standard Library Includes
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			/// <summary>
			/// Defines the strict contract for a provider that resolves physical Unicode grapheme cluster boundaries within a logical string.
			/// Essential for ensuring UI operations (like caret navigation or backspace deletion) do not arbitrarily split surrogate pairs, combined emojis, or complex ligatures.
			/// </summary>
			class IGraphemeProvider
			{

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle

			public:

				/// <summary>
				/// Destroys the provider through a pointer to the interface, guaranteeing that the destructor of the derived implementation runs.
				/// </summary>
				virtual ~IGraphemeProvider() = default;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods

			public:

				/// <summary>
				/// Computes the zero-based UTF-16 indices of every grapheme cluster boundary in <paramref name="text"/>.
				/// </summary>
				/// <param name="text">The single logical line to analyze. It contains no newline characters.</param>
				/// <param name="outBoundaries">
				/// Receives the boundaries. Implementations must replace its previous contents and produce a strictly ascending sequence whose first element is 0
				/// and whose last element is <c>text.length()</c> (a single 0 for empty text). Reusing the caller's capacity avoids per-call allocations.
				/// </param>
				/// <remarks>Implementations may throw only <c>std::bad_alloc</c>. Expected time: O(N) in the length of <paramref name="text"/>.</remarks>
				virtual void GetGraphemeBoundaries(std::wstring_view text, std::vector<size_t>& outBoundaries) = 0;

#pragma endregion // 6. Public Methods
			};
		}
	}
}