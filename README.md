# AlStack

AlStack is an open-source project to build a **modular, native-code Base Class Library (BCL)** in C++17. It aims to provide reusable foundations for system services, data processing, and text, compiled to native code without requiring a garbage-collected runtime in the library core.

Here, *BCL* means a collection of reusable foundational APIs—not a programming language, compiler, or application runtime. Applications can depend on the modules they need without taking a dependency on the user-interface layer.

AlStack also aims to provide high-performance custom controls. These can replace platform controls when their behavior or performance is insufficient—for example, a `TextBox` designed for very large documents—or provide controls for needs the platform does not cover.

## Why use a native engine for UI controls?

A reusable text model and editing logic should not be tied to one user interface. AlStack keeps document processing in native C++ and places platform behavior in wrappers. That lets a UWP control use the same text foundations as other library modules without bringing XAML or graphics dependencies into the engine.

Native compilation gives the engine direct control over memory ownership, object lifetimes, data layout, and CPU-specific implementations. It does not by itself guarantee a particular performance result; the benefit is that the library can choose and measure those tradeoffs directly.

For UWP controls, XAML provides the control and application integration, while Win2D provides the drawing surface. Win2D is used by the presentation layer; it is not part of the native BCL engine.

## How the layers fit together

- **Native engines** contain domain logic in ISO C++17 under `AlStack::<Domain>::Native`. They do not depend on WinRT, XAML, or Win2D. The native layer is the primary implementation: its static libraries are consumed directly by C++ projects, with no wrapper involved.
- **Platform wrappers** adapt an engine to a platform API and use the same domain namespace with the `Native` segment removed. Wrapper and native therefore share one namespace tree and differ only by that segment: `Native` closes the area it belongs to (`AlStack::Data::Encoding::Native::ComputeMode` for `AlStack::Data::Encoding::ComputeMode`, and `AlStack::System::Collections::Native::Foo` for `AlStack::System::Collections::Foo`), never the end of the whole path. A wrapper may add platform-specific types and behavior, but the engine remains independent.
- **UWP controls** use XAML and Win2D for control lifecycle, input, and drawing, while delegating reusable text operations to the text engine.

Namespaces follow concepts, not layers: `AlStack` is the root and the areas (`System`, `Data`, `Text`, `UI`) are peers. `System` is the foundational area — every other area may depend on it — but it is not the root of the namespace tree.

UWP is AlStack's current implementation target. Its wrapper is a WinRT component written in C++/CX: UWP is the application model, and WinRT is the API and component technology used by that wrapper. The separation is an architectural goal intended to allow future wrappers for WinUI 3 and non-Windows platforms such as Linux, Android, and macOS. Those targets are not implemented or validated by this repository.

## Modules

| Domain | Native engine | UWP wrapper or control | What it provides |
| --- | --- | --- | --- |
| System | `AlStack.System.Native` | `AlStack.System` | CPU capability detection and system services |
| Data encoding | `AlStack.Data.Encoding.Native` | `AlStack.Data.Encoding` | Base-N conversion for text and byte arrays |
| Text | `AlStack.Text.Native` | `AlStack.Text` | Text document operations and Unicode analysis |
| User interface | — | `AlStack.UI.Xaml.Controls` | UWP `TextBox` and `TextBlock` controls using XAML and Win2D |

The native engine and its UWP wrapper are separate projects and packages. The controls project consumes the text functionality and adds UWP-specific presentation and interaction.

## Examples

### Use the TextBox control

In a UWP XAML page, declare the AlStack controls namespace and add the control:

```xaml
<Page
    xmlns:AlStack="using:AlStack.UI.Xaml.Controls">

    <AlStack:TextBox x:Name="Editor" />
</Page>
```

### Encode and decode Base64

The encoding module can be used independently of the UI controls. This C++/CX example encodes UTF-8 text and decodes the result:

```cpp
using namespace AlStack::Data::Encoding;
using namespace Platform;

IBaseNProvider^ baseNProvider = ref new AlStackBaseNProvider();
String^ inputText = L"Example text";

String^ encodedText = baseNProvider->Encode(
    inputText,                  // Input text
    BaseNType::Base64,          // Base-N format
    TextEncoding::UTF8,         // Text encoding
    false,                      // true enables URL-safe encoding
    nullptr,                    // Custom alphabet; unused for Base64
    ComputeMode::AutoSelectCpu);// CPU execution mode

String^ decodedText = baseNProvider->Decode(
    encodedText,                // Encoded text
    BaseNType::Base64,          // Base-N format
    TextEncoding::UTF8,         // Text encoding
    false,                      // true enables URL-safe decoding
    nullptr,                    // Custom alphabet; unused for Base64
    ComputeMode::AutoSelectCpu);// CPU execution mode
```

For binary payloads, the provider also offers `EncodeBytes` and `DecodeStringToBytes`, which avoid interpreting the payload as text.

## Building and running tests

`AlStack.sln` is the Visual Studio solution for building the current Windows implementation. The unit-test projects participate in the standard `Debug` and `Release` configurations, but those configurations do not define `TESTING`; test cases and hooks guarded by that macro are therefore omitted.

`UnitTestDebug` and `UnitTestRelease` define `TESTING` and are the configurations for running the complete unit-test suite from Visual Studio Test Explorer. The profile distinction comes from conditional compilation of test-only code.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for the architecture, coding conventions, and validation workflow. [ROADMAP.md](ROADMAP.md) records current priorities and deferred work.

## License

AlStack is licensed under the Apache License 2.0. See [LICENSE.txt](LICENSE.txt).