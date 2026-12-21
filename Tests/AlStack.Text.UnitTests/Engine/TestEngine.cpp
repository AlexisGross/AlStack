#include "pch.h"

// 1. Related Header
#include "TestEngine.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes
#include "TextAnalysis/UnicodeAnalyzer.h"

using namespace AlStack::Text;
using namespace AlStack::Text::UnitTests::Engine;
using namespace std;

// ==========================================
	// 4. Lifecycle
	// ==========================================
#pragma region 4. Lifecycle

TestEngine::TestEngine()
{
	_editorState.SetGraphemeProvider(*this);
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

const wstring& TestEngine::GetLine(size_t lineIndex) const
{
	return _model.GetLine(lineIndex);
}

size_t TestEngine::GetLineCount() const noexcept
{
	return _model.GetLineCount();
}

size_t TestEngine::GetCaretChar() const noexcept
{
	return _editorState.GetCaretChar();
}

size_t TestEngine::GetCaretLine() const noexcept
{
	return _editorState.GetCaretLine();
}

bool TestEngine::HasSelection() const noexcept
{
	return _editorState.HasSelection();
}

void TestEngine::GetNormalizedSelection(
	size_t& outStartLine,
	size_t& outStartCharacter,
	size_t& outEndLine,
	size_t& outEndCharacter) const
{
	_editorState.GetNormalizedSelection(
		outStartLine,
		outStartCharacter,
		outEndLine,
		outEndCharacter);
}

void TestEngine::SetSelectionStart(size_t lineIndex, size_t characterIndex)
{
	_editorState.SetSelectionStart(_model, lineIndex, characterIndex);
}

void TestEngine::SetSelectionEnd(size_t lineIndex, size_t characterIndex)
{
	_editorState.SetSelectionEnd(_model, lineIndex, characterIndex);
}

void TestEngine::ClearSelection() noexcept
{
	_editorState.ClearSelection();
}

void TestEngine::SelectAll()
{
	const size_t lastLineIndex = _model.GetLineCount() - 1;
	_editorState.SetSelectionStart(_model, 0, 0);
	_editorState.SetSelectionEnd(
		_model,
		lastLineIndex,
		_model.GetLine(lastLineIndex).length());
}

void TestEngine::MoveCaretToLineStart(bool extendSelection)
{
	_editorState.MoveCaretToLineStart(_model, extendSelection);
}

void TestEngine::MoveCaretToLineEnd(bool extendSelection)
{
	_editorState.MoveCaretToLineEnd(_model, extendSelection);
}

void TestEngine::MoveCaret(
	ptrdiff_t lineDelta,
	ptrdiff_t characterDelta,
	bool extendSelection)
{
	_editorState.MoveCaret(_model, lineDelta, characterDelta, extendSelection);
}

void TestEngine::DeleteSelection()
{
	if (!_editorState.HasSelection())
	{
		return;
	}

	size_t startLine = 0;
	size_t startCharacter = 0;
	size_t endLine = 0;
	size_t endCharacter = 0;
	_editorState.GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);
	_model.DeleteText(startLine, startCharacter, endLine, endCharacter);
	_editorState.SetCaretPosition(startLine, startCharacter);
	_editorState.ClearSelection();
}

void TestEngine::InsertText(wstring_view text)
{
	size_t insertionLine = 0;
	size_t insertionCharacter = 0;
	size_t insertedEndLine = 0;
	size_t insertedEndCharacter = 0;

	if (_editorState.HasSelection())
	{
		size_t selectedStartLine = 0;
		size_t selectedStartCharacter = 0;
		size_t selectedEndLine = 0;
		size_t selectedEndCharacter = 0;
		_editorState.GetNormalizedSelection(
			selectedStartLine,
			selectedStartCharacter,
			selectedEndLine,
			selectedEndCharacter);

		_model.DeleteText(
			selectedStartLine,
			selectedStartCharacter,
			selectedEndLine,
			selectedEndCharacter);
		_editorState.SetCaretPosition(selectedStartLine, selectedStartCharacter);
		_editorState.ClearSelection();
		insertionLine = selectedStartLine;
		insertionCharacter = selectedStartCharacter;
	}
	else
	{
		insertionLine = _editorState.GetCaretLine();
		insertionCharacter = _editorState.GetCaretChar();
	}

	_model.InsertText(
		insertionLine,
		insertionCharacter,
		text,
		insertedEndLine,
		insertedEndCharacter);
	_editorState.SetCaretPosition(insertedEndLine, insertedEndCharacter);
}

#pragma endregion // 6. Public Methods

// ==========================================
// 8. Explicit Interface Implementations
// ==========================================
#pragma region 8. Explicit Interface Implementations

void TestEngine::GetGraphemeBoundaries(
	wstring_view text,
	vector<size_t>& outBoundaries)
{
	outBoundaries.clear();

	const size_t textLength = text.length();
	outBoundaries.reserve(textLength + 1);
	outBoundaries.push_back(0);

	size_t textIndex = 0;
	while (textIndex < textLength)
	{
		textIndex = ::Native::UnicodeAnalyzer::GetNextGraphemeBoundary(text, textIndex);
		outBoundaries.push_back(textIndex);
	}
}

#pragma endregion // 8. Explicit Interface Implementations