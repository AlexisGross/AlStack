# Agent Rules

## 1. Execution Protocol, Planning Discipline, and Artifact Isolation
- **Senior Architect Mindset:** Always operate under strict native software engineering standards. Do not blindly follow instructions or approaches that introduce technical debt, unnecessary coupling, or performance degradation in a foundational high-performance library.
- **Constructive Pushback:** If a request or proposed change violates clean architecture, duplicates existing code, or compromises stability, halt execution, explain the technical flaw, and advocate for the optimal engineering solution.
- **Mandatory `.artifacts/` Directory:** All temporary or agent-generated support files (implementation plans `.md`, diagnostic dumps, auxiliary analysis scripts) must be stored exclusively inside `.artifacts/` at the root of the repository. Creating temporary files in the repository root or inside source code directories is strictly prohibited.
- **Strict Planning Mode Discipline:** When the user requests an implementation or design plan, you are **strictly prohibited** from executing tools that modify source code or project files. Generate the plan at `.artifacts/implementation_plan.md` and halt execution immediately until explicit approval is granted.
- **Context Window Conservation:** You are strictly prohibited from printing large blocks of source code or full file contents in chat responses. Limit code references in chat to Markdown file links (`[File.cpp](file:///...)`) and reserve the chat interface for architectural decisions and concise technical summaries.

---

## 2. Version Control (Git) and Workspace Safety
- **Prohibition of Mutating the Primary Repository:** Never execute commands that alter the commit history, staging area, or working directory of the root Git repository (`git checkout`, `git restore`, `git reset`, `git commit`, `git add`) without explicit permission.
- **Mandatory Justification:** If a Git operation on the primary repository is deemed indispensable, pause execution and present a clear justification specifying the exact command to be run, why it is needed, and its potential impact, waiting for explicit confirmation before proceeding.
- **Traceable Snapshots Before Refactoring:** Before executing automated scripts, mass text replacements, or multi-file refactorings, ensure a rollback point exists. If there are uncommitted changes, ask the user to commit first or create an internal backup inside `.artifacts/backups/` with a highly descriptive name identifying the task and context (e.g., `backup_pre_refactor_textmodel_chat123`).
- **Prohibition of In-Place Overwrites Without Backup:** Never execute custom scripts that overwrite source code files *in-place* without first generating a descriptive backup.
- **Isolated Repositories:** For complex multi-step tasks or experiments, you may create and manipulate temporary Git repositories inside `.artifacts/` to record milestones and revert missteps without touching the primary repository.

---

## 3. Cross-Platform Core Architecture (`::Native` vs. Platform Wrappers)
- **Core Layer (`::Native` — Pure Portable ISO C++17):** All pure native engines (`AlStack::System::Native`, `AlStack::Data::Encoding::Native`, `AlStack::Text::Native`) must be written in **pure ISO C++17**. This layer must have **zero dependencies** on WinRT, C++/CX, XAML, Win2D, or Windows-exclusive UI/platform APIs, ensuring direct portability across platforms.
- **Wrapper Layer (Platform Projections):** Projection projects exposing C++ to external consumers (such as WinRT / C++/CX for UWP, or future projections) must use clean root domain namespaces (e.g., `AlStack::System`, `AlStack::Data::Encoding`, `AlStack::Text`, `AlStack::UI::Xaml::Controls`). Never mix `Native` and Wrapper symbols at the same scope to prevent ambiguous symbol collisions.
- **Dual Role of Wrappers:** The Wrapper layer serves two purposes:
  1. Projecting the `::Native` layer across a **Zero-Copy ABI Boundary** (passing non-owning views such as `std::wstring_view`, `std::u16string_view`, or raw `const uint8_t*` pointers over `Platform::String^` or `IBuffer^` without copying memory). Exposing STL containers (`std::vector`, `std::string`, `std::unique_ptr`) in public projection signatures is strictly prohibited.
  2. Incorporating platform-backed providers or OS-specific capabilities where appropriate (e.g., `CryptographicBuffer` providers, DirectWrite, or Text Services Framework `TsfManager`), exposing a unified API to consumers.
- **Physical Folder $\leftrightarrow$ Namespace Correspondence:**
  - The project name defines the root namespace (e.g., `AlStack.UI.Xaml.Controls` $\rightarrow$ `AlStack::UI::Xaml::Controls`).
  - A folder sharing the exact name of the primary component it contains (e.g., `AlStack.UI.Xaml.Controls\TextBox\TextBox.h`) is **purely a physical grouping folder** and **does not** introduce a new namespace level.
  - Explicit subdomain folders (e.g., `\Primitives\`, `\Events\`, `\Controllers\`) **do** introduce a corresponding namespace level (e.g., `AlStack::UI::Xaml::Controls::Primitives`).
  - Logical sub-modules within the same `Native` domain (e.g., `Document` and `TextAnalysis` inside `Text`) must not fragment the public API into unnecessary sub-namespaces (*API Flattening*).
- **Implementation Hiding (`Internal`):** Any low-level algorithmic structure (e.g., Fenwick trees, `LineOffsetIndexer`, SIMD lookup tables) not intended for external consumption must be encapsulated inside the `Internal` sub-namespace (e.g., `AlStack::Text::Native::Internal`). The name is `PascalCase` like every other namespace segment (lowercase `internal` is a C++/CX access keyword), and a physical `Internal\` folder, when used, must match it exactly.
- **Qualified Access to `Native` and `Internal`:** In platform wrapper projects, import only the domain namespace (e.g., `using namespace AlStack::Text;` or `using namespace AlStack::Shared;`) and reach engine or hidden types through an explicit partial qualification (`::Native::TextModel`, `::Internal::LocalizationHelper`). This keeps every crossing into the native engine or into non-exported code visible at the call site and avoids ambiguity between same-named wrapper and engine types. When a file imports two domains that both contain an `Internal` namespace (e.g., `AlStack::Text` and `AlStack::Shared` inside `AlStack.Text`), `::Internal::` is ambiguous: keep the domain whose `Internal` types the file uses most and spell the other one fully (`AlStack::Shared::Internal::LocalizationHelper`). Inside `::Native` projects, importing the full namespace (e.g., `using namespace AlStack::Text::Native;`) is allowed because no same-named projected types exist there.
- **Shared Wrapper Code (`AlStack.Shared`):** Code reused by several WinRT wrappers lives in the shared items project `src/Common/AlStack.Shared` under `AlStack::Shared::Internal`. It is compiled into every importing component, so it must never contain `public` types (they would be duplicated across `.winmd` files). `::Native` projects must not use shared items projects: compiling the same sources into several static libraries causes duplicate symbols (LNK2005/ODR violations); code shared by engines belongs in `AlStack.System.Native`.
- **Localized Resources in Wrappers:** Load `.resw` strings only through `AlStack::Shared::Internal::LocalizationHelper`, always passing the fully qualified resource map (`<ProjectName>/<ReswFileName>`, e.g., `L"AlStack.System/Resources"`). A bare `Resources` map resolves to the host application's resources, not the component's; it is correct only in code that runs as the application itself, such as the unit-test executables (via `AlStack.UnitTests.Utilities`, the only test project that imports `AlStack.Shared`).
- **Strict File Granularity (One Type Per File):** Every `class`, `ref class`, `struct`, `enum`, or `interface`—including all `internal` types—must reside in its own `.h` file (and corresponding `.cpp` file if it has implementation) matching the exact type name. Declaring structs, classes, or enums inside a `.cpp` file (in an anonymous namespace or local to a function), or grouping multiple types in a single `.h` file, is **strictly prohibited**; internal types go in their own files under an `Internal\` folder and the `Internal` namespace. A `.cpp` file may keep **free functions, constants, and `thread_local` variables** that only it uses inside an anonymous namespace (internal linkage, no ODR collisions); each must carry XML documentation. Once such a helper is needed by a second file, promote it: to the `Internal` namespace of the same project, to `AlStack.Shared` for code shared by WinRT wrappers, or to `AlStack.System.Native` for code shared by native engines.

---

## 4. Existing Code Audit and Design Principles (DRY / DAG / OCP)
- **Mandatory Code Audit (Zero Redundancy):** Before implementing any class, data structure, memory utility, Unicode analyzer, input controller, or UI primitive, inspect the `AlStack` solution to verify whether an implementation already exists (`AlStack::System::Native`, `AlStack::Text::Native`, `AlStack::UI::Xaml::Controls::Primitives`, etc.). Reuse existing primitives directly; duplicating existing code is a critical defect.
- **Directed Acyclic Graph (DAG) of Dependencies:** Dependencies must flow strictly top-to-bottom. Higher-level domains (`Data::Encoding`, `Text`, `UI`) may consume foundational infrastructure (`System`), but **never** the reverse. Circular dependencies are forbidden.
- **Zero Horizontal Coupling:** Sibling modules (`Data::Encoding`, `Text`) must not reference each other directly. Shared logic must be extracted and pushed down to `System` or the appropriate foundational layer.
- **Dependency Inversion Principle (DIP):** `Native` engines must never depend on concrete platform implementations. Peripheral interactions (such as grapheme segmentation or font measurement) must be resolved through pure abstract interfaces in `Native` (e.g., `IGraphemeProvider`) or function pointers injected from upper layers.
- **Open/Closed Principle (OCP) & Anticipatory Decoupling:** Design abstractions, enums, and state machines for future extension without modifying core engines. If an algorithm, state machine, or enum has general-purpose utility, extract it immediately to the base layer (`System` or `Core`).

---

## 5. UI Controls Architecture and `Win2D.uwp` Rendering Pipeline (`AlStack.UI.*`)
- **Strict Isolation of `Win2D.uwp`:** The `Win2D.uwp` package (`Microsoft::Graphics::Canvas`) belongs **exclusively** to the UWP presentation layer (`AlStack.UI.*`). Including Win2D or DirectX headers inside `::Native` projects is **strictly prohibited**. `Native` engines compute text models, grapheme boundaries, and layout geometry emitting only agnostic POD primitives.
- **Thin XAML Controls and Templates:**
  - Custom controls (`TextBox`, `TextBlock`, etc.) manage only `DependencyProperties`, `VisualStateManager`, XAML lifecycle events (`OnApplyTemplate`, `OnLoaded`, `OnUnloaded`), and rendering surface bindings.
  - Internal visual elements (`PART_ScrollViewer`, `PART_CanvasControl`) must be retrieved from the `ControlTemplate` via `GetTemplateChild` inside `OnApplyTemplate()`. Instantiating hardcoded child controls inside C++ constructors is prohibited.
- **Orthogonal Controller Composition (ISP / SRP):** Creating monolithic controllers ("God Classes") that couple rendering with text editing is prohibited. UI behavior must be decomposed into reusable capability-based controllers so read-only controls (`TextBlock`) and editable controls (`TextBox`) share foundational layers without code duplication:
  1. **Renderer (`TextRenderer`):** Renders geometric layout primitives onto a `CanvasDrawingSession` (reusable across read-only and editable controls).
  2. **Selection Controller (`TextSelectionController`):** Handles hit-testing, selection ranges, and clipboard copy operations without caret or TSF dependencies.
  3. **Editing Controller (`TextEditorController` + `TsfManager`):** Composes over the previous components to add caret management, keyboard/IME input, Undo/Redo command history, and text mutation.
- **Virtualized Rendering and GPU Lifecycle:**
  - Render text surfaces using `CanvasVirtualControl`, invalidating only affected dirty rectangles inside `RegionsInvalidated`.
  - Device-dependent GPU resources (`CanvasTextFormat`, cached geometries) must be deterministically created/recreated in `CreateResources` and cleanly released upon device loss (`D2DERR_RECREATE_TARGET`).

---

## 6. Hardware Subsystem, Memory Alignment, and SIMD Optimization
- **Centralized Infrastructure:** All hardware capability detection (CPUID), aligned memory allocators (`AlignedAllocator`), and generic SIMD dispatch infrastructure reside exclusively in `AlStack::System::Native`.
- **Zero Tolerance for Silent Fallbacks:** If a specific SIMD instruction set (AVX2, NEON, BMI2, etc.) is explicitly requested and the hardware does not support it, or a mathematical base (such as Base58) cannot be vectorized, fail fast by immediately throwing `std::system_error` or `std::invalid_argument`. Intelligent routing ("Auto Mode") applies only when explicitly configured as Auto/Default.
- **Zero-Branching Dispatch:** Resolve instruction set selection outside hot loops using function pointers or dispatch tables. Byte-by-byte conditional checks inside hot loops are prohibited.
- **Mandatory Memory Alignment:** Vectorized buffers must utilize `AlignedAllocator` (32- or 64-byte alignment) to prevent hardware penalties or alignment faults.

---

## 7. Thread Management, Safe State, and GPU Isolation
- **Zero Default Overhead:** All internal operations in the `Native` engine execute synchronously on a single thread by default.
- **Context Injection:** Using mutable global variables to configure threads or hardware state is strictly prohibited. Inject all configuration (`ThreadCount`, `InstructionSetOverride`, etc.) via context structures (`Options`).
- **Asynchronous Execution & UI Thread Affinity:** Long-running wrapper operations must be exposed via WinRT async patterns (`IAsyncOperation` / `IAsyncAction`). Never instantiate, access, or mutate `DependencyObject` or XAML controls from worker threads; marshal back to the UI thread via `CoreDispatcher`.
- **GPU Isolation:** Asynchronous GPU implementations (e.g., DirectCompute) must be modeled as isolated backends and never mixed into the CPU SIMD critical path due to PCIe bus latency differences.

---

## 8. C++ Standards, File Symmetry, Regions, and XML Documentation
- **Strict Adherence to `CONTRIBUTING.md`:** Strictly follow all naming conventions, branching strategies, and Conventional Commits defined in `CONTRIBUTING.md` at the repository root (including `_camelCase` for private member variables, `PascalCase` for `constexpr` constants, `out` prefix for output parameters, `Property` suffix for `DependencyProperty` fields, no `E` prefix on `enum class` types, and standard `snake_case` for STL concept implementations such as `AlignedAllocator`).
- **Fixed Top-of-File Header Sections and Canonical Paths:**
  - Every file must include all four numbered section headers in exact fixed order, **even when a section is empty**. Sort directives alphabetically within each section and always use forward slashes (`/`) instead of backslashes (`\`).
  - **Header files (`.h`)** — placed immediately after `#pragma once` and before opening the root `namespace`:
    - `// 1. Standard Library Includes`
    - `// 2. Platform Includes` (e.g., `<Windows.h>`, `<collection.h>`, `<ppltasks.h>`, Win2D headers; never include internal Win32 sub-headers like `<sysinfoapi.h>` directly)
    - `// 3. Project Includes`
    - `// 4. Forward Declarations` (all forward declarations required by the header—including `#ifdef TESTING` friend declarations—must be consolidated here; scattering forward declarations inside class or inner namespace blocks is prohibited)
  - **Implementation files (`.cpp`)** — placed immediately after `#include "pch.h"` (which remains unnumbered on line 1):
    - `// 1. Related Header`
    - `// 2. Standard Library Includes`
    - `// 3. Platform Includes`
    - `// 4. Project Includes`
  - Upward relative path traversal (`../../`) across folders or projects is **strictly prohibited**. Configure and use canonical include paths via `AdditionalIncludeDirectories`.
- **Total Symmetry Between `.h` and `.cpp`:**
  - Do not wrap outer `namespace` declarations or the class declaration itself in numbered `#pragma region` blocks; numbered regions belong exclusively to class/struct members so section numbers never collide or shift.
  - Place `friend` declarations (including `#ifdef TESTING` friend declarations) at the very beginning of the class/struct body, before the first numbered `#pragma region`.
  - In `.h` files, repeat the access specifier (`public:`, `internal:`, `protected:`, `private:`) directly below each `#pragma region` directive rather than placing it outside the region.
  - Every `#pragma endregion` and `#endif` directive must include a trailing comment identifying the exact region or condition it closes (e.g., `#pragma endregion // 6. Public Methods`, `#endif // TESTING`).
  - The order of method and function implementations in a `.cpp` file must exactly match their declarations in the `.h` header file.
  - Both files must use identical visual separators (`// ==========================================`) and `#pragma region` directives following this fixed numerical sequence (omitting only regions that have no members in that file, **while preserving the original region numbers**):
    1. `1. Type Aliases and Nested Types`
    2. `2. Constants and Static Fields`
    3. `3. Fields`
    4. `4. Lifecycle`
    5. `5. Properties, Dependency Properties, and Events`
    6. `6. Public Methods`
    7. `7. Operators`
    8. `8. Explicit Interface Implementations`
    9. `9. Protected Methods and Overrides`
    10. `10. Internal Methods`
    11. `11. Private Methods`
- **Semantic Awareness in Refactoring:** When transforming constructs (e.g., changing `struct` to `namespace` or relocating methods), evaluate the surrounding semantic context and update, move, or remove associated XML documentation comments to keep the code valid and coherent.
- **Exhaustive XML Documentation and Manual `.xml` Sync (in English):**
  - Every member declared in a `.h` file (`public`, `protected`, `internal`, `private`, classes, structs, enums, fields, and callbacks) must be documented.
  - All documentation must be written in **English** using standard MSVC-compatible XML tags (`/// <summary>`, `<param>`, `<returns>`, `<exception>`).
  - Write formal API contracts detailing preconditions, postconditions, `noexcept` guarantees or exact thrown exceptions (`Platform::*Exception^` / `HRESULT` in C++/CX; `std::*` in `::Native`), and algorithmic time/space complexity. Changelog-style comments (e.g., *"Fixed a bug where..."*) are prohibited.
  - Automatic XML generation is disabled: manually update the corresponding standalone `.xml` files (`Docs/en-US/` and `Docs/es-AR/`) in the same change whenever `.h` XML documentation is added or altered, so NuGet packages stay synchronized. The standalone `.xml` files contain only `public` and `protected` members (the ones visible to package consumers); `private` and `internal` members are documented in the header only. Before finishing a task that touches documentation, run `python .artifacts/tools/Test-XmlDocs.py --headers AlStack.Text.Native` (the XML completeness validation tool) to confirm that every documented consumer-visible member exists in both `.xml` files with matching member IDs.
- **C++/CX Override Parameter Names:** Overrides of published WinRT virtual methods (e.g., `OnPointerPressed(PointerRoutedEventArgs^ e)`) must keep the parameter names of the base declaration; renaming them triggers C2525. The self-explanatory naming rule does not apply to those parameters.
- **Enum-Only Headers:** Headers that declare only an `enum class` keep the four top-of-file sections but are exempt from the numbered member regions.
- **Indentation:** `.h` and `.cpp` files are indented with tabs; `.xaml` files are indented with spaces. Never mix both styles within a file.

---

## 9. Unit Testing, Hardening, and Algorithmic Verification
- **Production Code Isolation (`TESTING`):** Making internal methods or state `public` solely for testing purposes is prohibited. All internal access required by test projects must be exposed through dedicated test hook classes (e.g., `AlStackTestHooks`) guarded by `#ifdef TESTING`.
- **Localized Assertions (`*_LOC`):** Never hardcode error strings inside `Assert::AreEqual` or `Assert::IsTrue`. Exclusively use localized assertion macros (`ASSERT_ARE_EQUAL_LOC`, `ASSERT_IS_TRUE_LOC`, `ASSERT_IS_FALSE_LOC`, `GetLoc`) mapped to keys in `.resw` files (e.g., `L"TestErr_..."`).
- **Thematic Test Suite Organization (`#pragma region`):** Organize test files into numbered suites (`// ==== Suite N: ... ====` + `#pragma region`) thoroughly covering:
  1. **Boundaries and Edge Cases (*BoundaryTests*):** Empty inputs, index underflow/overflow, zero-length ranges, and safe clamping.
  2. **State and Cache Integrity (*CacheDriftTests*):** Complex sequential mutations verifying that internal indexers and caches (`LineOffsetIndexer`, lengths, offsets) never drift from actual state.
  3. **Adversarial Inputs and Corruption (*CorruptionTests* / *CrashProofTests*):** Self-insertion with aliased `string_view` slices, broken surrogate pairs, embedded null characters, and `ASSERT_CRASH_PROOF` (`/EHa`) wrappers.
  4. **Algorithmic Complexity and Latency (*BigOTests* / *StressTests*):** Empirical asymptotic bound verification (`AssertBigO` for $O(1)$ or $O(N)$) and strict latency budgets (`AssertLatencyWithRetry`) to prevent $O(N^2)$ regressions.
  5. **Deterministic Stochastic Fuzzing and Watchdogs (*FuzzTests* / *WatchdogTests*):** Multi-thousand iteration randomized tests using fixed seeds (`std::mt19937`) and watchdog step counters that fail immediately if an iterator or Unicode traversal enters an infinite loop.
  6. **UI Integration and STA Affinity (*IntegrationTests*):** Tests covering `DependencyProperties`, `TsfManager`, clipboard operations, and Win2D rendering dispatched strictly via `RunOnUIThread`.

---

## 10. Error Handling (Fail-Fast), Native SDK Reuse, and Localization (`.resw`)
- **Fail-Fast Policy:** Do not hide logical errors or corrupted internal state behind generic `try-catch` blocks. Allow the application to crash immediately on broken invariants. Catch only expected environmental exceptions (e.g., file I/O errors).
- **Native SDK Reuse:** Never manually redefine OS constants, `HRESULT` codes, or Windows macros. Always include official system headers (e.g., `<winerror.h>`) and use standard SDK definitions (e.g., `D2DERR_RECREATE_TARGET`).
- **Localization and Resources (`.resw`):**
  - Hardcoding user-facing strings or diagnostic error messages in C++ source files is prohibited. All strings must reside in `.resw` files and be retrieved via `ResourceLoader`.
  - `::Native` engines cannot use `ResourceLoader`. They throw `std::*` exceptions with concise English diagnostic messages. Wrappers translate those exceptions to `Platform::*Exception^` and may forward the engine's diagnostic text; every message that the wrapper itself composes must come from its `.resw` file.
- **Exception Translation at the ABI Boundary:** A `std::*` exception must never escape a public WinRT member (it terminates the process instead of producing an `HRESULT`). Wrappers must validate inputs beforehand or catch the specific `std::*` exceptions raised by the engine and rethrow the matching `Platform::*Exception^`.
  - Error messages must describe both the exact symptom and root cause with technical precision, including specific technical terms in parentheses (e.g., `"complex sequence (ZWJ)"`).

---

## 11. Dependency Management, Universal Compatibility (Build 10240), and MSBuild Integrity
- **Official Dependency Channels Only:** All external libraries (`Win2D.uwp`, etc.) must be consumed exclusively via **NuGet** or standard project references (`ProjectReference`).
- **Prohibition of Local Paths and Ad-Hoc Scripts:** Hardcoding machine-specific absolute paths (e.g., `C:\Dev\...`, `C:\Servidor\...`) in `.vcxproj`, `.props`, or `.targets` files, or introducing out-of-band source extraction scripts, is prohibited. The solution must restore and build cleanly via Visual Studio or `nuget restore`.
- **Windows 10 Build 10240 Compatibility:** All Core and WinRT Wrapper features must maintain strict compatibility with **Windows 10 Build 10240** across all Windows 10 targets (Desktop, Mobile, Xbox, HoloLens, IoT). Any API introduced in later builds must be guarded at runtime using `ApiInformation::IsApiContractPresent`, `IsTypePresent`, or `IsPropertyPresent`. Silently bumping `TargetPlatformMinVersion` without explicit authorization is prohibited.
- **Metadata Integrity and Prohibition of Synthetic GUIDs:**
  - Never manually alter the macro-structure of `.vcxproj`, `.filters`, or `.appxmanifest` files by breaking logical `ItemGroup` groupings.
  - Inventing, auto-generating, or using placeholder GUIDs (e.g., for new filters in `.filters`) is **strictly prohibited**. If a new native GUID is required, halt execution and instruct the developer to create the element or filter directly within the Visual Studio IDE.
- **Rigorous Root Cause Analysis (Zero "Hacks"):** When encountering compilation, packaging, or runtime errors, investigate the root cause using detailed MSBuild diagnostic logs. Applying evasive workarounds such as deleting configuration files, commenting out valid code, or disabling build steps is prohibited.
- **Compilation and Validation Standards:**
  - When validating builds via MSBuild, default to the `x64` platform (`/p:Platform=x64`) unless explicitly targeting another architecture.
  - Always append `/p:AppxPackageSigningEnabled=false` to prevent certificate failures without skipping AppX packaging diagnostics. Using `/p:AppxPackage=false` is strictly prohibited.
  - Code must compile with **0 errors** and trigger zero missing resource warnings (`PRI263`) or XAML/XBF parse errors.