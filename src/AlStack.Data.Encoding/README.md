# AlStack.Data.Encoding

`AlStack.Data.Encoding` is the UWP WinRT projection (written in C++/CX) over [AlStack.Data.Encoding.Native](../AlStack.Data.Encoding.Native/README.md). It brings AlStack's native Base-N and text-encoding engine to UWP applications across C++, C#, and Visual Basic.

## What this project provides

Under `AlStack::Data::Encoding`, this component bridges Windows Runtime types and the native engine:

- **Unified provider contract:** Defines `IBaseNProvider` along with AlStack's native-backed implementation (`AlStackBaseNProvider`) and a platform-backed cryptographic provider (`WinRTCryptographicProvider`), supporting both text (`Encode` / `Decode`) and raw binary (`EncodeBytes` / `DecodeStringToBytes`) workflows.
- **ABI adaptation:** Reads `Platform::String^` input through non-owning views, without copying the text, before converting it to bytes in the requested encoding. Byte-array input (`EncodeBytes`) is currently copied once into a `std::vector` before it reaches the engine.

## Relationship to other projects

- Wraps `AlStack.Data.Encoding.Native` for UWP; avoid linking the static native library separately into the same application process.
- A C++/CX usage example is available in the root [README.md](../../README.md).

For build profiles and NuGet packaging, see [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).