#include "pch.h"

// 1. Standard Library Includes
#include <cassert>

// 2. Project Includes
#include "TextModel.h"

using namespace AlStack::Engine::Document;
using namespace std;

// ==========================================
// 1. Lifecycle
// ==========================================
#pragma region 1. Lifecycle

TextModel::TextModel()
{
    // Initialize the text model with a single, empty line to represent an empty document.
    _textLines.emplace_back(L"");
}

#pragma endregion

// ==========================================
// 2. Data Retrieval
// ==========================================
#pragma region 2. Data Retrieval

const wstring& TextModel::GetLine(size_t index) const
{
    assert(index < _textLines.size() && "Line index is out of bounds");
    return _textLines[index];
}

size_t TextModel::GetLineCount() const noexcept
{
    return _textLines.size();
}

#pragma endregion

// ==========================================
// 3. Document Mutations
// ==========================================
#pragma region 3. Document Mutations

void TextModel::InsertText(size_t line, size_t character, wstring_view newText, size_t& outEndLine, size_t& outEndChar)
{
    assert(line < _textLines.size() && "Insertion line is out of bounds");
    assert(character <= _textLines[line].length() && "Insertion character index is out of bounds");

    // If the inserted text is empty, the cursor remains exactly where it started.
    if (newText.empty())
    {
        outEndLine = line;
        outEndChar = character;
        return;
    }

    vector<wstring_view> incomingLines;
    size_t lastPos = 0;
    const size_t length = newText.length();

    // Split the incoming text into discrete lines based on carriage return or line feed sequences.
    while (lastPos < length)
    {
        size_t breakPos = newText.find_first_of(L"\r\n", lastPos);
        if (breakPos == wstring_view::npos) break;

        incomingLines.emplace_back(newText.substr(lastPos, breakPos - lastPos));

        // Skip the CRLF pair together, otherwise just skip the single LF or CR.
        if (newText[breakPos] == L'\r' && breakPos + 1 < length && newText[breakPos + 1] == L'\n')
        {
            lastPos = breakPos + 2;
        }
        else
        {
            lastPos = breakPos + 1;
        }
    }
    
    // Append any remaining text after the final line break.
    incomingLines.emplace_back(newText.substr(lastPos));

    if (incomingLines.size() == 1)
    {
        // Simple insertion on a single line.
        _textLines[line].insert(character, incomingLines[0]);
        outEndLine = line;
        outEndChar = character + incomingLines[0].length();
    }
    else
    {
        // Multi-line insertion: split the current line into two segments.
        wstring stringAfterCaret = _textLines[line].substr(character);

        // Terminate the first part of the split line and append the first incoming line.
        _textLines[line].erase(character);
        _textLines[line].append(incomingLines[0]);

        const size_t linesToAdd = incomingLines.size() - 1;
        vector<wstring> newPreparedLines;
        newPreparedLines.reserve(linesToAdd);

        // Prepare the intermediate lines.
        for (size_t index = 1; index < linesToAdd; ++index)
        {
            newPreparedLines.emplace_back(incomingLines[index]);
        }

        // The final new line absorbs the remainder of the originally split line.
        wstring lastLine(incomingLines.back());
        lastLine.append(stringAfterCaret);
        newPreparedLines.emplace_back(move(lastLine));

        outEndLine = line + linesToAdd;
        outEndChar = incomingLines.back().length();

        // Insert the prepared lines seamlessly into the middle of the document's structure.
        _textLines.insert(
            _textLines.begin() + (outEndLine - linesToAdd + 1),
            make_move_iterator(newPreparedLines.begin()),
            make_move_iterator(newPreparedLines.end())
        );
    }
}

void TextModel::DeleteText(size_t startLine, size_t startChar, size_t endLine, size_t endChar)
{
    assert(startLine < _textLines.size() && "Start line is out of bounds");
    assert(endLine < _textLines.size() && "End line is out of bounds");
    assert(startLine <= endLine && "Start line cannot be greater than end line");
    assert(startChar <= _textLines[startLine].length() && "Start character is out of bounds");
    assert(endChar <= _textLines[endLine].length() && "End character is out of bounds");

    if (startLine == endLine)
    {
        // Single line deletion.
        _textLines[startLine].erase(startChar, endChar - startChar);
    }
    else
    {
        // Multi-line deletion requires merging the unaltered prefix of the start line 
        // with the unaltered suffix of the end line.
        const wstring& tailString = _textLines[endLine];
        wstring& headString = _textLines[startLine];

        headString.erase(startChar);
        headString.append(tailString, endChar, wstring::npos);

        // Remove the internal lines that were fully engulfed by the deletion span.
        _textLines.erase(_textLines.begin() + startLine + 1, _textLines.begin() + endLine + 1);
    }
}

#pragma endregion