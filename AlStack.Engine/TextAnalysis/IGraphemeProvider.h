#pragma once

// 1. Standard Library Includes
#include <vector>
#include <string>
#include <string_view>

namespace AlStack
{
	namespace Engine
	{
		namespace Document
		{
			/// <summary>
			/// Defines the strict contract for a provider that resolves physical Unicode grapheme cluster boundaries within a logical string.
			/// Essential for ensuring UI operations (like caret navigation or backspace deletion) do not arbitrarily split surrogate pairs, combined emojis, or complex ligatures.
			/// </summary>
			class IGraphemeProvider
			{
			public:
				// ==========================================
				// 1. Lifecycle
				// ==========================================

				/// <summary>
				/// Virtual destructor ensuring proper deterministic cleanup of any derived implementation.
				/// </summary>
				virtual ~IGraphemeProvider() = default;

				// ==========================================
				// 2. Interface Methods
				// ==========================================

				/// <summary>
				/// Computes the zero-based character indices representing the boundaries of all grapheme clusters in the provided text.
				/// Implementations must guarantee that the output vector includes both the absolute beginning (0) and the absolute end (text.length()) indices.
				/// </summary>
				/// <param name="text">The string to analyze for grapheme boundaries.</param>
				/// <param name="outBoundaries">The vector populated with acceptable caret indices.</param>
				virtual void GetGraphemeBoundaries(std::wstring_view text, std::vector<size_t>& outBoundaries) = 0;
			};
		}
	}
}