# AlStack.Text.Native

`AlStack.Text.Native` is the pure ISO C++17 text engine of AlStack. It handles document storage, editing state, Unicode analysis, and high-performance string formatting without any dependency on WinRT, XAML, DirectWrite, or Win2D.

## What this project provides

Keeping text logic in portable C++17 lets the same engine power UWP controls today and target other platforms in the future. Under `AlStack::Text::Native`, this project covers:

- **Document model & indexing:** Stores logical lines and maintains editing state alongside logarithmic line-offset indexing (an internal Fenwick tree), so offset queries and edits scale with very large documents. `EditCommand` is currently an empty base class reserved for a future undo/redo stack; no undo/redo is implemented yet.
- **Unicode & text analysis:** Provides character classification, word-navigation rules, and grapheme-aware traversal decoupled from platform-specific text segmentation via abstract provider interfaces.
- **Text processing & formatting:** Implements single-allocation two-pass composite string formatting, MIME formatting, and line-ending normalization.

## Relationship to other projects

- Depends on `AlStack.System.Native` for foundational system and memory primitives.
- **Native C++ consumers** can link `AlStack.Text.Native` directly.
- **UWP / WinRT consumers** and `AlStack.UI.Xaml.Controls` consume [AlStack.Text](../AlStack.Text/README.md), which projects this engine into WinRT.

For solution-wide architecture, build profiles, and NuGet packaging, see [README.md](../../README.md) and [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).