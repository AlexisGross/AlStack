# AlStack.Shared

`AlStack.Shared` is a Visual Studio shared items project (`.vcxitems`) that holds C++/CX source code reused by AlStack's WinRT wrappers. It produces no binary and no package of its own: its files are compiled into every project that imports it, as if they belonged to that project.

## What this project provides

All code lives under `AlStack::Shared::Internal` and is never projected into Windows Runtime metadata:

- **Localization:** `LocalizationHelper` loads localized `.resw` strings through cached, thread-safe `ResourceLoader` instances, one per resource map.

## Usage

Import the domain namespace and qualify the hidden types explicitly, so every use of non-exported code is visible at the call site:

```cpp
#include "Localization/LocalizationHelper.h"

using namespace AlStack::Shared;

Platform::String^ message = ::Internal::LocalizationHelper::GetString(L"AlStack.System/Resources", L"ErrInnerNull/Text");
```

Always pass the fully qualified resource map (`<ProjectName>/<ReswFileName>`). When an application is packaged, every `.resw` file is merged into the application's single PRI index, and each library's resources are placed under its own subtree. A bare `Resources` map therefore resolves to the host application's strings, not to the component's. It is correct only in code that runs as the application itself, such as the unit-test executables.

## Rules

- **No public types.** Because the sources are compiled into each importing component, a `public ref class` would be emitted into several `.winmd` files. Non-public `ref class` and native types are fine.
- **One copy per binary.** Each importing component gets its own copy, including function-local static caches. Within a single executable, only one project should import it; among the unit tests, only `AlStack.UnitTests.Utilities` does.
- **WinRT wrappers only.** `::Native` engines must not import shared items projects: compiling the same sources into several static libraries causes duplicate symbols (LNK2005) or One Definition Rule violations. Code shared by native engines belongs in [AlStack.System.Native](../../AlStack.System.Native/README.md).

## Consumers

`AlStack.System`, `AlStack.Data.Encoding`, `AlStack.Text`, `AlStack.UI.Xaml.Controls`, and `AlStack.UnitTests.Utilities`.

For solution-wide architecture, see [README.md](../../../README.md).