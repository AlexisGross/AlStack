#include "pch.h"
#include "TextModel.h"
#include <stdexcept>

using namespace AlStack::Engine::Core;
using namespace std;

TextModel::TextModel() :
    selectionStartLine(-1), selectionStartChar(-1), selectionEndLine(-1), selectionEndChar(-1),
    caretLineIndex(0), caretCharIndex(0)
{
    textLines.emplace_back(L"");
}

void TextModel::LoadTestData()
{
    textLines.clear();
    for (int index = 0; index < 100000; index++)
    {
        textLines.push_back(L"Línea de prueba estructural número: " + to_wstring(index));
    }
    caretLineIndex = 0;
    caretCharIndex = 0;
}

const wstring& TextModel::GetLine(size_t index) const
{
    if (index >= textLines.size()) throw out_of_range("Índice de línea fuera de límites.");
    return textLines[index];
}

size_t TextModel::GetLineCount() const noexcept
{
    return textLines.size();
}

void TextModel::GetNormalizedSelection(int& outStartLine, int& outStartChar, int& outEndLine, int& outEndChar) const noexcept
{
    if (selectionStartLine < selectionEndLine || (selectionStartLine == selectionEndLine && selectionStartChar <= selectionEndChar))
    {
        outStartLine = selectionStartLine;
        outStartChar = selectionStartChar;
        outEndLine = selectionEndLine;
        outEndChar = selectionEndChar;
    }
    else
    {
        outStartLine = selectionEndLine;
        outStartChar = selectionEndChar;
        outEndLine = selectionStartLine;
        outEndChar = selectionStartChar;
    }
}

bool TextModel::HasSelection() const noexcept
{
    return selectionStartLine != -1 && (selectionStartLine != selectionEndLine || selectionStartChar != selectionEndChar);
}

void TextModel::ClearSelection() noexcept
{
    selectionStartLine = -1;
    selectionEndLine = -1;
}

void TextModel::SetSelectionStart(int lineIndex, int characterIndex) noexcept
{
    selectionStartLine = lineIndex;
    selectionStartChar = characterIndex;
    caretLineIndex = lineIndex;
    caretCharIndex = characterIndex;
}

void TextModel::SetSelectionEnd(int lineIndex, int characterIndex) noexcept
{
    selectionEndLine = lineIndex;
    selectionEndChar = characterIndex;
    caretLineIndex = lineIndex;
    caretCharIndex = characterIndex;
}

void TextModel::SelectAll()
{
    if (textLines.empty()) return;
    selectionStartLine = 0;
    selectionStartChar = 0;
    selectionEndLine = static_cast<int>(textLines.size() - 1);
    selectionEndChar = static_cast<int>(textLines.back().length());
    caretLineIndex = selectionEndLine;
    caretCharIndex = selectionEndChar;
}

void TextModel::DeleteSelection()
{
    if (!HasSelection()) return;

    int startLine, startChar, endLine, endChar;
    GetNormalizedSelection(startLine, startChar, endLine, endChar);

    wstring headString = textLines[startLine];
    wstring tailString = textLines[endLine];

    wstring mergedString = headString.substr(0, startChar) + tailString.substr(endChar);
    textLines[startLine] = mergedString;

    if (endLine > startLine)
    {
        textLines.erase(textLines.begin() + startLine + 1, textLines.begin() + endLine + 1);
    }

    caretLineIndex = startLine;
    caretCharIndex = startChar;
    ClearSelection();
}

void TextModel::InsertText(wstring_view newText)
{
    if (HasSelection())
    {
        DeleteSelection();
    }

    vector<wstring> incomingLines;
    size_t currentPos = 0, lastPos = 0;

    while ((currentPos = newText.find(L'\n', lastPos)) != wstring_view::npos)
    {
        size_t segmentLength = currentPos - lastPos;
        if (segmentLength > 0 && newText[lastPos + segmentLength - 1] == L'\r') segmentLength--;
        incomingLines.emplace_back(newText.substr(lastPos, segmentLength));
        lastPos = currentPos + 1;
    }
    incomingLines.emplace_back(newText.substr(lastPos));

    wstring activeLine = textLines[caretLineIndex];
    wstring stringBeforeCaret = activeLine.substr(0, caretCharIndex);
    wstring stringAfterCaret = activeLine.substr(caretCharIndex);

    if (incomingLines.size() == 1)
    {
        textLines[caretLineIndex] = stringBeforeCaret + incomingLines[0] + stringAfterCaret;
        caretCharIndex += static_cast<int>(incomingLines[0].length());
    }
    else
    {
        textLines[caretLineIndex] = stringBeforeCaret + incomingLines[0];

        vector<wstring> insertionBlock;
        insertionBlock.reserve(incomingLines.size() - 1);

        for (size_t index = 1; index < incomingLines.size() - 1; ++index)
        {
            insertionBlock.push_back(incomingLines[index]);
        }
        insertionBlock.push_back(incomingLines.back() + stringAfterCaret);

        textLines.insert(textLines.begin() + caretLineIndex + 1, insertionBlock.begin(), insertionBlock.end());

        caretLineIndex += static_cast<int>(incomingLines.size() - 1);
        caretCharIndex = static_cast<int>(incomingLines.back().length());
    }
}

void TextModel::MoveCaret(int lineDelta, int charDelta, bool shiftPressed)
{
    if (!shiftPressed)
    {
        ClearSelection();
    }
    else if (!HasSelection())
    {
        selectionStartLine = caretLineIndex;
        selectionStartChar = caretCharIndex;
    }

    if (charDelta != 0)
    {
        caretCharIndex += charDelta;
        if (caretCharIndex < 0 && caretLineIndex > 0)
        {
            caretLineIndex--;
            caretCharIndex = static_cast<int>(textLines[caretLineIndex].length());
        }
        else if (caretCharIndex > static_cast<int>(textLines[caretLineIndex].length()) && caretLineIndex < static_cast<int>(textLines.size() - 1))
        {
            caretLineIndex++;
            caretCharIndex = 0;
        }
        caretCharIndex = (max)(0, (min)(static_cast<int>(textLines[caretLineIndex].length()), caretCharIndex));
    }

    if (lineDelta != 0)
    {
        caretLineIndex += lineDelta;
        caretLineIndex = (max)(0, (min)(static_cast<int>(textLines.size() - 1), caretLineIndex));
        caretCharIndex = (min)(caretCharIndex, static_cast<int>(textLines[caretLineIndex].length()));
    }

    if (shiftPressed)
    {
        selectionEndLine = caretLineIndex;
        selectionEndChar = caretCharIndex;
    }
}