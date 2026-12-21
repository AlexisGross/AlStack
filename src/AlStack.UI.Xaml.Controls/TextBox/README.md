# TextBox control

`AlStack.UI.Xaml.Controls` provides a UWP `TextBox` implemented by the AlStack control project. It uses a templated XAML control and a Win2D virtual drawing surface for text rendering. Text modeling and Unicode operations are provided by the text engine; editing, selection, and rendering responsibilities are composed in the control layer.

## XAML usage

```xaml
<Page
    xmlns:AlStack="using:AlStack.UI.Xaml.Controls">
    <AlStack:TextBox x:Name="Editor" />
</Page>
```

The control template must provide the parts declared by `TextBox`, including `PART_ScrollViewer` and `PART_CanvasControl`. Consumers should use the package's default theme resources unless they provide a compatible template.

## Native `TextBox` vs. AlStack `TextBox`

Both recordings show the standard UWP `TextBox` (left) and the AlStack `TextBox` (right) side by side, receiving the same automated input. The AlStack `TextBox` holds **900,978 lines** of text; the native `TextBox` holds **12,500 lines**, and in this test it stopped rendering text from line 12,109 onward. They were captured at 120 FPS and are played back here at 4x slow motion.

**Selecting text** from line 4 to line 32 and back:

![Selecting text in the native UWP TextBox (left) and the AlStack TextBox (right)](../../../docs/media/textbox-selection-comparison.gif)

**Scrolling** by dragging the scroll bar from top to bottom and back (the same drag covers 12,500 lines on the left and 900,978 lines on the right):

![Scrolling the native UWP TextBox (left) and the AlStack TextBox (right)](../../../docs/media/textbox-scroll-comparison.gif)

### Measured numbers

Both controls were given the **same 20,000-line document** (with emoji, Arabic, Japanese and ZWJ sequences). Every figure is the median of 2 runs, Release x64, on a Ryzen 5 3400G and a 75 Hz screen. The control under test has the keyboard focus.

| Measurement | Native `TextBox` | AlStack `TextBox` | Ratio |
| --- | ---: | ---: | ---: |
| Assign text: call | 85.97 s | 16.4 ms | 5,200x faster |
| Assign text: layout | 2.52 s | 0.84 ms | 3,000x faster |
| Assign text: until the next frame | 94.05 s | 65.7 ms | 1,400x faster |
| Clear text: until the next frame | 76.6 ms | 13.8 ms | 5.6x faster |
| Scroll | 2.2 FPS | 18.5 FPS | 8.5x faster |
| Scroll: slow frame (95th percentile) | 472.5 ms | 70.5 ms | 6.7x faster |
| Selection | 2.5 FPS | 29.5 FPS | 12x faster |
| Selection: slow frame (95th percentile) | 469.1 ms | 49.8 ms | 9.4x faster |
| Replace a line: call | 13.5 ms | 5.71 ms | 2.4x faster |
| Replace a line: until the next frame | 395.0 ms | 26.2 ms | 15x faster |
| Insert a line: call | 2.37 s | 5.85 ms | 405x faster |
| Insert a line: until the next frame | 2.74 s | 24.6 ms | 111x faster |
| Delete a line: call | 2.38 s | 0.42 ms | 5,700x faster |
| Delete a line: until the next frame | 2.75 s | 24.2 ms | 114x faster |
| Live heap memory added by the loaded document | 22.7 MB | 3.8 MB | 5.9x less |
| App memory added, highest reading | 28.8 MB | 51.2 MB | **1.8x more** |

How it was measured:

- Scrolling goes from line 1 to line 12,000 and back, 2 seconds each way, 3 times. It stops there because the native `TextBox` no longer drew text past line 12,109 in our tests. The rate counts changes of the scroll offset, not frames that repeat the same position.
- Selection grows from line 4 to line 32 and shrinks back, 3 times.
- Edits are applied near line 10: 4 of each kind on the native control and 10 on the AlStack one.
- Memory is compared to the same app with both controls empty. The document itself takes less heap in AlStack, but the app as a whole takes more.
- Two runs are a small sample: the native scroll measured 2.7 and 1.7 FPS, and the AlStack one 18.8 and 18.2 FPS.
- The GIFs above come from a different scenario, so these figures do not describe them.

To repeat it, run `Tests/AlStack.Text.UnitTests` in Release and press the play button (or set `AutoStart` to `true` to start it as soon as the app opens); the results button shows the last run, even after closing the app. The parameters are in `Benchmark/BenchmarkSettings.h`.

## Design notes

- The control is a UWP/C++/CX presentation component and depends on platform UI and Win2D facilities.
- Native text processing remains outside the XAML control implementation.
- Rendering is virtualized around the visible surface; this does not imply that every document size is supported without limits.
- The current implementation is not a drop-in guarantee for every behavior or dependency property of the platform `TextBox`. Check the public API and tests for the supported contract.

Build and package instructions are in [Packaging/NuGet/README.md](../../../Packaging/NuGet/README.md). The repository-wide architecture and contribution rules are in [README.md](../../../README.md) and [CONTRIBUTING.md](../../../CONTRIBUTING.md).