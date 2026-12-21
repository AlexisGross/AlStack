# AlStack.System

`AlStack.System` is the UWP WinRT projection (written in C++/CX) over [AlStack.System.Native](../AlStack.System.Native/README.md). It exposes foundational system queries and UWP-oriented utilities to Windows Runtime consumers across C++, C#, and Visual Basic.

## What this project provides

While the underlying capability detection lives in pure ISO C++17, UWP applications interact with it through standard WinRT types under `AlStack::System`:

- **CPU capability & topology queries:** Exposes supported instruction-set feature flags and logical processor counts to UWP apps without requiring callers to drop into native C++ or CPUID intrinsics.
- **UWP collection primitives:** Provides WinRT-compatible collection views (such as read-only observable vector views) designed to integrate cleanly with XAML data binding.

## Relationship to other projects

- Builds directly on `AlStack.System.Native` and serves as the WinRT system foundation for higher-level AlStack UWP packages.
- UWP applications should consume `AlStack.System` rather than linking `AlStack.System.Native` separately, so the process keeps a single shared runtime state.

For solution-wide architecture, build profiles, and NuGet packaging, see [README.md](../../README.md) and [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).