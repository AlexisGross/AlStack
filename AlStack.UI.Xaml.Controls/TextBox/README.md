# AlStack TextBox

The native `TextBox` in the Universal Windows Platform (UWP) inherits much of its underlying architecture from the legacy Windows RichEdit control. While functional for small forms, it presents serious structural and performance flaws when subjected to heavy workloads or used as the basis for intensive text editing.

This control (`AlStack::TextBox`) has been rebuilt from scratch using **Win2D** and C++ to solve those defects.

## Differences and Resolved Issues vs. Native

### 1. Performance and Massive File Loading
* **Native:** Inserting tens of thousands of lines blocks the UI thread, as the native control must calculate complex document structures (Rich Text) and integrate them into the XAML visual tree, consuming enormous amounts of CPU and memory.
* **AlStack:** Uses absolute virtualization (`CanvasVirtualControl`). It only calculates the layout and renders the lines that are mathematically within the visible pixels of the screen, maintaining a minimal memory footprint regardless of whether the text has a thousand or a million lines.

### 2. Line Break Corruption (CRLF)
* **Native:** The native control silently modifies standard `\r\n` line breaks to `\r` in its internal state. This causes properties like `SelectionStart` or `SelectionLength` to return incorrect indices that do not match the real string length in memory, forcing developers to write cumbersome patches if they want to synchronize visible text with real files on disk.
* **AlStack:** Maintains 100% data fidelity. By using its own C++ text engine, selection coordinates always mathematically match the real memory buffers, without destructive line break alterations.

### 3. Perfect Navigation with Emojis and Complex Texts
* Many custom controls fail when navigating with the keyboard through composite Emojis (such as 👨‍👩‍👧‍👦, which internally are multiple joined characters) or Flags (🇦🇷), splitting the character in half or requiring multiple arrow key presses to cross a single emoji.
* **AlStack:** Integrates a native C++ lexical analyzer (`UnicodeAnalyzer`) that strictly respects Unicode *Grapheme Clusters* boundaries. Pressing the left/right arrow key moves the cursor exactly one visual character at a time (even in complex sequences like 👍🏽), ensuring a fluid and professional editing experience.

## Basic Usage

The usage of this control is designed to be practically identical to the native control, allowing for a drop-in replacement in your XAML files:

```xaml
<Page
    xmlns:AlStack="using:AlStack.UI.Xaml.Controls">

    <AlStack:TextBox x:Name="CustomEditor" />
</Page>
```