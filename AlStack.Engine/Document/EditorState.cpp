#include "pch.h"

// 1. Standard Library Includes
#include <algorithm>
#include <cmath>
#include <vector>

// 2. Project Includes
#include "EditorState.h"
#include "TextAnalysis/IGraphemeProvider.h"
#include "TextModel.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

using namespace AlStack::Engine::Document;
using namespace AlStack::Engine::TextAnalysis;
using namespace std;

// ==========================================
// 2. Lifecycle
// ==========================================
#pragma region 2. Lifecycle

EditorState::EditorState() :
    _selectionStartLine(NoSelection), _selectionStartChar(NoSelection), _selectionEndLine(NoSelection), _selectionEndChar(NoSelection),
    _caretLineIndex(0), _caretCharIndex(0), _graphemeProvider(nullptr)
{
    // Initialize state with default values and no active selection.
}

#pragma endregion

// ==========================================
// 3. Properties & State Providers
// ==========================================
#pragma region 3. Properties & State Providers

void EditorState::SetGraphemeProvider(IGraphemeProvider& provider) noexcept
{
    _graphemeProvider = &provider;
}

#pragma endregion

// ==========================================
// 4. Cursor Movement
// ==========================================
#pragma region 4. Cursor Movement

void EditorState::SetCaretPosition(size_t line, size_t character) noexcept
{
    _caretLineIndex = line;
    _caretCharIndex = character;
}

void EditorState::MoveCaret(const TextModel& model, ptrdiff_t lineDelta, ptrdiff_t charDelta, bool shiftPressed)
{
    // Handle clearing the selection if shifting is disabled.
    if (!shiftPressed && HasSelection())
    {
        size_t startLine, startChar, endLine, endChar;
        GetNormalizedSelection(startLine, startChar, endLine, endChar);

        if (charDelta < 0 || lineDelta < 0)
        {
            _caretLineIndex = startLine;
            _caretCharIndex = startChar;
        }
        else if (charDelta > 0 || lineDelta > 0)
        {
            _caretLineIndex = endLine;
            _caretCharIndex = endChar;
        }

        ClearSelection();
        return;
    }

    // Begin a new selection if shifting was just initiated.
    if (shiftPressed && !HasSelection())
    {
        SetSelectionStart(model, _caretLineIndex, _caretCharIndex);
    }
    else if (!shiftPressed)
    {
        ClearSelection();
    }

    // Process horizontal character movement.
    if (charDelta != 0)
    {
        ptrdiff_t stepsToTake = abs(charDelta);
        const bool movingRight = (charDelta > 0);
        size_t cachedLineIndex = NoSelection;

        while (stepsToTake > 0)
        {
            if (cachedLineIndex != _caretLineIndex)
            {
                const wstring& currentLineText = model.GetLine(_caretLineIndex);
                if (_graphemeProvider)
                {
                    _cachedBoundaries.clear();
                    _graphemeProvider->GetGraphemeBoundaries(currentLineText, _cachedBoundaries);
                } 
                else
                {
                    _cachedBoundaries = { 0, currentLineText.length() };
                }
                cachedLineIndex = _caretLineIndex;
            }
            
            const wstring& currentLineText = model.GetLine(_caretLineIndex);

            if (movingRight)
            {
                // Move to the next line if we are at the end of the current line.
                if (_caretCharIndex >= currentLineText.length())
                {
                    if (_caretLineIndex + 1 < model.GetLineCount())
                    {
                        _caretLineIndex++;
                        _caretCharIndex = 0;
                    }
                    else break;
                }
                else
                {
                    // Snap to the next grapheme boundary.
                    vector<size_t>::iterator it = upper_bound(_cachedBoundaries.begin(), _cachedBoundaries.end(), _caretCharIndex);
                    if (it != _cachedBoundaries.end())
                    {
                        _caretCharIndex = *it;
                    } 
                    else
                    {
                        _caretCharIndex = currentLineText.length();
                    }
                }
            }
            else
            {
                // Move to the previous line if we are at the beginning of the current line.
                if (_caretCharIndex == 0)
                {
                    if (_caretLineIndex > 0)
                    {
                        _caretLineIndex--;
                        _caretCharIndex = model.GetLine(_caretLineIndex).length();
                    }
                    else break;
                }
                else
                {
                    // Snap to the previous grapheme boundary.
                    vector<size_t>::iterator it = lower_bound(_cachedBoundaries.begin(), _cachedBoundaries.end(), _caretCharIndex);
                    if (it != _cachedBoundaries.begin())
                    {
                        _caretCharIndex = *(--it);
                    } 
                    else
                    {
                        _caretCharIndex = 0;
                    }
                }
            }
            stepsToTake--;
        }
    }

    // Process vertical line movement.
    if (lineDelta != 0)
    {
        if (lineDelta < 0 && static_cast<size_t>(-lineDelta) > _caretLineIndex)
        {
            _caretLineIndex = 0;
        }
        else
        {
            _caretLineIndex += lineDelta;
        }
        
        if (_caretLineIndex >= model.GetLineCount())
        {
            _caretLineIndex = model.GetLineCount() > 0 ? model.GetLineCount() - 1 : 0;
        }

        const size_t currentLineLen = model.GetLine(_caretLineIndex).length();
        if (_caretCharIndex > currentLineLen)
        {
            _caretCharIndex = currentLineLen;
        }

        if (_caretCharIndex > 0 && _caretCharIndex < currentLineLen)
        {
            if (_graphemeProvider)
            {
                _cachedBoundaries.clear();
                _graphemeProvider->GetGraphemeBoundaries(model.GetLine(_caretLineIndex), _cachedBoundaries);
            } 
            else
            {
                _cachedBoundaries = { 0, currentLineLen };
            }
            
            // Adjust the caret character index to ensure it rests on a valid grapheme boundary.
            vector<size_t>::iterator it = lower_bound(_cachedBoundaries.begin(), _cachedBoundaries.end(), _caretCharIndex);
            if (it != _cachedBoundaries.end() && *it == _caretCharIndex)
            {
                // Exact match found; no adjustment needed.
            } 
            else if (it != _cachedBoundaries.begin())
            {
                _caretCharIndex = *(--it);
            } 
            else
            {
                _caretCharIndex = 0;
            }
        }
    }

    // Finalize the selection span if shifting is active.
    if (shiftPressed)
    {
        SetSelectionEnd(model, _caretLineIndex, _caretCharIndex);
    }
}

void EditorState::MoveCaretWord(const TextModel& model, bool movingRight, bool shiftPressed)
{
    if (!shiftPressed && HasSelection())
    {
        size_t startLine, startChar, endLine, endChar;
        GetNormalizedSelection(startLine, startChar, endLine, endChar);

        if (!movingRight)
        {
            _caretLineIndex = startLine;
            _caretCharIndex = startChar;
        }
        else
        {
            _caretLineIndex = endLine;
            _caretCharIndex = endChar;
        }

        ClearSelection();
        return;
    }

    if (shiftPressed && !HasSelection())
    {
        SetSelectionStart(model, _caretLineIndex, _caretCharIndex);
    }
    else if (!shiftPressed)
    {
        ClearSelection();
    }

    const wstring& currentLineText = model.GetLine(_caretLineIndex);

    if (movingRight)
    {
        // Navigate to the next line if the end of the current line is reached.
        if (_caretCharIndex >= currentLineText.length())
        {
            if (_caretLineIndex + 1 < model.GetLineCount())
            {
                _caretLineIndex++;
                _caretCharIndex = 0;
            }
        }
        else
        {
            _caretCharIndex = UnicodeAnalyzer::GetNextWordBoundary(currentLineText, _caretCharIndex);
        }
    }
    else
    {
        // Navigate to the previous line if the start of the current line is reached.
        if (_caretCharIndex == 0)
        {
            if (_caretLineIndex > 0)
            {
                _caretLineIndex--;
                _caretCharIndex = model.GetLine(_caretLineIndex).length();
            }
        }
        else
        {
            _caretCharIndex = UnicodeAnalyzer::GetPreviousWordBoundary(currentLineText, _caretCharIndex);
        }
    }

    if (shiftPressed)
    {
        SetSelectionEnd(model, _caretLineIndex, _caretCharIndex);
    }
}

void EditorState::MoveCaretToLineStart(const TextModel& model, bool shiftPressed) noexcept
{
    if (!shiftPressed) ClearSelection();
    else if (!HasSelection()) SetSelectionStart(model, _caretLineIndex, _caretCharIndex);

    _caretCharIndex = 0;
    if (shiftPressed) SetSelectionEnd(model, _caretLineIndex, _caretCharIndex);
}

void EditorState::MoveCaretToLineEnd(const TextModel& model, bool shiftPressed) noexcept
{
    if (!shiftPressed) ClearSelection();
    else if (!HasSelection()) SetSelectionStart(model, _caretLineIndex, _caretCharIndex);

    _caretCharIndex = model.GetLine(_caretLineIndex).length();
    if (shiftPressed) SetSelectionEnd(model, _caretLineIndex, _caretCharIndex);
}

#pragma endregion

// ==========================================
// 5. Selection Management
// ==========================================
#pragma region 5. Selection Management

bool EditorState::HasSelection() const noexcept
{
    return _selectionStartLine != NoSelection &&
        (_selectionStartLine != _selectionEndLine || _selectionStartChar != _selectionEndChar);
}

void EditorState::GetNormalizedSelection(size_t& outStartLine, size_t& outStartChar, size_t& outEndLine, size_t& outEndChar) const noexcept
{
    // Return the caret position for both start and end if no selection exists.
    if (!HasSelection())
    {
        outStartLine = outEndLine = _caretLineIndex;
        outStartChar = outEndChar = _caretCharIndex;
        return;
    }

    // Ensure the start coordinates represent the top-left boundary and end coordinates the bottom-right.
    if (_selectionStartLine < _selectionEndLine ||
        (_selectionStartLine == _selectionEndLine && _selectionStartChar <= _selectionEndChar))
    {
        outStartLine = _selectionStartLine; outStartChar = _selectionStartChar;
        outEndLine = _selectionEndLine; outEndChar = _selectionEndChar;
    }
    else
    {
        outStartLine = _selectionEndLine; outStartChar = _selectionEndChar;
        outEndLine = _selectionStartLine; outEndChar = _selectionStartChar;
    }
}

void EditorState::SelectAll(const TextModel& model)
{
    if (model.GetLineCount() == 0) return;
    
    _selectionStartLine = 0;
    _selectionStartChar = 0;
    _selectionEndLine = model.GetLineCount() - 1;
    _selectionEndChar = model.GetLine(_selectionEndLine).length();
    _caretLineIndex = _selectionEndLine;
    _caretCharIndex = _selectionEndChar;
}

void EditorState::ClearSelection() noexcept
{
    _selectionStartLine = NoSelection;
    _selectionStartChar = NoSelection;
    _selectionEndLine = NoSelection;
    _selectionEndChar = NoSelection;
}

void EditorState::SetSelectionStart(const TextModel& model, size_t lineIndex, size_t characterIndex) noexcept
{
    if (model.GetLineCount() == 0) return;
    if (lineIndex >= model.GetLineCount()) lineIndex = model.GetLineCount() - 1;
    
    const size_t currentLineLen = model.GetLine(lineIndex).length();
    if (characterIndex > currentLineLen) characterIndex = currentLineLen;
    
    // Ensure the selection anchor aligns with a valid grapheme boundary.
    if (characterIndex > 0 && characterIndex < currentLineLen)
    {
        if (_graphemeProvider)
        {
            _cachedBoundaries.clear();
            _graphemeProvider->GetGraphemeBoundaries(model.GetLine(lineIndex), _cachedBoundaries);
        } 
        else
        {
            _cachedBoundaries = { 0, currentLineLen };
        }
        
        vector<size_t>::iterator it = lower_bound(_cachedBoundaries.begin(), _cachedBoundaries.end(), characterIndex);
        if (it != _cachedBoundaries.end() && *it == characterIndex)
        {
            // Exact match found.
        } 
        else if (it != _cachedBoundaries.begin())
        {
            characterIndex = *(--it);
        } 
        else
        {
            characterIndex = 0;
        }
    }

    _selectionStartLine = lineIndex; _selectionStartChar = characterIndex;
    _caretLineIndex = lineIndex; _caretCharIndex = characterIndex;
}

void EditorState::SetSelectionEnd(const TextModel& model, size_t lineIndex, size_t characterIndex) noexcept
{
    if (model.GetLineCount() == 0) return;
    if (lineIndex >= model.GetLineCount()) lineIndex = model.GetLineCount() - 1;
    
    const size_t currentLineLen = model.GetLine(lineIndex).length();
    if (characterIndex > currentLineLen) characterIndex = currentLineLen;
    
    // Ensure the selection terminus aligns with a valid grapheme boundary.
    if (characterIndex > 0 && characterIndex < currentLineLen)
    {
        if (_graphemeProvider)
        {
            _cachedBoundaries.clear();
            _graphemeProvider->GetGraphemeBoundaries(model.GetLine(lineIndex), _cachedBoundaries);
        } 
        else
        {
            _cachedBoundaries = { 0, currentLineLen };
        }
        
        vector<size_t>::iterator it = lower_bound(_cachedBoundaries.begin(), _cachedBoundaries.end(), characterIndex);
        if (it != _cachedBoundaries.end() && *it == characterIndex)
        {
            // Exact match found.
        } 
        else if (it != _cachedBoundaries.begin())
        {
            characterIndex = *(--it);
        } 
        else
        {
            characterIndex = 0;
        }
    }

    _selectionEndLine = lineIndex; _selectionEndChar = characterIndex;
    _caretLineIndex = lineIndex; _caretCharIndex = characterIndex;
}

#pragma endregion