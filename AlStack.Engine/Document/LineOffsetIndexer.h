#pragma once

// 1. Standard Library Includes
#include <cstddef>
#include <vector>

namespace AlStack
{
	namespace Engine
	{
		namespace Document
		{
			/// <summary>
			/// Manages a high-performance cumulative length tree used to map discrete line indices to absolute, contiguous one-dimensional character offsets.
			/// Essential for interacting with APIs like the Windows Text Services Framework (TSF) that do not understand multi-line structures.
			/// </summary>
			class LineOffsetIndexer
			{
				// ==========================================
				// 1. Lifecycle
				// ==========================================
#pragma region 1. Lifecycle

			public:
				
				/// <summary>
				/// Initializes a new instance of the LineOffsetIndexer class, preparing the underlying structure for layout tracking.
				/// </summary>
				LineOffsetIndexer();

#pragma endregion

				// ==========================================
				// 2. Initialization & Rebuilding
				// ==========================================
#pragma region 2. Initialization & Rebuilding

				/// <summary>
				/// Pre-allocates internal structures to accommodate a specific number of lines, assuming an initial length of zero for each.
				/// </summary>
				/// <param name="totalLineCount">The number of lines to track.</param>
				void Initialize(size_t totalLineCount);

				/// <summary>
				/// Completely rebuilds the internal Binary Indexed Tree (Fenwick tree) using a contiguous array of line lengths.
				/// This guarantees mathematically optimal initialization for subsequent offset mapping operations.
				/// </summary>
				/// <param name="lineLengths">A vector containing the individual character length of every line in the document.</param>
				/// <param name="newlineCharacterLength">The constant length of the newline sequence (defaults to 2 for \r\n).</param>
				void RebuildFromLengths(const std::vector<size_t>& lineLengths, size_t newlineCharacterLength = 2);

#pragma endregion

				// ==========================================
				// 3. Offset Mutations
				// ==========================================
#pragma region 3. Offset Mutations

				/// <summary>
				/// Computes and applies a length delta into the tracking tree, mathematically shifting the absolute character offsets of all subsequent lines.
				/// Intended to be invoked immediately after a text insertion or deletion operation in the underlying buffer.
				/// </summary>
				/// <param name="targetLineIndex">The index of the line whose length changed.</param>
				/// <param name="characterDelta">The positive or negative change in character length.</param>
				void AddLengthDelta(size_t targetLineIndex, ptrdiff_t characterDelta);

#pragma endregion

				// ==========================================
				// 4. Queries
				// ==========================================
#pragma region 4. Queries

				/// <summary>
				/// Resolves the absolute, zero-based character offset of the very first character of the specified line.
				/// This operation computes the prefix sum derived from the Fenwick tree.
				/// </summary>
				/// <param name="targetLineIndex">The target line index to query.</param>
				/// <returns>The absolute character offset from the beginning of the document.</returns>
				/// <exception cref="std::out_of_range">Thrown if the index exceeds the tracked line count.</exception>
				[[nodiscard]] size_t GetAbsoluteOffset(size_t targetLineIndex) const;

				/// <summary>
				/// Performs an optimized binary-lifting search across the Fenwick tree to resolve which logical line index contains the specified absolute character offset.
				/// </summary>
				/// <param name="targetCharacterOffset">The absolute character offset to locate.</param>
				/// <returns>The zero-based index of the line containing the offset.</returns>
				[[nodiscard]] size_t GetLineIndexFromOffset(size_t targetCharacterOffset) const;

#pragma endregion

				// ==========================================
				// 5. Private Fields
				// ==========================================
#pragma region 5. Private Fields

			private:
				
				/// <summary>
				/// A 1-indexed vector acting as a Binary Indexed Tree (Fenwick Tree). It stores partial sums of line lengths to allow logarithmic prefix queries and updates.
				/// </summary>
				std::vector<size_t> _cumulativeLengthTree;

#pragma endregion
			};
		}
	}
}