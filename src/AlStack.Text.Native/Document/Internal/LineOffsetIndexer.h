#pragma once

// 1. Standard Library Includes
#include <cstddef>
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
			namespace Internal
			{
				/// <summary>
				/// Maps zero-based logical line indices to absolute, one-dimensional character offsets (and back) through a Binary Indexed Tree (Fenwick tree).
				/// Required by flat-offset consumers such as the Windows Text Services Framework (TSF), which have no notion of multi-line structure.
				/// </summary>
				/// <remarks>
				/// The physical length of every line except the last one includes the newline sequence length supplied to <see cref="RebuildFromLengths"/>.
				/// Every mutating operation either succeeds completely or throws without modifying the tree (strong exception guarantee).
				/// The type is not thread-safe; concurrent readers are safe only while no writer is active.
				/// </remarks>
				class LineOffsetIndexer
				{

					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields

				private:

					/// <summary>
					/// One-based Fenwick tree storing partial sums of physical line lengths. Element 0 is an unused sentinel; element <c>i</c> covers the
					/// lines <c>(i - lowbit(i), i]</c>. Its size is always the tracked line count plus one.
					/// </summary>
					std::vector<size_t> _cumulativeLengthTree;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle

				public:

					/// <summary>
					/// Initializes an empty indexer that tracks zero lines.
					/// </summary>
					/// <exception cref="std::bad_alloc">Thrown if the sentinel node cannot be allocated.</exception>
					LineOffsetIndexer();

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods

				public:

					/// <summary>
					/// Discards the current state and tracks <paramref name="totalLineCount"/> lines whose physical lengths are all zero.
					/// </summary>
					/// <param name="totalLineCount">The number of lines to track.</param>
					/// <exception cref="std::length_error">Thrown if <paramref name="totalLineCount"/> equals <c>SIZE_MAX</c>.</exception>
					/// <exception cref="std::bad_alloc">Thrown if the tree cannot be allocated.</exception>
					/// <remarks>Time: O(N). Space: O(N), where N is <paramref name="totalLineCount"/>.</remarks>
					void Initialize(size_t totalLineCount);

					/// <summary>
					/// Discards the current state and rebuilds the tree from the logical length of every line using the linear-time Fenwick construction.
					/// </summary>
					/// <param name="lineLengths">The logical character length of every line, excluding newline sequences.</param>
					/// <param name="newlineCharacterLength">The length of the newline sequence appended to every line except the last (2 for CRLF).</param>
					/// <exception cref="std::length_error">Thrown if the line count equals <c>SIZE_MAX</c>.</exception>
					/// <exception cref="std::overflow_error">Thrown if any physical line length or the total document length exceeds <c>SIZE_MAX</c>.</exception>
					/// <exception cref="std::bad_alloc">Thrown if the tree cannot be allocated.</exception>
					/// <remarks>Time: O(N). Space: O(N), where N is the number of lines.</remarks>
					void RebuildFromLengths(const std::vector<size_t>& lineLengths, size_t newlineCharacterLength = 2);

					/// <summary>
					/// Adds a signed length variation to one line, shifting the absolute offsets of every subsequent line.
					/// Invoke it immediately after inserting into or deleting from the corresponding line of the text buffer.
					/// </summary>
					/// <param name="targetLineIndex">The zero-based index of the line whose length changed. Must be less than the tracked line count.</param>
					/// <param name="characterDelta">The signed change in physical length.</param>
					/// <exception cref="std::out_of_range">Thrown if <paramref name="targetLineIndex"/> is not a tracked line.</exception>
					/// <exception cref="std::underflow_error">Thrown if the delta would make any cumulative offset negative.</exception>
					/// <exception cref="std::overflow_error">Thrown if the delta would make any cumulative offset exceed <c>SIZE_MAX</c>.</exception>
					/// <remarks>Time: O(log N). Space: O(1). The tree is validated before it is modified, so a throwing call leaves it unchanged.</remarks>
					void AddLengthDelta(size_t targetLineIndex, ptrdiff_t characterDelta);

					/// <summary>
					/// Returns the absolute character offset of the first character of a line, which equals the sum of the physical lengths of all preceding lines.
					/// </summary>
					/// <param name="targetLineIndex">A zero-based line index in the closed range [0, line count]. Passing the line count returns the total document length.</param>
					/// <returns>The absolute character offset measured from the beginning of the document.</returns>
					/// <exception cref="std::out_of_range">Thrown if <paramref name="targetLineIndex"/> is greater than the tracked line count.</exception>
					/// <remarks>Time: O(log N). Space: O(1).</remarks>
					[[nodiscard]] size_t GetAbsoluteOffset(size_t targetLineIndex) const;

					/// <summary>
					/// Returns the zero-based index of the line that contains an absolute character offset, using a binary-lifting descent over the tree.
					/// </summary>
					/// <param name="targetCharacterOffset">The absolute character offset to locate. Offsets at or beyond the end of the document resolve to the last line.</param>
					/// <returns>The zero-based index of the containing line, clamped to the last tracked line.</returns>
					/// <exception cref="std::logic_error">Thrown if the indexer tracks zero lines.</exception>
					/// <remarks>Time: O(log N). Space: O(1).</remarks>
					[[nodiscard]] size_t GetLineIndexFromOffset(size_t targetCharacterOffset) const;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}