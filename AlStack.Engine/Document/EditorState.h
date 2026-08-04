#pragma once

// 1. Standard Library Includes
#include <vector>
#include <limits>

// 2. Forward Declarations
// Forward declaration of the core TextModel class.
namespace AlStack { namespace Engine { namespace Document { class TextModel; } } }
// Forward declaration of the grapheme provider interface.
namespace AlStack { namespace Engine { namespace Document { class IGraphemeProvider; } } }

namespace AlStack
{
	namespace Engine
	{
		namespace Document
		{
			/// <summary>
			/// Maintains the volatile spatial state of the editor. This includes cursor coordinates, text selection boundaries, and grapheme context.
			/// Acts as the central authority for navigation logic, independent of the underlying text buffer or rendering pipeline.
			/// </summary>
			class EditorState
			{
				// ==========================================
				// 1. Constants
				// ==========================================
#pragma region 1. Constants

			public:
				
				/// <summary>
				/// A sentinel value representing an inactive state, specifically used to denote the absence of a text selection anchor or terminus.
				/// </summary>
				static constexpr size_t NoSelection = std::numeric_limits<size_t>::max();

#pragma endregion

				// ==========================================
				// 2. Lifecycle
				// ==========================================
#pragma region 2. Lifecycle
				
				/// <summary>
				/// Initializes a new instance of the EditorState class.
				/// The internal state is deterministically initialized with the caret at origin (0, 0) and an inactive selection state.
				/// </summary>
				EditorState();

#pragma endregion

				// ==========================================
				// 3. Properties & State Providers
				// ==========================================
#pragma region 3. Properties & State Providers
				
				/// <summary>
				/// Binds an external provider responsible for analyzing Unicode grapheme clusters.
				/// Essential for ensuring that caret navigation respects physical character boundaries (e.g., emojis, ligatures) rather than raw code points.
				/// </summary>
				/// <param name="provider">A pointer to the grapheme provider implementation.</param>
				void SetGraphemeProvider(IGraphemeProvider& provider) noexcept;

				/// <summary>
				/// Retrieves the zero-based, logical line index indicating the active row of the caret.
				/// </summary>
				/// <returns>The line index.</returns>
				[[nodiscard]] size_t GetCaretLine() const noexcept { return _caretLineIndex; }

				/// <summary>
				/// Retrieves the zero-based character index indicating the caret's column within the active row.
				/// </summary>
				/// <returns>The character index.</returns>
				[[nodiscard]] size_t GetCaretChar() const noexcept { return _caretCharIndex; }

#pragma endregion

				// ==========================================
				// 4. Cursor Movement
				// ==========================================
#pragma region 4. Cursor Movement
				
				/// <summary>
				/// Forcibly repositions the caret to absolute logical coordinates, bypassing grapheme boundary checks.
				/// Primarily utilized by programmable actions or absolute layout restoration algorithms.
				/// </summary>
				/// <param name="line">The target zero-based line index.</param>
				/// <param name="character">The target zero-based character index.</param>
				void SetCaretPosition(size_t line, size_t character) noexcept;

				/// <summary>
				/// Translates the caret position by relative delta coordinates, strictly adhering to Unicode grapheme cluster constraints.
				/// Automatically updates or anchors selection boundaries if the shift modifier is active.
				/// </summary>
				/// <param name="model">The underlying text model used for boundary validation.</param>
				/// <param name="lineDelta">The number of lines to move (positive for down, negative for up).</param>
				/// <param name="charDelta">The number of characters to move (positive for right, negative for left).</param>
				/// <param name="shiftPressed">True if the shift key is held, extending the current selection.</param>
				/// <exception cref="std::out_of_range">Thrown if the resulting coordinates exceed the model's bounds.</exception>
				void MoveCaret(const TextModel& model, ptrdiff_t lineDelta, ptrdiff_t charDelta, bool shiftPressed);

				/// <summary>
				/// Navigates the caret to the nearest word boundary in the specified direction.
				/// </summary>
				/// <param name="model">The underlying text model.</param>
				/// <param name="movingRight">True to move forward to the next word; false to move backward.</param>
				/// <param name="shiftPressed">True to extend the text selection.</param>
				void MoveCaretWord(const TextModel& model, bool movingRight, bool shiftPressed);

				/// <summary>
				/// Moves the caret to the very beginning of the current line.
				/// </summary>
				/// <param name="model">The underlying text model.</param>
				/// <param name="shiftPressed">True to extend the text selection.</param>
				void MoveCaretToLineStart(const TextModel& model, bool shiftPressed) noexcept;

				/// <summary>
				/// Moves the caret to the very end of the current line, after the last character.
				/// </summary>
				/// <param name="model">The underlying text model.</param>
				/// <param name="shiftPressed">True to extend the text selection.</param>
				void MoveCaretToLineEnd(const TextModel& model, bool shiftPressed) noexcept;

#pragma endregion

				// ==========================================
				// 5. Selection Management
				// ==========================================
#pragma region 5. Selection Management
				
				/// <summary>
				/// Determines whether there is currently an active text selection spanning one or more characters.
				/// </summary>
				/// <returns>True if text is selected; otherwise, false.</returns>
				[[nodiscard]] bool HasSelection() const noexcept;

				/// <summary>
				/// Retrieves the normalized, strictly ordered boundaries of the current selection.
				/// Guarantees that the start coordinates appear before or at the end coordinates in the document.
				/// </summary>
				/// <param name="outStartLine">Populated with the top-most line index of the selection.</param>
				/// <param name="outStartChar">Populated with the left-most character index of the start line.</param>
				/// <param name="outEndLine">Populated with the bottom-most line index of the selection.</param>
				/// <param name="outEndChar">Populated with the right-most character index of the end line.</param>
				void GetNormalizedSelection(size_t& outStartLine, size_t& outStartChar, size_t& outEndLine, size_t& outEndChar) const noexcept;

				/// <summary>
				/// Selects the entire contents of the provided document model.
				/// </summary>
				/// <param name="model">The text model whose boundaries will define the selection.</param>
				void SelectAll(const TextModel& model);

				/// <summary>
				/// Clears the active text selection, collapsing the selection anchor to the current caret position.
				/// </summary>
				void ClearSelection() noexcept;

				/// <summary>
				/// Explicitly sets the anchor point where a text selection begins.
				/// </summary>
				/// <param name="model">The underlying text model for validation.</param>
				/// <param name="lineIndex">The line index for the selection start.</param>
				/// <param name="characterIndex">The character index for the selection start.</param>
				void SetSelectionStart(const TextModel& model, size_t lineIndex, size_t characterIndex) noexcept;

				/// <summary>
				/// Explicitly sets the terminus point where a text selection ends.
				/// </summary>
				/// <param name="model">The underlying text model for validation.</param>
				/// <param name="lineIndex">The line index for the selection end.</param>
				/// <param name="characterIndex">The character index for the selection end.</param>
				void SetSelectionEnd(const TextModel& model, size_t lineIndex, size_t characterIndex) noexcept;

#pragma endregion

				// ==========================================
				// 6. Private Fields
				// ==========================================
#pragma region 6. Private Fields

			private:
				
				/// <summary>
				/// The line index where the selection anchor is placed. Set to NoSelection if inactive.
				/// </summary>
				size_t _selectionStartLine;
				
				/// <summary>
				/// The character index where the selection anchor is placed.
				/// </summary>
				size_t _selectionStartChar;
				
				/// <summary>
				/// The line index where the selection terminus is placed. Set to NoSelection if inactive.
				/// </summary>
				size_t _selectionEndLine;
				
				/// <summary>
				/// The character index where the selection terminus is placed.
				/// </summary>
				size_t _selectionEndChar;

				/// <summary>
				/// The zero-based index of the line containing the caret.
				/// </summary>
				size_t _caretLineIndex;
				
				/// <summary>
				/// The zero-based index of the character immediately following the caret.
				/// </summary>
				size_t _caretCharIndex;

				/// <summary>
				/// A pointer to the external grapheme boundary analysis provider.
				/// </summary>
				IGraphemeProvider* _graphemeProvider;
				
				/// <summary>
				/// Pre-allocated cache used to store calculated grapheme boundaries for the active line, preventing repeated allocations.
				/// </summary>
				std::vector<size_t> _cachedBoundaries;

#pragma endregion
			};
		}
	}
}