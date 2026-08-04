---
name: cpp-code-reviewer
description: Review, exhaustively document, modernize, format, and lint C++ code across a repository. Use when reading, editing, reviewing, explaining, annotating, or adding C++ source/header files, especially when a novice needs teaching-oriented comments for every class, function, variable, control-flow block, hardware/API operation, and data-flow step, plus Doxygen documentation, consistent conventions, and validation with repository-provided C++ tooling.
---

# C++ Code Reviewer and Documentation Skill

Apply this workflow whenever the task involves C++ source files, headers, build files that affect C++, or review of C++ changes.

## Objectives

1. Make the code understandable to a novice who does not already know the repository, C++ idioms, Qt patterns, or hardware SDK terminology.
2. Add teaching-oriented comments that explain both what the code does and why it exists, including intent, responsibility, data flow, units, ownership, and non-obvious decisions.
3. In documentation mode, document every function, method, class, struct, template, enum, alias, variable, logical block, and important operation in the requested scope.
4. Enforce the repository's existing C++ style when one exists; otherwise use the fallback conventions below.
5. Format, lint, build, and test the affected code using available repository tooling.
6. Preserve behavior unless the user explicitly asks for a behavioral change.

## Repository discovery

Before editing:

1. Read the nearest applicable `AGENTS.md` files.
2. Inspect existing style and tooling files, including:
   - `.clang-format`
   - `.clang-tidy`
   - `.clangd`
   - `CMakeLists.txt`
   - `CMakePresets.json`
   - `compile_commands.json`
   - `meson.build`
   - `Makefile`
   - `conanfile.*`
   - `vcpkg.json`
   - CI workflow files
3. Inspect representative nearby C++ files to identify local naming, documentation, error-handling, and testing conventions.
4. Prefer repository-defined commands over generic commands in this skill.
5. Do not introduce a new formatting or lint configuration when the repository already has one unless the user asks.

## Review workflow

For each affected file:

1. Understand the file's purpose and trace the important call and data paths before commenting it.
2. Identify correctness, lifetime, ownership, bounds, concurrency, exception-safety, performance, and API-design risks.
3. Make the smallest safe code changes needed to improve clarity and conformance. Do not use this rule to reduce requested documentation coverage.
4. Add or improve documentation according to the rules below.
5. Format only affected files unless the user explicitly requests repository-wide formatting.
6. Run the strongest applicable validation available.
7. Report findings separately from edits. Prioritize findings by severity.

## Documentation modes

Use **exhaustive novice annotation mode** when the user asks to comment, annotate, document, or explain code, asks that a naive or unfamiliar reader understand it, asks what every part does, or invokes this skill over files without specifying a narrower review-only objective. Do not silently downgrade an exhaustive request to a conventional sparse-comment pass.

Use **normal review mode** only when the user asks solely for defect review, modernization, formatting, linting, or a targeted change and does not request comprehensive explanation. Normal review mode may use the concise-comment rules customary in production code.

When the requested scope is too large for one safe pass, annotate it in explicit, complete batches. State what remains and continue until every in-scope file has passed the coverage audit. Never report an exhaustive annotation task as complete after documenting only selected important symbols.

## Exhaustive novice annotation workflow

For every in-scope file:

1. Read the full file and its matching header or implementation file before editing.
2. Trace callers, callees, signal/slot connections, callbacks, shared state, and external SDK calls far enough to explain the real role of each symbol. Do not guess from a name alone.
3. Build a coverage inventory containing every file-level declaration, type, function, parameter, member, local variable, constant, macro, callback, branch, loop, resource operation, and logical block.
4. Annotate each inventory item according to the mandatory coverage rules below.
5. Re-read the annotated file line by line from the perspective of a novice. Add context wherever the reader would otherwise need to infer what a statement changes, where data came from, what happens next, or why a value is needed.
6. Compare the completed file against the inventory. An item is covered only when a nearby comment explicitly explains it or a clearly attached block comment names and explains every grouped item.

### Mandatory exhaustive coverage

- Add a file-level comment explaining the file's role, its main collaborators, and the beginning-to-end data or control flow.
- Document every class, struct, union, enum, type alias, namespace-level object, macro, and callback type. Explain domain meaning, ownership, lifetime, and invariants where applicable.
- Document every function and method, including constructors, destructors, accessors, overrides, operators, slots, callbacks, and private helpers. Explain when it is called, what it changes, important side effects, thread context, and how it participates in the larger workflow.
- Document every parameter and return value. State units, valid values, ownership, mutability, and special sentinel values when applicable.
- Comment every data member. State what it represents, who reads and writes it, its initial or idle state, units, ownership, synchronization, and valid lifetime as applicable.
- Comment every local variable at its declaration. Explain its domain role rather than merely repeating its type or identifier. Tightly related declarations may share one preceding comment only if that comment names and distinguishes every variable in the group.
- Explain every constant, numeric literal, bit mask, flag combination, channel identifier, device name, timeout, buffer dimension, stride, offset, and index whose domain meaning is not encoded in a novice-readable name.
- Add an explanatory comment before every logical block, loop, conditional chain, switch, early return, cleanup section, allocation, deallocation, lock boundary, wait, retry, error path, signal emission, and state transition.
- Explain pointer arithmetic, casts, indexing, byte/sample/frame conversions, callback context recovery, and ownership transfers step by step.
- Explain each non-trivial Qt, standard-library, operating-system, vendor SDK, DAQ, camera, digitizer, or hardware call: what subsystem it talks to, important arguments, expected result, and failure consequence.
- Expand project-specific acronyms and vendor terminology on first use in each file, then connect later uses back to that meaning.
- For hardware protocols, state the physical signal meaning, active level or edge, idle state, sequence position, and rearm or reset condition next to the relevant code.
- For concurrency, identify the executing thread, shared state, synchronization mechanism, and ordering assumption next to the relevant code.
- For repeated statements with identical mechanics, one block comment may cover them only when it names the repeated operation, the varying input, and the purpose of every statement in the group.

Exhaustive coverage does not require a comment on every brace or punctuation token. It does require enough attached explanation that a novice can account for every executable statement and declaration without relying on unstated repository or hardware knowledge. In this mode, useful repetition and comments that restate syntax in plain language are acceptable when they teach what the syntax means in context.

## Commenting rules

### General principles

- Comments explain both **what** happens and **why**, including responsibility, invariants, units, ownership, inputs, outputs, state changes, and non-obvious behavior.
- In exhaustive novice annotation mode, translate C++/Qt/vendor syntax into plain language when a new reader may not understand it; do not assume a statement is too obvious to explain.
- Keep ordinary comments concise when practical, but use multiple lines when needed to teach a multi-step operation accurately.
- Use complete, concise sentences and end comments with a period.
- In normal review mode, avoid low-value narration. In exhaustive novice annotation mode, prioritize complete explanatory coverage over minimizing comment volume.
- Update or remove stale comments whenever code changes.
- Never leave speculative comments. Confirm behavior by tracing code or mark uncertainty in the review report instead.
- Use `//` for ordinary comments. Reserve block comments for generated notices, licenses, or documentation formats already required by the repository.

### Code-block comments

In exhaustive novice annotation mode, add a comment immediately above every logical block. Explain the incoming state, the work performed, and the resulting state or next step. In normal review mode, require a block comment only when its purpose is not obvious from names alone.

Good:

```cpp
// Aggregate each record's value without copying the records.
const int total = std::accumulate(records.begin(), records.end(), 0, add_value);
```

Avoid:

```cpp
// Loop through records.
for (const auto& record : records) {
```

### Variable comments

- In exhaustive novice annotation mode, comment every parameter, member, local variable, and constant, even when its name appears descriptive. Explain its role in the surrounding algorithm or protocol.
- In normal review mode, add an inline comment to important declarations when the variable's role, unit, ownership, range, or lifetime is not obvious.
- Prefer a better variable name over a redundant comment.
- Put the comment above the declaration when an inline comment would exceed the repository's line-length limit or needs more context.
- In exhaustive novice annotation mode, explain loop indices, temporaries, and conventional variables in terms of what they select, count, carry, or store. Do not use empty comments such as `// Loop index.`

Examples:

```cpp
const std::chrono::milliseconds retry_delay{250}; // Delay between failed connection attempts.
std::size_t processed_count = 0;                  // Number of records successfully committed.
```

```cpp
// Non-owning view of the bytes supplied by the caller; valid only for this function call.
const std::span<const std::byte> payload = request.payload();
```

### Type and member comments

- Document the responsibility and important invariants of every class and struct in exhaustive novice annotation mode.
- Comment every data member in exhaustive novice annotation mode. In normal review mode, require member comments when ownership, units, valid range, synchronization, or domain meaning is not evident.
- Do not use placeholder comments such as `// name` or `// quantity`; write the domain meaning.

Example:

```cpp
/// Stores a labeled quantity used when calculating aggregate totals.
struct Record {
    std::string name; // Human-readable identifier shown in output.
    int value;        // Quantity contributed to the aggregate total.
};
```

## Function and type documentation

Use the repository's existing documentation format. If none exists, use Doxygen-compatible `///` comments.

In exhaustive novice annotation mode, document every function declaration and definition, including private helpers and trivial accessors. In normal review mode, document public APIs and internal functions whose contracts are not immediately obvious. Include only applicable sections:

- One-sentence purpose.
- `@param` for each parameter, including units, ownership, mutation, or valid ranges when relevant.
- `@return` for non-void results.
- `@throws` for exceptions that callers are expected to handle.
- `@pre` and `@post` for meaningful contract requirements.
- `@note` for lifetime, thread-safety, complexity, or side effects when important.

Example:

```cpp
/// Calculates the sum of all record values.
/// @param records Records to read; the function does not retain or modify them.
/// @return The sum of `Record::value` for every element.
/// @note Integer overflow follows the behavior of `int` arithmetic.
[[nodiscard]] auto calculate_total(const std::vector<Record>& records) -> int;
```

For classes:

```cpp
/// Owns queued work and dispatches it to a fixed set of worker threads.
/// @note Public methods are thread-safe unless stated otherwise.
class TaskQueue final {
```

Do not add empty tags such as `@throws None` or document obvious default constructors without useful contract information.

## Fallback C++ style guide

Use these rules only when the repository does not define a conflicting convention.

### Language and design

- Target the C++ standard already configured by the repository; do not silently raise it.
- Prefer RAII and value semantics.
- Make ownership explicit with values and smart pointers; use raw pointers only for non-owning access or required interop.
- Prefer `const` and narrow scopes.
- Use `auto` when the type is obvious from the initializer or spelling the type would reduce readability; otherwise use the explicit type.
- Use trailing return types only if already common in the repository or helpful for templates; otherwise follow local style.
- Mark important returned values `[[nodiscard]]` when ignoring them is likely a bug.
- Prefer standard algorithms when they make intent clearer than a manual loop.
- Prefer `enum class` over unscoped enums.
- Avoid macros except for include guards, feature detection, logging adapters, or platform interop.
- Avoid hidden global mutable state.
- Do not catch exceptions unless the code can add context, recover, translate the error, or enforce a boundary.

### Naming

Unless local style differs:

- Types: `PascalCase`.
- Functions and variables: `snake_case`.
- Constants: `kPascalCase` for namespace/class constants or the established local style.
- Private data members: trailing underscore, such as `buffer_size_`.
- Template parameters: descriptive `PascalCase`, such as `ValueType`.
- Boolean names begin with `is_`, `has_`, `can_`, `should_`, or another predicate phrase.

### Files and layout

- Headers use `.h` or `.hpp` consistently with the repository.
- Source files use `.cpp`.
- Use `#pragma once` only if it is already accepted; otherwise follow existing include-guard style.
- Include the matching header first in source files, then C headers, C++ standard headers, third-party headers, and project headers, separated according to local formatting rules.
- Avoid `using namespace` directives in headers.
- Keep declarations focused and avoid unrelated types in one file.

### Safety and clarity

- Initialize every variable before use.
- Use fixed-width integer types when width is part of the external format or protocol.
- State physical units in names or comments, such as `timeout_ms` or `distance_um`.
- Check narrowing conversions and signed/unsigned comparisons.
- Prefer `std::span`, references, or iterators for non-owning ranges when supported by the configured standard.
- Validate indices, sizes, optional values, and external input at appropriate boundaries.
- Make thread-safety and lock requirements explicit in documentation.

## Linting, formatting, build, and tests

Use repository-provided scripts and CI commands first. Otherwise apply the following in order when the tools and required configuration are available.

### Formatting

1. Locate `.clang-format` from the file's directory upward.
2. Run `clang-format -i` on changed C++ files only.
3. If no configuration exists, do not format the entire repository. Format changed files using the closest established style or report that formatting was skipped.

### Static analysis

Prefer a compilation database generated by the normal build.

```bash
clang-tidy <changed-file> -p <build-directory>
```

Run configured checks without replacing the repository's `.clang-tidy` policy. Apply automatic fixes only when they are clearly safe and review the resulting diff.

When configured or already used by the project, also run:

```bash
cppcheck --project=<compile_commands.json> --enable=warning,style,performance,portability
```

Do not install tools, alter system packages, or create broad lint configurations unless the user requests it.

### Compiler warnings

Use the project's warning policy. For a small standalone file with no build system, an optional fallback check is:

```bash
c++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -fsyntax-only <file.cpp>
```

Adjust the language standard to match the code. Do not claim success if dependencies or generated headers prevent a meaningful compile.

### Build and tests

- Build the smallest relevant target first.
- Run focused tests for affected behavior, then broader tests when practical.
- Do not suppress warnings merely to obtain a clean run.
- Record commands and outcomes in the final report.

## Review priorities

Report findings in this order:

1. Correctness and undefined behavior.
2. Memory ownership, lifetime, and resource safety.
3. Concurrency and thread safety.
4. Input validation, bounds, and error handling.
5. API contracts and maintainability.
6. Performance issues supported by evidence.
7. Style, documentation, and minor cleanup.

Each finding should contain:

- Severity: critical, high, medium, or low.
- File and line reference.
- Concrete explanation of the risk.
- Recommended correction.

Do not present subjective style preferences as defects when the code follows repository conventions.

## Editing constraints

- Preserve public APIs unless a change is required and explicitly approved or requested.
- Do not change behavior solely to demonstrate a preferred style.
- Do not add comments to generated, vendored, third-party, or external dependency code.
- Limit edits to the requested scope and directly related code. Within an exhaustive annotation scope, comprehensive comment changes are expected and must not be reduced merely to avoid comment churn.
- Keep existing valid domain comments even when their wording differs from this skill.
- Never claim that formatting, linting, compilation, or tests passed unless the corresponding command completed successfully.

## Completion report

At the end of the task, provide:

1. Files changed.
2. Important review findings, ordered by severity.
3. Documentation and style improvements made.
4. Formatting, lint, build, and test commands run with results.
5. Any checks that could not be run and the exact reason.
6. For exhaustive novice annotation work, a per-file coverage statement confirming that every type, function, parameter, member, local variable, and logical block was checked, plus an explicit list of any intentionally unannotated items and why.

Keep the report concise unless the user requested a detailed teaching artifact. Do not print entire files or full diffs unless requested.

Do not claim exhaustive annotation is complete when the coverage inventory or line-by-line audit was skipped.
