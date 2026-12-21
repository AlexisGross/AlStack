# AlStack.Data.Encoding.Native

`AlStack.Data.Encoding.Native` is an ISO C++17 static library dedicated to high-throughput Base-N encoding/decoding and text-encoding conversions. It builds on [AlStack.System.Native](../AlStack.System.Native/README.md) and has no dependencies on WinRT, XAML, or UI frameworks.

## What this project provides

Under `AlStack::Data::Encoding::Native`, this project implements the core encoding engine independently of any application model:

- **Base-N engine:** Encodes and decodes text and raw byte payloads across standard Base-N formats (such as Base64, with URL-safe and custom-alphabet support), allowing callers to choose automatic CPU selection or explicit compute modes and attach synchronous progress callbacks for large payloads.
- **Zero-overhead views & text conversion:** Uses non-owning span views and dedicated UTF/URL-safe conversion helpers to minimize intermediate allocations during encoding pipelines.

## Relationship to other projects

- Depends on `AlStack.System.Native` for CPU capability detection and compute dispatch.
- **Native C++ consumers** link `AlStack.Data.Encoding.Native` directly.
- **UWP / WinRT consumers** should use [AlStack.Data.Encoding](../AlStack.Data.Encoding/README.md), which projects this engine into the Windows Runtime.

For solution-wide architecture, build profiles, and NuGet packaging, see [README.md](../../README.md) and [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).