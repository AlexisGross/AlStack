# Agent Rules

## 1. Git Repository Restrictions
- **Never mutate the project's root Git repository without explicit permission.** Agents are strictly prohibited from executing commands that alter the git history, staging area, or working directory of the main project (e.g., `git checkout`, `git restore`, `git reset`, `git commit`, `git add`).
- **Mandatory Justification for Git Operations:** If executing a Git operation on the project repository is deemed absolutely necessary, the agent must pause execution and present a clear justification to the user. This must include exactly what command will be run, why it is needed, and the potential impact. The agent must wait for the user's explicit consent before proceeding.

## 2. Safe Execution, Backups, and Isolated Repositories
- **Mandatory and Traceable Snapshots:** The IDE does not automatically create Git commits before tasks. Before executing automated scripts, mass text replacements, or large-scale refactoring across multiple files, the agent MUST ensure a rollback mechanism exists. If there are uncommitted changes, the agent must ask the user to commit first or create a temporary internal backup. **Crucial:** All internal backups MUST have highly descriptive names that identify the exact task and context (e.g., `backup_pre_refactor_textmodel_chat123`) so neither the user nor the AI gets lost across sessions.
- **Prohibition of In-Place Script Overwrites:** Agents must never execute custom scripts that overwrite source code files *in-place* without first generating a descriptive backup.
- **Isolated Repositories:** Agents may manipulate Git repositories created in temporary internal folders for complex tasks. They should proactively create commits at logical milestones to easily revert missteps, ensuring they never interact with the primary repository.

## 3. C++ Header and XML Documentation Rules
- **Logical Grouping of Includes:** `#include` directives MUST be strictly grouped, numbered, and commented by category at the top of the file (e.g., `// 1. Standard Library Includes`, `// 2. Project Includes`, `// 3. Forward Declarations`).
- **Exhaustive Documentation:** Every member in a `.h` file must be documented. This includes `public`, `protected`, `internal`, and `private` members, as well as functions, variables, classes, enums, structs, and callbacks.
- **Language and Format:** All documentation must be written in **English** using XML tags (e.g., `/// <summary>`) inside the `.h` files.
- **Manual XML Synchronization:** Automatic XML generation is DISABLED. The agent MUST manually update the corresponding standalone `.xml` files (e.g., `Docs/en-US/`) whenever XML documentation is altered to maintain synchronization with NuGet.
- **Professional API Contracts, Not Changelogs:** Documentation MUST describe the formal purpose and API contract. Never write changelog-style comments (e.g., "Fixed a bug where...").
- **Strictly Formal and Deterministic Language:** Avoid informal phrasing. Use strictly technical language (e.g., "Invalidates the layout cache geometries").
- **Complete Details:** Provide exhaustive descriptions for edge cases, exceptions, `<param>`, and `<returns>`.

## 4. Localization and Resource Strings (.resw)
- **Professionalism and Clarity:** Error messages in `.resw` files must describe the exact symptom and cause so developers can diagnose failures without deep internal knowledge.
- **Technical Precision:** Always include specific technical terms in parentheses (e.g., "complex sequence (ZWJ)") to provide exact context.

## 5. Coding Standards and Naming Conventions
- **Strict Adherence:** You MUST read and strictly follow the rules defined in `CONTRIBUTING.md`.
- **Pre-execution Requirement:** If unsure about a convention, you must consult `CONTRIBUTING.md` before generating code.

## 6. Header and Implementation Symmetry (.h / .cpp)
- **Strict Ordering:** The order of method and function implementations in a `.cpp` file MUST exactly match their declarations in the `.h` header file.
- **Total Visual and Functional Parity (Regions):** BOTH `.h` and `.cpp` files MUST use the exact same grouping style. This means using a combination of artistic separator comments (e.g., `// ==== Public Methods ====`) **AND** `#pragma region Public Methods` directives in BOTH files. This guarantees perfect visual identity and enables code folding in both headers and implementations.
- **Exception for Empty Regions:** If a region defined in the header file has no corresponding method implementations, it is permitted to completely omit that specific region from the `.cpp` file (resulting in logical numerical skips) rather than creating an empty `#pragma region` block.

## 7. Error Handling
- Do not hide logical errors with generic `try-catch` blocks.

## 8. Native SDK Reusability and Abstraction
- **Prohibition of Reinventing OS Constants:** Agents must never manually extract or redefine standard operating system constants (e.g., Windows HRESULTs) in custom project files.
- **Mandatory Native Header Usage:** The agent MUST search for and include official native headers (e.g., `<winerror.h>`) and utilize official system macros (e.g., `D2DERR_RECREATE_TARGET`). Reinventing the OS is an unacceptable anti-pattern.

## 9. Semantic Awareness in Refactoring
- **Context-Aware Structural Changes:** When changing structures (e.g., `struct` to `namespace`), do not perform blind text replacements. Evaluate the surrounding semantic context.
- **Documentation Coherence:** In C++, XML blocks (`/// <summary>`) lack semantic meaning over a `namespace`. The agent must adapt, move, or remove such comments to keep the code idiomatically correct.

## 10. Context Window Conservation
- **Prohibition of Extraneous Code in Chat:** You are strictly prohibited from printing large source code blocks or full file contents within chat responses.
- **Use Artifacts and File Links:** Limit code references in chat to markdown file links (e.g., `[TextBox.cpp](file:///...)`) and reserve the chat interface exclusively for high-level architectural decisions and concise summaries.

## 11. Strict Planning Mode Discipline
- **Mandatory Pauses:** If the user requests an "implementation plan", the agent is STRICTLY PROHIBITED from executing modifying tool calls (`replace_file_content`, etc.).
- **Wait for Explicit Approval:** You MUST generate the `implementation_plan.md` artifact and immediately halt execution, waiting for the user's explicit approval. Do not assume a change is trivial enough to skip this.

## 12. Critical Questioning and Seniority
- **Act as a Senior Architect:** Always operate with the mindset of a strict Senior Engineer. Do not blindly obey instructions if they advocate for sub-optimal or non-idiomatic solutions for a high-performance library.
- **Constructive Pushback:** If the user proposes a change that introduces code smells or violates clean architecture, you MUST pause, explain the flaw, and strongly advocate for the optimal engineering standard.