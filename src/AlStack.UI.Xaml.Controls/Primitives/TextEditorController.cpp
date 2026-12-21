#include "pch.h"

// 1. Related Header
#include "TextEditorController.h"

// 2. Standard Library Includes
#include <algorithm>
#include <cwctype>

// 3. Platform Includes

// 4. Project Includes
#include "Primitives/TextRenderer.h"
#include "Primitives/TsfManager.h"

using namespace AlStack::Text;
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
using namespace Windows::UI::ViewManagement;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI;
using namespace concurrency;
using namespace std;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

TextEditorController::TextEditorController() :
	_document(ref new TextDocument()),
	_textRenderer(ref new TextRenderer()),
	_activeTextFormat(ref new CanvasTextFormat()),
	_estimatedAverageCharWidth(8.0f),
	_currentLineHeight(0.0f),
	_currentMaxLineWidth(0.0f),
	_lastClickTimestamp(0),
	_consecutiveClickCount(0),
	_isPointerSelecting(false),
	_isCaretCurrentlyVisible(false),
	_acceptsReturn(false)
{
	// Inject the Win2D-backed shaping provider so complex-script navigation uses font cluster metrics.
	_document->SetShapingProvider(ref new CanvasClusterShaper());

	// Initialize the TSF manager to handle text input services.
	_tsfManager = ref new TsfManager(this);

	// Set up the blinking caret timer using standard UI metrics.
	constexpr long long CaretBlinkRateTicks = 500 * 10000LL;
	_caretTimer = ref new Windows::UI::Xaml::DispatcherTimer();
	_caretTimer->Interval = TimeSpan{ CaretBlinkRateTicks };
	WeakReference weakThis(this);
	_caretTimerToken = _caretTimer->Tick += ref new EventHandler<Object^>(
		[weakThis](Object^ sender, Object^ args) {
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
#pragma endregion // 4. Lifecycle

// ==========================================
// 5. Properties, Dependency Properties, and Events
// ==========================================
#pragma region 5. Properties, Dependency Properties, and Events

bool TextEditorController::IsCaretVisible::get() { return _isCaretCurrentlyVisible; }
void TextEditorController::IsCaretVisible::set(bool value)
{
	if (_isCaretCurrentlyVisible != value)
	{
		_isCaretCurrentlyVisible = value;
		if (_boundCanvasSurface != nullptr)
		{
			float caretPositionY = static_cast<float>(_document->CaretLine) * _currentLineHeight;
			SafeInvalidateSurfaceRect(0.0f, caretPositionY, _currentMaxLineWidth + CanvasHorizontalPadding, _currentLineHeight);
		}
	}
}

bool TextEditorController::AcceptsReturn::get() { return _acceptsReturn; }
void TextEditorController::AcceptsReturn::set(bool value) { _acceptsReturn = value; }
float TextEditorController::LineHeight::get() { return _currentLineHeight; }
float TextEditorController::MaxLineWidth::get() { return _currentMaxLineWidth; }
#pragma endregion // 5. Properties, Dependency Properties, and Events

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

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

	UISettings^ uiSettings = ref new UISettings();
	uint64_t doubleClickTime = static_cast<uint64_t>(uiSettings->DoubleClickTime) * 1000ULL;

	if (elapsedMicroseconds <= doubleClickTime && distanceSquared <= 25.0) _consecutiveClickCount++;
	else _consecutiveClickCount = 1;

	_lastClickTimestamp = currentTimestamp;
	_lastClickPosition = currentPosition;

	if (_consecutiveClickCount >= 3 && _consecutiveClickCount % 2 == 1)
	{
		uint32_t clickedLineIndex = 0;
		uint32_t clickedCharacterIndex = 0;
		GetPointerHitInfo(currentPosition, clickedLineIndex, clickedCharacterIndex);

		_document->ClearSelection();
		_document->SetSelectionAnchor(clickedLineIndex, 0);

		if (clickedLineIndex + 1 < _document->GetLineCount())
		{
			_document->SetSelectionExtent(clickedLineIndex + 1, 0);
		}
		else
		{
			uint32_t lineCharacterLength = _document->GetLineLength(clickedLineIndex);
			_document->SetSelectionExtent(clickedLineIndex, lineCharacterLength);
		}

		RestartCaretBlinkTimer();
		_boundCanvasSurface->Invalidate();
		_tsfManager->NotifySelectionChanged();
		return;
	}

	_isPointerSelecting = true;
	uint32_t clickedLineIndex = 0;
	uint32_t clickedCharacterIndex = 0;
	GetPointerHitInfo(mousePointerPoint->Position, clickedLineIndex, clickedCharacterIndex);

	CoreVirtualKeyStates shiftKeyState = CoreWindow::GetForCurrentThread()->GetKeyState(VirtualKey::Shift);
	if ((shiftKeyState & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down)
	{
		if (!_document->HasSelection()) _document->SetSelectionAnchor(_document->CaretLine, _document->CaretCharacter);
		_document->SetSelectionExtent(clickedLineIndex, clickedCharacterIndex);
	}
	else
	{
		_document->ClearSelection();
		_document->SetSelectionAnchor(clickedLineIndex, clickedCharacterIndex);
		_document->SetSelectionExtent(clickedLineIndex, clickedCharacterIndex);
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
		uint32_t anchorLineIndex = 0;
		uint32_t anchorCharacterIndex = 0;
		GetPointerHitInfo(_lastClickPosition, anchorLineIndex, anchorCharacterIndex);
		_document->SetSelectionAnchor(anchorLineIndex, anchorCharacterIndex);

		uint32_t dragLineIndex = 0;
		uint32_t dragCharacterIndex = 0;
		GetPointerHitInfo(currentPointerPoint->Position, dragLineIndex, dragCharacterIndex);
		_document->SetSelectionExtent(dragLineIndex, dragCharacterIndex);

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
	uint32_t clickedLineIndex = 0;
	uint32_t clickedCharacterIndex = 0;
	GetPointerHitInfo(hitPoint, clickedLineIndex, clickedCharacterIndex, false);

	if (clickedLineIndex >= _document->GetLineCount()) return;
	if (_document->GetLineLength(clickedLineIndex) == 0) return;

	TextRange wordRange = _document->GetWordSelectionRange(clickedLineIndex, clickedCharacterIndex);

	_document->ClearSelection();
	_document->SetSelectionAnchor(clickedLineIndex, wordRange.StartIndex);
	_document->SetSelectionExtent(clickedLineIndex, wordRange.EndIndex);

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
	case VirtualKey::Home:     _document->MoveToLineStart(isShiftActive); didCursorMove = true; break;
	case VirtualKey::End:      _document->MoveToLineEnd(isShiftActive); didCursorMove = true; break;
	case VirtualKey::Back:
	{
		if (_document->HasSelection() || _document->CaretCharacter > 0 || _document->CaretLine > 0)
		{
			if (_notifyTextChanging) _notifyTextChanging();
			if (!_document->HasSelection())
			{
				if (isControlActive) _document->MoveCaretWord(false, true);
				else _document->MoveCaret(0, -1, true);
			}

			DocumentSelection selectionBeforeDeletion = _document->GetSelection();
			TextEditResult editResult = _document->DeleteSelection();

			RecalculateSurgicalLayout(selectionBeforeDeletion.StartLine, editResult.LinesRemoved, 0);

			arguments->Handled = true;
			didCursorMove = true;
			if (_notifyTextChanged) _notifyTextChanged();
			// [ASSUMED RISK]: TsfManager (Text Services Framework) requires int32_t values for absolute offsets.
			// We assume that the total size of the active document will never exceed 2GB of continuous characters,
			// which is a limit inherent to the Windows UI architecture for TextBox.
			_tsfManager->NotifyTextChanged(
				static_cast<int>(min(editResult.StartOffset, static_cast<int64>(INT32_MAX))),
				static_cast<int>(min(editResult.RemovedCharacters, static_cast<int64>(INT32_MAX))), 0);
		}
		break;
	}
	case VirtualKey::Delete:
	{
		if (_document->HasSelection() ||
			_document->CaretCharacter < _document->GetLineLength(_document->CaretLine) ||
			_document->CaretLine < _document->GetLineCount() - 1)
		{
			if (_notifyTextChanging) _notifyTextChanging();
			if (!_document->HasSelection())
			{
				if (isControlActive) _document->MoveCaretWord(true, true);
				else _document->MoveCaret(0, 1, true);
			}

			DocumentSelection selectionBeforeDeletion = _document->GetSelection();
			TextEditResult editResult = _document->DeleteSelection();

			RecalculateSurgicalLayout(selectionBeforeDeletion.StartLine, editResult.LinesRemoved, 0);

			arguments->Handled = true;
			didCursorMove = true;
			if (_notifyTextChanged) _notifyTextChanged();
			_tsfManager->NotifyTextChanged(
				static_cast<int>(min(editResult.StartOffset, static_cast<int64>(INT32_MAX))),
				static_cast<int>(min(editResult.RemovedCharacters, static_cast<int64>(INT32_MAX))), 0);
		}
		break;
	}
	case VirtualKey::Enter:
	{
		if (_acceptsReturn)
		{
			int insertionStartOffset = 0;
			int selectionEndOffset = 0;
			_document->GetSelectionRange(&insertionStartOffset, &selectionEndOffset);

			PerformSurgicalInsert(L"\n");
			arguments->Handled = true;
			didCursorMove = true;
			_tsfManager->NotifyTextChanged(
				static_cast<int>(min(static_cast<int64>(insertionStartOffset), static_cast<int64>(INT32_MAX))), 0, static_cast<int>(NewlineCharacterLength));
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
			_document->MoveCaretWord(horizontalMoveDelta > 0, isShiftActive);
		}
		else
		{
			_document->MoveCaret(static_cast<int64>(verticalMoveDelta), static_cast<int64>(horizontalMoveDelta), isShiftActive);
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

void TextEditorController::ForceFullLayoutRecalculation()
{
	const uint32_t lineCount = _document->GetLineCount();
	if (lineCount == 0) return;

	vector<pair<uint32_t, uint32_t>> topLongestLines;
	auto shortestOnTopComparer = [](const pair<uint32_t, uint32_t>& leftEntry, const pair<uint32_t, uint32_t>& rightEntry) { return leftEntry.first > rightEntry.first; };

	for (uint32_t lineIndex = 0; lineIndex < lineCount; ++lineIndex)
	{
		uint32_t lineLength = _document->GetLineLength(lineIndex);

		if (topLongestLines.size() < 50)
		{
			topLongestLines.push_back({ lineLength, lineIndex });
			if (topLongestLines.size() == 50)
			{
				make_heap(topLongestLines.begin(), topLongestLines.end(), shortestOnTopComparer);
			}
		}
		else if (lineLength > topLongestLines.front().first)
		{
			pop_heap(topLongestLines.begin(), topLongestLines.end(), shortestOnTopComparer);
			topLongestLines.back() = { lineLength, lineIndex };
			push_heap(topLongestLines.begin(), topLongestLines.end(), shortestOnTopComparer);
		}
	}

	if (_activeTextFormat == nullptr) return;

	CanvasTextLayout^ sampleLayout;
	try {
		CanvasDevice^ sharedDevice = CanvasDevice::GetSharedDevice();
		StringReference sampleStringReference(L"Wj", 2);
		sampleLayout = ref new CanvasTextLayout(sharedDevice, sampleStringReference, _activeTextFormat, 0.0f, 0.0f);
		_currentLineHeight = sampleLayout->LineMetrics[0].Height;
		_estimatedAverageCharWidth = sampleLayout->LayoutBounds.Width / 2.0f;
	}
	catch (Exception^ e) {
		if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) return;
		throw;
	}

	_layoutMap.clear();
	_layoutList.clear();
	_lineWidthsCache.assign(lineCount, -1.0f);

	float exactMaxLineWidth = 0.0f;

	for (const pair<uint32_t, uint32_t>& candidate : topLongestLines)
	{
		String^ lineString = _document->GetLineText(candidate.second);
		if (lineString->Length() == 0) continue;

		CanvasTextLayout^ exactLayout;
		try {
			exactLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), lineString, _activeTextFormat, MaxLayoutWidthConstraint, MaxLayoutHeightConstraint);
			exactLayout->WordWrapping = CanvasWordWrapping::NoWrap;
		}
		catch (Exception^) {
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

void TextEditorController::RecalculateSurgicalLayout(uint32 startLine, uint32 linesRemoved, uint32 linesAdded)
{
	const size_t lineCount = _document->GetLineCount();
	if (lineCount == 0 || _currentLineHeight == 0.0f)
	{
		ForceFullLayoutRecalculation();
		return;
	}

	if (linesRemoved > 0 || linesAdded > 0)
	{
		ptrdiff_t delta = static_cast<ptrdiff_t>(linesAdded) - static_cast<ptrdiff_t>(linesRemoved);
		_layoutMap.clear();
		for (auto layoutEntry = _layoutList.begin(); layoutEntry != _layoutList.end(); )
		{
			if (layoutEntry->first < startLine)
			{
				_layoutMap[layoutEntry->first] = layoutEntry;
				++layoutEntry;
			}
			else if (layoutEntry->first > startLine + linesRemoved)
			{
				layoutEntry->first += delta;
				_layoutMap[layoutEntry->first] = layoutEntry;
				++layoutEntry;
			}
			else
			{
				layoutEntry = _layoutList.erase(layoutEntry);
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
	auto modifiedLineEntry = _layoutMap.find(startLine);
	if (modifiedLineEntry != _layoutMap.end())
	{
		_layoutList.erase(modifiedLineEntry->second);
		_layoutMap.erase(modifiedLineEntry);
	}
	if (startLine < _lineWidthsCache.size())
	{
		_lineWidthsCache[startLine] = -1.0f;
	}

	// Instantiate layouts for the modified base line and any new lines, avoiding double instantiation later.
	uint32_t linesToCache = 1 + linesAdded;
	for (uint32_t index = 0; index < linesToCache; ++index)
	{
		uint32_t currentLineIndex = startLine + index;
		if (currentLineIndex < lineCount)
		{
			String^ lineString = _document->GetLineText(currentLineIndex);
			CanvasTextLayout^ exactLayout;
			try {
				exactLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), lineString, _activeTextFormat, MaxLayoutWidthConstraint, MaxLayoutHeightConstraint);
				exactLayout->WordWrapping = CanvasWordWrapping::NoWrap;
				exactLayout->Options = CanvasDrawTextOptions::EnableColorFont;
			}
			catch (Exception^ e) {
				if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) continue;
				throw;
			}

			if (currentLineIndex < _lineWidthsCache.size())
			{
				_lineWidthsCache[currentLineIndex] = exactLayout->LayoutBounds.Width;
			}

			_layoutList.push_front({ currentLineIndex, exactLayout });
			_layoutMap[currentLineIndex] = _layoutList.begin();

			if (_layoutList.size() > 500)
			{
				auto leastRecentlyUsedEntry = _layoutList.end();
				--leastRecentlyUsedEntry;
				_layoutMap.erase(leastRecentlyUsedEntry->first);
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
	}
	else
	{
		_currentMaxLineWidth = 0.0f;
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
		incomingText.erase(remove_if(incomingText.begin(), incomingText.end(), [](wchar_t character) { return character == L'\r' || character == L'\n'; }), incomingText.end());
	}

	String^ filteredTextInput = ref new String(incomingText.c_str());

	if (_notifyTextChanging) _notifyTextChanging();

	DocumentSelection selectionBeforeInsertion = _document->GetSelection();
	TextEditResult editResult = _document->InsertAtCaret(filteredTextInput);

	RecalculateSurgicalLayout(selectionBeforeInsertion.StartLine, editResult.LinesRemoved, editResult.LinesAdded);

	ScrollViewportToCaret();
	if (_notifyTextChanged) _notifyTextChanged();
}

void TextEditorController::SetTextFromProperty(String^ text)
{
	_document->SetText(text);
	ForceFullLayoutRecalculation();
}

uint64 TextEditorController::GetTextLength()
{
	return _document->GetLength();
}

void TextEditorController::RenderSurfaceRegion(CanvasDrawingSession^ drawSession, Rect renderRegion, Color textColor, Color selectionColor, Color selectedTextColor)
{
	function<CanvasTextLayout ^ (uint32_t)> layoutProviderCallback = [this](uint32_t targetLineIndex) -> CanvasTextLayout^
		{
			return this->GetLineLayout(targetLineIndex);
		};

	_textRenderer->Render(drawSession, _document, layoutProviderCallback, renderRegion, _currentLineHeight, textColor, selectionColor, selectedTextColor, _isCaretCurrentlyVisible);
}
#pragma endregion // 6. Public Methods

// ==========================================
// 8. Explicit Interface Implementations
// ==========================================
#pragma region 8. Explicit Interface Implementations

void TextEditorController::ExecuteCut()
{
	ExecuteCopy();
	if (_document->HasSelection())
	{
		if (_notifyTextChanging) _notifyTextChanging();

		DocumentSelection selectionBeforeDeletion = _document->GetSelection();
		TextEditResult editResult = _document->DeleteSelection();

		RecalculateSurgicalLayout(selectionBeforeDeletion.StartLine, editResult.LinesRemoved, 0);

		if (_boundCanvasSurface != nullptr) _boundCanvasSurface->Invalidate();
		if (_notifyTextChanged) _notifyTextChanged();
	}
}

void TextEditorController::ExecuteCopy()
{
	if (!_document->HasSelection()) return;

	DataPackage^ clipboardDataPackage = ref new DataPackage();
	clipboardDataPackage->SetText(_document->GetSelectedText());
	Clipboard::SetContent(clipboardDataPackage);
}

void TextEditorController::ExecutePaste()
{
	DataPackageView^ clipboardDataPackageView = Clipboard::GetContent();
	if (clipboardDataPackageView->Contains(StandardDataFormats::Text))
	{
		WeakReference weakThis(this);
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
	_document->SelectAll();
	if (_boundCanvasSurface != nullptr) _boundCanvasSurface->Invalidate();
	_tsfManager->NotifySelectionChanged();
}

bool TextEditorController::HasSelection()
{
	return _document->HasSelection();
}

String^ TextEditorController::GetTextRange(int startOffset, int length)
{
	return _document->GetTextRange(startOffset, length);
}

void TextEditorController::GetSelectionRange(int* startOffset, int* endOffset)
{
	_document->GetSelectionRange(startOffset, endOffset);
}

void TextEditorController::SetSelectionRange(int startOffset, int endOffset)
{
	_document->SetSelectionRange(startOffset, endOffset);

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

	uint32_t caretLine = _document->CaretLine;
	uint32_t caretCharacter = _document->CaretCharacter;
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
#pragma endregion // 8. Explicit Interface Implementations

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

void TextEditorController::RegisterLifecycleCallbacks(TextMutationCallback onTextChanging, TextMutationCallback onTextChanged)
{
	_notifyTextChanging = onTextChanging;
	_notifyTextChanged = onTextChanged;
}

#pragma endregion // 10. Internal Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

/// <summary>Converts a native boundary list into its managed array representation.</summary>
/// <param name="boundaries">The native boundary indices.</param>
/// <returns>The managed boundary array.</returns>
static Array<int>^ ShapingBoundariesToArray(const vector<size_t>& boundaries)
{
	Array<int>^ managedBoundaries = ref new Array<int>(static_cast<unsigned int>(boundaries.size()));
	for (size_t boundaryIndex = 0; boundaryIndex < boundaries.size(); ++boundaryIndex)
	{
		managedBoundaries[static_cast<unsigned int>(boundaryIndex)] = static_cast<int>(boundaries[boundaryIndex]);
	}
	return managedBoundaries;
}

/// <summary>Resolves grapheme cluster boundaries through Win2D font cluster metrics.</summary>
/// <param name="text">The string to analyze.</param>
/// <returns>The ordered array of acceptable caret indices.</returns>
Array<int>^ CanvasClusterShaper::GetGraphemeBoundaries(String^ text)
{
	if (text == nullptr || text->Length() == 0)
	{
		vector<size_t> emptyBoundaries;
		emptyBoundaries.push_back(0);
		return ShapingBoundariesToArray(emptyBoundaries);
	}

	wstring cacheKey(text->Data(), text->Length());
	auto cacheIterator = _graphemeMap.find(cacheKey);
	if (cacheIterator != _graphemeMap.end())
	{
		_graphemeList.splice(_graphemeList.begin(), _graphemeList, cacheIterator->second);
		return ShapingBoundariesToArray(cacheIterator->second->second);
	}

	vector<size_t> resolvedBoundaries;
	CanvasTextLayout^ temporaryLayout;
	try {
		temporaryLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), text, ref new CanvasTextFormat(), 0.0f, 0.0f);
	}
	catch (Exception^ exception) {
		if (exception->HResult == D2DERR_RECREATE_TARGET || exception->HResult == DXGI_ERROR_DEVICE_REMOVED) {
			resolvedBoundaries.push_back(text->Length());
			return ShapingBoundariesToArray(resolvedBoundaries);
		}
		throw;
	}

	resolvedBoundaries.push_back(0);
	size_t currentIndex = 0;

	Array<CanvasClusterMetrics>^ clusterMetrics = temporaryLayout->ClusterMetrics;
	for (unsigned int metricIndex = 0; metricIndex < clusterMetrics->Length; metricIndex++) {
		currentIndex += clusterMetrics[metricIndex].CharacterCount;
		resolvedBoundaries.push_back(currentIndex);
	}

	if (resolvedBoundaries.back() != text->Length())
	{
		resolvedBoundaries.push_back(text->Length());
	}

	_graphemeList.push_front({ cacheKey, resolvedBoundaries });
	_graphemeMap[cacheKey] = _graphemeList.begin();

	if (_graphemeList.size() > 1000)
	{
		auto leastRecentlyUsedEntry = _graphemeList.end();
		--leastRecentlyUsedEntry;
		_graphemeMap.erase(leastRecentlyUsedEntry->first);
		_graphemeList.pop_back();
	}

	return ShapingBoundariesToArray(resolvedBoundaries);
}

CanvasTextLayout^ TextEditorController::GetLineLayout(uint32_t lineIndex)
{
	auto cachedLayout = _layoutMap.find(lineIndex);
	if (cachedLayout != _layoutMap.end())
	{
		_layoutList.splice(_layoutList.begin(), _layoutList, cachedLayout->second);
		return cachedLayout->second->second;
	}

	String^ lineString = _document->GetLineText(lineIndex);
	CanvasTextLayout^ generatedLayout;
	try {
		generatedLayout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), lineString, _activeTextFormat, MaxLayoutWidthConstraint, MaxLayoutHeightConstraint);
		generatedLayout->WordWrapping = CanvasWordWrapping::NoWrap;
		generatedLayout->Options = CanvasDrawTextOptions::EnableColorFont;
	}
	catch (Exception^ e) {
		if (e->HResult == D2DERR_RECREATE_TARGET || e->HResult == DXGI_ERROR_DEVICE_REMOVED) return nullptr;
		throw;
	}

	_layoutList.push_front({ lineIndex, generatedLayout });
	_layoutMap[lineIndex] = _layoutList.begin();

	if (_layoutList.size() > 500)
	{
		list<TextEditorController::LayoutCacheItem>::iterator leastRecentlyUsedEntry = _layoutList.end();
		--leastRecentlyUsedEntry;
		_layoutMap.erase(leastRecentlyUsedEntry->first);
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
		_boundCanvasSurface->Invalidate(Rect(originX, originY, width, height));
	}
}

void TextEditorController::ScrollViewportToCaret()
{
	using namespace Windows::UI::Xaml::Controls;
	if (_boundScrollViewer == nullptr) return;

	uint32_t caretLine = _document->CaretLine;
	uint32_t caretCharacter = _document->CaretCharacter;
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

void TextEditorController::GetPointerHitInfo(Point hitPoint, uint32_t& outLineIndex, uint32_t& outCharacterIndex, bool resolveToCaret)
{
	function<CanvasTextLayout ^ (uint32_t)> layoutProviderCallback = [this](uint32_t targetLineIndex) -> CanvasTextLayout^ { return this->GetLineLayout(targetLineIndex); };
	_textRenderer->GetPointerInfo(_document, layoutProviderCallback, hitPoint, _currentLineHeight, outLineIndex, outCharacterIndex, resolveToCaret);
}

void TextEditorController::OnCaretTimerTick(Object^ sender, Object^ arguments)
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
#pragma endregion // 11. Private Methods