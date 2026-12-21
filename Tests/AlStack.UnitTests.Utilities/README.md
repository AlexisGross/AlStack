# AlStack.UnitTests.Utilities

`AlStack.UnitTests.Utilities` is the static library shared by the AlStack unit-test projects (`AlStack.Text.UnitTests`, `AlStack.Data.Encoding.UnitTests` and `AlStack.System.UnitTests`). It contains test-support code only and is never linked into the shipped libraries.

## What this project provides

- **Localized assertions:** `ASSERT_ARE_EQUAL_LOC`, `ASSERT_IS_TRUE_LOC` and `ASSERT_IS_FALSE_LOC` take a resource key instead of a hard-coded message, and `GetLoc` reads that key from the `Resources` map of the test application.
- **UI-thread execution:** `RunOnUIThread` runs a test body on the XAML `CoreDispatcher` and waits for it, so tests of dependency properties, Text Services Framework (TSF), clipboard and Win2D code run with the right thread affinity. Exceptions thrown there are carried back to the test thread through `AsyncState`.
- **Crash-proof execution:** `ASSERT_CRASH_PROOF` (`Hardening::RunCrashProof`) runs code inside a Structured Exception Handling (SEH) wrapper. `CRTScopeGuard` redirects C runtime aborts, invalid-parameter reports and SEH exceptions during that call, so a fault fails the test instead of ending the test host. Projects that use it must compile with asynchronous exception handling (`/EHa`), as the AlStack test projects do.
- **Complexity and latency checks:** `Hardening::AssertBigO` measures how the run time grows with the input size and compares it with an expected `ComplexityLevel` (for example O(1) or O(N)). `AssertLatencyWithRetry` checks a time budget and repeats the measurement a limited number of times to tolerate scheduler noise.

## Usage

Test projects reference this project, or the `AlStack.UnitTests.Utilities` NuGet package, and include `TestUtilities.h`. The assertion messages come from the `.resw` files of each test application, so every key passed to a `*_LOC` macro must exist there.

The NuGet package carries both the Debug and the Release library for each architecture. Its MSBuild files link the Debug one for the `Debug` and `UnitTestDebug` configurations and the Release one otherwise.

For how to run the tests, see [CONTRIBUTING.md](../../CONTRIBUTING.md#tests-and-validation). For packaging, see [Packaging/NuGet/README.md](../../Packaging/NuGet/README.md).