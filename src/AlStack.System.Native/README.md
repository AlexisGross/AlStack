# AlStack.System.Native

`AlStack.System.Native` is the foundational ISO C++ 17 static library of the AlStack Base Class Library. Every other `::Native` engine in the solution builds on top of it, while the library itself remains completely independent of WinRT, C++/CX, XAML, and graphics APIs.

## What this project provides

At the bottom of the stack, AlStack needs direct control over hardware capabilities, memory alignment, and execution policies without dragging platform UI or runtime dependencies into core algorithms. Under `AlStack::System::Native`, this project provides:

- **Runtime CPU detection:** Queries host processor instruction-set extensions (via CPUID) and hardware topology so higher-level engines can select optimal code paths at runtime.
- **Explicit compute dispatch:** Resolves requested SIMD backends and threading policies against actual host support. When a caller explicitly requests an unsupported instruction set or backend, the dispatcher fails fast with `std::system_error` rather than silently falling back.
- **Aligned memory & concurrency primitives:** Provides STL-compatible aligned allocators for vectorized buffers alongside thread-pool and work-stealing primitives for parallel native workloads.

## Relationship to other projects

- **Native C++ consumers** link `AlStack.System.Native` directly as a static library.
- **UWP / WinRT consumers** should reference [AlStack.System](../AlStack.System/README.md) instead. Avoid linking both the WinRT component and the static native library into the same process, as their internal state would not be shared.

For solution-wide architecture, build profiles, and NuGet packaging, see [README.md](../../README.md) and [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).