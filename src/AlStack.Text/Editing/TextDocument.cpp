#include "pch.h"

// 1. Related Header
#include "Editing/TextDocument.h"

// 2. Standard Library Includes
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>

// 3. Platform Includes

// 4. Project Includes
#include "Document/EditorState.h"
#include "Document/Internal/LineOffsetIndexer.h"
#include "Document/TextModel.h"
#include "Editing/Internal/TextDocumentGraphemeBridge.h"
#include "Localization/LocalizationHelper.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

using namespace AlStack::Text;
using namespace Platform;
using namespace std;

namespace
{
	/// <summary>Fully qualified resource map of this component's localized strings.</summary>
	constexpr const wchar_t* ResourceMapName = L"AlStack.Text/Resources";

	/// <summary>Resolves a localized error message of this component.</summary>
	/// <param name="resourceKey">The resource key (for example, <c>L"ErrLineIndexOutOfRange/Text"</c>).</param>
	/// <returns>The localized message.</returns>
	String^ GetErrorMessage(const wchar_t* resourceKey)
	{
		return AlStack::Shared::Internal::LocalizationHelper::GetString(ResourceMapName, resourceKey);
	}
}

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

TextDocument::TextDocument() :
	_textModel(make_unique<::Native::TextModel>()),
	_editorState(make_unique<::Native::EditorState>()),
	_offsetIndexer(make_unique<::Native::Internal::LineOffsetIndexer>()),
	_graphemeBridge(make_unique<::Internal::TextDocumentGraphemeBridge>(this))
{
	_offsetIndexer->Initialize(1);
	_editorState->SetGraphemeProvider(*_graphemeBridge);
}

TextDocument::~TextDocument()
{
	_graphemeBridge.reset();
	_offsetIndexer.reset();
	_editorState.reset();
	_textModel.reset();
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

uint64 TextDocument::GetLength()
{
	const size_t lastLine = _textModel->GetLineCount() - 1;
	const size_t measuredLength =
		static_cast<size_t>(_offsetIndexer->GetAbsoluteOffset(lastLine)) + _textModel->GetLine(lastLine).length();
	return static_cast<uint64>(measuredLength);
}

uint32 TextDocument::GetLineCount()
{
	const size_t lineCount = _textModel->GetLineCount();
	if (lineCount > numeric_limits<uint32>::max())
	{
		throw ref new OutOfBoundsException(GetErrorMessage(L"ErrLineCountOverflow/Text"));
	}
	return static_cast<uint32>(lineCount);
}

String^ TextDocument::GetLineText(uint32 lineIndex)
{
	ValidateLineIndex(lineIndex);
	const wstring& lineData = _textModel->GetLine(lineIndex);
	return ref new String(lineData.c_str(), static_cast<unsigned int>(lineData.length()));
}

uint32 TextDocument::GetLineLength(uint32 lineIndex)
{
	ValidateLineIndex(lineIndex);
	const size_t lineLength = _textModel->GetLine(lineIndex).length();
	if (lineLength > numeric_limits<uint32>::max())
	{
		throw ref new OutOfBoundsException(GetErrorMessage(L"ErrLineLengthOverflow/Text"));
	}
	return static_cast<uint32>(lineLength);
}

String^ TextDocument::GetTextRange(int startOffset, int length)
{
	if (startOffset < 0 || static_cast<uint64>(startOffset) > GetLength())
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrStartOffsetOutOfRange/Text"));
	}
	if (length <= 0) return ref new String();

	const size_t nativeStartOffset = static_cast<size_t>(startOffset);
	const size_t startLineIndex = _offsetIndexer->GetLineIndexFromOffset(nativeStartOffset);
	const size_t absoluteLineStartOffset = _offsetIndexer->GetAbsoluteOffset(startLineIndex);
	if (nativeStartOffset < absoluteLineStartOffset)
	{
		// Broken internal invariant: fail fast (std::logic_error terminates the process at the ABI boundary by design).
		throw logic_error("The line offset index returned a start position after the requested offset.");
	}
	ptrdiff_t characterOffsetWithinLine = static_cast<ptrdiff_t>(nativeStartOffset - absoluteLineStartOffset);

	wstring extractedTextBuffer;
	extractedTextBuffer.reserve(length);

	size_t currentLineIndex = startLineIndex;
	ptrdiff_t currentCharacterIndex = characterOffsetWithinLine;
	int remainingCharactersToRetrieve = length;
	const size_t totalLineCount = _textModel->GetLineCount();

	while (remainingCharactersToRetrieve > 0 && currentLineIndex < totalLineCount)
	{
		const wstring& lineString = _textModel->GetLine(currentLineIndex);
		ptrdiff_t lineLength = static_cast<ptrdiff_t>(lineString.length());

		if (currentCharacterIndex < lineLength)
		{
			ptrdiff_t charactersToTake = min(static_cast<ptrdiff_t>(remainingCharactersToRetrieve), lineLength - currentCharacterIndex);
			extractedTextBuffer.append(lineString, currentCharacterIndex, charactersToTake);
			remainingCharactersToRetrieve -= static_cast<int>(charactersToTake);
			currentCharacterIndex += charactersToTake;
		}

		if (remainingCharactersToRetrieve > 0)
		{
			if (currentLineIndex + 1 < totalLineCount)
			{
				if (currentCharacterIndex == lineLength)
				{
					extractedTextBuffer.append(L"\r");
					remainingCharactersToRetrieve--;
					currentCharacterIndex++;
				}
				if (remainingCharactersToRetrieve > 0 && currentCharacterIndex == lineLength + 1)
				{
					extractedTextBuffer.append(L"\n");
					remainingCharactersToRetrieve--;
					currentCharacterIndex++;
				}

				if (currentCharacterIndex >= lineLength + 2)
				{
					currentLineIndex++;
					currentCharacterIndex = 0;
				}
			}
			else
			{
				break;
			}
		}
	}

	return ref new String(extractedTextBuffer.c_str());
}

String^ TextDocument::GetSelectedText()
{
	if (!_editorState->HasSelection()) return ref new String();

	size_t startLine, startCharacter, endLine, endCharacter;
	_editorState->GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);

	size_t totalReserve = 0;
	for (size_t lineIndex = startLine; lineIndex <= endLine; ++lineIndex)
	{
		const wstring& lineData = _textModel->GetLine(lineIndex);
		size_t segmentStart = (lineIndex == startLine) ? startCharacter : 0;
		size_t segmentEnd = (lineIndex == endLine) ? endCharacter : lineData.length();
		if (segmentEnd > segmentStart) totalReserve += (segmentEnd - segmentStart);
		if (lineIndex < endLine) totalReserve += 2;
	}

	wstring selectedTextBuffer;
	selectedTextBuffer.reserve(totalReserve);

	for (size_t lineIndex = startLine; lineIndex <= endLine; ++lineIndex)
	{
		const wstring& lineData = _textModel->GetLine(lineIndex);
		size_t segmentStart = (lineIndex == startLine) ? startCharacter : 0;
		size_t segmentEnd = (lineIndex == endLine) ? endCharacter : lineData.length();

		if (segmentEnd > segmentStart) selectedTextBuffer.append(lineData, segmentStart, segmentEnd - segmentStart);
		if (lineIndex < endLine) selectedTextBuffer.append(L"\r\n");
	}

	return ref new String(selectedTextBuffer.c_str());
}


void TextDocument::SetText(String^ text)
{
	_textModel = make_unique<::Native::TextModel>();
	_editorState = make_unique<::Native::EditorState>();
	_offsetIndexer = make_unique<::Native::Internal::LineOffsetIndexer>();

	_offsetIndexer->Initialize(1);
	_editorState->SetGraphemeProvider(*_graphemeBridge);

	size_t outEndLine, outEndChar;
	_textModel->InsertText(0, 0, text->Data(), outEndLine, outEndChar);

	RebuildOffsetIndex();
}

TextEditResult TextDocument::InsertAtCaret(String^ text)
{
	TextEditResult result = {};
	result.StartOffset = 0;
	result.RemovedCharacters = 0;
	result.LinesRemoved = 0;
	result.LinesAdded = 0;

	if (text == nullptr) return result;

	wstring incomingText(text->Data(), text->Length());

	size_t startLine = _editorState->GetCaretLine();
	size_t startChar = _editorState->GetCaretChar();

	if (_editorState->HasSelection())
	{
		size_t selectionStartLine, selectionStartChar, selectionEndLine, selectionEndChar;
		_editorState->GetNormalizedSelection(selectionStartLine, selectionStartChar, selectionEndLine, selectionEndChar);
		result = DeleteRangeInternal(selectionStartLine, selectionStartChar, selectionEndLine, selectionEndChar);

		startLine = _editorState->GetCaretLine();
		startChar = _editorState->GetCaretChar();
	}

	result.StartOffset = static_cast<int64>(_offsetIndexer->GetAbsoluteOffset(startLine) + startChar);

	ptrdiff_t oldLineLength = static_cast<ptrdiff_t>(_textModel->GetLine(startLine).length());

	size_t outEndLine, outEndChar;
	size_t beforeLineCount = _textModel->GetLineCount();
	_textModel->InsertText(startLine, startChar, wstring_view(incomingText.c_str(), incomingText.length()), outEndLine, outEndChar);
	size_t afterLineCount = _textModel->GetLineCount();

	result.LinesAdded = static_cast<uint32>(afterLineCount - beforeLineCount);

	_editorState->SetCaretPosition(outEndLine, outEndChar);

	if (result.LinesAdded > 0)
	{
		RebuildOffsetIndex();
	}
	else
	{
		ApplyLineLengthDelta(startLine, oldLineLength, static_cast<ptrdiff_t>(_textModel->GetLine(startLine).length()));
	}

	return result;
}

TextEditResult TextDocument::DeleteSelection()
{
	if (!_editorState->HasSelection())
	{
		TextEditResult emptyResult = {};
		return emptyResult;
	}

	size_t startLine, startCharacter, endLine, endCharacter;
	_editorState->GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);
	return DeleteRangeInternal(startLine, startCharacter, endLine, endCharacter);
}


bool TextDocument::HasSelection()
{
	return _editorState->HasSelection();
}

DocumentSelection TextDocument::GetSelection()
{
	DocumentSelection selection = {};
	selection.IsActive = _editorState->HasSelection();

	if (selection.IsActive)
	{
		size_t startLine, startChar, endLine, endChar;
		_editorState->GetNormalizedSelection(startLine, startChar, endLine, endChar);
		selection.StartLine = static_cast<uint32>(startLine);
		selection.StartCharacter = static_cast<uint32>(startChar);
		selection.EndLine = static_cast<uint32>(endLine);
		selection.EndCharacter = static_cast<uint32>(endChar);
	}
	else
	{
		selection.StartLine = static_cast<uint32>(_editorState->GetCaretLine());
		selection.StartCharacter = static_cast<uint32>(_editorState->GetCaretChar());
		selection.EndLine = selection.StartLine;
		selection.EndCharacter = selection.StartCharacter;
	}

	return selection;
}

void TextDocument::ClearSelection()
{
	_editorState->ClearSelection();
}

void TextDocument::SelectAll()
{
	_editorState->SelectAll(*_textModel);
}

void TextDocument::SetSelectionAnchor(uint32 lineIndex, uint32 characterIndex)
{
	_editorState->SetSelectionStart(*_textModel, lineIndex, characterIndex);
}

void TextDocument::SetSelectionExtent(uint32 lineIndex, uint32 characterIndex)
{
	_editorState->SetSelectionEnd(*_textModel, lineIndex, characterIndex);
}

void TextDocument::GetSelectionRange(int* startOffset, int* endOffset)
{
	if (startOffset == nullptr || endOffset == nullptr)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrSelectionOutputNull/Text"));
	}

	size_t startLine, startCharacter, endLine, endCharacter;
	if (_editorState->HasSelection())
	{
		_editorState->GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);
	}
	else
	{
		startLine = endLine = _editorState->GetCaretLine();
		startCharacter = endCharacter = _editorState->GetCaretChar();
	}

	const size_t absoluteStartOffset = _offsetIndexer->GetAbsoluteOffset(startLine) + startCharacter;
	const size_t absoluteEndOffset = _offsetIndexer->GetAbsoluteOffset(endLine) + endCharacter;
	if (absoluteStartOffset > static_cast<size_t>(numeric_limits<int>::max()) ||
		absoluteEndOffset > static_cast<size_t>(numeric_limits<int>::max()))
	{
		throw ref new OutOfBoundsException(GetErrorMessage(L"ErrSelectionRangeOverflow/Text"));
	}
	*startOffset = static_cast<int>(absoluteStartOffset);
	*endOffset = static_cast<int>(absoluteEndOffset);
}

void TextDocument::SetSelectionRange(int startOffset, int endOffset)
{
	if (startOffset < 0 || endOffset < 0 || endOffset < startOffset)
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrSelectionOffsetsInvalid/Text"));
	}
	if (static_cast<uint64>(endOffset) > GetLength())
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrSelectionEndOutOfRange/Text"));
	}

	const size_t nativeStartOffset = static_cast<size_t>(startOffset);
	const size_t nativeEndOffset = static_cast<size_t>(endOffset);
	const size_t startLineIndex = _offsetIndexer->GetLineIndexFromOffset(nativeStartOffset);
	const size_t startLineOffset = _offsetIndexer->GetAbsoluteOffset(startLineIndex);
	const size_t startCharacterIndex = nativeStartOffset - startLineOffset;

	const size_t endLineIndex = _offsetIndexer->GetLineIndexFromOffset(nativeEndOffset);
	const size_t endLineOffset = _offsetIndexer->GetAbsoluteOffset(endLineIndex);
	const size_t endCharacterIndex = nativeEndOffset - endLineOffset;

	_editorState->ClearSelection();
	_editorState->SetSelectionStart(*_textModel, startLineIndex, static_cast<size_t>(startCharacterIndex));
	_editorState->SetSelectionEnd(*_textModel, endLineIndex, static_cast<size_t>(endCharacterIndex));
}

uint32 TextDocument::CaretLine::get()
{
	return static_cast<uint32>(_editorState->GetCaretLine());
}

uint32 TextDocument::CaretCharacter::get()
{
	return static_cast<uint32>(_editorState->GetCaretChar());
}

void TextDocument::SetCaretPosition(uint32 lineIndex, uint32 characterIndex)
{
	// Clamp to the document bounds: the engine stores the caret unchecked and later indexes lines with it.
	const size_t clampedLineIndex = min(static_cast<size_t>(lineIndex), _textModel->GetLineCount() - 1);
	const size_t clampedCharacterIndex = min(static_cast<size_t>(characterIndex), _textModel->GetLine(clampedLineIndex).length());
	_editorState->SetCaretPosition(clampedLineIndex, clampedCharacterIndex);
}

void TextDocument::MoveCaret(int64 lineDelta, int64 characterDelta, bool extendSelection)
{
	_editorState->MoveCaret(*_textModel, static_cast<ptrdiff_t>(lineDelta), static_cast<ptrdiff_t>(characterDelta), extendSelection);
}

void TextDocument::MoveCaretWord(bool movingForward, bool extendSelection)
{
	_editorState->MoveCaretWord(*_textModel, movingForward, extendSelection);
}

void TextDocument::MoveToLineStart(bool extendSelection)
{
	_editorState->MoveCaretToLineStart(*_textModel, extendSelection);
}

void TextDocument::MoveToLineEnd(bool extendSelection)
{
	_editorState->MoveCaretToLineEnd(*_textModel, extendSelection);
}


TextRange TextDocument::GetWordSelectionRange(uint32 lineIndex, uint32 characterIndex)
{
	TextRange range = {};
	range.StartIndex = 0;
	range.EndIndex = 0;

	if (lineIndex >= _textModel->GetLineCount()) return range;

	const wstring& lineText = _textModel->GetLine(lineIndex);
	if (lineText.empty()) return range;

	size_t rawIndex = min(static_cast<size_t>(characterIndex), lineText.length());
	size_t scanIndex = ::Native::UnicodeAnalyzer::GetNextGraphemeBoundary(lineText, rawIndex);

	range.StartIndex = static_cast<uint32>(::Native::UnicodeAnalyzer::GetPreviousWordBoundary(lineText, scanIndex));
	range.EndIndex = static_cast<uint32>(::Native::UnicodeAnalyzer::GetNextWordBoundary(lineText, range.StartIndex));

	return range;
}

uint32 TextDocument::SnapToGraphemeBoundary(uint32 lineIndex, uint32 characterIndex)
{
	if (lineIndex >= _textModel->GetLineCount()) return characterIndex;

	const wstring& lineText = _textModel->GetLine(lineIndex);
	if (characterIndex == 0 || characterIndex >= lineText.length()) return characterIndex;

	size_t previousBoundary = ::Native::UnicodeAnalyzer::GetPreviousGraphemeBoundary(lineText, characterIndex);
	size_t nextBoundary = ::Native::UnicodeAnalyzer::GetNextGraphemeBoundary(lineText, previousBoundary);

	if (characterIndex != previousBoundary && characterIndex != nextBoundary)
	{
		return static_cast<uint32>(nextBoundary);
	}

	return characterIndex;
}


uint64 TextDocument::GetAbsoluteOffset(uint32 lineIndex)
{
	ValidateLineIndex(lineIndex);
	return static_cast<uint64>(_offsetIndexer->GetAbsoluteOffset(lineIndex));
}

uint32 TextDocument::GetLineFromOffset(uint64 offset)
{
	if (offset > GetLength())
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrOffsetOutOfRange/Text"));
	}
	const size_t lineIndex = _offsetIndexer->GetLineIndexFromOffset(static_cast<size_t>(offset));
	if (lineIndex > numeric_limits<uint32>::max())
	{
		throw ref new OutOfBoundsException(GetErrorMessage(L"ErrLineIndexOverflow/Text"));
	}
	return static_cast<uint32>(lineIndex);
}


void TextDocument::SetShapingProvider(ITextShapingProvider^ provider)
{
	_shapingProvider = provider;
}

#pragma endregion // 6. Public Methods

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

ITextShapingProvider^ TextDocument::GetShapingProvider()
{
	return _shapingProvider;
}

#pragma endregion // 10. Internal Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void TextDocument::RebuildOffsetIndex()
{
	const size_t lineCount = _textModel->GetLineCount();
	vector<size_t> lineLengthVector(lineCount, 0);
	for (size_t index = 0; index < lineCount; ++index)
	{
		lineLengthVector[index] = _textModel->GetLine(index).length();
	}
	_offsetIndexer->RebuildFromLengths(lineLengthVector, 2);
}

void TextDocument::ApplyLineLengthDelta(size_t lineIndex, ptrdiff_t oldLength, ptrdiff_t newLength)
{
	ptrdiff_t delta = newLength - oldLength;
	if (delta != 0)
	{
		_offsetIndexer->AddLengthDelta(lineIndex, delta);
	}
}

TextEditResult TextDocument::DeleteRangeInternal(size_t startLine, size_t startChar, size_t endLine, size_t endChar)
{
	TextEditResult result = {};

	ptrdiff_t startAbsoluteOffset = _offsetIndexer->GetAbsoluteOffset(startLine) + startChar;
	ptrdiff_t removedCharacterCount = (_offsetIndexer->GetAbsoluteOffset(endLine) + endChar) - startAbsoluteOffset;

	result.LinesRemoved = static_cast<uint32>(endLine - startLine);

	ptrdiff_t oldLineLength = static_cast<ptrdiff_t>(_textModel->GetLine(startLine).length());

	_textModel->DeleteText(startLine, startChar, endLine, endChar);
	_editorState->SetCaretPosition(startLine, startChar);
	_editorState->ClearSelection();

	if (result.LinesRemoved > 0)
	{
		RebuildOffsetIndex();
	}
	else
	{
		ApplyLineLengthDelta(startLine, oldLineLength, static_cast<ptrdiff_t>(_textModel->GetLine(startLine).length()));
	}

	result.StartOffset = static_cast<int64>(startAbsoluteOffset);
	result.RemovedCharacters = static_cast<int64>(removedCharacterCount);

	return result;
}

void TextDocument::ValidateLineIndex(uint32 lineIndex)
{
	if (static_cast<size_t>(lineIndex) >= _textModel->GetLineCount())
	{
		throw ref new InvalidArgumentException(GetErrorMessage(L"ErrLineIndexOutOfRange/Text"));
	}
}

#pragma endregion // 11. Private Methods