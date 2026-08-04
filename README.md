# AlStack

[![Build, Test & Publish](https://github.com/AlexisGross/AlStack/actions/workflows/ci.yml/badge.svg)](https://github.com/AlexisGross/AlStack/actions/workflows/ci.yml)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
[![Platform](https://img.shields.io/badge/Platform-UWP%20(Build%2010240%2B)-blueviolet.svg)](https://docs.microsoft.com/en-us/windows/uwp/)

AlStack is a C++/CX component library for the Universal Windows Platform (UWP) that provides specialized UI controls for ultra-high-performance text processing.

It was primarily created to be the definitive replacement for the native UWP `TextBox` and `RichEditBox`, solving their severe performance issues. However, its underlying architecture is designed to serve as the foundational engine for **a complete, open-source code editor (on par with industry-leading editors)**.

## Why a C++ and Win2D Engine?

Intensive text manipulation (files with hundreds of thousands or millions of lines) and real-time virtualization often collapse in managed language environments due to massive pressure on the Garbage Collector, resulting in excessive RAM consumption and random UI freezing.

To achieve extreme performance and zero latency, AlStack implements:
1. **A 100% C++ Core:** All document structuring and memory management are handled in pure C++, ensuring predictable execution times and zero cleanup pauses.
2. **UI Virtualization:** Layout calculations and rendering operations are strictly limited to the visible viewport boundaries via `CanvasVirtualControl`.
3. **Hardware-Accelerated Pipeline:** Uses DirectWrite through the Win2D API for low-level glyph composition and rendering directly on the GPU, completely bypassing the heavy architecture of the native XAML visual tree.
4. **Advanced Unicode Analysis (Grapheme Clusters):** AlStack features its own native C++ lexical engine (`UnicodeAnalyzer`) capable of correctly processing complex sequences that break other editors. It natively supports Zero-Width Joiner (ZWJ) ligatures (e.g. 👨‍👩‍👧‍👦), Emojis with skin tone modifiers (e.g. 👍🏽), Regional Indicators (e.g. 🇦🇷), and complex scripts (Arabic, Hebrew).
5. **TSF (Text Services Framework) Support:** Unlike many custom implementations, AlStack features an integrated TSF manager (`TsfManager`), ensuring full compatibility with complex input methods (IME), on-screen keyboards, and dictation.

## Available Controls

AlStack is not a monolithic editor, but a suite of decoupled controls that, by inheriting from the UWP platform, are designed to natively support features like Data Binding. For detailed documentation, visit:

* [**TextBox**](AlStack.UI.Xaml.Controls/TextBox/README.md) - Direct replacement for text input (single or multi-line).
* **TextBlock** - *(In development)* Ultra-lightweight replacement for text visualization.
* **CodeEditBox** - *(Coming soon)* Full code editor with support for syntax highlighting and dynamic rendering (AI, auto-completion).

## Architecture and Layers

The library enforces strict separation of concerns to ensure deterministic memory management and maintain code portability for potential future platform migrations (e.g., to WinUI 3):

- **AlStack.Engine**: Pure C++ static library layer. Manages the underlying raw text buffers (`Document::TextModel`), caret state machines (`EditorState`), selection coordinate logic, and manual Unicode analysis algorithms (`TextAnalysis::UnicodeAnalyzer`). This layer has **zero dependencies** on WinRT or XAML.
- **AlStack.UI.Xaml.Controls**: XAML integration layer implemented in C++/CX. Acts as a WinRT wrapper that manages OS input events via the Edit Controllers (`Primitives::TextEditorController`) and routes drawing to the graphics engine (`Primitives::TextRenderer`).

## Integration

The recommended way to integrate AlStack into your application is via NuGet. When installing the AlStack package, rendering dependencies (such as `Win2D.uwp`) will be downloaded and installed automatically.

Register the namespace prefix within the target XAML file:

```xaml
<Page
    xmlns:AlStack="using:AlStack.UI.Xaml.Controls">

    <AlStack:TextBox x:Name="CustomEditor" />
</Page>
```

## Contribution Guidelines

Please read our [CONTRIBUTING.md](CONTRIBUTING.md) for details on the architectural rules and strict C++/CX coding standards you must follow before submitting any code to this repository.

## License

This project is licensed under the Apache License 2.0 - see the [LICENSE.txt](LICENSE.txt) file for details.
