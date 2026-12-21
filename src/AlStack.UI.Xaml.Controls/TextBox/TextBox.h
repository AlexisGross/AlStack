#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Events/TextBoxTextChangingEventArgs.h"
#include "Events/TextChangedEventArgs.h"
#include "Events/TextChangedEventHandler.h"
#include "Primitives/ITextEditorActions.h"
#include "Primitives/ITsfTextProvider.h"

// 4. Forward Declarations
// Forward declaration of the internal text logic controller.
namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				namespace Primitives
				{
					ref class TextEditorController;
				}
			}
		}
	}
}

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				/// <summary>Forward declaration of the TextBox class required for delegate signatures.</summary>
				ref class TextBox;

#ifdef TESTING
				// Forward declaration of the test hooks class to allow friend access in testing builds.
				namespace Testing { ref class AlStackTestHooks; }
#endif // TESTING

				/// <summary>
				/// Represents the method that will handle the TextChanging event for the TextBox control.
				/// </summary>
				/// <param name="sender">The TextBox instance where the event handler is attached.</param>
				/// <param name="arguments">The event data containing text changing information.</param>
				[Windows::Foundation::Metadata::WebHostHidden]
				public delegate void TextBoxTextChangingEventHandler(TextBox^ sender, AlStack::UI::Xaml::Controls::Events::TextBoxTextChangingEventArgs^ arguments);

				/// <summary>
				/// Represents a highly optimized, hardware-accelerated, multi-line text input control designed as an alternative to the native UWP TextBox.
				/// It leverages direct DirectX (Win2D) rendering for massive text payloads while conforming to the standard Windows.UI.Xaml.Controls.Control contract.
				/// </summary>
				[Windows::Foundation::Metadata::WebHostHidden]
				[Windows::UI::Xaml::TemplatePart(Name = "PART_ScrollViewer", Type = Windows::UI::Xaml::Controls::ScrollViewer::typeid)]
				[Windows::UI::Xaml::TemplatePart(Name = "PART_CanvasControl", Type = Microsoft::Graphics::Canvas::UI::Xaml::CanvasVirtualControl::typeid)]
				[Windows::UI::Xaml::TemplateVisualState(Name = "Normal", GroupName = "CommonStates")]
				[Windows::UI::Xaml::TemplateVisualState(Name = "PointerOver", GroupName = "CommonStates")]
				[Windows::UI::Xaml::TemplateVisualState(Name = "Focused", GroupName = "CommonStates")]
				[Windows::UI::Xaml::TemplateVisualState(Name = "Disabled", GroupName = "CommonStates")]
				[Windows::UI::Xaml::TemplateVisualState(Name = "PlaceholderVisible", GroupName = "PlaceholderStates")]
				[Windows::UI::Xaml::TemplateVisualState(Name = "PlaceholderCollapsed", GroupName = "PlaceholderStates")]
					public ref class TextBox sealed : public Windows::UI::Xaml::Controls::Control,
					public AlStack::UI::Xaml::Controls::Primitives::ITextEditorActions,
					public AlStack::UI::Xaml::Controls::Primitives::ITsfTextProvider
				{
#ifdef TESTING
					/// <summary>
					/// Grants the test assembly direct access to internal and private state for rigorous validation.
					/// </summary>
					friend ref class AlStack::UI::Xaml::Controls::Testing::AlStackTestHooks;
#endif // TESTING

					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:

					/// <summary>Backing field for the AcceptsReturn dependency property.</summary>
					static Windows::UI::Xaml::DependencyProperty^ _acceptsReturnProperty;

					/// <summary>Backing field for the Text dependency property.</summary>
					static Windows::UI::Xaml::DependencyProperty^ _textProperty;

					/// <summary>Backing field for the PlaceholderText dependency property.</summary>
					static Windows::UI::Xaml::DependencyProperty^ _placeholderTextProperty;

					/// <summary>Backing field for the PlaceholderForeground dependency property.</summary>
					static Windows::UI::Xaml::DependencyProperty^ _placeholderForegroundProperty;

					/// <summary>Backing field for the Header dependency property.</summary>
					static Windows::UI::Xaml::DependencyProperty^ _headerProperty;

					/// <summary>Backing field for the SelectionHighlightColor dependency property.</summary>
					static Windows::UI::Xaml::DependencyProperty^ _selectionHighlightColorProperty;

					/// <summary>
					/// The underlying Win2D virtual control used for rendering text and selections.
					/// </summary>
					Microsoft::Graphics::Canvas::UI::Xaml::CanvasVirtualControl^ _uiCanvasControl;

					/// <summary>
					/// The scroll viewer that allows the user to scroll through the text document.
					/// </summary>
					Windows::UI::Xaml::Controls::ScrollViewer^ _uiScrollViewer;

					/// <summary>
					/// The visual element that acts as the blinking caret.
					/// </summary>
					Windows::UI::Xaml::Shapes::Rectangle^ _caretElement;

					/// <summary>
					/// The text block that displays the placeholder text when the document is empty.
					/// </summary>
					Windows::UI::Xaml::Controls::TextBlock^ _placeholderTextElement;

					/// <summary>
					/// The controller responsible for managing the logical document structure and cursor state.
					/// </summary>
					AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ _controller;

					/// <summary>
					/// A cached context menu for right-click interactions.
					/// </summary>
					Windows::UI::Xaml::Controls::MenuFlyout^ _contextMenu;

					/// <summary>
					/// Token for tracking the Canvas.RegionsInvalidated event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _regionsInvalidatedToken;

					/// <summary>
					/// Token for tracking the FrameworkElement.ActualThemeChanged event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _actualThemeChangedToken;

					/// <summary>
					/// Token for tracking the FrameworkElement.Loaded event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _loadedToken;

					/// <summary>
					/// Token for tracking the FrameworkElement.Unloaded event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _unloadedToken;

					/// <summary>
					/// Token for tracking the ContextMenu.Opening event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _menuOpeningToken;

					/// <summary>
					/// Token for tracking the Cut menu item click event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _menuCutToken;

					/// <summary>
					/// Token for tracking the Copy menu item click event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _menuCopyToken;

					/// <summary>
					/// Token for tracking the Paste menu item click event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _menuPasteToken;

					/// <summary>
					/// Token for tracking the Select All menu item click event.
					/// </summary>
					Windows::Foundation::EventRegistrationToken _menuSelectAllToken;

					/// <summary>The 'Cut' item in the context menu.</summary>
					Windows::UI::Xaml::Controls::MenuFlyoutItem^ _menuCutItem;

					/// <summary>The 'Copy' item in the context menu.</summary>
					Windows::UI::Xaml::Controls::MenuFlyoutItem^ _menuCopyItem;

					/// <summary>The 'Paste' item in the context menu.</summary>
					Windows::UI::Xaml::Controls::MenuFlyoutItem^ _menuPasteItem;

					/// <summary>The 'Select All' item in the context menu.</summary>
					Windows::UI::Xaml::Controls::MenuFlyoutItem^ _menuSelectAllItem;

					/// <summary>Indicates whether the context menu has been instantiated.</summary>
					bool _isContextMenuInitialized = false;

					/// <summary>Indicates whether the context menu event handlers are currently wired up.</summary>
					bool _isContextMenuSubscribed = false;

					/// <summary>Indicates whether the current text modification was triggered internally rather than by the user.</summary>
					bool _isInternalTextChange = false;

					/// <summary>Indicates whether the ActualThemeChanged event handler is currently subscribed.</summary>
					bool _isActualThemeChangedSubscribed = false;

#pragma endregion // 3. Fields
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle

				public:

					/// <summary>
					/// Initializes a new instance of the TextBox class, preparing its internal visual and interaction sub-systems.
					/// </summary>
					TextBox();

					/// <summary>
					/// Finalizes the instance, guaranteeing deterministic release of COM references and unhooking of event listeners to prevent cyclic memory leaks.
					/// </summary>
					virtual ~TextBox();

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 5. Properties, Dependency Properties, and Events
					// ==========================================
#pragma region 5. Properties, Dependency Properties, and Events
				public:

					/// <summary>Identifies the AcceptsReturn dependency property.</summary>
					static property Windows::UI::Xaml::DependencyProperty^ AcceptsReturnProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
					/// <summary>Gets or sets a value that determines whether the TextBox allows and accepts newline characters when the Return (Enter) key is pressed.</summary>
					property bool AcceptsReturn { bool get(); void set(bool value); }

					/// <summary>Identifies the Text dependency property.</summary>
					static property Windows::UI::Xaml::DependencyProperty^ TextProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
					/// <summary>Gets or sets the complete string content rendered and editable within the control.</summary>
					property Platform::String^ Text { Platform::String^ get(); void set(Platform::String^ value); }

					/// <summary>Identifies the PlaceholderText dependency property.</summary>
					static property Windows::UI::Xaml::DependencyProperty^ PlaceholderTextProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
					/// <summary>Gets or sets the text that is displayed in the control until the value is changed by a user action.</summary>
					property Platform::String^ PlaceholderText { Platform::String^ get(); void set(Platform::String^ value); }

					/// <summary>Identifies the PlaceholderForeground dependency property.</summary>
					static property Windows::UI::Xaml::DependencyProperty^ PlaceholderForegroundProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
					/// <summary>Gets or sets a brush that describes the color of placeholder text.</summary>
					property Windows::UI::Xaml::Media::Brush^ PlaceholderForeground { Windows::UI::Xaml::Media::Brush^ get(); void set(Windows::UI::Xaml::Media::Brush^ value); }

					/// <summary>Identifies the Header dependency property.</summary>
					static property Windows::UI::Xaml::DependencyProperty^ HeaderProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
					/// <summary>Gets or sets the content for the control's header.</summary>
					property Platform::Object^ Header { Platform::Object^ get(); void set(Platform::Object^ value); }

					/// <summary>Identifies the SelectionHighlightColor dependency property.</summary>
					static property Windows::UI::Xaml::DependencyProperty^ SelectionHighlightColorProperty { Windows::UI::Xaml::DependencyProperty^ get(); }
					/// <summary>Gets or sets the brush used to highlight selected text.</summary>
					property Windows::UI::Xaml::Media::SolidColorBrush^ SelectionHighlightColor { Windows::UI::Xaml::Media::SolidColorBrush^ get(); void set(Windows::UI::Xaml::Media::SolidColorBrush^ value); }

					/// <summary>Occurs synchronously when the text content starts to change, before the layout is updated.</summary>
					event AlStack::UI::Xaml::Controls::TextBoxTextChangingEventHandler^ TextChanging;
					/// <summary>Occurs when content changes in the text box are complete.</summary>
					event AlStack::UI::Xaml::Controls::Events::TextChangedEventHandler^ TextChanged;

#pragma endregion // 5. Properties, Dependency Properties, and Events

					// ==========================================
					// 8. Explicit Interface Implementations
					// ==========================================
#pragma region 8. Explicit Interface Implementations
				public:

					/// <summary>Cuts the current selection to the clipboard.</summary>
					virtual void ExecuteCut();

					/// <summary>Copies the current selection to the clipboard.</summary>
					virtual void ExecuteCopy();

					/// <summary>Pastes the contents of the clipboard at the current caret position.</summary>
					virtual void ExecutePaste();

					/// <summary>Selects the entire contents of the text editor.</summary>
					virtual void ExecuteSelectAll();

					/// <summary>Determines whether any text is currently selected.</summary>
					/// <returns>True if text is selected; otherwise, false.</returns>
					virtual bool HasSelection();

					/// <summary>Retrieves a specific range of text from the document buffer.</summary>
					/// <param name="startOffset">The zero-based starting character index.</param>
					/// <param name="length">The number of characters to retrieve.</param>
					/// <returns>The string containing the requested text.</returns>
					virtual Platform::String^ GetTextRange(int startOffset, int length);

					/// <summary>Gets the start and end character offsets of the current selection.</summary>
					/// <param name="startOffset">Pointer to an integer that receives the start offset.</param>
					/// <param name="endOffset">Pointer to an integer that receives the end offset.</param>
					virtual void GetSelectionRange(int* startOffset, int* endOffset);

					/// <summary>Sets the current selection to a specific range.</summary>
					/// <param name="startOffset">The zero-based starting character index of the new selection.</param>
					/// <param name="endOffset">The zero-based ending character index of the new selection.</param>
					virtual void SetSelectionRange(int startOffset, int endOffset);

					/// <summary>Inserts the specified text at the current selection or caret position.</summary>
					/// <param name="text">The text to insert.</param>
					virtual void InsertTextAtSelection(Platform::String^ text);

					/// <summary>Calculates the physical on-screen bounding box of the active caret.</summary>
					/// <returns>The bounding rectangle in screen coordinates.</returns>
					virtual Windows::Foundation::Rect GetCaretScreenBounds();

#pragma endregion // 8. Explicit Interface Implementations

					// ==========================================
					// 9. Protected Methods and Overrides
					// ==========================================
#pragma region 9. Protected Methods and Overrides

				protected:

					/// <summary>Invoked whenever application code or internal processes call ApplyTemplate. Retrieves the necessary template parts (e.g., CanvasVirtualControl) from the loaded XAML style.</summary>
					virtual void OnApplyTemplate() override;
					/// <summary>Called before the PointerEntered event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerEntered(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called before the PointerExited event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerExited(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called before the PointerPressed event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerPressed(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called before the PointerMoved event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerMoved(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called before the PointerReleased event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerReleased(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called before the PointerCanceled event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerCanceled(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called when pointer capture is lost.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnPointerCaptureLost(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e) override;
					/// <summary>Called before the DoubleTapped event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnDoubleTapped(Windows::UI::Xaml::Input::DoubleTappedRoutedEventArgs^ e) override;
					/// <summary>Called before the RightTapped event occurs. Invokes the context menu.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnRightTapped(Windows::UI::Xaml::Input::RightTappedRoutedEventArgs^ e) override;
					/// <summary>Called before the GotFocus event occurs. Notifies the TSF system.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnGotFocus(Windows::UI::Xaml::RoutedEventArgs^ e) override;
					/// <summary>Called before the LostFocus event occurs.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnLostFocus(Windows::UI::Xaml::RoutedEventArgs^ e) override;
					/// <summary>Called before the KeyDown event occurs. Handles physical keyboard input natively.</summary>
					/// <param name="e">Event data for the event.</param>
					virtual void OnKeyDown(Windows::UI::Xaml::Input::KeyRoutedEventArgs^ e) override;

#pragma endregion // 9. Protected Methods and Overrides

					// ==========================================
					// 11. Private Methods
					// ==========================================
#pragma region 11. Private Methods

				private:

					/// <summary>
					/// Updates the visual state of the placeholder text based on whether the document is empty and the control has focus.
					/// </summary>
					void UpdatePlaceholderState();

					/// <summary>
					/// Event handler for the Loaded routed event. Registers internal listeners and initializes the controller.
					/// </summary>
					/// <param name="sender">The object where the event handler is attached.</param>
					/// <param name="arguments">The event data.</param>
					void OnLoaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);

					/// <summary>
					/// Event handler for the Unloaded routed event. Triggers the teardown sequence to prevent memory leaks.
					/// </summary>
					/// <param name="sender">The object where the event handler is attached.</param>
					/// <param name="arguments">The event data.</param>
					void OnUnloaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);

					/// <summary>
					/// Event handler triggered by the Win2D CanvasVirtualControl when specific regions of the viewport need repainting.
					/// </summary>
					/// <param name="sender">The canvas control that triggered the event.</param>
					/// <param name="arguments">The event data containing the regions to invalidate.</param>
					void OnRegionsInvalidated(Microsoft::Graphics::Canvas::UI::Xaml::CanvasVirtualControl^ sender, Microsoft::Graphics::Canvas::UI::Xaml::CanvasRegionsInvalidatedEventArgs^ arguments);

					/// <summary>
					/// Event handler invoked when the app or system theme changes (Light/Dark mode), triggering a full redraw to update colors.
					/// </summary>
					/// <param name="sender">The framework element whose theme changed.</param>
					/// <param name="arguments">The event data.</param>
					void OnActualThemeChanged(Windows::UI::Xaml::FrameworkElement^ sender, Platform::Object^ arguments);

					/// <summary>
					/// Dependency property changed callback for the Text property.
					/// </summary>
					/// <param name="dependencyObject">The dependency object on which the property changed.</param>
					/// <param name="arguments">The event data containing the old and new values.</param>
					static void OnTextPropertyChanged(Windows::UI::Xaml::DependencyObject^ dependencyObject, Windows::UI::Xaml::DependencyPropertyChangedEventArgs^ arguments);

					/// <summary>
					/// Dependency property changed callback for the AcceptsReturn property.
					/// </summary>
					/// <param name="dependencyObject">The dependency object on which the property changed.</param>
					/// <param name="arguments">The event data containing the old and new values.</param>
					static void OnAcceptsReturnPropertyChanged(Windows::UI::Xaml::DependencyObject^ dependencyObject, Windows::UI::Xaml::DependencyPropertyChangedEventArgs^ arguments);

					/// <summary>
					/// Dependency property changed callback for the PlaceholderText property.
					/// </summary>
					/// <param name="dependencyObject">The dependency object on which the property changed.</param>
					/// <param name="arguments">The event data containing the old and new values.</param>
					static void OnPlaceholderTextPropertyChanged(Windows::UI::Xaml::DependencyObject^ dependencyObject, Windows::UI::Xaml::DependencyPropertyChangedEventArgs^ arguments);

					/// <summary>
					/// Dependency property changed callback for the SelectionHighlightColor property.
					/// </summary>
					/// <param name="dependencyObject">The dependency object on which the property changed.</param>
					/// <param name="arguments">The event data containing the old and new values.</param>
					static void OnSelectionHighlightColorPropertyChanged(Windows::UI::Xaml::DependencyObject^ dependencyObject, Windows::UI::Xaml::DependencyPropertyChangedEventArgs^ arguments);

					/// <summary>
					/// Safely invokes the TextChanging event handlers.
					/// </summary>
					void RaiseTextChanging();

					/// <summary>
					/// Safely invokes the TextChanged event handlers.
					/// </summary>
					void RaiseTextChanged();

					/// <summary>
					/// Lazily constructs the right-click context menu and its items (Cut, Copy, Paste, Select All).
					/// </summary>
					void InitializeContextMenu();

					/// <summary>
					/// Event handler invoked just before the context menu opens. Used to enable/disable items based on selection/clipboard state.
					/// </summary>
					/// <param name="sender">The menu flyout that is opening.</param>
					/// <param name="arguments">The event data.</param>
					void OnContextMenuOpening(Platform::Object^ sender, Platform::Object^ arguments);

					/// <summary>
					/// Event handler for the Context Menu 'Cut' click.
					/// </summary>
					/// <param name="sender">The menu item that was clicked.</param>
					/// <param name="arguments">The routed event data.</param>
					void OnMenuCutClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);

					/// <summary>
					/// Event handler for the Context Menu 'Copy' click.
					/// </summary>
					/// <param name="sender">The menu item that was clicked.</param>
					/// <param name="arguments">The routed event data.</param>
					void OnMenuCopyClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);

					/// <summary>
					/// Event handler for the Context Menu 'Paste' click.
					/// </summary>
					/// <param name="sender">The menu item that was clicked.</param>
					/// <param name="arguments">The routed event data.</param>
					void OnMenuPasteClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);

					/// <summary>
					/// Event handler for the Context Menu 'Select All' click.
					/// </summary>
					/// <param name="sender">The menu item that was clicked.</param>
					/// <param name="arguments">The routed event data.</param>
					void OnMenuSelectAllClick(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ arguments);

#pragma endregion // 11. Private Methods

				};

			}
		}
	}
}