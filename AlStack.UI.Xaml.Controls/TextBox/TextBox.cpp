#include "pch.h"

// 1. Project Includes
#include "TextBox.h"
#include "Primitives/TextEditorController.h"
#include "Primitives/TsfManager.h"

using namespace AlStack::Engine::Document;
using namespace AlStack::UI::Xaml::Controls;
using namespace AlStack::UI::Xaml::Controls::Events;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace Microsoft::Graphics::Canvas;
using namespace Microsoft::Graphics::Canvas::UI::Xaml;
using namespace Platform;
using namespace Windows::ApplicationModel::DataTransfer;
using namespace Windows::ApplicationModel::Resources;
using namespace Windows::Devices::Input;
using namespace Windows::Foundation;
using namespace Windows::UI;
using namespace Windows::UI::Core;
using namespace Windows::UI::Xaml::Controls::Primitives;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI::Xaml;


// ==========================================
// 3. Lifecycle
// ==========================================
#pragma region 3. Lifecycle

TextBox::TextBox() :
    _controller(ref new TextEditorController()),
    _isInternalTextChange(false)
{
    // Configure default properties for a focusable control.
    IsTabStop = true;
    XYFocusKeyboardNavigation = Windows::UI::Xaml::Input::XYFocusKeyboardNavigationMode::Disabled;
    DefaultStyleKey = "AlStack.UI.Xaml.Controls.TextBox";
    // Hook into fundamental framework lifecycle and theme events.
    _loadedToken = Loaded += ref new RoutedEventHandler(this, &TextBox::OnLoaded);
    _unloadedToken = Unloaded += ref new RoutedEventHandler(this, &TextBox::OnUnloaded);
    _actualThemeChangedToken = ActualThemeChanged += ref new TypedEventHandler<FrameworkElement^, Object^>(this, &TextBox::OnActualThemeChanged);
    
    // Delegate state change notifications to the internal controller using WeakReference to prevent cyclic memory leaks.
    WeakReference weakThis(this);
    _controller->RegisterLifecycleCallbacks(
        [weakThis]() 
        { 
            auto strongThis = weakThis.Resolve<TextBox>();
            if (strongThis != nullptr) strongThis->RaiseTextChanging(); 
        },
        [weakThis]() 
        { 
            auto strongThis = weakThis.Resolve<TextBox>();
            if (strongThis != nullptr) strongThis->RaiseTextChanged(); 
        }
    );
}

TextBox::~TextBox()
{
    // Detach from the rendering surface.
    if (_uiCanvasControl != nullptr)
    {
        _uiCanvasControl->RegionsInvalidated -= _regionsInvalidatedToken;
    }
    
    // Release context menu subscriptions.
    if (_isContextMenuSubscribed && _contextMenu != nullptr)
    {
        _contextMenu->Opening -= _menuOpeningToken;
        if (_menuCutItem != nullptr) _menuCutItem->Click -= _menuCutToken;
        if (_menuCopyItem != nullptr) _menuCopyItem->Click -= _menuCopyToken;
        if (_menuPasteItem != nullptr) _menuPasteItem->Click -= _menuPasteToken;
        if (_menuSelectAllItem != nullptr) _menuSelectAllItem->Click -= _menuSelectAllToken;
        _isContextMenuSubscribed = false;
    }
}
#pragma endregion

// ==========================================
// 4. Dependency Properties
// ==========================================
#pragma region 4. Dependency Properties

DependencyProperty^ TextBox::_acceptsReturnProperty = DependencyProperty::Register("AcceptsReturn", bool::typeid, TextBox::typeid, ref new PropertyMetadata(false, ref new PropertyChangedCallback(&TextBox::OnAcceptsReturnPropertyChanged)));
DependencyProperty^ TextBox::_textProperty = DependencyProperty::Register("Text", String::typeid, TextBox::typeid, ref new PropertyMetadata(L"", ref new PropertyChangedCallback(&TextBox::OnTextPropertyChanged)));
DependencyProperty^ TextBox::_placeholderTextProperty = DependencyProperty::Register("PlaceholderText", String::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr, ref new PropertyChangedCallback(&TextBox::OnPlaceholderTextPropertyChanged)));
DependencyProperty^ TextBox::_placeholderForegroundProperty = DependencyProperty::Register("PlaceholderForeground", Brush::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr));
DependencyProperty^ TextBox::_headerProperty = DependencyProperty::Register("Header", Object::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr));
DependencyProperty^ TextBox::_selectionHighlightColorProperty = DependencyProperty::Register("SelectionHighlightColor", SolidColorBrush::typeid, TextBox::typeid, ref new PropertyMetadata(nullptr, ref new PropertyChangedCallback(&TextBox::OnSelectionHighlightColorPropertyChanged)));

DependencyProperty^ TextBox::AcceptsReturnProperty::get() { return _acceptsReturnProperty; }
bool TextBox::AcceptsReturn::get() { return (bool)GetValue(AcceptsReturnProperty); }
void TextBox::AcceptsReturn::set(bool value) { SetValue(AcceptsReturnProperty, value); }

DependencyProperty^ TextBox::TextProperty::get() { return _textProperty; }
String^ TextBox::Text::get()
{ 
    if (_controller != nullptr && _controller->GetTextLength() > 0)
    {
        // [ASSUMED RISK]: size_t is cast to int because GetTextRange() must comply with the public 
        // interoperability signature for COM/Windows interfaces. We assume that the text length will never exceed INT_MAX (2GB), 
        // which is a reasonable physical limit for a TextBox in UI.
        return _controller->GetTextRange(0, static_cast<int>(_controller->GetTextLength()));
    }
    return (String^)GetValue(TextProperty); 
}
void TextBox::Text::set(String^ value)
{ 
    SetValue(TextProperty, value); 
}

DependencyProperty^ TextBox::PlaceholderTextProperty::get() { return _placeholderTextProperty; }
String^ TextBox::PlaceholderText::get() { return (String^)GetValue(PlaceholderTextProperty); }
void TextBox::PlaceholderText::set(String^ value) { SetValue(PlaceholderTextProperty, value); }

DependencyProperty^ TextBox::PlaceholderForegroundProperty::get() { return _placeholderForegroundProperty; }
Brush^ TextBox::PlaceholderForeground::get() { return (Brush^)GetValue(PlaceholderForegroundProperty); }
void TextBox::PlaceholderForeground::set(Brush^ value) { SetValue(PlaceholderForegroundProperty, value); }

DependencyProperty^ TextBox::HeaderProperty::get() { return _headerProperty; }
Object^ TextBox::Header::get() { return GetValue(HeaderProperty); }
void TextBox::Header::set(Object^ value) { SetValue(HeaderProperty, value); }

DependencyProperty^ TextBox::SelectionHighlightColorProperty::get() { return _selectionHighlightColorProperty; }
SolidColorBrush^ TextBox::SelectionHighlightColor::get() { return (SolidColorBrush^)GetValue(SelectionHighlightColorProperty); }
void TextBox::SelectionHighlightColor::set(SolidColorBrush^ value) { SetValue(SelectionHighlightColorProperty, value); }

#pragma endregion

// ==========================================
// 6. Explicit Interface Implementations
// ==========================================
#pragma region 6. Explicit Interface Implementations

void TextBox::ExecuteCut() { if (_controller != nullptr) _controller->ExecuteCut(); }
void TextBox::ExecuteCopy() { if (_controller != nullptr) _controller->ExecuteCopy(); }
void TextBox::ExecutePaste() { if (_controller != nullptr) _controller->ExecutePaste(); }
void TextBox::ExecuteSelectAll() { if (_controller != nullptr) _controller->ExecuteSelectAll(); }
bool TextBox::HasSelection() { return _controller != nullptr ? _controller->HasSelection() : false; }

String^ TextBox::GetTextRange(int startOffset, int length) { return _controller != nullptr ? _controller->GetTextRange(startOffset, length) : ref new String(); }
void TextBox::GetSelectionRange(int* startOffset, int* endOffset) { if (_controller != nullptr) _controller->GetSelectionRange(startOffset, endOffset); }
void TextBox::SetSelectionRange(int startOffset, int endOffset) { if (_controller != nullptr) _controller->SetSelectionRange(startOffset, endOffset); }
void TextBox::InsertTextAtSelection(String^ text) { if (_controller != nullptr) _controller->InsertTextAtSelection(text); }
Rect TextBox::GetCaretScreenBounds() { return _controller != nullptr ? _controller->GetCaretScreenBounds() : Rect(0, 0, 0, 0); }

#pragma endregion

// ==========================================
// 7. Protected Overrides
// ==========================================
#pragma region 7. Protected Overrides

void TextBox::OnApplyTemplate()
{
    using namespace Windows::UI::Xaml::Controls;
    Control::OnApplyTemplate();

    if (_uiCanvasControl != nullptr)
    {
        _uiCanvasControl->RegionsInvalidated -= _regionsInvalidatedToken;
    }
    
    _uiScrollViewer = dynamic_cast<ScrollViewer^>(GetTemplateChild("PART_ScrollViewer"));
    _uiCanvasControl = dynamic_cast<CanvasVirtualControl^>(GetTemplateChild("PART_CanvasControl"));

    if (_uiCanvasControl != nullptr)
    {
        _regionsInvalidatedToken = _uiCanvasControl->RegionsInvalidated += ref new TypedEventHandler<CanvasVirtualControl^, CanvasRegionsInvalidatedEventArgs^>(this, &TextBox::OnRegionsInvalidated);
    }

    _controller->BindVisualSurface(_uiCanvasControl, _uiScrollViewer);
    _controller->SetFontConfiguration(FontFamily, FontSize, FontWeight, FontStyle);
    _controller->AcceptsReturn = AcceptsReturn;

    UpdatePlaceholderState();
    
    _isInternalTextChange = true;
    _controller->ForceFullLayoutRecalculation();
    _isInternalTextChange = false;
}

void TextBox::OnPointerEntered(PointerRoutedEventArgs^ e)
{
    Control::OnPointerEntered(e);
    if (this->FocusState == ::FocusState::Unfocused)
    {
        VisualStateManager::GoToState(this, "PointerOver", true);
    }
}

void TextBox::OnPointerExited(PointerRoutedEventArgs^ e)
{
    Control::OnPointerExited(e);
    if (this->FocusState == ::FocusState::Unfocused)
    {
        VisualStateManager::GoToState(this, "Normal", true);
    }
}

void TextBox::OnPointerPressed(PointerRoutedEventArgs^ e)
{
    if (e->Pointer->PointerDeviceType != PointerDeviceType::Mouse) return;

    Control::OnPointerPressed(e);
    DependencyObject^ currentSource = dynamic_cast<DependencyObject^>(e->OriginalSource);
    while (currentSource != nullptr && currentSource != this)
    {
        if (dynamic_cast<ScrollBar^>(currentSource) != nullptr)
        {
            return;
        }
        currentSource = VisualTreeHelper::GetParent(currentSource);
    }

    if (this->FocusState == ::FocusState::Unfocused)
    {
        this->Focus(::FocusState::Pointer);
    }

    e->Handled = true;
    CapturePointer(e->Pointer);
    if (_controller != nullptr) _controller->ProcessPointerPressed(e);
}

void TextBox::OnPointerMoved(PointerRoutedEventArgs^ e)
{
    Control::OnPointerMoved(e);
    if (_controller != nullptr) _controller->ProcessPointerMoved(e);
}

void TextBox::OnPointerReleased(PointerRoutedEventArgs^ e)
{
    Control::OnPointerReleased(e);
    ReleasePointerCapture(e->Pointer);
    if (_controller != nullptr) _controller->ProcessPointerReleased(e);
}

void TextBox::OnPointerCanceled(PointerRoutedEventArgs^ e)
{
    Control::OnPointerCanceled(e);
    ReleasePointerCapture(e->Pointer);
    if (_controller != nullptr) _controller->ProcessPointerCanceled();
}

void TextBox::OnPointerCaptureLost(PointerRoutedEventArgs^ e)
{
    Control::OnPointerCaptureLost(e);
    if (_controller != nullptr) _controller->ProcessPointerCanceled();
}

void TextBox::OnDoubleTapped(DoubleTappedRoutedEventArgs^ e)
{
    Control::OnDoubleTapped(e);
    if (_controller != nullptr) _controller->ProcessDoubleTapped(e);
}

void TextBox::OnRightTapped(RightTappedRoutedEventArgs^ e)
{
    Control::OnRightTapped(e);
    if (_contextMenu != nullptr) {
        _contextMenu->ShowAt(this, e->GetPosition(this));
        e->Handled = true;
    }
}

void TextBox::OnGotFocus(RoutedEventArgs^ e)
{
    Control::OnGotFocus(e);
    VisualStateManager::GoToState(this, "Focused", true);
    
    if (_controller != nullptr)
    {
        _controller->IsCaretVisible = true;
        if (_controller->_tsfManager != nullptr)
        {
            _controller->_tsfManager->NotifyFocusEnter();
        }
    }
    if (_uiCanvasControl != nullptr) _uiCanvasControl->Invalidate();
}

void TextBox::OnLostFocus(RoutedEventArgs^ e)
{
    Control::OnLostFocus(e);
    VisualStateManager::GoToState(this, "Normal", true);
    
    if (_controller != nullptr)
    {
        _controller->IsCaretVisible = false;
        if (_controller->_tsfManager != nullptr)
        {
            _controller->_tsfManager->NotifyFocusLeave();
        }
    }
    if (_uiCanvasControl != nullptr) _uiCanvasControl->Invalidate();
}

#pragma endregion

// ==========================================
// 8. Private Methods
// ==========================================
#pragma region 8. Private Methods

void TextBox::UpdatePlaceholderState()
{
    bool isEmpty = true;
    if (_controller != nullptr)
    {
        isEmpty = (_controller->GetTextLength() == 0);
    } else
    {
        String^ textValue = (String^)GetValue(TextProperty);
        isEmpty = (textValue == nullptr || textValue->IsEmpty());
    }
    
    if (isEmpty)
    {
        VisualStateManager::GoToState(this, "PlaceholderVisible", true);
    } else
    {
        VisualStateManager::GoToState(this, "PlaceholderCollapsed", true);
    }
}

void TextBox::OnLoaded(Object^ sender, RoutedEventArgs^ arguments)
{
    InitializeContextMenu();
    
    if (!_isContextMenuSubscribed && _contextMenu != nullptr)
    {
        _menuOpeningToken = _contextMenu->Opening += ref new EventHandler<Object^>(this, &TextBox::OnContextMenuOpening);
        if (_menuCutItem != nullptr) _menuCutToken = _menuCutItem->Click += ref new RoutedEventHandler(this, &TextBox::OnMenuCutClick);
        if (_menuCopyItem != nullptr) _menuCopyToken = _menuCopyItem->Click += ref new RoutedEventHandler(this, &TextBox::OnMenuCopyClick);
        if (_menuPasteItem != nullptr) _menuPasteToken = _menuPasteItem->Click += ref new RoutedEventHandler(this, &TextBox::OnMenuPasteClick);
        if (_menuSelectAllItem != nullptr) _menuSelectAllToken = _menuSelectAllItem->Click += ref new RoutedEventHandler(this, &TextBox::OnMenuSelectAllClick);
        _isContextMenuSubscribed = true;
    }
    
    if (this->FocusState != ::FocusState::Unfocused)
    {
        if (_controller != nullptr)
        {
            _controller->IsCaretVisible = true;
        }
        if (_uiCanvasControl != nullptr)
        {
            _uiCanvasControl->Invalidate();
        }
    }
}

void TextBox::OnUnloaded(Object^ sender, RoutedEventArgs^ arguments)
{
    using namespace Windows::UI::Xaml::Controls;
    
    if (_uiCanvasControl != nullptr)
    {
        _uiCanvasControl->RegionsInvalidated -= _regionsInvalidatedToken;
    }

    if (_isContextMenuSubscribed && _contextMenu != nullptr)
    {
        _contextMenu->Opening -= _menuOpeningToken;
        if (_menuCutItem != nullptr) _menuCutItem->Click -= _menuCutToken;
        if (_menuCopyItem != nullptr) _menuCopyItem->Click -= _menuCopyToken;
        if (_menuPasteItem != nullptr) _menuPasteItem->Click -= _menuPasteToken;
        if (_menuSelectAllItem != nullptr) _menuSelectAllItem->Click -= _menuSelectAllToken;
        _isContextMenuSubscribed = false;
    }

    if (_controller != nullptr)
    {
        _controller->Teardown();
    }

    Loaded -= _loadedToken;
    Unloaded -= _unloadedToken;
    ActualThemeChanged -= _actualThemeChangedToken;
}

void TextBox::OnRegionsInvalidated(CanvasVirtualControl^ sender, CanvasRegionsInvalidatedEventArgs^ arguments)
{
    if (_controller == nullptr) return;

    Color selectionHighlight = Colors::CornflowerBlue;
    if (SelectionHighlightColor != nullptr)
    {
        selectionHighlight = SelectionHighlightColor->Color;
    }

    Color textColor = Colors::Black;
    SolidColorBrush^ fgBrush = dynamic_cast<SolidColorBrush^>(Foreground);
    if (this->FocusState != ::FocusState::Unfocused && _uiScrollViewer != nullptr)
    {
        SolidColorBrush^ focusedBrush = dynamic_cast<SolidColorBrush^>(_uiScrollViewer->Foreground);
        if (focusedBrush != nullptr)
        {
            fgBrush = focusedBrush;
        }
    }
    if (fgBrush != nullptr)
    {
        textColor = fgBrush->Color;
    }

    Color selectedTextColor = Colors::White;

    for (const Rect& region : arguments->InvalidatedRegions)
    {
        CanvasDrawingSession^ drawSession = sender->CreateDrawingSession(region);
        drawSession->Clear(Colors::Transparent);
        _controller->RenderSurfaceRegion(drawSession, region, textColor, selectionHighlight, selectedTextColor);
        delete drawSession;
    }
}

void TextBox::OnKeyDown(KeyRoutedEventArgs^ arguments)
{
    Control::OnKeyDown(arguments);
    
    if (_controller != nullptr && !arguments->Handled)
    {
        _controller->ProcessKeyDown(arguments);
    }
}

void TextBox::OnActualThemeChanged(FrameworkElement^ sender, Object^ args)
{
    if (_uiCanvasControl != nullptr) _uiCanvasControl->Invalidate();
}

void TextBox::OnTextPropertyChanged(DependencyObject^ d, DependencyPropertyChangedEventArgs^ e)
{
    TextBox^ box = (TextBox^)d;
    if (box->_isInternalTextChange) return;
    
    if (box->_controller != nullptr)
    {
        String^ newText = dynamic_cast<String^>(e->NewValue);
        if (newText == nullptr) newText = "";
        box->_controller->SetTextFromProperty(newText);
    }
    box->UpdatePlaceholderState();
}

void TextBox::OnAcceptsReturnPropertyChanged(DependencyObject^ d, DependencyPropertyChangedEventArgs^ e)
{
    TextBox^ box = (TextBox^)d;
    if (box->_controller != nullptr)
    {
        box->_controller->AcceptsReturn = (bool)e->NewValue;
    }
}

void TextBox::OnPlaceholderTextPropertyChanged(DependencyObject^ d, DependencyPropertyChangedEventArgs^ e)
{
    TextBox^ box = (TextBox^)d;
    box->UpdatePlaceholderState();
}

void TextBox::OnSelectionHighlightColorPropertyChanged(DependencyObject^ d, DependencyPropertyChangedEventArgs^ e)
{
    TextBox^ box = (TextBox^)d;
    if (box->_uiCanvasControl != nullptr) box->_uiCanvasControl->Invalidate();
}

void TextBox::RaiseTextChanging()
{
    TextBoxTextChangingEventArgs^ args = ref new TextBoxTextChangingEventArgs(_isInternalTextChange);
    TextChanging(this, args);
}

void TextBox::RaiseTextChanged()
{
    if (_controller != nullptr)
    {
        _isInternalTextChange = true;
        SetValue(TextProperty, _controller->GetTextRange(0, static_cast<int>(_controller->GetTextLength())));
        _isInternalTextChange = false;
    }

    TextChanged(this, ref new TextChangedEventArgs());
    
    UpdatePlaceholderState();
}

void TextBox::InitializeContextMenu()
{
    using namespace Windows::UI::Xaml::Controls;
    using namespace Windows::Foundation::Metadata;
    if (_isContextMenuInitialized) return;
    
    _contextMenu = ref new MenuFlyout();
    ContextFlyout = _contextMenu;
    
    ResourceLoader^ resourceLoader = ResourceLoader::GetForViewIndependentUse(L"AlStack.UI.Xaml.Controls/ContextMenu");
    bool supportsAccelText = ApiInformation::IsPropertyPresent("Windows.UI.Xaml.Controls.MenuFlyoutItem", "KeyboardAcceleratorTextOverride");
    bool supportsIcon = ApiInformation::IsPropertyPresent("Windows.UI.Xaml.Controls.MenuFlyoutItem", "Icon");

    _menuCutItem = ref new MenuFlyoutItem();
    _menuCutItem->Text = resourceLoader->GetString("Cut/Text");
    if (supportsAccelText) _menuCutItem->KeyboardAcceleratorTextOverride = "Ctrl+X";
    if (supportsIcon) _menuCutItem->Icon = ref new SymbolIcon(Symbol::Cut);
    
    _menuCopyItem = ref new MenuFlyoutItem();
    _menuCopyItem->Text = resourceLoader->GetString("Copy/Text");
    if (supportsAccelText) _menuCopyItem->KeyboardAcceleratorTextOverride = "Ctrl+C";
    if (supportsIcon) _menuCopyItem->Icon = ref new SymbolIcon(Symbol::Copy);
    
    _menuPasteItem = ref new MenuFlyoutItem();
    _menuPasteItem->Text = resourceLoader->GetString("Paste/Text");
    if (supportsAccelText) _menuPasteItem->KeyboardAcceleratorTextOverride = "Ctrl+V";
    if (supportsIcon) _menuPasteItem->Icon = ref new SymbolIcon(Symbol::Paste);
    
    _menuSelectAllItem = ref new MenuFlyoutItem();
    _menuSelectAllItem->Text = resourceLoader->GetString("SelectAll/Text");
    if (supportsAccelText) _menuSelectAllItem->KeyboardAcceleratorTextOverride = "Ctrl+A";
    if (supportsIcon) _menuSelectAllItem->Icon = ref new SymbolIcon(Symbol::SelectAll);
    
    _contextMenu->Items->Append(_menuCutItem);
    _contextMenu->Items->Append(_menuCopyItem);
    _contextMenu->Items->Append(_menuPasteItem);
    _contextMenu->Items->Append(_menuSelectAllItem);
    
    _isContextMenuInitialized = true;
}

void TextBox::OnContextMenuOpening(Object^ sender, Object^ arguments)
{
    using namespace Windows::UI::Xaml::Controls;
    if (_contextMenu == nullptr || _contextMenu->Items->Size < 4) return;
    
    bool hasSelection = _controller->HasSelection();
    
    if (_menuCutItem != nullptr) _menuCutItem->IsEnabled = hasSelection; // Cut
    if (_menuCopyItem != nullptr) _menuCopyItem->IsEnabled = hasSelection; // Copy
    if (_menuPasteItem != nullptr) _menuPasteItem->IsEnabled = true;         // Paste
    if (_menuSelectAllItem != nullptr) _menuSelectAllItem->IsEnabled = true;         // Select All
}

void TextBox::OnMenuCutClick(Object^ sender, RoutedEventArgs^ arguments) { ExecuteCut(); }
void TextBox::OnMenuCopyClick(Object^ sender, RoutedEventArgs^ arguments) { ExecuteCopy(); }
void TextBox::OnMenuPasteClick(Object^ sender, RoutedEventArgs^ arguments) { ExecutePaste(); }
void TextBox::OnMenuSelectAllClick(Object^ sender, RoutedEventArgs^ arguments) { ExecuteSelectAll(); }
#pragma endregion
