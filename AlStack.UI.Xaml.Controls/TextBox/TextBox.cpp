#include "pch.h"
#include "TextBox.h"

#include <ppltasks.h>

using namespace AlStack::Engine::Core;
using namespace AlStack::UI::Xaml::Controls;
using namespace Microsoft::Graphics::Canvas;
using namespace Microsoft::Graphics::Canvas::Brushes;
using namespace Microsoft::Graphics::Canvas::Text;
using namespace Microsoft::Graphics::Canvas::UI::Xaml;
using namespace Platform;
using namespace std;
using namespace Windows::ApplicationModel::DataTransfer;
using namespace Windows::ApplicationModel::Resources;
using namespace Windows::Foundation;
using namespace Windows::System;
using namespace Windows::UI;
using namespace Windows::UI::Core;
using namespace Windows::UI::Input;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Interop;
using namespace Windows::UI::Xaml::Media;

DependencyProperty^ TextBox::_PlaceholderTextProperty = DependencyProperty::Register("PlaceholderText", String::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr));

DependencyProperty^ TextBox::PlaceholderTextProperty::get() { return _PlaceholderTextProperty; }

DependencyProperty^ TextBox::_HeaderProperty = DependencyProperty::Register("Header", Object::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr));

DependencyProperty^ TextBox::HeaderProperty::get() { return _HeaderProperty; }

DependencyProperty^ TextBox::_SelectionHighlightColorProperty = DependencyProperty::Register("SelectionHighlightColor", SolidColorBrush::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr));

DependencyProperty^ TextBox::SelectionHighlightColorProperty::get() { return _SelectionHighlightColorProperty; }

TextBox::TextBox() :
    textModel(new TextModel()),
    isSelecting(false), isCaretVisible(true), isContextMenuOpen(false),
    lineHeight(22.0f), maxLineWidth(10.0f)
{
    this->DefaultStyleKey = TypeName(TextBox::typeid);

    selectionColor = GetResourceColor("SystemControlHighlightAccentBrush", Colors::Blue);

    caretTimer = ref new DispatcherTimer();
    TimeSpan timerInterval;
    timerInterval.Duration = 5000000;
    caretTimer->Interval = timerInterval;
    caretTimer->Tick += ref new EventHandler<Object^>(this, &TextBox::OnCaretTimerTick);

    CoreWindow::GetForCurrentThread()->KeyDown += ref new TypedEventHandler<CoreWindow^, KeyEventArgs^>(this, &TextBox::OnCoreKeyDown);
    CoreWindow::GetForCurrentThread()->CharacterReceived += ref new TypedEventHandler<CoreWindow^, CharacterReceivedEventArgs^>(this, &TextBox::OnCharacterReceived);

    this->Loaded += ref new RoutedEventHandler(this, &TextBox::OnLoaded);
    LoadDemoData();

    BuildDefaultContextMenu();
}

TextBox::~TextBox()
{
    delete textModel;
}

void TextBox::OnLoaded(Object^ sender, RoutedEventArgs^ arguments)
{
    FullLayoutRecalculation();
}

void TextBox::LoadDemoData()
{
    textModel->LoadTestData();
}

Color TextBox::GetResourceColor(String^ resourceKey, Color defaultColor)
{
    if (Application::Current->Resources->HasKey(resourceKey))
    {
        SolidColorBrush^ solidBrush = static_cast<SolidColorBrush^>(Application::Current->Resources->Lookup(resourceKey));
        if (solidBrush != nullptr) return solidBrush->Color;
    }
    return defaultColor;
}

void TextBox::FullLayoutRecalculation()
{
    if (textModel->GetLineCount() == 0) return;

    size_t longestLineIndex = 0;
    for (size_t index = 0; index < textModel->GetLineCount(); ++index)
    {
        if (textModel->GetLine(index).length() > textModel->GetLine(longestLineIndex).length())
        {
            longestLineIndex = index;
        }
    }

    CanvasDevice^ renderDevice = CanvasDevice::GetSharedDevice();
    CanvasTextFormat^ format = CreateTextFormatFromSystem();

    String^ longestStringNative = ref new String(textModel->GetLine(longestLineIndex).c_str());
    CanvasTextLayout^ layoutMax = ref new CanvasTextLayout(renderDevice, longestStringNative, format, 30000.0f, 1000.0f);

    lineHeight = layoutMax->LineMetrics[0].Height;
    maxLineWidth = layoutMax->LayoutBounds.Width;

    if (uiCanvasControl != nullptr)
    {
        uiCanvasControl->Width = maxLineWidth + 12.0f;
        uiCanvasControl->Height = textModel->GetLineCount() * lineHeight;
        uiCanvasControl->Invalidate();
    }
}

void TextBox::FastLayoutUpdate(const wstring& modifiedLine)
{
    String^ nativeLine = ref new String(modifiedLine.c_str());
    CanvasTextLayout^ layout = ref new CanvasTextLayout(CanvasDevice::GetSharedDevice(), nativeLine, CreateTextFormatFromSystem(), 30000.0f, 1000.0f);

    if (layout->LayoutBounds.Width > maxLineWidth)
    {
        maxLineWidth = layout->LayoutBounds.Width;
        uiCanvasControl->Width = maxLineWidth + 12.0f;
    }
    uiCanvasControl->Height = textModel->GetLineCount() * lineHeight;
    uiCanvasControl->Invalidate();
}

void TextBox::OnApplyTemplate()
{
    Windows::UI::Xaml::Controls::Control::OnApplyTemplate();

    uiScrollViewer = static_cast<Windows::UI::Xaml::Controls::ScrollViewer^>(GetTemplateChild("PART_ScrollViewer"));
    uiCanvasControl = static_cast<CanvasVirtualControl^>(GetTemplateChild("PART_CanvasControl"));

    if (uiCanvasControl != nullptr)
    {
        uiCanvasControl->RegionsInvalidated += ref new TypedEventHandler<CanvasVirtualControl^, CanvasRegionsInvalidatedEventArgs^>(this, &TextBox::OnRegionsInvalidated);
        uiCanvasControl->PointerPressed += ref new PointerEventHandler(this, &TextBox::OnPointerPressed);
        uiCanvasControl->PointerMoved += ref new PointerEventHandler(this, &TextBox::OnPointerMoved);
        uiCanvasControl->PointerReleased += ref new PointerEventHandler(this, &TextBox::OnPointerReleased);

        uiCanvasControl->PointerCanceled += ref new PointerEventHandler(this, &TextBox::OnPointerCanceled);
        uiCanvasControl->PointerCaptureLost += ref new PointerEventHandler(this, &TextBox::OnPointerCaptureLost);
    }
}

void TextBox::CopySelectedTextToClipboard()
{
    if (!textModel->HasSelection()) return;

    int startLine, startChar, endLine, endChar;
    textModel->GetNormalizedSelection(startLine, startChar, endLine, endChar);

    wstring selectedText = L"";
    for (uint32 index = startLine; index <= endLine; index++)
    {
        wstring lineData = textModel->GetLine(index);
        uint32 segmentStart = index == startLine ? startChar : 0;
        uint32 segmentEnd = index == endLine ? endChar : static_cast<uint32>(lineData.length());

        if (segmentEnd > segmentStart)
        {
            selectedText += lineData.substr(segmentStart, segmentEnd - segmentStart);
        }
        if (index < endLine)
        {
            selectedText += L"\r\n";
        }
    }

    DataPackage^ dataPackage = ref new DataPackage();
    dataPackage->SetText(ref new String(selectedText.c_str()));
    Clipboard::SetContent(dataPackage);
}

void TextBox::CutSelectedTextToClipboard()
{
    CopySelectedTextToClipboard();
    textModel->DeleteSelection();
    FullLayoutRecalculation();
}

void TextBox::PasteFromClipboard()
{
    DataPackageView^ dataPackageView = Clipboard::GetContent();
    if (dataPackageView->Contains(StandardDataFormats::Text))
    {
        TextBox^ selfInstance = this;
        concurrency::create_task(dataPackageView->GetTextAsync()).then([selfInstance](String^ text)
            {
                selfInstance->Dispatcher->RunAsync(CoreDispatcherPriority::Normal, ref new DispatchedHandler([selfInstance, text]()
                    {
                        selfInstance->textModel->InsertText(text->Data());
                        selfInstance->FullLayoutRecalculation();
                    }));
            });
    }
}

void TextBox::OnCoreKeyDown(CoreWindow^ sender, KeyEventArgs^ arguments)
{
    if (this->FocusState == Windows::UI::Xaml::FocusState::Unfocused) return;

    CoreVirtualKeyStates controlKey = sender->GetKeyState(VirtualKey::Control);
    CoreVirtualKeyStates shiftKey = sender->GetKeyState(VirtualKey::Shift);
    bool isCtrlActive = (controlKey & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down;
    bool isShiftActive = (shiftKey & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down;

    if (isCtrlActive)
    {
        if (arguments->VirtualKey == VirtualKey::C) { CopySelectedTextToClipboard(); arguments->Handled = true; return; }
        if (arguments->VirtualKey == VirtualKey::X) { CutSelectedTextToClipboard(); arguments->Handled = true; return; }
        if (arguments->VirtualKey == VirtualKey::V) { PasteFromClipboard(); arguments->Handled = true; return; }
        if (arguments->VirtualKey == VirtualKey::A) { textModel->SelectAll(); uiCanvasControl->Invalidate(); arguments->Handled = true; return; }
    }

    int verticalMove = 0;
    int horizontalMove = 0;

    switch (arguments->VirtualKey)
    {
    case VirtualKey::Left:   horizontalMove = -1; break;
    case VirtualKey::Right:  horizontalMove = 1;  break;
    case VirtualKey::Up:     verticalMove = -1;   break;
    case VirtualKey::Down:   verticalMove = 1;    break;

    case VirtualKey::Back:
        if (textModel->HasSelection()) { textModel->DeleteSelection(); }
        else if (textModel->GetCaretChar() > 0 || textModel->GetCaretLine() > 0)
        {
            textModel->MoveCaret(0, -1, true);
            textModel->DeleteSelection();
        }
        FastLayoutUpdate(textModel->GetLine(textModel->GetCaretLine()));
        arguments->Handled = true;
        return;

    case VirtualKey::Delete:
        if (textModel->HasSelection()) { textModel->DeleteSelection(); }
        else
        {
            textModel->MoveCaret(0, 1, true);
            textModel->DeleteSelection();
        }
        FastLayoutUpdate(textModel->GetLine(textModel->GetCaretLine()));
        arguments->Handled = true;
        return;

    case VirtualKey::Enter:
        textModel->InsertText(L"\n");
        FullLayoutRecalculation();
        arguments->Handled = true;
        return;
    default:
        return;
    }

    if (verticalMove != 0 || horizontalMove != 0)
    {
        textModel->MoveCaret(verticalMove, horizontalMove, isShiftActive);

        float targetY = textModel->GetCaretLine() * lineHeight;
        if (uiScrollViewer != nullptr)
        {
            if (targetY < uiScrollViewer->VerticalOffset || targetY > uiScrollViewer->VerticalOffset + uiScrollViewer->ViewportHeight)
            {
                uiScrollViewer->ChangeView(nullptr, ref new Box<double>(static_cast<double>(targetY)), nullptr);
            }
        }
        uiCanvasControl->Invalidate();
        arguments->Handled = true;
    }
}

void TextBox::OnCharacterReceived(CoreWindow^ sender, CharacterReceivedEventArgs^ arguments)
{
    if (arguments->KeyCode >= 32 && this->FocusState != Windows::UI::Xaml::FocusState::Unfocused)
    {
        wchar_t rawInput[2] = { static_cast<wchar_t>(arguments->KeyCode), L'\0' };
        textModel->InsertText(rawInput);
        FastLayoutUpdate(textModel->GetLine(textModel->GetCaretLine()));
    }
}

void TextBox::GetPointerInfo(Point hitPoint, uint32& outLineIndex, uint32& outCharacterIndex)
{
    uint32 maxLines = static_cast<uint32>(textModel->GetLineCount());
    outLineIndex = (max)(0U, (min)(static_cast<uint32>(maxLines - 1), static_cast<uint32>(hitPoint.Y / lineHeight)));

    CanvasTextFormat^ format = CreateTextFormatFromSystem();
    String^ currentLineStr = ref new String(textModel->GetLine(outLineIndex).c_str());
    CanvasTextLayout^ textLayout = ref new CanvasTextLayout(uiCanvasControl, currentLineStr, format, static_cast<float>(uiCanvasControl->Width), lineHeight);

    CanvasTextLayoutRegion hitRegion;
    Boolean trailingHit = false;
    textLayout->HitTest(static_cast<float>(hitPoint.X), 0.0f, &hitRegion, &trailingHit);

    outCharacterIndex = hitRegion.CharacterIndex;
    if (trailingHit) outCharacterIndex++;
}

void TextBox::OnPointerPressed(Object^ sender, PointerRoutedEventArgs^ arguments)
{
    this->Focus(Windows::UI::Xaml::FocusState::Pointer);
    arguments->Handled = true;
    PointerPoint^ mousePoint = arguments->GetCurrentPoint(uiCanvasControl);

    if (mousePoint->Properties->IsLeftButtonPressed)
    {
        uiCanvasControl->CapturePointer(arguments->Pointer);
        isSelecting = true;

        uint32 clickedLine, clickedChar;
        GetPointerInfo(mousePoint->Position, clickedLine, clickedChar);

        CoreVirtualKeyStates shiftKey = CoreWindow::GetForCurrentThread()->GetKeyState(VirtualKey::Shift);
        if ((shiftKey & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down)
        {
            if (!textModel->HasSelection()) {
                textModel->SetSelectionStart(textModel->GetCaretLine(), textModel->GetCaretChar());
            }
            textModel->SetSelectionEnd(clickedLine, clickedChar);
        }
        else
        {
            textModel->ClearSelection();
            textModel->SetSelectionStart(clickedLine, clickedChar);
            textModel->SetSelectionEnd(clickedLine, clickedChar);
        }
        uiCanvasControl->Invalidate();
    }
}

void TextBox::OnPointerMoved(Object^ sender, PointerRoutedEventArgs^ arguments)
{
    if (isSelecting)
    {
        arguments->Handled = true;
        auto currentPos = arguments->GetCurrentPoint(uiCanvasControl)->Position;

        uint32 dragLine, dragChar;
        GetPointerInfo(currentPos, dragLine, dragChar);

        textModel->SetSelectionEnd(dragLine, dragChar);
        uiCanvasControl->Invalidate();
    }
}

void TextBox::OnPointerReleased(Object^ sender, PointerRoutedEventArgs^ arguments)
{
    arguments->Handled = true;
    if (isSelecting)
    {
        uiCanvasControl->ReleasePointerCapture(arguments->Pointer);
        isSelecting = false;
    }
}

void TextBox::OnPointerCanceled(Object^ sender, PointerRoutedEventArgs^ arguments)
{
    isSelecting = false;
}

void TextBox::OnPointerCaptureLost(Object^ sender, PointerRoutedEventArgs^ arguments)
{
    isSelecting = false;
}

void TextBox::OnRightTapped(Object^ sender, RightTappedRoutedEventArgs^ arguments)
{
    arguments->Handled = true;
    isContextMenuOpen = true;

    ResourceLoader^ libraryResources = ResourceLoader::GetForCurrentView("AlStack.UI.Xaml.Controls/SharedResources");

    auto flyoutMenu = ref new Windows::UI::Xaml::Controls::MenuFlyout();
    flyoutMenu->Closed += ref new EventHandler<Object^>(this, &TextBox::OnContextFlyoutClosed);

    auto itemCut = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemCut->Text = libraryResources->GetString("Cut");
    itemCut->Click += ref new RoutedEventHandler(this, &TextBox::OnCutMenuClick);

    auto itemCopy = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemCopy->Text = libraryResources->GetString("Copy");
    itemCopy->Click += ref new RoutedEventHandler(this, &TextBox::OnCopyMenuClick);

    auto itemPaste = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemPaste->Text = libraryResources->GetString("Paste");
    itemPaste->Click += ref new RoutedEventHandler(this, &TextBox::OnPasteMenuClick);

    flyoutMenu->Items->Append(itemCut);
    flyoutMenu->Items->Append(itemCopy);
    flyoutMenu->Items->Append(itemPaste);

    FrameworkElement^ visualTarget = static_cast<FrameworkElement^>(sender);
    if (visualTarget != nullptr) flyoutMenu->ShowAt(visualTarget, arguments->GetPosition(visualTarget));
}

void TextBox::OnContextFlyoutClosed(Object^ sender, Object^ arguments)
{
    isContextMenuOpen = false;
    this->Focus(::FocusState::Programmatic);
}

void TextBox::OnCaretTimerTick(Object^ sender, Object^ arguments)
{
    isCaretVisible = !isCaretVisible;
    uiCanvasControl->Invalidate();
}

CanvasTextFormat^ TextBox::CreateTextFormatFromSystem()
{
    CanvasTextFormat^ textFormat = ref new CanvasTextFormat();
    textFormat->FontFamily = this->FontFamily->Source;
    textFormat->FontSize = static_cast<float>(this->FontSize);
    textFormat->FontWeight = this->FontWeight;
    textFormat->FontStyle = this->FontStyle;
    return textFormat;
}

void TextBox::OnRegionsInvalidated(CanvasVirtualControl^ sender, CanvasRegionsInvalidatedEventArgs^ arguments)
{
    Color textForeground = Colors::White;
    SolidColorBrush^ fgBrush = static_cast<SolidColorBrush^>(this->Foreground);

    if (this->FocusState != ::FocusState::Unfocused && uiScrollViewer != nullptr)
    {
        SolidColorBrush^ focusedBrush = static_cast<SolidColorBrush^>(uiScrollViewer->Foreground);
        if (focusedBrush != nullptr) fgBrush = focusedBrush;
    }
    if (fgBrush != nullptr) textForeground = fgBrush->Color;

    Color currentSelectionColor = GetResourceColor("SystemControlHighlightAccentBrush", ColorHelper::FromArgb(255, 0, 120, 215));
    if (this->SelectionHighlightColor != nullptr)
    {
        currentSelectionColor = this->SelectionHighlightColor->Color;
    }

    Color selectedTextColor = GetResourceColor("TextControlSelectionForeground", Colors::White);
    CanvasSolidColorBrush^ selectionTextBrush = ref new CanvasSolidColorBrush(sender, selectedTextColor);

    auto drawFormat = CreateTextFormatFromSystem();

    int startL, startC, endL, endC;
    textModel->GetNormalizedSelection(startL, startC, endL, endC);

    for (Rect renderRegion : arguments->InvalidatedRegions)
    {
        CanvasDrawingSession^ drawSession = sender->CreateDrawingSession(renderRegion);
        drawSession->Clear(Colors::Transparent);

        uint32 renderStartLine = (max)(0U, static_cast<uint32>(renderRegion.Top / lineHeight));
        uint32 renderEndLine = (min)(static_cast<uint32>(textModel->GetLineCount() - 1), static_cast<uint32>(renderRegion.Bottom / lineHeight));

        for (uint32 lineIdx = renderStartLine; lineIdx <= renderEndLine; ++lineIdx)
        {
            float visualY = lineIdx * lineHeight;
            String^ nativeRowStr = ref new String(textModel->GetLine(lineIdx).c_str());
            auto rowLayout = ref new CanvasTextLayout(sender, nativeRowStr, drawFormat, 30000.0f, lineHeight);

            if (textModel->HasSelection() && lineIdx >= startL && lineIdx <= endL)
            {
                uint32 len = static_cast<uint32>(textModel->GetLine(lineIdx).length());
                uint32 blockStart = lineIdx == startL ? startC : 0;
                uint32 blockEnd = lineIdx == endL ? endC : len;
                uint32 charCount = blockEnd - blockStart;

                if (charCount > 0 && blockStart < len)
                {
                    Array<CanvasTextLayoutRegion>^ blockRegions = rowLayout->GetCharacterRegions(blockStart, charCount);
                    for (uint32 regionIdx = 0; regionIdx < blockRegions->Length; ++regionIdx)
                    {
                        Rect highlightRect = blockRegions[regionIdx].LayoutBounds;
                        highlightRect.Y += visualY;
                        drawSession->FillRectangle(highlightRect, currentSelectionColor);
                    }

                    rowLayout->SetBrush(blockStart, charCount, selectionTextBrush);
                }
            }

            drawSession->DrawTextLayout(rowLayout, 0.0f, visualY, textForeground);

            if (isCaretVisible && lineIdx == textModel->GetCaretLine())
            {
                float caretX = 0.0f;
                if (textModel->GetCaretChar() > 0)
                {
                    Array<CanvasTextLayoutRegion>^ caretBounds = rowLayout->GetCharacterRegions(0, textModel->GetCaretChar());
                    if (caretBounds->Length > 0)
                    {
                        caretX = caretBounds[caretBounds->Length - 1].LayoutBounds.Right;
                    }
                }
                drawSession->DrawLine(caretX, visualY, caretX, visualY + lineHeight, textForeground, 1.5f);
            }
        }
    }
}

void TextBox::BuildDefaultContextMenu()
{
    if (this->ContextFlyout != nullptr) return;

    ResourceLoader^ libraryResources = ResourceLoader::GetForCurrentView("AlStack.UI.Xaml.Controls/SharedResources");
    auto defaultFlyout = ref new Windows::UI::Xaml::Controls::MenuFlyout();

    defaultFlyout->Opening += ref new EventHandler<Object^>(this, &TextBox::OnContextMenuOpening);

    auto itemCut = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemCut->Name = "PART_CutItem";
    itemCut->Text = libraryResources->GetString("Cut");
    itemCut->Icon = ref new Windows::UI::Xaml::Controls::SymbolIcon(Windows::UI::Xaml::Controls::Symbol::Cut);
    itemCut->Click += ref new RoutedEventHandler(this, &TextBox::OnCutMenuClick);

    auto itemCopy = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemCopy->Name = "PART_CopyItem";
    itemCopy->Text = libraryResources->GetString("Copy");
    itemCopy->Icon = ref new Windows::UI::Xaml::Controls::SymbolIcon(Windows::UI::Xaml::Controls::Symbol::Copy);
    itemCopy->Click += ref new RoutedEventHandler(this, &TextBox::OnCopyMenuClick);

    auto itemPaste = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemPaste->Text = libraryResources->GetString("Paste");
    itemPaste->Icon = ref new Windows::UI::Xaml::Controls::SymbolIcon(Windows::UI::Xaml::Controls::Symbol::Paste);
    itemPaste->Click += ref new RoutedEventHandler(this, &TextBox::OnPasteMenuClick);

    auto separator = ref new Windows::UI::Xaml::Controls::MenuFlyoutSeparator();

    auto itemSelectAll = ref new Windows::UI::Xaml::Controls::MenuFlyoutItem();
    itemSelectAll->Text = libraryResources->GetString("SelectAll");
    itemSelectAll->Icon = ref new Windows::UI::Xaml::Controls::SymbolIcon(Windows::UI::Xaml::Controls::Symbol::SelectAll);
    itemSelectAll->Click += ref new RoutedEventHandler(this, &TextBox::OnSelectAllMenuClick);

    defaultFlyout->Items->Append(itemCut);
    defaultFlyout->Items->Append(itemCopy);
    defaultFlyout->Items->Append(itemPaste);
    defaultFlyout->Items->Append(separator);
    defaultFlyout->Items->Append(itemSelectAll);

    this->ContextFlyout = defaultFlyout;
}

void TextBox::OnContextMenuOpening(Object^ sender, Object^ arguments)
{
    auto flyout = static_cast<Windows::UI::Xaml::Controls::MenuFlyout^>(sender);
    if (flyout == nullptr) return;

    bool textIsSelected = textModel->HasSelection();

    unsigned int itemCount = flyout->Items->Size;
    for (unsigned int index = 0; index < itemCount; ++index)
    {
        auto item = flyout->Items->GetAt(index);

        auto menuItem = static_cast<Windows::UI::Xaml::Controls::MenuFlyoutItem^>(item);
        if (menuItem != nullptr)
        {
            if (menuItem->Name == "PART_CutItem" || menuItem->Name == "PART_CopyItem")
            {
                menuItem->IsEnabled = textIsSelected;
            }
        }
    }
}

void TextBox::OnSelectAllMenuClick(Object^ sender, RoutedEventArgs^ arguments)
{
    textModel->SelectAll();
    if (uiCanvasControl != nullptr) uiCanvasControl->Invalidate();
}

void TextBox::OnCopyMenuClick(Object^ sender, RoutedEventArgs^ arguments) { CopySelectedTextToClipboard(); }
void TextBox::OnCutMenuClick(Object^ sender, RoutedEventArgs^ arguments) { CutSelectedTextToClipboard(); }
void TextBox::OnPasteMenuClick(Object^ sender, RoutedEventArgs^ arguments) { PasteFromClipboard(); }

void TextBox::OnGotFocus(RoutedEventArgs^ e)
{
    Windows::UI::Xaml::Controls::Control::OnGotFocus(e);
    VisualStateManager::GoToState(this, "Focused", true);
    caretTimer->Start();
    isCaretVisible = true;
    if (uiCanvasControl != nullptr) uiCanvasControl->Invalidate();
}

void TextBox::OnLostFocus(RoutedEventArgs^ arguments)
{
    Control::OnLostFocus(arguments);
    VisualStateManager::GoToState(this, "Normal", true);
    caretTimer->Stop();
    isCaretVisible = false;
    if (uiCanvasControl != nullptr) uiCanvasControl->Invalidate();
}

void TextBox::OnPointerEntered(PointerRoutedEventArgs^ e)
{
    Control::OnPointerEntered(e);
    if (this->FocusState == Windows::UI::Xaml::FocusState::Unfocused)
    {
        VisualStateManager::GoToState(this, "PointerOver", true);
    }
}

void TextBox::OnPointerExited(PointerRoutedEventArgs^ e)
{
    Windows::UI::Xaml::Controls::Control::OnPointerExited(e);
    if (this->FocusState == Windows::UI::Xaml::FocusState::Unfocused)
    {
        VisualStateManager::GoToState(this, "Normal", true);
    }
}