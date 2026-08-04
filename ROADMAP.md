# AlStack - Roadmap

## Progress Status

### TextBox

**Inherited Properties (from `Control`)**
*Note: These properties already exist in the base class, but need to be bound to the Win2D rendering engine or the Template.*
- [x] `Foreground`: Main text color.
- [x] `Background`: Control background color.
- [x] `BorderBrush` / `BorderThickness`: Control border.
- [x] `FontFamily`, `FontSize`, `FontStyle`, `FontWeight`: Text typography.
- [x] `Padding`: Internal text margin.
- [ ] `CornerRadius` *(16299+)*: Border corner radius.

**Custom Dependency Properties**
- [x] `Text`: Gets or sets the text content of the control.
- [x] `AcceptsReturn`: Determines if line breaks are allowed when pressing Enter.
- [x] `Header`: The content of the control's top label or header.
- [x] `PlaceholderText`: Watermark text shown when the control is empty.
- [x] `PlaceholderForeground`: The Brush used to paint the watermark text.
- [x] `SelectionHighlightColor`: The background Brush for selected text when the control is focused.
- [ ] `SelectedText`: Gets or sets the currently selected text.
- [ ] `SelectionStart`: The character index where the current selection begins.
- [ ] `SelectionLength`: The number of selected characters.
- [ ] `MaxLength`: The maximum number of characters the user can input.
- [ ] `IsReadOnly`: If `true`, the user cannot edit the text but can select and copy it.
- [ ] `InputScope`: Hint for the OS about which touch keyboard to show (e.g., Numeric, Email, URL).
- [ ] `CharacterCasing` *(14393+)*: Forces the input text to be normal, all uppercase, or all lowercase.
- [ ] `TextAlignment`: Horizontal text alignment (Left, Center, Right, Justified).
- [ ] `TextWrapping`: Controls whether the text should wrap to the next line when it reaches the edge.
- [ ] `SelectionHighlightColorWhenNotFocused` *(14393+)*: Selection color when the control loses focus.
- [ ] `IsSpellCheckEnabled`: Enables or disables spell checking (red squiggly line).
- [ ] `IsTextPredictionEnabled`: Enables auto-complete suggestions on the touch keyboard.
- [ ] `PreventKeyboardDisplayOnProgrammaticFocus`: Prevents the touch keyboard from opening if the control receives focus programmatically.
- [ ] `DesiredCandidateWindowAlignment`: Alignment of the Input Method Editor (IME) candidate window.
- [ ] `HeaderTemplate`: DataTemplate to customize how the `Header` is drawn.
- [ ] `Description` *(19041+)*: Small descriptive text shown below the TextBox (WinUI style).
- [ ] `IsColorFontEnabled`: Determines if color emojis and fonts are drawn.
- [ ] `TextReadingOrder` *(14393+)*: Text reading order (Left to Right, Right to Left).
- [ ] `CanPasteClipboardContent` *(16299+)*: (Read-only) Indicates if the clipboard has pasteable content.
- [ ] `CanUndo` *(16299+)*: (Read-only) Indicates if there is an action in the history to undo.
- [ ] `CanRedo` *(16299+)*: (Read-only) Indicates if there is an action in the history to redo.
- [ ] `HandwritingView` / `IsHandwritingViewEnabled` *(17134+)*: Support for ink input drawing.
- [ ] `ProofingMenuFlyout` *(17134+)*: Context menu specialized in spell checking.

**Events**
- [x] `TextChanging`: Occurs synchronously before the text changes visually.
- [x] `TextChanged`: Occurs when the text content has already been modified.
- [ ] `SelectionChanged`: Fired whenever the selection range or position changes.
- [ ] `ContextMenuOpening`: Fired before opening the context menu, allowing item customization.
- [ ] `BeforeTextChanging`: Allows intercepting, canceling, or modifying a text insertion before it occurs.
- [ ] `CopyingToClipboard`: Fired before copying text, allowing alteration of what goes to the clipboard.
- [ ] `CuttingToClipboard`: Fired before cutting text, allowing interception of the action.
- [ ] `Paste` / `PastingFromClipboard`: Occurs before pasting, allowing filtering or cleaning of incoming text.
- [ ] `CandidateWindowBoundsChanged`: Fired when the IME candidate window changes size or position.

**Public Methods**
- [ ] `SelectAll()`: Selects all the text contained in the control.
- [ ] `Select(int start, int length)`: Selects a specific range of characters.
- [ ] `GetRectFromCharacterIndex(int charIndex, bool trailingEdge)`: Returns the physical screen position (X,Y) of a specific character.
- [ ] `ClearUndoRedoHistory()`: Clears the undo and redo command history.

---

### TextBlock

**Dependency Properties**
- [ ] `Text`: The plain text content of the control.
- [ ] `Inlines`: Collection that allows combining multiple formats in the same paragraph (`Run`, `LineBreak`, `Hyperlink`).
- [ ] `Foreground`: Main text color.
- [ ] `FontFamily`, `FontSize`, `FontStyle`, `FontWeight`, `FontStretch`: Base typography properties.
- [ ] `CharacterSpacing`: Spacing between characters.
- [ ] `LineHeight`: Height of each line of text.
- [ ] `LineStackingStrategy`: How the line height is calculated between different fonts.
- [ ] `Padding`: Internal margin between the control's border and the text.
- [ ] `MaxLines`: The maximum number of lines to draw before truncating.
- [ ] `TextAlignment`: Horizontal alignment (Left, Right, Center, Justified).
- [ ] `TextWrapping`: Line wrapping when reaching the width limit.
- [ ] `TextTrimming`: Trimming behavior if the text overflows (e.g., Ellipsis).
- [ ] `IsTextSelectionEnabled`: Determines if the user can select and copy this read-only text.
- [ ] `SelectedText`: (Read-only) The text the user has currently selected.
- [ ] `SelectionHighlightColor`: Selection background color.
- [ ] `TextDecorations`: Allows adding underline or strikethrough to the text.
- [ ] `TextLineBounds`: Defines how the text interacts with its bounding box based on font metrics.
- [ ] `IsColorFontEnabled`: Support for drawing emojis.
- [ ] `OpticalMarginAlignment`: Alignment of the font's optical margins.

**Events**
- [ ] `SelectionChanged`: Fired when the user changes the selection (if enabled).
- [ ] `ContextMenuOpening`: Fired before the standard copy context menu opens.

---

## Coming Soon

### RichEditBox (Rich Text Editor)
*Advanced control designed to view and edit text with multiple styles, ideal for word processors or complex note editors.*
- **Multiple Format Support**: Ability to have different fonts, colors, and sizes (bold, italics, etc.) applied to individual words within the same document.
- **Native Load and Save**: Import and export files in standard RTF (Rich Text Format).
- **UI Object Embedding**: Will allow inserting images, buttons, or other UWP controls directly into the text flow (Inline UI Containers).
- **Complex Tables and Paragraphs**: Support for paragraph alignment, indents, and advanced spacing.

### CodeEditBox (Source Code Editor)
*A specialized high-performance control built for creating IDEs, script editors, or code viewers.*
- **Syntax Highlighting**: Dynamic coloring of keywords, variables, and strings in real-time, optimized for processing giant files.
- **IntelliSense and Auto-completion**: API to anchor suggestion dropdown menus that dynamically follow the text cursor's position.
- **Typing Assistance**: Automatic closing of braces, brackets, parentheses, and quotes.
- **Left Margin (Gutter)**: Interactive side panel with line numbers, error indicators, breakpoints, and code folding capabilities.
- **Indentation Management**: Smart support for tabs and spaces.

### MarkdownTextBlock (Dynamic Markdown Viewer)
*A reading control optimized to immediately transform Markdown text into a native UWP visual interface.*
- **Native Rendering**: Transforms Markdown tags (`#`, `**`, `>`) into attractive visual elements without relying on Web or HTML controls (WebView).
- **Styled Code Blocks**: Detection of code blocks and backticks with integrated syntax coloring support.
- **Advanced Interaction**: Tables rendered with native grids, bulleted lists, and clickable hyperlinks that trigger app events.

### LogViewer (High-Speed Log Viewer)
*A specialized read-only control designed exclusively to receive massive streams of logs in real-time without blocking the UI.*
- **Performance-Critical Insertion (Append-Only)**: O(1) new line insertion with instant auto-scroll.
- **Severity Highlighting**: Automatic line coloring (e.g., Errors in red, Warnings in yellow) using simple regular expressions or metadata.
- **View Freezing**: Ability to pause auto-scroll by clicking to inspect a log while the control continues storing in the background.

### MathTextBlock (Mathematical Formula Renderer)
*A specialized geometric control for reading LaTeX code and drawing the resulting mathematical formula.*
- **Geometric Layout**: Native handling of fractions, subscripts, superscripts, matrices, and square roots.
- **Modular Embedding**: Designed to work independently or to be embedded (Inline) within the `RichEditBox` or `MarkdownTextBlock`.
