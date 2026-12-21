# NuGet packaging

This directory contains the NuGet manifests, packaging documentation, and the script that stages and packs AlStack packages. Generated files belong under `.artifacts/`.

## Package groups

| Packages | Contents | Consumers |
| --- | --- | --- |
| `AlStack.System`, `AlStack.Data.Encoding`, `AlStack.Text`, `AlStack.UI.Xaml.Controls` | WinRT metadata and runtime artifacts, as applicable | UWP applications |
| `AlStack.System.Native`, `AlStack.Data.Encoding.Native`, `AlStack.Text.Native` | Static libraries, public headers, and MSBuild integration files | Native C++ applications supported by the package layout |
| `AlStack.UnitTests.Utilities` | Static test-support library | AlStack unit-test projects |

Use the package model appropriate to the application. A process should avoid linking separate copies of the same engine through both a WinRT component and its static native package because their state and caches would not be shared.

## Build and pack

From the repository root, run:

```powershell
.\Packaging\NuGet\Stage-NuGet.ps1 -Pack
```

The script builds the requested solution projects when needed, stages package contents under `.artifacts\NuGetStage`, and writes `.nupkg` files under `.artifacts\NuGetOut`. It bootstraps `nuget.exe` under `.artifacts\tools` when the executable is not already available. Defaults and supported parameters are documented in the script's help.

Local package validation can write to a custom directory via `-NuGetOut <path>` and overwrite an existing package while retaining its version. This workflow does not publish packages to NuGet.org.

## Package layout

WinRT packages provide the metadata and runtime files needed by UWP consumers. Native packages provide headers, static libraries, and the corresponding MSBuild integration. Exact package contents are defined by each `.nuspec` and the staging logic; inspect the generated `.nupkg` when changing either.

The unit-test runner projects have platform restrictions imposed by the available test framework SDKs. The shared `AlStack.UnitTests.Utilities` library is packaged separately from those runners.

## Before public release

Review package IDs, versions, dependency ranges, descriptions, repository metadata, license metadata, and README inclusion. Confirm package restore and consumption from a clean consumer project for every supported architecture. Public release versioning and publication are separate from local package validation.