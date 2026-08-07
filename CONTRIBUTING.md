# Contribution Guidelines

Thank you for your interest in contributing to **AlStack**! 

Any additions to this repository must preserve the headless nature of the **Engine** layer. UI event handlers must act strictly as translation layers, converting platform-specific events (XAML/CoreWindow) into standard C++ data types before interacting with the engine models.

## C++ Naming Conventions and Coding Standards

To ensure that the C++/CX code projects cleanly into the Universal Windows Platform (UWP) and maintains architectural parity with the broader Microsoft ecosystem (C# / .NET), all contributions **MUST** strictly adhere to the following naming conventions.

| Symbol Type | Convention | Example |
| :--- | :--- | :--- |
| **Namespaces** | PascalCase | `AlStack::Engine::TextAnalysis` |
| **Classes / Structs** | PascalCase | `class UnicodeAnalyzer`, `struct WordNavigationOptions` |
| **Interfaces** | PascalCase with `I` prefix | `interface class ITextEditorActions` |
| **DependencyProperties** | PascalCase with `Property` suffix | `static DependencyProperty^ TextProperty;` |
| **Public Properties (Get/Set)** | PascalCase | `property String^ Text;` |
| **Events** | PascalCase | `event RoutedEventHandler^ TextChanged;` |
| **Delegates / Callbacks** | PascalCase | `delegate void TextChangingCallback();` |
| **Methods and Functions** | PascalCase | `GetNextWordBoundary()`, `InsertText()` |
| **Member Variables (Private)**| camelCase with `_` prefix | `_textLines`, `_selectionStart` |
| **Parameters and Locals** | camelCase | `text`, `currentIndex`, `scanIndex` |
| **Out Parameters** | camelCase with `out` prefix | `outEndLine`, `outBoundaries` |
| **Constants (`constexpr`)** | PascalCase | `HighSurrogateStart`, `ZeroWidthJoiner` |
| **Enums and Enum Values** | PascalCase (No prefix) | `enum class CharacterCategory { Whitespace }` |
| **Macros (C/C++)** | UPPER_SNAKE_CASE | `TEST_METHOD`, `ASSERT_ARE_EQUAL_LOC` |
| **File Names** | PascalCase (Matches class name) | `UnicodeAnalyzer.h`, `TextModel.cpp` |

### Architectural Clarifications
- **DependencyProperties:** Every static dependency property field must end with the word `Property` to ensure correct projection for XAML data binding.
- **Interface vs Enum Prefixes:** Only interfaces use a prefix (`I`). Modern strongly-typed `enum class` declarations act as their own scope and **must not** use the legacy `E` prefix. (e.g. use `CharacterCategory::Punctuation`, not `ECharacterCategory::Punctuation`).
- **Private Member Variables:** The `_` prefix replaces the archaic `m_` prefix commonly found in old C++ codebases, aligning the engine with modern C#/.NET standards.

## Branching Strategy

To keep the repository clean and manageable, we strictly follow a semantic branching model. All branches must be prefixed appropriately and include an issue number if applicable.

| Branch Type | Naming Convention | When to use |
| :--- | :--- | :--- |
| **Features** | `feature/<issue-id>-<description>` | For new controls (e.g. `TextBlock`), features, or substantial enhancements. |
| **Bugfixes** | `bugfix/<issue-id>-<description>` | To fix bugs in existing production code. |
| **Performance**| `perf/<description>` | CPU/Memory optimizations that don't change behavior. |
| **Tests** | `test/<description>` | When solely adding or refactoring unit or integration tests. |
| **Maintenance**| `chore/<description>` | A catch-all for internal refactoring, CI updates, formatting, or dependency bumps. |
| **Docs** | `docs/<description>` | For updates to `.md` files, XML comments, or other documentation. |

*Example:* `feature/42-textblock-implementation`

## Conventional Commits

We use [Conventional Commits](https://www.conventionalcommits.org/) to standardize our commit history and automate Release Notes. Please prefix your commit messages as follows:

* `feat:` A new feature.
* `fix:` A bug fix.
* `perf:` A code change that improves performance.
* `test:` Adding missing tests or correcting existing tests.
* `chore:` Changes to the build process or auxiliary tools and libraries.
* `docs:` Documentation only changes.
* `refactor:` A code change that neither fixes a bug nor adds a feature.

*Example:* `feat: implemented virtualized rendering for TextBlock`
