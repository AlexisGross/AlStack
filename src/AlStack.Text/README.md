# AlStack.Text

`AlStack.Text` is the UWP WinRT projection (written in C++/CX) over [AlStack.Text.Native](../AlStack.Text.Native/README.md). It exposes AlStack's native document model and text-processing utilities to UWP applications and UI control libraries.

## What this project provides

Under `AlStack::Text`, this component adapts the C++17 text engine for Windows Runtime consumers without pulling in XAML or Win2D:

- **Document & edit tracking:** Exposes `TextDocument` and mutation metadata (`TextEditResult`) so presentation layers can react to insertions, deletions, and line-count changes with surgical layout invalidation rather than full-document reloads.
- **Text processing utilities:** Projects composite string formatting, MIME formatting, and newline normalization for direct use from UWP apps in C++, C#, or Visual Basic.

## Relationship to other projects

- Wraps `AlStack.Text.Native` and serves as the text backbone for [AlStack.UI.Xaml.Controls](../AlStack.UI.Xaml.Controls/README.md).
- Useful on its own if your UWP app needs AlStack's document model or text-formatting APIs without any UI control dependency.

For solution-wide architecture, build profiles, and NuGet packaging, see [README.md](../../README.md) and [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).