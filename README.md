# AlStack

AlStack is a C++/CX component library for the Universal Windows Platform (UWP) that provides specialized UI controls for text processing. The library implements UI virtualization and hardware-accelerated rendering via Win2D to eliminate the memory and layout overhead associated with the native XAML Visual Tree when handling large datasets.

## Technical Specifications

* **UI Virtualization**: Layout calculations and rendering operations are constrained strictly to the visible viewport boundaries via CanvasVirtualControl, decoupling rendering time from total document length.
* **Hardware-Accelerated Pipeline**: Uses DirectWrite through the Win2D API for low-level glyph composition and text layout execution directly on the GPU.
* **Decoupled Architecture**: Architectural split between data management (C++ Standard Library) and the UI platform (C++/CX), minimizing cross-boundary Marshalling overhead.
* **API Compatibility**: Designed as a custom control architecture to allow drop-in replacement syntax for native TextBox and TextBlock components via XAML control templating.

## Architecture and Layering

The library enforces strict separation of concerns to ensure deterministic memory management and maintain code portability for potential future platform migrations:

- **Engine**: Pure C++ standard library layer. Manages the underlying raw text buffers (std::vector of std::wstring), caret state machines, selection coordinate logic, and character mutation algorithms. This layer has zero dependencies on WinRT or XAML.
- **Common**: Shared utility layer. Handles spatial coordinate mapping, font metric calculations, and the internal Win2D text layout rendering pipelines.
- **Controls**: XAML integration layer implemented in C++/CX. Acts as a WinRT wrapper that manages OS input events (keyboard, mouse, clipboard) and forwards raw data payload instructions to the Engine.

## Integration

The library requires the Win2D NuGet package (Win2D.uwp) in the consuming application solution.

1. Reference the `AlStack.UI.Xaml.Controls` project.
2. Register the namespace prefix within the target XAML file:

```xaml
<Page
    xmlns:alstack="using:AlStack.UI.Xaml.Controls">

    <alstack:TextBox x:Name="CustomEditor" />
</Page>
```

## Engineering Requirements

All additions to this repository must preserve the headless nature of the Engine layer. UI event handlers must act strictly as translation layers, converting platform-specific event arguments into standard C++ data types before invoking internal model mutations.

## License

This project is licensed under the Apache License 2.0 - see the [LICENSE](LICENSE.txt) file for details.
