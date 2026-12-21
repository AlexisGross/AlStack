#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		/// <summary>
		/// Defines the contract for an external text shaping source capable of resolving physical Unicode grapheme cluster boundaries.
		/// Implementations typically rely on a font shaping engine (e.g., DirectWrite cluster metrics) to guarantee that caret navigation
		/// and deletion operations never split surrogate pairs, combined emojis, or complex ligatures.
		/// </summary>
		public interface class ITextShapingProvider
		{
			/// <summary>
			/// Computes the zero-based character indices representing the boundaries of all grapheme clusters in the provided text.
			/// Implementations must guarantee that the returned array includes both the absolute beginning (0) and the absolute end (text length) indices, in strictly ascending order.
			/// </summary>
			/// <param name="text">The string to analyze for grapheme boundaries.</param>
			/// <returns>The ordered array of acceptable caret indices.</returns>
			Platform::Array<int>^ GetGraphemeBoundaries(Platform::String^ text);
		};
	}
}