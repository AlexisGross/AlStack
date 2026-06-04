#pragma once

#include "Core/TextModel.h"

namespace AlStack
{
    namespace UI
    {
        namespace Xaml
        {
            namespace Controls
            {

                [Windows::Foundation::Metadata::WebHostHidden]
                // 1. Contrato de Partes del Árbol Visual (Visual Tree Parts)
                [Windows::UI::Xaml::TemplatePart(Name = "PART_ScrollViewer", Type = Windows::UI::Xaml::Controls::ScrollViewer::typeid)]
                [Windows::UI::Xaml::TemplatePart(Name = "PART_CanvasControl", Type = Microsoft::Graphics::Canvas::UI::Xaml::CanvasVirtualControl::typeid)]

                // 2. Contrato de Estados Visuales (Visual States)
                [Windows::UI::Xaml::TemplateVisualState(Name = "Normal", GroupName = "CommonStates")]
                [Windows::UI::Xaml::TemplateVisualState(Name = "PointerOver", GroupName = "CommonStates")]
                [Windows::UI::Xaml::TemplateVisualState(Name = "Focused", GroupName = "CommonStates")]
                [Windows::UI::Xaml::TemplateVisualState(Name = "Disabled", GroupName = "CommonStates")]
                public ref class TextBox sealed : public Windows::UI::Xaml::Controls::Control
                {
                public:
                    TextBox();
                    virtual ~TextBox();

                    void LoadDemoData();

                    static property Windows::UI::Xaml::DependencyProperty^ PlaceholderTextProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
                    property Platform::String^ PlaceholderText
                    {
                        Platform::String^ get() { return static_cast<Platform::String^>(GetValue(PlaceholderTextProperty)); }
                        void set(Platform::String^ value) { SetValue(PlaceholderTextProperty, value); }
                    }

                    // Propiedad: Header (Título superior del control)
                    static property Windows::UI::Xaml::DependencyProperty^ HeaderProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
                    property Platform::Object^ Header
                    {
                        Platform::Object^ get() { return GetValue(HeaderProperty); }
                        void set(Platform::Object^ value) { SetValue(HeaderProperty, value); }
                    }

                    static property Windows::UI::Xaml::DependencyProperty^ SelectionHighlightColorProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
                    property Windows::UI::Xaml::Media::SolidColorBrush^ SelectionHighlightColor
                    {
                        Windows::UI::Xaml::Media::SolidColorBrush^ get() { return static_cast<Windows::UI::Xaml::Media::SolidColorBrush^>(GetValue(SelectionHighlightColorProperty)); }
                        void set(Windows::UI::Xaml::Media::SolidColorBrush^ value) { SetValue(SelectionHighlightColorProperty, value); }
                    }

                protected:
                    virtual void OnApplyTemplate() override;

                    virtual void OnGotFocus(Windows::UI::Xaml::RoutedEventArgs^ e) override;
                    virtual void OnLostFocus(Windows::UI::Xaml::RoutedEventArgs^ e) override;
                    virtual void OnPointerEntered(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
                    virtual void OnPointerExited(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;

                private:
                    static Windows::UI::Xaml::DependencyProperty^ _PlaceholderTextProperty;
                    static Windows::UI::Xaml::DependencyProperty^ _HeaderProperty;
                    static Windows::UI::Xaml::DependencyProperty^ _SelectionHighlightColorProperty;

                    AlStack::Engine::Core::TextModel* textModel;

                    Windows::UI::Xaml::Controls::ScrollViewer^ uiScrollViewer;
                    Microsoft::Graphics::Canvas::UI::Xaml::CanvasVirtualControl^ uiCanvasControl;
                    Windows::UI::Xaml::DispatcherTimer^ caretTimer;

                    float lineHeight;
                    float maxLineWidth;
                    Windows::UI::Color selectionColor;

                    bool isSelecting;
                    bool isCaretVisible;
                    bool isContextMenuOpen;

                    void FullLayoutRecalculation();
                    void FastLayoutUpdate(const std::wstring& modifiedLine);
                    Microsoft::Graphics::Canvas::Text::CanvasTextFormat^ CreateTextFormatFromSystem();
                    Windows::UI::Color GetResourceColor(Platform::String^ resourceKey, Windows::UI::Color defaultColor);
                    void GetPointerInfo(Windows::Foundation::Point hitPoint, uint32& outLineIndex, uint32& outCharacterIndex);

                    void CopySelectedTextToClipboard();
                    void CutSelectedTextToClipboard();
                    void PasteFromClipboard();

                    void OnLoaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);
                    void OnRegionsInvalidated(Microsoft::Graphics::Canvas::UI::Xaml::CanvasVirtualControl^ sender,
                                              Microsoft::Graphics::Canvas::UI::Xaml::CanvasRegionsInvalidatedEventArgs^ arguments);
                    void OnCaretTimerTick(Platform::Object^ sender, Platform::Object^ arguments);

                    void OnCoreKeyDown(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::KeyEventArgs^ arguments);
                    void OnCharacterReceived(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::CharacterReceivedEventArgs^ arguments);

                    void OnPointerPressed(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ arguments);
                    void OnPointerMoved(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ arguments);
                    void OnPointerReleased(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ arguments);
                    void OnPointerCanceled(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ arguments);
                    void OnPointerCaptureLost(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ arguments);

                    void BuildDefaultContextMenu();
                    void OnContextMenuOpening(Platform::Object^ sender, Platform::Object^ arguments);

                    void OnRightTapped(Platform::Object^ sender, Windows::UI::Xaml::Input::RightTappedRoutedEventArgs^ arguments);
                    void OnContextFlyoutClosed(Platform::Object^ sender, Platform::Object^ arguments);
                    void OnCutMenuClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);
                    void OnCopyMenuClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);
                    void OnPasteMenuClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);
                    void OnSelectAllMenuClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);
                };
            }
        }
    }
}