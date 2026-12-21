# AlStack roadmap

This roadmap describes project direction rather than a checklist of every API surface. Items are proposals until they have an implementation plan and acceptance criteria.

## Current foundation

The Visual Studio solution contains native engine projects, UWP projections, a Win2D-based controls project, and separated unit-test projects. Local NuGet packaging is available through `Packaging/NuGet/Stage-NuGet.ps1`. See the project inventory in [README.md](README.md).

## Near-term engineering priorities

1. Keep the Visual Studio/MSBuild solution as the supported build path and maintain the dedicated `UnitTestDebug` and `UnitTestRelease` test profiles.
2. Complete the API and documentation review before the first public NuGet release, including package descriptions, repository metadata, and package READMEs.
3. Continue auditing names, ownership, namespace boundaries, documentation, and test coverage as the native and UWP APIs evolve.

## Deferred investigations

- Measure text-document workloads before replacing the current line storage and Fenwick index. Compare the existing design with a Rope or an augmented piece tree only if representative editing workloads show that the current structure is a bottleneck.
- Revisit the observed TextBox limit near 900,000 lines only if product requirements demand support beyond the currently accepted workload.
- Validate native projects on additional platforms when a concrete port is scheduled. Linux, Android, macOS, and WinUI 3 are not current build targets.

## Longer-term product areas

Future work may include a code editor, Markdown viewer, and richer document editor built on shared text and rendering components. Each should receive a separate design and scope before implementation. GPU compute, a general rich-text model, and new cryptographic modules are not committed roadmap items.