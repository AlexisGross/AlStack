#pragma once

// 1. Standard Library Includes
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Document/EditorState.h"
#include "Document/TextModel.h"
#include "TextAnalysis/IGraphemeProvider.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Engine
			{
				/// <summary>
				/// Provides a small test fixture that composes the native text model with its editor state.
				/// </summary>
				/// <remarks>
				/// This helper exists only in the unit-test assembly and does not alter the production API.
				/// </remarks>
				class TestEngine final : public AlStack::Text::Native::IGraphemeProvider
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:

					/// <summary>The document model exercised by the test fixture.</summary>
					AlStack::Text::Native::TextModel _model;

					/// <summary>The editing state composed with the document model.</summary>
					AlStack::Text::Native::EditorState _editorState;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Initializes the fixture and registers it as the editor state's grapheme provider.
					/// </summary>
					TestEngine();

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:

					/// <summary>Returns the line at the specified zero-based line index.</summary>
					/// <param name="lineIndex">The zero-based index of the requested line.</param>
					/// <returns>A reference to the line stored by the model.</returns>
					const std::wstring& GetLine(std::size_t lineIndex) const;

					/// <summary>Returns the number of lines currently stored by the model.</summary>
					/// <returns>The current line count.</returns>
					std::size_t GetLineCount() const noexcept;

					/// <summary>Returns the caret's zero-based character index on its current line.</summary>
					/// <returns>The caret character index.</returns>
					std::size_t GetCaretChar() const noexcept;

					/// <summary>Returns the caret's zero-based line index.</summary>
					/// <returns>The caret line index.</returns>
					std::size_t GetCaretLine() const noexcept;

					/// <summary>Indicates whether the editor state contains a selection.</summary>
					/// <returns><see langword="true"/> when a selection exists; otherwise, <see langword="false"/>.</returns>
					bool HasSelection() const noexcept;

					/// <summary>Retrieves the selection endpoints in document order.</summary>
					/// <param name="outStartLine">Receives the zero-based starting line.</param>
					/// <param name="outStartCharacter">Receives the starting character index.</param>
					/// <param name="outEndLine">Receives the zero-based ending line.</param>
					/// <param name="outEndCharacter">Receives the ending character index.</param>
					void GetNormalizedSelection(
						std::size_t& outStartLine,
						std::size_t& outStartCharacter,
						std::size_t& outEndLine,
						std::size_t& outEndCharacter) const;

					/// <summary>Sets the selection's starting endpoint, clamped by the native editor state.</summary>
					/// <param name="lineIndex">The zero-based line index.</param>
					/// <param name="characterIndex">The zero-based character index within the line.</param>
					void SetSelectionStart(std::size_t lineIndex, std::size_t characterIndex);

					/// <summary>Sets the selection's ending endpoint, clamped by the native editor state.</summary>
					/// <param name="lineIndex">The zero-based line index.</param>
					/// <param name="characterIndex">The zero-based character index within the line.</param>
					void SetSelectionEnd(std::size_t lineIndex, std::size_t characterIndex);

					/// <summary>Clears the current selection.</summary>
					void ClearSelection() noexcept;

					/// <summary>Selects the complete document.</summary>
					void SelectAll();

					/// <summary>Moves the caret to the beginning of its current line.</summary>
					/// <param name="extendSelection">Whether the movement extends the current selection.</param>
					void MoveCaretToLineStart(bool extendSelection);

					/// <summary>Moves the caret to the end of its current line.</summary>
					/// <param name="extendSelection">Whether the movement extends the current selection.</param>
					void MoveCaretToLineEnd(bool extendSelection);

					/// <summary>Moves the caret by signed line and character deltas.</summary>
					/// <param name="lineDelta">The signed number of lines to move.</param>
					/// <param name="characterDelta">The signed number of characters to move.</param>
					/// <param name="extendSelection">Whether the movement extends the current selection.</param>
					void MoveCaret(
						ptrdiff_t lineDelta,
						ptrdiff_t characterDelta,
						bool extendSelection);

					/// <summary>Deletes the selected text and places the caret at the selection's start.</summary>
					void DeleteSelection();

					/// <summary>Replaces the selection, or inserts text at the caret when no selection exists.</summary>
					/// <param name="text">The non-owning text view to insert.</param>
					void InsertText(std::wstring_view text);

#pragma endregion // 6. Public Methods

					// ==========================================
					// 8. Explicit Interface Implementations
					// ==========================================
#pragma region 8. Explicit Interface Implementations
				public:

					/// <summary>Appends grapheme boundaries for the supplied text to the output vector.</summary>
					/// <param name="text">The text whose grapheme boundaries are requested.</param>
					/// <param name="outBoundaries">Receives zero and each subsequent grapheme boundary.</param>
					void GetGraphemeBoundaries(
						std::wstring_view text,
						std::vector<std::size_t>& outBoundaries) override;

#pragma endregion // 8. Explicit Interface Implementations
				};
			}
		}
	}
}