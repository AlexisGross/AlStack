#include "pch.h"
// 1. Standard / SDK Includes
#include <algorithm>
#include <cwctype>

// 2. Project Includes
#include "TextEditorController.h"
#include "Document/EditorState.h"
#include "Document/TextModel.h"
#include "Document/LineOffsetIndexer.h"
#include "Primitives/TextRenderer.h"
#include "Primitives/TsfManager.h"
#include "TextAnalysis/UnicodeAnalyzer.h"

using namespace AlStack::Engine::Document;
using namespace AlStack::Engine::TextAnalysis;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace Microsoft::Graphics::Canvas::Text;
using namespace Microsoft::Graphics::Canvas::UI::Xaml;
using namespace Microsoft::Graphics::Canvas;
using namespace Platform;
using namespace Windows::ApplicationModel::DataTransfer;
using namespace Windows::Data::Text;
using namespace Windows::Devices::Input;
using namespace Windows::Foundation;
using namespace Windows::System;
using namespace Windows::UI::Core;
using namespace Windows::UI::Input;
using namespace Windows::UI::Text;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI;
using namespace concurrency;
using namespace std;

// ==========================================
// 3. Lifecycle & Teardown
// ==========================================
#pragma region 3. Lifecycle & Teardown

TextEditorController::TextEditorController() :
    _textModel(make_unique<TextModel>()),
    _editorState(make_unique<EditorState>()),
    _offsetIndexer(make_unique<LineOffsetIndexer>()),
    _textRenderer(ref new TextRenderer()),
    _currentLineHeight(0.0f),
    _currentMaxLineWidth(0.0f),
    _lastClickTimestamp(0),
    _activeTextFormat(ref new CanvasTextFormat()),
    _consecutiveClickCount(0),
    _isPointerSelecting(false),
    _isCaretCurrentlyVisible(false),
    _acceptsReturn(false),
    _estimatedAverageCharWidth(8.0f)
{
    // Initialize the TSF manager to handle text input services.
    _tsfManager = ref new TsfManager(this);
    
    // Ensure the offset indexer has at least one tracked line.
    _offsetIndexer->Initialize(1);
    
    // Bind the grapheme provider to the editor state for caret movement logic.
    _editorState->SetGraphemeProvider(_graphemeProviderImpl);

    // Set up the blinking caret timer using standard UI metrics.
    constexpr long long CaretBlinkRateTicks = 500 * 10000LL;
    _caretTimer = ref new Windows::UI::Xaml::DispatcherTimer();
    _caretTimer->Interval = TimeSpan{ CaretBlinkRateTicks };
    Platform::WeakReference weakThis(this);
    _caretTimerToken = _caretTimer->Tick += ref new Windows::Foundation::EventHandler<Platform::Object^>(
        [weakThis](Platform::Object^ sender, Platform::Object^ args) {
            auto strongThis = weakThis.Resolve<TextEditorController>();
            if (strongThis != nullptr) strongThis->OnCaretTimerTick(sender, args);
        });
}

TextEditorController::~TextEditorController()
{
    
}

void TextEditorController::Teardown()
{
    // Tear down the TSF manager to unhook any OS-level text services.
    if (_tsfManager != nullptr)
    {
        _tsfManager->Teardown();
    }

    // Clean up the caret timer to prevent memory leaks and ghost ticks.
    if (_caretTimer != nullptr)
    {
        _caretTimer->Tick -= _caretTimerToken;
        _caretTimer->Stop();
    }

    // Clear layout caches to release Win2D objects.
    _layoutMap.clear();
    _layoutList.clear();

    // Detach from the visual tree elements.
    _boundCanvasSurface = nullptr;
    _boundScrollViewer = nullptr;
}
#pragma endregion

// ==========================================
// 4. Configuration & Binding
// ==========================================
#pragma region 4. Configuration & Binding

void TextEditorController::BindVisualSurface(CanvasVirtualControl^ canvasSurface, Windows::UI::Xaml::Controls::ScrollViewer^ scrollViewer)
{
    using namespace Windows::UI::Xaml::Controls;
    _boundCanvasSurface = canvasSurface;
    _boundScrollViewer = scrollViewer;
}

void TextEditorController::SetFontConfiguration(
    FontFamily^ fontFamily,
    double fontSize,
    FontWeight fontWeight,
    FontStyle fontStyle)
{
    _activeTextFormat = ref new CanvasTextFormat();
    wstring resolvedFontFamilyName(fontFamily->Source->Data());
    if (resolvedFontFamilyName.find(L"Segoe UI Emoji") == wstring::npos)
    {
        resolvedFontFamilyName += L", Segoe UI Emoji";
    }
    _activeTextFormat->FontFamily = ref new String(resolvedFontFamilyName.c_str());
    _activeTextFormat->FontSize = static_cast<float>(fontSize);
    _activeTextFormat->FontWeight = fontWeight;
    _activeTextFormat->FontStyle = fontStyle;
    _activeTextFormat->Options = CanvasDrawTextOptions::EnableColorFont;
}
#pragma endregion

// ==========================================
// 5. Input Processing
// ==========================================
#pragma region 5. Input Processing

void TextEditorController::ProcessPointerPressed(PointerRoutedEventArgs^ arguments)
{
    if (arguments->Pointer->PointerDeviceType != PointerDeviceType::Mouse || _boundCanvasSurface == nullptr) return;

    PointerPoint^ mousePointerPoint = arguments->GetCurrentPoint(_boundCanvasSurface);
    if (!mousePointerPoint->Properties->IsLeftButtonPressed) return;

    uint64_t currentTimestamp = mousePointerPoint->Timestamp;
    Point currentPosition = mousePointerPoint->Position;
    double deltaX = currentPosition.X - _lastClickPosition.X;
    double deltaY = currentPosition.Y - _lastClickPosition.Y;
    double distanceSquared = (deltaX * deltaX) + (deltaY * deltaY);
    uint64_t elapsedMicroseconds = currentTimestamp - _lastClickTimestamp;

    Windows::UI::ViewManagement::UISettings^ uiSettings = ref new Windows::UI::ViewManagement::UISettings();
    uint64_t doubleClickTime = static_cast<uint64_t>(uiSettings->DoubleClickTime) * 1000ULL;

    if (elapsedMicroseconds <= doubleClickTime && distanceSquared <= 25.0) _consecutiveClickCount++;
    else _consecutiveClickCount = 1;

    _lastClickTimestamp = currentTimestamp;
    _lastClickPosition = currentPosition;

    if (_consecutiveClickCount >= 3 && _consecutiveClickCount % 2 == 1)
    {
        size_t clickedLineIndex = 0;
        size_t clickedCharacterIndex = 0;
        GetPointerHitInfo(currentPosition, clickedLineIndex, clickedCharacterIndex);

        _editorState->ClearSelection();
        _editorState->SetSelectionStart(*_textModel, clickedLineIndex, 0);

        if (clickedLineIndex + 1 < _textModel->GetLineCount())
        {
            _editorState->SetSelectionEnd(*_textModel, clickedLineIndex + 1, 0);
        }
        else
        {
            size_t lineCharacterLength = _textModel->GetLine(clickedLineIndex).length();
            _editorState->SetSelectionEnd(*_textModel, clickedLineIndex, lineCharacterLength);
        }

        RestartCaretBlinkTimer();
        _boundCanvasSurface->Invalidate();
        _tsfManager->NotifySelectionChanged();
        return;
    }

    _isPointerSelecting = true;
    size_t clickedLineIndex = 0;
    size_t clickedCharacterIndex = 0;
    GetPointerHitInfo(mousePointerPoint->Position, clickedLineIndex, clickedCharacterIndex);

    CoreVirtualKeyStates shiftKeyState = CoreWindow::GetForCurrentThread()->GetKeyState(VirtualKey::Shift);
    if ((shiftKeyState & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down)
    {
        if (!_editorState->HasSelection()) _editorState->SetSelectionStart(*_textModel, _editorState->GetCaretLine(), _editorState->GetCaretChar());
        _editorState->SetSelectionEnd(*_textModel, clickedLineIndex, clickedCharacterIndex);
    }
    else
    {
        _editorState->ClearSelection();
        _editorState->SetSelectionStart(*_textModel, clickedLineIndex, clickedCharacterIndex);
        _editorState->SetSelectionEnd(*_textModel, clickedLineIndex, clickedCharacterIndex);
    }

    RestartCaretBlinkTimer();
    _boundCanvasSurface->Invalidate();
    _tsfManager->NotifySelectionChanged();
}

void TextEditorController::ProcessPointerMoved(PointerRoutedEventArgs^ arguments)
{
    if (_boundCanvasSurface == nullptr || !_isPointerSelecting) return;

    PointerPoint^ currentPointerPoint = arguments->GetCurrentPoint(_boundCanvasSurface);
    CoreWindow^ currentCoreWindow = CoreWindow::GetForCurrentThread();
    bool isLeftButtonDown = false;

    if (currentCoreWindow != nullptr)
    {
        CoreVirtualKeyStates buttonKeyState = currentCoreWindow->GetKeyState(VirtualKey::LeftButton);
        isLeftButtonDown = (buttonKeyState & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down;
    }

    if (isLeftButtonDown)
    {
        size_t anchorLineIndex = 0;
        size_t anchorCharacterIndex = 0;
        GetPointerHitInfo(_lastClickPosition, anchorLineIndex, anchorCharacterIndex);
        _editorState->SetSelectionStart(*_textModel, anchorLineIndex, anchorCharacterIndex);

        size_t dragLineIndex = 0;
        size_t dragCharacterIndex = 0;
        GetPointerHitInfo(currentPointerPoint->Position, dragLineIndex, dragCharacterIndex);
        _editorState->SetSelectionEnd(*_textModel, dragLineIndex, dragCharacterIndex);

        RestartCaretBlinkTimer();
        _boundCanvasSurface->Invalidate();
        ScrollViewportToCaret();
    }
    else _isPointerSelecting = false;
}

void TextEditorController::ProcessPointerReleased(PointerRoutedEventArgs^ arguments)
{
    _isPointerSelecting = false;
    _tsfManager->NotifySelectionChanged();
}

void TextEditorController::ProcessDoubleTapped(DoubleTappedRoutedEventArgs^ arguments)
{
    if (_boundCanvasSurface == nullptr) return;

    Point hitPoint = arguments->GetPosition(_boundCanvasSurface);
    size_t clickedLineIndex = 0;
    size_t clickedCharacterIndex = 0;
    GetPointerHitInfo(hitPoint, clickedLineIndex, clickedCharacterIndex, false);

    if (clickedLineIndex >= _textModel->GetLineCount()) return;

    const wstring& lineText = _textModel->GetLine(clickedLineIndex);
    if (lineText.empty()) return;

    size_t rawIndex = min(static_cast<size_t>(clickedCharacterIndex), lineText.length());
    size_t scanIndex = UnicodeAnalyzer::GetNextGraphemeBoundary(lineText, rawIndex);
    
    size_t wordStartIndex = UnicodeAnalyzer::GetPreviousWordBoundary(lineText, scanIndex);
    size_t wordEndIndex = UnicodeAnalyzer::GetNextWordBoundary(lineText, wordStartIndex);

    _editorState->ClearSelection();
    _editorState->SetSelectionStart(*_textModel, clickedLineIndex, wordStartIndex);
    _editorState->SetSelectionEnd(*_textModel, clickedLineIndex, wordEndIndex);

    RestartCaretBlinkTimer();
    _boundCanvasSurface->Invalidate();
    _tsfManager->NotifySelectionChanged();
}

void TextEditorController::ProcessKeyDown(Windows::UI::Xaml::Input::KeyRoutedEventArgs^ arguments)
{
    CoreWindow^ window = CoreWindow::GetForCurrentThread();
    CoreVirtualKeyStates controlKeyState = window->GetKeyState(VirtualKey::Control);
    CoreVirtualKeyStates shiftKeyState = window->GetKeyState(VirtualKey::Shift);
    bool isControlActive = (controlKeyState & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down;
    bool isShiftActive = (shiftKeyState & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down;

    VirtualKey virtualKey = arguments->Key;

    if (isControlActive)
    {
        if (virtualKey == VirtualKey::C) { ExecuteCopy(); arguments->Handled = true; return; }
        if (virtualKey == VirtualKey::X) { ExecuteCut(); arguments->Handled = true; return; }
        if (virtualKey == VirtualKey::V) { ExecutePaste(); arguments->Handled = true; return; }
        if (virtualKey == VirtualKey::A) { ExecuteSelectAll(); arguments->Handled = true; return; }
    }

    ptrdiff_t verticalMoveDelta = 0;
    ptrdiff_t horizontalMoveDelta = 0;
    size_t visibleLineCount = (_boundScrollViewer != nullptr && _currentLineHeight >= 1.0f) ? static_cast<size_t>(_boundScrollViewer->ViewportHeight / _currentLineHeight) : 10;
    bool didCursorMove = false;

    switch (virtualKey)
    {
    case VirtualKey::Left:     horizontalMoveDelta = -1; break;
    case VirtualKey::Right:    horizontalMoveDelta = 1;  break;
    case VirtualKey::Up:       verticalMoveDelta = -1;   break;
    case VirtualKey::Down:     verticalMoveDelta = 1;    break;
    case VirtualKey::PageUp:   verticalMoveDelta = -static_cast<ptrdiff_t>(visibleLineCount); break;
    case VirtualKey::PageDown: verticalMoveDelta = static_cast<ptrdiff_t>(visibleLineCount); break;
    case VirtualKey::Home:     _editorState->MoveCaretToLineStart(*_textModel, isShiftActive); didCursorMove = true; break;
    case VirtualKey::End:      _editorState->MoveCaretToLineEnd(*_textModel, isShiftActive); didCursorMove = true; break;
    case VirtualKey::Back:
    {
        if (_editorState->HasSelection() || _editorState->GetCaretChar() > 0 || _editorState->GetCaretLine() > 0)
        {
            if (_notifyTextChanging) _notifyTextChanging();
            if (!_editorState->HasSelection())
            {
                if (isControlActive) _editorState->MoveCaretWord(*_textModel, false, true);
                else _editorState->MoveCaret(*_textModel, 0, -1, true);
            }

            size_t startLine, startCharacter, endLine, endCharacter;
            _editorState->GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);
            ptrdiff_t startAbsoluteOffset = _offsetIndexer->GetAbsoluteOffset(startLine) + startCharacter;
            ptrdiff_t removedCharacterCount = (_offsetIndexer->GetAbsoluteOffset(endLine) + endCharacter) - startAbsoluteOffset;

            size_t linesRemoved = endLine - startLine;
            _textModel->DeleteText(startLine, startCharacter, endLine, endCharacter);
            _editorState->SetCaretPosition(startLine, startCharacter);
            _editorState->ClearSelection();

            RecalculateSurgicalLayout(startLine, linesRemoved, 0);

            arguments->Handled = true;
            didCursorMove = true;
            if (_notifyTextChanged) _notifyTextChanged();
            // [ASSUMED RISK]: TsfManager (Text Services Framework) requires int32_t values for absolute offsets.
            // We assume that the total size of the active document will never exceed 2GB of continuous characters, 
            // which is a limit inherent to the Windows UI architecture for TextBox.
            _tsfManager->NotifyTextChanged(
                static_cast<int>(min(startAbsoluteOffset, static_cast<ptrdiff_t>(INT32_MAX))), 
                static_cast<int>(min(removedCharacterCount, static_cast<ptrdiff_t>(INT32_MAX))), 0);
        }
        break;
    }
    case VirtualKey::Delete:
    {
        if (_editorState->HasSelection() ||
            _editorState->GetCaretChar() < _textModel->GetLine(_editorState->GetCaretLine()).length() ||
            _editorState->GetCaretLine() < _textModel->GetLineCount() - 1)
        {
            if (_notifyTextChanging) _notifyTextChanging();
            if (!_editorState->HasSelection())
            {
                if (isControlActive) _editorState->MoveCaretWord(*_textModel, true, true);
                else _editorState->MoveCaret(*_textModel, 0, 1, true);
            }

            size_t startLine, startCharacter, endLine, endCharacter;
            _editorState->GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);
            ptrdiff_t startAbsoluteOffset = _offsetIndexer->GetAbsoluteOffset(startLine) + startCharacter;
            ptrdiff_t removedCharacterCount = (_offsetIndexer->GetAbsoluteOffset(endLine) + endCharacter) - startAbsoluteOffset;

            size_t linesRemoved = endLine - startLine;
            _textModel->DeleteText(startLine, startCharacter, endLine, endCharacter);
            _editorState->SetCaretPosition(startLine, startCharacter);
            _editorState->ClearSelection();

            RecalculateSurgicalLayout(startLine, linesRemoved, 0);

            arguments->Handled = true;
            didCursorMove = true;
            if (_notifyTextChanged) _notifyTextChanged();
            _tsfManager->NotifyTextChanged(
                static_cast<int>(min(startAbsoluteOffset, static_cast<ptrdiff_t>(INT32_MAX))), 
                static_cast<int>(min(removedCharacterCount, static_cast<ptrdiff_t>(INT32_MAX))), 0);
        }
        break;
    }
    case VirtualKey::Enter:
    {
        if (_acceptsReturn)
        {
            ptrdiff_t caretAbsoluteOffset = _offsetIndexer->GetAbsoluteOffset(_editorState->GetCaretLine()) + _editorState->GetCaretChar();
            PerformSurgicalInsert(L"\n");
            arguments->Handled = true;
            didCursorMove = true;
            _tsfManager->NotifyTextChanged(static_cast<int>(min(caretAbsoluteOffset, static_cast<ptrdiff_t>(INT32_MAX))), 0, static_cast<int>(NewlineCharacterLength));
        }
        break;
    }
    default:
        break;
    }

    if (verticalMoveDelta != 0 || horizontalMoveDelta != 0)
    {
        if (isControlActive && verticalMoveDelta == 0)
        {
            _editorState->MoveCaretWord(*_textModel, horizontalMoveDelta > 0, isShiftActive);
        } else
        {
            _editorState->MoveCaret(*_textModel, verticalMoveDelta, horizontalMoveDelta, isShiftActive);
        }
        didCursorMove = true;
    }

    if (didCursorMove)
    {
        RestartCaretBlinkTimer();
        if (_boundCanvasSurface != nullptr) _boundCanvasSurface->Invalidate();
        ScrollViewportToCaret();
        _tsfManager->NotifySelectionChanged();
        arguments->Handled = true;
    }
}

void TextEditorController::ProcessPointerCanceled()
{
    _isPointerSelecting = false;
    _tsfManager->NotifySelectionChanged();
}
#pragma endregion

// ==========================================
// 6. Layout & Rendering Directives
// ==========================================
#pragma region 6. Layout & Rendering Directives

void TextEditorController::ForceFullLayoutRecalculation()
{
    const size_t lineCount = _textModel->GetLineCount();
    if (lineCount == 0) return;

    vector<size_t> lineLengthVector(lineCount, 0);
    vector<pair<size_t, size_t>> topLongestLines; 
    auto heapComp = [](const pair<size_t, size_t>& a, const pair<size_t, size_t>& b) { return a.first > b.first; };
    
    for (size_t lineIndex = 0; lineIndex < lineCount; ++lineIndex)
    {
        size_t lineLength = _textModel->GetLine(lineIndex).length();
        lineLengthVector[lineIndex] = lineLength;

        if (topLongestLines.size() < 50)
        {
            topLongestLines.push_back({lineLength, lineIndex});
            if (topLongestLines.size() == 50)
            {
                make_heap(topLongestLines.begin(), topLongestLines.end(), heapComp);
            }
        } else if (lineLength > topLongestLines.front().first)
        {
            pop_heap(topLongestLines.begin(), topLongestLines.end(), heapComp);
            topLongestLines.back() = {lineLength, lineIndex};
            push_heap(topLongestLines.begin(), topLongestLines.end(), heapComp);
        }
    }
    
    _offsetIndexer->RebuildFromLengths(lineLengthVector, NewlineCharacterLength);

    if (_activeTextFormat == nullptr) return;

    CanvasTextLayout^ sampleLayout;
    try {
        CanvasDevice^ sharedDevice = CanvasDevice::GetSharedDevice();
        StringReference sampleStringReference(L"Wj", 2);
        sampleLayout = ref new CanvasTextLayout(sharedDevice, sampleStringReference, _activeTextFormat, 0.0f, 0.0f);
        _currentLineHeight = sampleLayout->LineMetrics[0].Height;
        _estimatedAverageCharWidth = sampleLayout->LayoutBounds.Width / 2.0f;
    } catch (Platform::Exception^ e) {
        if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) return;
        throw;
    }

    _layoutMap.clear();
    _layoutList.clear();
    _lineWidthsCache.assign(_textModel->GetLineCount(), -1.0f);

    float exactMaxLineWidth = 0.0f;

    for (const pair<size_t, size_t>& candidate : topLongestLines)
    {
        const wstring& lineString = _textModel->GetLine(candidate.second);
        if (lineString.empty()) continue;
        
        StringReference lineReference(lineString.c_str(), lineString.length());
        CanvasTextLayout^ exactLayout;
        try {
            exactLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), lineReference, _activeTextFormat, MaxLayoutWidthConstraint, MaxLayoutHeightConstraint);
            exactLayout->WordWrapping = CanvasWordWrapping::NoWrap;
        } catch (Platform::Exception^) {
            continue;
        }
        float actualWidth = exactLayout->LayoutBounds.Width;
        
        _lineWidthsCache[candidate.second] = actualWidth;
        if (actualWidth > exactMaxLineWidth)
        {
            exactMaxLineWidth = actualWidth;
        }
    }

    _currentMaxLineWidth = exactMaxLineWidth;

    if (_boundCanvasSurface != nullptr)
    {
        _boundCanvasSurface->Width = _currentMaxLineWidth + CanvasHorizontalPadding;
        _boundCanvasSurface->Height = static_cast<float>(lineCount) * _currentLineHeight;
        _boundCanvasSurface->Invalidate();
    }
}

void TextEditorController::RecalculateSurgicalLayout(size_t startLine, size_t linesRemoved, size_t linesAdded)
{
    const size_t lineCount = _textModel->GetLineCount();
    if (lineCount == 0 || _currentLineHeight == 0.0f)
    {
        ForceFullLayoutRecalculation();
        return;
    }

    if (linesRemoved > 0 || linesAdded > 0)
    {
        ptrdiff_t delta = static_cast<ptrdiff_t>(linesAdded) - static_cast<ptrdiff_t>(linesRemoved);
        _layoutMap.clear();
        for (auto it = _layoutList.begin(); it != _layoutList.end(); )
        {
            if (it->first < startLine)
            {
                _layoutMap[it->first] = it;
                ++it;
            } else if (it->first > startLine + linesRemoved)
            {
                it->first += delta;
                _layoutMap[it->first] = it;
                ++it;
            } else
            {
                it = _layoutList.erase(it);
            }
        }
        
        if (linesRemoved > 0)
        {
            _lineWidthsCache.erase(_lineWidthsCache.begin() + startLine + 1, _lineWidthsCache.begin() + startLine + 1 + linesRemoved);
        }
        if (linesAdded > 0)
        {
            _lineWidthsCache.insert(_lineWidthsCache.begin() + startLine + 1, linesAdded, -1.0f);
        }
    }
    
    // Always invalidate the original line since it was the insertion/modification point
    auto layoutIt = _layoutMap.find(startLine);
    if (layoutIt != _layoutMap.end())
    {
        _layoutList.erase(layoutIt->second);
        _layoutMap.erase(layoutIt);
    }
    if (startLine < _lineWidthsCache.size())
    {
        _lineWidthsCache[startLine] = -1.0f;
    }

    // Instantiate layouts for the modified base line and any new lines, avoiding double instantiation later.
    size_t linesToCache = 1 + static_cast<size_t>(linesAdded);
    for (size_t index = 0; index < linesToCache; ++index)
    {
        size_t currentLineIndex = startLine + index;
        if (currentLineIndex < lineCount)
        {
            const wstring& lineString = _textModel->GetLine(currentLineIndex);
            StringReference lineReference(lineString.c_str(), lineString.length());
            CanvasTextLayout^ exactLayout;
            try {
                exactLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), lineReference, _activeTextFormat, MaxLayoutWidthConstraint, MaxLayoutHeightConstraint);
                exactLayout->WordWrapping = CanvasWordWrapping::NoWrap;
                exactLayout->Options = CanvasDrawTextOptions::EnableColorFont;
            } catch (Platform::Exception^ e) {
                if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) continue;
                throw;
            }
            
            if (currentLineIndex < _lineWidthsCache.size())
            {
                _lineWidthsCache[currentLineIndex] = exactLayout->LayoutBounds.Width;
            }
            
            _layoutList.push_front({currentLineIndex, exactLayout});
            _layoutMap[currentLineIndex] = _layoutList.begin();
            
            if (_layoutList.size() > 500)
            {
                auto last = _layoutList.end();
                --last;
                _layoutMap.erase(last->first);
                _layoutList.pop_back();
            }
        }
    }

    // Ultra-fast O(N) scan (14us for 100k lines) to deterministically find the new maximum width and always shrink correctly
    if (!_lineWidthsCache.empty())
    {
        _currentMaxLineWidth = 0.0f;
        for (float widthVal : _lineWidthsCache)
        {
            if (widthVal > _currentMaxLineWidth) _currentMaxLineWidth = widthVal;
        }
    } else
    {
        _currentMaxLineWidth = 0.0f;
    }

    if (linesRemoved > 0 || linesAdded > 0)
    {
        vector<size_t> lineLengthVector(lineCount, 0);
        for (size_t index = 0; index < lineCount; ++index)
        {
            lineLengthVector[index] = _textModel->GetLine(index).length();
        }
        _offsetIndexer->RebuildFromLengths(lineLengthVector, NewlineCharacterLength);
    } else
    {
        // O(log N) optimization for typing characters on the same line
        ptrdiff_t currentLength = static_cast<ptrdiff_t>(_textModel->GetLine(startLine).length());
        ptrdiff_t oldLength = _offsetIndexer->GetAbsoluteOffset(startLine + 1) - _offsetIndexer->GetAbsoluteOffset(startLine) - NewlineCharacterLength;
        // The last line does not add NewlineCharacterLength in LineOffsetIndexer (this is handled by RebuildFromLengths)
        if (startLine == lineCount - 1)
        {
            oldLength += NewlineCharacterLength; 
        }
        ptrdiff_t delta = currentLength - oldLength;
        if (delta != 0)
        {
            _offsetIndexer->AddLengthDelta(startLine, delta);
        }
    }

    if (_boundCanvasSurface != nullptr)
    {
        double newWidth = static_cast<double>(_currentMaxLineWidth + CanvasHorizontalPadding);
        double newHeight = static_cast<double>(static_cast<float>(lineCount) * _currentLineHeight);

        if (_boundCanvasSurface->Width != newWidth) _boundCanvasSurface->Width = newWidth;
        if (_boundCanvasSurface->Height != newHeight) _boundCanvasSurface->Height = newHeight;

        float invalidationY = static_cast<float>(startLine) * _currentLineHeight;
        SafeInvalidateSurfaceRect(0.0f, invalidationY, static_cast<float>(newWidth), static_cast<float>(newHeight) - invalidationY);
    }
}

void TextEditorController::PerformSurgicalInsert(String^ textInput)
{
    if (textInput == nullptr) return;

    wstring incomingText(textInput->Data(), textInput->Length());
    if (!_acceptsReturn)
    {
        incomingText.erase(remove_if(incomingText.begin(), incomingText.end(), [](wchar_t c){ return c == L'\r' || c == L'\n'; }), incomingText.end());
    }

    if (_notifyTextChanging) _notifyTextChanging();
    
    size_t startLine = _editorState->GetCaretLine();
    size_t startChar = _editorState->GetCaretChar();
    
    size_t linesRemoved = 0;
    if (_editorState->HasSelection())
    {
        size_t endLine, endChar;
        _editorState->GetNormalizedSelection(startLine, startChar, endLine, endChar);
        linesRemoved = endLine - startLine;
        _textModel->DeleteText(startLine, startChar, endLine, endChar);
        _editorState->SetCaretPosition(startLine, startChar);
        _editorState->ClearSelection();
    }

    size_t outEndLine, outEndChar;
    size_t beforeLineCount = _textModel->GetLineCount();
    _textModel->InsertText(startLine, startChar, wstring_view(incomingText.c_str(), incomingText.length()), outEndLine, outEndChar);
    size_t afterLineCount = _textModel->GetLineCount();
    
    size_t linesAdded = afterLineCount - beforeLineCount;
    
    _editorState->SetCaretPosition(outEndLine, outEndChar);
    RecalculateSurgicalLayout(startLine, linesRemoved, linesAdded);

    ScrollViewportToCaret();
    if (_notifyTextChanged) _notifyTextChanged();
}

void TextEditorController::SetTextFromProperty(String^ text)
{
    _textModel = make_unique<TextModel>();
    _editorState = make_unique<EditorState>();
    _offsetIndexer = make_unique<LineOffsetIndexer>();

    _offsetIndexer->Initialize(1);
    _editorState->SetGraphemeProvider(_graphemeProviderImpl);

    size_t outEndL, outEndC;
    _textModel->InsertText(0, 0, text->Data(), outEndL, outEndC);
    
    ForceFullLayoutRecalculation();
}

size_t TextEditorController::GetTextLength()
{
    size_t lastLine = _textModel->GetLineCount() - 1;
    return _offsetIndexer->GetAbsoluteOffset(lastLine) + _textModel->GetLine(lastLine).length();
}
void TextEditorController::RenderSurfaceRegion(CanvasDrawingSession^ drawSession, Rect renderRegion, Color textColor, Color selectionColor, Color selectedTextColor)
{
    size_t renderStartLine = max(static_cast<size_t>(0), static_cast<size_t>(renderRegion.Top / _currentLineHeight));
    size_t renderEndLine = min(_textModel->GetLineCount() > 0 ? _textModel->GetLineCount() - 1 : 0, static_cast<size_t>(renderRegion.Bottom / _currentLineHeight));
    size_t margin = 20;
    size_t keepStart = (renderStartLine > margin) ? renderStartLine - margin : 0;
    size_t keepEnd = renderEndLine + margin;

    // Manual cache eviction based on view boundaries is no longer needed 
    // because GetLineLayout now uses a bounded LRU Cache (layoutList/Map) 
    // capped at 500 items, which safely handles eviction automatically.

    function<CanvasTextLayout^(size_t)> layoutProviderCallback = [this](size_t targetLineIndex) -> CanvasTextLayout^
        {
        return this->GetLineLayout(targetLineIndex);
        };

    _textRenderer->Render(drawSession, _textModel.get(), layoutProviderCallback, renderRegion, _currentLineHeight, textColor, selectionColor, selectedTextColor, _isCaretCurrentlyVisible, _editorState.get());
}
#pragma endregion

// ==========================================
// 7. Properties
// ==========================================
#pragma region 7. Properties

bool TextEditorController::IsCaretVisible::get() { return _isCaretCurrentlyVisible; }
void TextEditorController::IsCaretVisible::set(bool value)
{
    if (_isCaretCurrentlyVisible != value)
    {
        _isCaretCurrentlyVisible = value;
        if (_boundCanvasSurface != nullptr)
        {
            float caretPositionY = static_cast<float>(_editorState->GetCaretLine()) * _currentLineHeight;
            SafeInvalidateSurfaceRect(0.0f, caretPositionY, _currentMaxLineWidth + CanvasHorizontalPadding, _currentLineHeight);
        }
    }
}

bool TextEditorController::AcceptsReturn::get() { return _acceptsReturn; }
void TextEditorController::AcceptsReturn::set(bool value) { _acceptsReturn = value; }
float TextEditorController::LineHeight::get() { return _currentLineHeight; }
float TextEditorController::MaxLineWidth::get() { return _currentMaxLineWidth; }

#pragma endregion

// ==========================================
// 8. Explicit Interface Implementations
// ==========================================
#pragma region 8. Explicit Interface Implementations

void TextEditorController::ExecuteCut()
{
    ExecuteCopy();
    if (_editorState->HasSelection())
    {
        if (_notifyTextChanging) _notifyTextChanging();
        
        size_t startLine, startCharacter, endLine, endCharacter;
        _editorState->GetNormalizedSelection(startLine, startCharacter, endLine, endCharacter);
        size_t linesRemoved = endLine - startLine;
        
        _textModel->DeleteText(startLine, startCharacter, endLine, endCharacter);
        _editorState->SetCaretPosition(startLine, startCharacter);
        _editorState->ClearSelection();
        
        RecalculateSurgicalLayout(startLine, linesRemoved, 0);
        
        if (_boundCanvasSurface != nullptr) _boundCanvasSurface->Invalidate();
        if (_notifyTextChanged) _notifyTextChanged();
    }
}

void TextEditorController::ExecuteCopy()
{
    if (!_editorState->HasSelection()) return;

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

    wstring copiedTextBuffer;
    copiedTextBuffer.reserve(totalReserve);

    for (size_t lineIndex = startLine; lineIndex <= endLine; ++lineIndex)
    {
        const wstring& lineData = _textModel->GetLine(lineIndex);
        size_t segmentStart = (lineIndex == startLine) ? startCharacter : 0;
        size_t segmentEnd = (lineIndex == endLine) ? endCharacter : lineData.length();

        if (segmentEnd > segmentStart) copiedTextBuffer.append(lineData, segmentStart, segmentEnd - segmentStart);
        if (lineIndex < endLine) copiedTextBuffer.append(L"\r\n");
    }

    DataPackage^ clipboardDataPackage = ref new DataPackage();
    clipboardDataPackage->SetText(ref new String(copiedTextBuffer.c_str()));
    Clipboard::SetContent(clipboardDataPackage);
}

void TextEditorController::ExecutePaste()
{
    DataPackageView^ clipboardDataPackageView = Clipboard::GetContent();
    if (clipboardDataPackageView->Contains(StandardDataFormats::Text))
    {
        Platform::WeakReference weakThis(this);
        CoreWindow^ window = CoreWindow::GetForCurrentThread();
        if (window == nullptr) return;
        CoreDispatcher^ dispatcher = window->Dispatcher;
        
        create_task(clipboardDataPackageView->GetTextAsync()).then([weakThis, dispatcher](String^ clipboardText)
            {
            if (dispatcher != nullptr)
            {
                dispatcher->RunAsync(CoreDispatcherPriority::Normal, ref new DispatchedHandler([weakThis, clipboardText]()
                    {
                    TextEditorController^ localThis = weakThis.Resolve<TextEditorController>();
                    if (localThis != nullptr && clipboardText != nullptr)
                    {
                        localThis->PerformSurgicalInsert(clipboardText);
                    }
                }));
            }
        });
    }
}

void TextEditorController::ExecuteSelectAll()
{
    _editorState->SelectAll(*_textModel);
    if (_boundCanvasSurface != nullptr) _boundCanvasSurface->Invalidate();
    _tsfManager->NotifySelectionChanged();
}

bool TextEditorController::HasSelection()
{
    return _editorState->HasSelection();
}

String^ TextEditorController::GetTextRange(int startOffset, int length)
{
    if (length <= 0) return ref new String();

    size_t startLineIndex = _offsetIndexer->GetLineIndexFromOffset(startOffset);
    ptrdiff_t absoluteLineStartOffset = _offsetIndexer->GetAbsoluteOffset(startLineIndex);
    ptrdiff_t characterOffsetWithinLine = startOffset - absoluteLineStartOffset;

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

void TextEditorController::GetSelectionRange(int* startOffset, int* endOffset)
{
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

    *startOffset = static_cast<int>(_offsetIndexer->GetAbsoluteOffset(startLine) + startCharacter);
    *endOffset = static_cast<int>(_offsetIndexer->GetAbsoluteOffset(endLine) + endCharacter);
}

void TextEditorController::SetSelectionRange(int startOffset, int endOffset)
{
    size_t startLineIndex = _offsetIndexer->GetLineIndexFromOffset(startOffset);
    ptrdiff_t startCharacterIndex = startOffset - _offsetIndexer->GetAbsoluteOffset(startLineIndex);

    size_t endLineIndex = _offsetIndexer->GetLineIndexFromOffset(endOffset);
    ptrdiff_t endCharacterIndex = endOffset - _offsetIndexer->GetAbsoluteOffset(endLineIndex);

    _editorState->ClearSelection();
    _editorState->SetSelectionStart(*_textModel, startLineIndex, static_cast<size_t>(startCharacterIndex));
    _editorState->SetSelectionEnd(*_textModel, endLineIndex, static_cast<size_t>(endCharacterIndex));

    if (_boundCanvasSurface != nullptr) _boundCanvasSurface->Invalidate();
    ScrollViewportToCaret();
}

void TextEditorController::InsertTextAtSelection(String^ text)
{
    PerformSurgicalInsert(text);
}

Rect TextEditorController::GetCaretScreenBounds()
{
    if (_boundCanvasSurface == nullptr) return Rect(0, 0, 0, 0);

    ptrdiff_t caretLine = _editorState->GetCaretLine();
    ptrdiff_t caretCharacter = _editorState->GetCaretChar();
    double caretPositionY = static_cast<double>(caretLine) * _currentLineHeight;
    double caretPositionX = 0.0f;

    if (caretCharacter > 0)
    {
        CanvasTextLayout^ layout = GetLineLayout(caretLine);
        if (layout != nullptr)
        {
            Array<CanvasTextLayoutRegion>^ caretRegions = layout->GetCharacterRegions(0, static_cast<int>(caretCharacter));
            if (caretRegions->Length > 0) caretPositionX = caretRegions[caretRegions->Length - 1].LayoutBounds.Right;
        }
    }

    Point localSurfacePoint(static_cast<float>(caretPositionX), static_cast<float>(caretPositionY));
    GeneralTransform^ visualTransform = _boundCanvasSurface->TransformToVisual(nullptr);
    Point windowTranslatedPoint = visualTransform->TransformPoint(localSurfacePoint);

    CoreWindow^ activeWindow = CoreWindow::GetForCurrentThread();
    if (activeWindow != nullptr)
    {
        windowTranslatedPoint.X += activeWindow->Bounds.X;
        windowTranslatedPoint.Y += activeWindow->Bounds.Y;
    }

    return Rect(windowTranslatedPoint.X, windowTranslatedPoint.Y, 2.0f, _currentLineHeight);
}
#pragma endregion

// ==========================================
// 9. Internal API
// ==========================================
#pragma region 9. Internal API

void TextEditorController::RegisterLifecycleCallbacks(TextMutationCallback onTextChanging, TextMutationCallback onTextChanged)
{
    _notifyTextChanging = onTextChanging;
    _notifyTextChanged = onTextChanged;
}

#pragma endregion

// ==========================================
// 10. Private Methods
// ==========================================
#pragma region 10. Private Methods

CanvasTextLayout^ TextEditorController::GetLineLayout(size_t lineIndex)
{
    auto it = _layoutMap.find(lineIndex);
    if (it != _layoutMap.end())
    {
        _layoutList.splice(_layoutList.begin(), _layoutList, it->second);
        return it->second->second;
    }

    const wstring& lineString = _textModel->GetLine(lineIndex);
    StringReference lineReference(lineString.c_str(), lineString.length());
    CanvasTextLayout^ generatedLayout;
    try {
        generatedLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), lineReference, _activeTextFormat, MaxLayoutWidthConstraint, MaxLayoutHeightConstraint);
        generatedLayout->WordWrapping = CanvasWordWrapping::NoWrap;
        generatedLayout->Options = CanvasDrawTextOptions::EnableColorFont;
    } catch (Platform::Exception^ e) {
        if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) return nullptr;
        throw;
    }
    
    _layoutList.push_front({lineIndex, generatedLayout});
    _layoutMap[lineIndex] = _layoutList.begin();

    if (_layoutList.size() > 500)
    {
        auto last = _layoutList.end();
        --last;
        _layoutMap.erase(last->first);
        _layoutList.pop_back();
    }

    if (lineIndex < _lineWidthsCache.size())
    {
        _lineWidthsCache[lineIndex] = generatedLayout->LayoutBounds.Width;
    }
    
    return generatedLayout;
}

void TextEditorController::SafeInvalidateSurfaceRect(float originX, float originY, float width, float height)
{
    if (_boundCanvasSurface == nullptr || !isfinite(originX) || !isfinite(originY) || !isfinite(width) || !isfinite(height)) return;

    float allocatedSurfaceWidth = static_cast<float>(_boundCanvasSurface->ActualWidth);
    float allocatedSurfaceHeight = static_cast<float>(_boundCanvasSurface->ActualHeight);

    if (allocatedSurfaceWidth <= 0.0f || allocatedSurfaceHeight <= 0.0f) return;

    if (originX < 0.0f) { width += originX; originX = 0.0f; }
    if (originY < 0.0f) { height += originY; originY = 0.0f; }

    // Floating-point math safety margin to prevent InvalidArgumentException from CanvasVirtualControl
    // when origin + dimension infinitesimally exceeds the strict Size bounds due to layout rounding.
    if (originX >= allocatedSurfaceWidth - 0.01f || originY >= allocatedSurfaceHeight - 0.01f || width <= 0.0f || height <= 0.0f) return;

    if ((originX + width) > allocatedSurfaceWidth) width = allocatedSurfaceWidth - originX;
    if ((originY + height) > allocatedSurfaceHeight) height = allocatedSurfaceHeight - originY;
    
    if (width > 0.0f && height > 0.0f) 
    {
        _boundCanvasSurface->Invalidate(Windows::Foundation::Rect(originX, originY, width, height));
    }
}

void TextEditorController::ScrollViewportToCaret()
{
    using namespace Windows::UI::Xaml::Controls;
    if (_boundScrollViewer == nullptr) return;

    ptrdiff_t caretLine = _editorState->GetCaretLine();
    ptrdiff_t caretCharacter = _editorState->GetCaretChar();
    double caretPositionY = static_cast<double>(caretLine) * _currentLineHeight;
    double caretPositionX = 0.0f;

    if (caretCharacter > 0)
    {
        CanvasTextLayout^ layout = GetLineLayout(caretLine);
        if (layout != nullptr)
        {
            Array<CanvasTextLayoutRegion>^ caretRegions = layout->GetCharacterRegions(0, static_cast<int>(caretCharacter));
            if (caretRegions->Length > 0) caretPositionX = caretRegions[caretRegions->Length - 1].LayoutBounds.Right;
        }
    }

    double viewportLeft = _boundScrollViewer->HorizontalOffset;
    double viewportRight = viewportLeft + _boundScrollViewer->ViewportWidth;
    double viewportTop = _boundScrollViewer->VerticalOffset;
    double viewportBottom = viewportTop + _boundScrollViewer->ViewportHeight;

    IBox<double>^ targetHorizontalOffset = nullptr;
    IBox<double>^ targetVerticalOffset = nullptr;

    if (caretPositionX < viewportLeft) targetHorizontalOffset = caretPositionX;
    else if (caretPositionX > (viewportRight - 15.0)) targetHorizontalOffset = (caretPositionX - _boundScrollViewer->ViewportWidth) + 15.0;

    if (caretPositionY < viewportTop) targetVerticalOffset = caretPositionY;
    else if ((caretPositionY + _currentLineHeight) > viewportBottom) targetVerticalOffset = (caretPositionY - _boundScrollViewer->ViewportHeight) + _currentLineHeight;

    if (targetHorizontalOffset != nullptr || targetVerticalOffset != nullptr) _boundScrollViewer->ChangeView(targetHorizontalOffset, targetVerticalOffset, nullptr, true);
    _tsfManager->NotifyLayoutChanged();
}

void TextEditorController::GetPointerHitInfo(Point hitPoint, size_t& outLineIndex, size_t& outCharacterIndex, bool resolveToCaret)
{
    function<CanvasTextLayout^(size_t)> layoutProviderCallback = [this](size_t targetLineIndex) -> CanvasTextLayout^ { return this->GetLineLayout(targetLineIndex); };
    _textRenderer->GetPointerInfo(_textModel.get(), layoutProviderCallback, hitPoint, _currentLineHeight, outLineIndex, outCharacterIndex, resolveToCaret);
}

void TextEditorController::OnCaretTimerTick(Platform::Object^ sender, Platform::Object^ arguments)
{
    IsCaretVisible = !IsCaretVisible;
}

void TextEditorController::RestartCaretBlinkTimer()
{
    IsCaretVisible = true;
    if (_caretTimer != nullptr)
    {
        _caretTimer->Stop();
        _caretTimer->Start();
    }
}

#pragma endregion

// ==========================================
// 12. Nested Implementations
// ==========================================
#pragma region 12. Nested Implementations

void TextEditorController::GraphemeProviderImpl::GetGraphemeBoundaries(wstring_view text, vector<size_t>& outBoundaries)
{
    outBoundaries.clear();

    if (text.empty())
    {
        outBoundaries.push_back(0);
        return;
    }

    if (!UnicodeAnalyzer::IsComplexScript(text))
    {
        outBoundaries.push_back(0);
        size_t currentIndex = 0;
        const size_t length = text.length();
        while (currentIndex < length)
        {
            currentIndex = UnicodeAnalyzer::GetNextGraphemeBoundary(text, currentIndex);
            outBoundaries.push_back(currentIndex);
        }
        return;
    }

    wstring textString(text);
    auto cacheIterator = _graphemeMap.find(textString);
    if (cacheIterator != _graphemeMap.end())
    {
        _graphemeList.splice(_graphemeList.begin(), _graphemeList, cacheIterator->second);
        outBoundaries = cacheIterator->second->second;
        return;
    }

    String^ uwpString = ref new String(text.data(), static_cast<unsigned int>(text.length()));
    CanvasTextFormat^ tempFormat = ref new CanvasTextFormat();
    CanvasTextLayout^ tempLayout;
    try {
        tempLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), uwpString, tempFormat, 0.0f, 0.0f);
    } catch (Platform::Exception^ e) {
        if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) {
            outBoundaries.push_back(text.length());
            return;
        }
        throw;
    }
    
    outBoundaries.push_back(0);
    size_t currentIndex = 0;
    
    Array<CanvasClusterMetrics>^ clusterMetrics = tempLayout->ClusterMetrics;
    for (unsigned int metricIndex = 0; metricIndex < clusterMetrics->Length; metricIndex++) {
        currentIndex += clusterMetrics[metricIndex].CharacterCount;
        outBoundaries.push_back(currentIndex);
    }
    
    const size_t length = text.length();
    if (outBoundaries.back() != length)
    {
        outBoundaries.push_back(length);
    }
    
    _graphemeList.push_front({textString, outBoundaries});
    _graphemeMap[textString] = _graphemeList.begin();

    if (_graphemeList.size() > 1000)
    {
        auto last = _graphemeList.end();
        --last;
        _graphemeMap.erase(last->first);
        _graphemeList.pop_back();
    }
}
#pragma endregion
