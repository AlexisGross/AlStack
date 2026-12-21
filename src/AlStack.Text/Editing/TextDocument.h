#pragma once

// 1. Standard Library Includes
#include <memory>

// 2. Platform Includes

// 3. Project Includes
#include "Editing/ITextShapingProvider.h"

// 4. Forward Declarations
// Forward declarations for the native engine internals owned by this document.
namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			class TextModel;
			class EditorState;
			class IGraphemeProvider;

			namespace Internal
			{
				class LineOffsetIndexer;
			}
		}
	}
}

namespace AlStack
{
	namespace Text
	{
		/// <summary>
		/// Value type describing the measurable side effects of a document mutation.
		/// Provides every datum required by presentation layers to perform surgical layout invalidations and to notify text services.
		/// </summary>
		public value struct TextEditResult
		{
			/// <summary>The absolute character offset where the mutation began (pre-mutation coordinate).</summary>
			int64 StartOffset;
			/// <summary>The total number of characters removed by the mutation.</summary>
			int64 RemovedCharacters;
			/// <summary>The number of logical lines eliminated by the mutation.</summary>
			uint32 LinesRemoved;
			/// <summary>The number of logical lines injected by the mutation.</summary>
			uint32 LinesAdded;
		};

		/// <summary>
		/// Value type describing the normalized, strictly ordered boundaries of a text selection.
		/// </summary>
		public value struct DocumentSelection
		{
			/// <summary>Indicates whether an active selection spanning one or more characters exists.</summary>
			bool IsActive;
			/// <summary>The top-most line index of the selection.</summary>
			uint32 StartLine;
			/// <summary>The left-most character index on the start line.</summary>
			uint32 StartCharacter;
			/// <summary>The bottom-most line index of the selection.</summary>
			uint32 EndLine;
			/// <summary>The right-most character index on the end line.</summary>
			uint32 EndCharacter;
		};

		/// <summary>
		/// Value type representing a half-open character range within a single line.
		/// </summary>
		public value struct TextRange
		{
			/// <summary>The zero-based index of the first character in the range.</summary>
			uint32 StartIndex;
			/// <summary>The zero-based index immediately after the last character in the range.</summary>
			uint32 EndIndex;
		};

		/// <summary>
		/// Represents the headless editing core of the AlStack text stack.
		/// Owns the document buffer, caret/selection state, and absolute offset indexing, exposing them through a runtime-callable API that is fully independent of any UI framework.
		/// Presentation layers consume this type as the single entry point into the native text engine.
		/// </summary>
		[Windows::Foundation::Metadata::WebHostHidden]
		public ref class TextDocument sealed
		{
			// ==========================================
			// 3. Fields
			// ==========================================
#pragma region 3. Fields
		private:

			/// <summary>The underlying data model containing the raw text content.</summary>
			std::unique_ptr<AlStack::Text::Native::TextModel> _textModel;

			/// <summary>The state tracker managing selection boundaries and caret position.</summary>
			std::unique_ptr<AlStack::Text::Native::EditorState> _editorState;

			/// <summary>The indexer mapping absolute character offsets to logical line coordinates.</summary>
			std::unique_ptr<AlStack::Text::Native::Internal::LineOffsetIndexer> _offsetIndexer;

			/// <summary>The native bridge bound to the engine's grapheme provider injection point. Defined in the implementation file.</summary>
			std::unique_ptr<AlStack::Text::Native::IGraphemeProvider> _graphemeBridge;

			/// <summary>The externally supplied shaping provider for complex-script analysis.</summary>
			ITextShapingProvider^ _shapingProvider;

#pragma endregion // 3. Fields

			// ==========================================
			// 4. Lifecycle
			// ==========================================
#pragma region 4. Lifecycle

		public:

			/// <summary>
			/// Initializes a new instance of the TextDocument class.
			/// The document is deterministically initialized with a single empty line, the caret at origin, and no active selection.
			/// </summary>
			TextDocument();

			/// <summary>
			/// Finalizes the document instance, releasing all native engine resources deterministically.
			/// </summary>
			virtual ~TextDocument();

#pragma endregion // 4. Lifecycle

			// ==========================================
			// 6. Public Methods
			// ==========================================
#pragma region 6. Public Methods
		public:

			/// <summary>Retrieves the total aggregate character length of the entire document, including newline sequences.</summary>
			/// <returns>The character length.</returns>
			uint64 GetLength();

			/// <summary>Retrieves the total count of logical lines. A document strictly contains at least one line.</summary>
			/// <returns>The total line count.</returns>
			/// <exception cref="Platform::OutOfBoundsException">Thrown if the line count exceeds <c>UINT32_MAX</c>.</exception>
			uint32 GetLineCount();

			/// <summary>Retrieves the text content of a specific logical line, excluding its trailing newline sequence.</summary>
			/// <param name="lineIndex">The zero-based index of the line.</param>
			/// <returns>The line's text content.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="lineIndex"/> is not less than the line count.</exception>
			Platform::String^ GetLineText(uint32 lineIndex);

			/// <summary>Retrieves the character length of a specific logical line, excluding its trailing newline sequence.</summary>
			/// <param name="lineIndex">The zero-based index of the line.</param>
			/// <returns>The line's character length.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="lineIndex"/> is not less than the line count.</exception>
			/// <exception cref="Platform::OutOfBoundsException">Thrown if the line length exceeds <c>UINT32_MAX</c>.</exception>
			uint32 GetLineLength(uint32 lineIndex);

			/// <summary>Retrieves a bounded slice of the document addressed by absolute character offsets, reconstructing newline sequences across lines.</summary>
			/// <param name="startOffset">The absolute starting character index.</param>
			/// <param name="length">The number of characters to retrieve.</param>
			/// <returns>The requested text slice, truncated at the end of the document.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="startOffset"/> is negative or beyond the end of the document.</exception>
			Platform::String^ GetTextRange(int startOffset, int length);

			/// <summary>Retrieves the currently selected text, joining multi-line selections with carriage return + line feed sequences.</summary>
			/// <returns>The selected text, or an empty string when no selection is active.</returns>
			Platform::String^ GetSelectedText();

			/// <summary>Wipes the entire document and replaces it with the provided payload, resetting caret and selection state.</summary>
			/// <param name="text">The complete text payload.</param>
			void SetText(Platform::String^ text);

			/// <summary>
			/// Inserts raw text at the active caret position, deterministically replacing any currently selected text.
			/// The caret is positioned at the end of the inserted payload.
			/// </summary>
			/// <param name="text">The text to insert. Newline sequences split the buffer into additional lines.</param>
			/// <returns>A descriptor of the mutation's measurable side effects.</returns>
			TextEditResult InsertAtCaret(Platform::String^ text);

			/// <summary>Deletes the currently selected text and collapses the caret at the deletion origin.</summary>
			/// <returns>A descriptor of the mutation's measurable side effects.</returns>
			TextEditResult DeleteSelection();

			/// <summary>Determines whether there is currently an active text selection spanning one or more characters.</summary>
			/// <returns>True if text is selected; otherwise, false.</returns>
			bool HasSelection();

			/// <summary>Retrieves the normalized, strictly ordered boundaries of the current selection.</summary>
			/// <returns>The selection descriptor.</returns>
			DocumentSelection GetSelection();

			/// <summary>Clears the active text selection, collapsing the selection anchor to the current caret position.</summary>
			void ClearSelection();

			/// <summary>Selects the entire contents of the document.</summary>
			void SelectAll();

			/// <summary>Explicitly sets the anchor point where a text selection begins.</summary>
			/// <param name="lineIndex">The line index for the selection anchor.</param>
			/// <param name="characterIndex">The character index for the selection anchor.</param>
			void SetSelectionAnchor(uint32 lineIndex, uint32 characterIndex);

			/// <summary>Explicitly sets the terminus point where a text selection ends.</summary>
			/// <param name="lineIndex">The line index for the selection terminus.</param>
			/// <param name="characterIndex">The character index for the selection terminus.</param>
			void SetSelectionExtent(uint32 lineIndex, uint32 characterIndex);

			/// <summary>Gets the start and end absolute character offsets of the current selection, or of the collapsed caret.</summary>
			/// <param name="startOffset">Pointer to an integer that receives the start offset.</param>
			/// <param name="endOffset">Pointer to an integer that receives the end offset.</param>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if either output pointer is null.</exception>
			/// <exception cref="Platform::OutOfBoundsException">Thrown if an offset exceeds <c>INT32_MAX</c>.</exception>
			void GetSelectionRange(int* startOffset, int* endOffset);

			/// <summary>Sets the current selection to the specified absolute character coordinates.</summary>
			/// <param name="startOffset">The absolute starting character index.</param>
			/// <param name="endOffset">The absolute ending character index.</param>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if an offset is negative, if <paramref name="startOffset"/> is greater than <paramref name="endOffset"/>, or if <paramref name="endOffset"/> exceeds the document length.</exception>
			void SetSelectionRange(int startOffset, int endOffset);

			/// <summary>Gets the zero-based line index of the caret.</summary>
			property uint32 CaretLine { uint32 get(); }

			/// <summary>Gets the zero-based character index immediately following the caret within its line.</summary>
			property uint32 CaretCharacter { uint32 get(); }

			/// <summary>Forcibly repositions the caret to absolute logical coordinates, bypassing grapheme boundary checks.</summary>
			/// <remarks>Coordinates beyond the document are clamped to the last line and to the end of the target line.</remarks>
			/// <param name="lineIndex">The target zero-based line index.</param>
			/// <param name="characterIndex">The target zero-based character index.</param>
			void SetCaretPosition(uint32 lineIndex, uint32 characterIndex);

			/// <summary>Translates the caret by relative delta coordinates, adhering to Unicode grapheme cluster constraints.</summary>
			/// <param name="lineDelta">Number of lines to move (positive for down, negative for up).</param>
			/// <param name="characterDelta">Number of characters to move (positive for right, negative for left).</param>
			/// <param name="extendSelection">True to extend the selection; false to collapse it.</param>
			void MoveCaret(int64 lineDelta, int64 characterDelta, bool extendSelection);

			/// <summary>Navigates the caret to the nearest word boundary in the specified direction.</summary>
			/// <param name="movingForward">True to move to the next word; false to move to the previous word.</param>
			/// <param name="extendSelection">True to extend the selection; false to collapse it.</param>
			void MoveCaretWord(bool movingForward, bool extendSelection);

			/// <summary>Moves the caret to the very beginning of the current line.</summary>
			/// <param name="extendSelection">True to extend the selection; false to collapse it.</param>
			void MoveToLineStart(bool extendSelection);

			/// <summary>Moves the caret to the very end of the current line, after the last character.</summary>
			/// <param name="extendSelection">True to extend the selection; false to collapse it.</param>
			void MoveToLineEnd(bool extendSelection);

			/// <summary>
			/// Resolves the full-word character range surrounding a position within a line, commonly utilized for double-click word selection.
			/// </summary>
			/// <param name="lineIndex">The zero-based line index to analyze.</param>
			/// <param name="characterIndex">The approximate character index within the line.</param>
			/// <returns>The half-open character range of the encompassing word.</returns>
			TextRange GetWordSelectionRange(uint32 lineIndex, uint32 characterIndex);

			/// <summary>Rounds a character index upward to the next valid grapheme cluster boundary, preventing cursor splitting.</summary>
			/// <param name="lineIndex">The zero-based line index to analyze.</param>
			/// <param name="characterIndex">The raw character index to snap.</param>
			/// <returns>The nearest acceptable caret index at or after the provided position.</returns>
			uint32 SnapToGraphemeBoundary(uint32 lineIndex, uint32 characterIndex);

			/// <summary>Resolves the absolute character offset of the first character of the specified line.</summary>
			/// <param name="lineIndex">The target line index.</param>
			/// <returns>The absolute character offset from the beginning of the document.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="lineIndex"/> is not less than the line count.</exception>
			uint64 GetAbsoluteOffset(uint32 lineIndex);

			/// <summary>Resolves which logical line contains the specified absolute character offset.</summary>
			/// <param name="offset">The absolute character offset to locate.</param>
			/// <returns>The zero-based index of the containing line.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="offset"/> is beyond the end of the document.</exception>
			/// <exception cref="Platform::OutOfBoundsException">Thrown if the line index exceeds <c>UINT32_MAX</c>.</exception>
			uint32 GetLineFromOffset(uint64 offset);

			/// <summary>
			/// Injects an external shaping source used to resolve complex-script grapheme clusters.
			/// When absent, complex scripts fall back to algorithmic boundary analysis.
			/// </summary>
			/// <param name="provider">The shaping provider implementation, or null to detach.</param>
			void SetShapingProvider(ITextShapingProvider^ provider);

#pragma endregion // 6. Public Methods

			// ==========================================
			// 10. Internal Methods
			// ==========================================
#pragma region 10. Internal Methods
		internal:

			/// <summary>Retrieves the externally supplied shaping provider for the native grapheme bridge.</summary>
			/// <returns>The current shaping provider, or null when absent.</returns>
			ITextShapingProvider^ GetShapingProvider();

#pragma endregion // 10. Internal Methods

			// ==========================================
			// 11. Private Methods
			// ==========================================
#pragma region 11. Private Methods
		private:

			/// <summary>Rebuilds the absolute offset index from the current line lengths.</summary>
			void RebuildOffsetIndex();

			/// <summary>Applies an incremental length correction to the offset index for a modified line.</summary>
			/// <param name="lineIndex">The zero-based index of the modified line.</param>
			/// <param name="oldLength">The logical length of the line before the mutation.</param>
			/// <param name="newLength">The logical length of the line after the mutation.</param>
			void ApplyLineLengthDelta(size_t lineIndex, ptrdiff_t oldLength, ptrdiff_t newLength);

			/// <summary>Erases a contiguous span of text and updates all dependent state atomically.</summary>
			/// <param name="startLine">The line index where the deletion begins.</param>
			/// <param name="startChar">The character index where the deletion begins.</param>
			/// <param name="endLine">The line index where the deletion ends.</param>
			/// <param name="endChar">The exclusive character index where the deletion ends.</param>
			/// <returns>A descriptor of the mutation's measurable side effects.</returns>
			TextEditResult DeleteRangeInternal(size_t startLine, size_t startChar, size_t endLine, size_t endChar);

			/// <summary>Validates that a line index addresses an existing line.</summary>
			/// <param name="lineIndex">The zero-based line index to validate.</param>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="lineIndex"/> is not less than the line count.</exception>
			void ValidateLineIndex(uint32 lineIndex);

#pragma endregion // 11. Private Methods
		};
	}
}