## Summary

<!-- Describe the change, its motivation, and the affected modules or layers. -->

## Related issue

<!-- Link an issue when applicable (e.g. Fixes #123). -->

## Change type

- [ ] Bug fix
- [ ] Feature
- [ ] Performance improvement
- [ ] Refactoring
- [ ] Documentation, tests, or build/packaging maintenance
- [ ] Breaking change

## Validation

- [ ] `::Native` changes remain pure ISO C++ 17 with no WinRT, C++/CX, XAML, or Win2D dependencies.
- [ ] Windows 10 Build 10240 compatibility is preserved (newer OS APIs are guarded via `ApiInformation`).
- [ ] Built cleanly without errors or warnings across target architectures (`x86`, `x64`, `ARM`, `ARM64`).
- [ ] XML documentation, standalone `.xml` files (if applicable), and relevant `README.md` files are updated.

<!-- Record the exact configurations, platforms, and test suites used for validation. -->