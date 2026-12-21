# AlStack.UI.Xaml.Controls

`AlStack.UI.Xaml.Controls` is the UWP presentation layer of AlStack. It provides high-performance custom XAML controls (written in C++/CX and rendered with `Win2D.uwp`) designed to replace or supplement native UWP controls when platform implementations fall short on latency, scalability, or behavior.

## What this project provides

Rather than coupling text modeling or Unicode logic to XAML, this project keeps UI concerns strictly separated from [AlStack.Text](../AlStack.Text/README.md) and [AlStack.Text.Native](../AlStack.Text.Native/README.md). Inside this project you will find:

- **Custom controls:** Controls under `AlStack::UI::Xaml::Controls` such as `TextBox` and `TextBlock`. Where appropriate for large-payload workloads, controls use virtualized rendering surfaces (via Win2D's `CanvasVirtualControl`) to keep scrolling and input responsive on massive documents. See [TextBox/README.md](TextBox/README.md) for control-specific details.
- **Composable UI primitives:** Reusable rendering, editing, and Text Services Framework (TSF/IME) controllers that separate drawing, selection, and text mutation instead of bundling everything into monolithic control classes.
- **Templates, events, and converters:** Default XAML styles (`Themes/Generic.xaml`), control event arguments, and supporting value converters.

## Native `TextBox` vs. AlStack `TextBox`

Scrolling by dragging the scroll bar from top to bottom and back: the standard UWP `TextBox` (left) holds 12,500 lines and the AlStack `TextBox` (right) holds 900,978. Recorded at 120 FPS and played back at 4x slow motion.

![Scrolling the native UWP TextBox (left) and the AlStack TextBox (right)](../../docs/media/textbox-scroll-comparison.gif)

The selection recording and the measured comparison are in [TextBox/README.md](TextBox/README.md#native-textbox-vs-alstack-textbox).

## Platform & compatibility

- Targets UWP starting from **Windows 10 Build 10240** (any APIs introduced in newer builds are guarded at runtime).
- `Win2D.uwp` is consumed via NuGet and remains isolated to this UI project; lower-level `AlStack.Text` and `::Native` packages carry no graphics or XAML dependencies.

For solution-wide architecture, build profiles, and NuGet packaging, see [README.md](../../README.md) and [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).