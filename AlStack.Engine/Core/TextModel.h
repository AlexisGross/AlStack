#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace AlStack
{
	namespace Engine
	{
		namespace Core
		{
			class TextModel {
			public:
				TextModel();

				void InsertText(std::wstring_view newText);
				void DeleteSelection();
				void MoveCaret(int lineDelta, int charDelta, bool shiftPressed);

				void SelectAll();
				void ClearSelection() noexcept;
				void SetSelectionStart(int lineIndex, int characterIndex) noexcept;
				void SetSelectionEnd(int lineIndex, int characterIndex) noexcept;
				void GetNormalizedSelection(int& outStartLine, int& outStartChar, int& outEndLine, int& outEndChar) const noexcept;
				bool HasSelection() const noexcept;

				const std::wstring& GetLine(size_t index) const;
				size_t GetLineCount() const noexcept;
				int GetCaretLine() const noexcept { return caretLineIndex; }
				int GetCaretChar() const noexcept { return caretCharIndex; }

				void LoadTestData();

			private:
				std::vector<std::wstring> textLines;

				int selectionStartLine;
				int selectionStartChar;
				int selectionEndLine;
				int selectionEndChar;

				int caretLineIndex;
				int caretCharIndex;
			};
		}
	}
}