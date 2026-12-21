# Contributing to AlStack

AlStack is a foundational C++ library. Contributions should preserve clear dependency direction between portable engines, platform projections, and user-interface components. Prefer measured behavior and explicit contracts over performance claims that cannot be reproduced.

## Architecture

- Keep platform-independent engine code under the appropriate `AlStack::<Domain>::Native` namespace and project.
- Keep WinRT projections in the corresponding namespace without `Native`.
- Keep XAML, Win2D, DirectX, and other platform APIs in platform-specific projects; native engines expose platform-neutral data and behavior.
- Maintain an acyclic dependency graph. Foundational modules must not depend on higher-level domains or platform wrappers.
- Inspect existing projects and utilities before adding a new abstraction or algorithm.

## C++ conventions

| Element | Convention | Example |
| --- | --- | --- |
| Types and namespaces | PascalCase | `CpuInformation`, `AlStack::System::Native` |
| Interfaces | `I` prefix | `IGraphemeProvider` |
| Methods and public properties | PascalCase | `GetInstructionSet`, `Text` |
| Private fields | `_camelCase` | `_textLines` |
| Parameters and local variables | descriptive `camelCase` | `currentIndex`, `threadCount` |
| Output parameters | `out` prefix | `outEndLine` |
| `enum class` types and values | PascalCase, no `E` prefix | `InstructionSet::Avx2` |
| Dependency-property fields | PascalCase with `Property` suffix | `TextProperty` |

Use names that describe the value's meaning; avoid single-letter names and opaque abbreviations except where a well-established mathematical or language convention makes the meaning clear. Follow standard-library naming requirements when implementing STL concepts.

Keep declarations and definitions in matching order. Group includes consistently, use canonical project include paths, and maintain the repository's header and source documentation conventions. Document every member declared in a header, including non-public members, with XML comments in English. Contracts should state relevant preconditions, postconditions, errors, and complexity. When header documentation changes, update the corresponding manually maintained package XML documentation.

## Tests and validation

- Add tests to the project and directory matching the code's namespace and responsibility.
- Use the `UnitTestDebug` or `UnitTestRelease` solution profiles when running unit tests in Visual Studio Test Explorer.
- Prefer deterministic inputs for boundary, regression, and randomized tests.
- Run the narrowest relevant test suite, then the broader solution validation appropriate to the change. Report configurations and platforms that were actually checked.
- Do not claim a performance improvement without recording the workload and measurement method.

## Build and packaging

Visual Studio/MSBuild through `AlStack.sln` is the supported build path. CMake is not currently part of the repository. Package locally with `Packaging/NuGet/Stage-NuGet.ps1`; local validation may overwrite packages without changing their version. Do not publish to a public feed as part of routine local validation.

## Branches and commits

Use descriptive branch names such as `feature/<description>`, `fix/<description>`, `perf/<description>`, `test/<description>`, `chore/<description>`, and `docs/<description>`.

Use [Conventional Commits](https://www.conventionalcommits.org/): `feat`, `fix`, `perf`, `test`, `refactor`, `chore`, and `docs`. Add `!` and a `BREAKING CHANGE` footer when a change intentionally breaks a previously supported public contract. Group commits by reviewable responsibility and do not include generated build output.