# Formatter Configuration

This document specifies formatter configuration and ignore files consumed by `strictfmt`.

Formatter configuration is intentionally narrow. The supported layout settings are listed below; other layout decisions are fixed in formatter source and documented in [format.md](format.md).

## Discovery and inheritance

When `--style` is omitted, `strictfmt` searches upward from each formatted file for `.cpp-format`. For a file dump mode, discovery starts at the dumped source file. For `--stdin`, including stdin dump modes, discovery starts at `--stdin-filename` when provided, otherwise at the current working directory. `--style <path>` uses the provided formatter configuration path for every input. Formatting file paths are still checked against the nearest ignore file found by walking upward from each formatted file.

`Inherit` selects a base configuration:

- `Inherit: Parent` searches ancestor directories above the directory containing the configuration for the next `.cpp-format`. If none exists, inheritance starts from built-in defaults.
- `Inherit: <path>` loads the named file. Relative paths resolve from the directory containing the configuration, not the source file or working directory; absolute paths are also accepted. Use `./Parent` to refer to a file named `Parent`.

Inheritance is recursive and works identically with discovered configurations and explicit `--style <path>`. Explicitly named files must exist and be readable; empty paths, invalid inherited configurations, and inheritance cycles are errors.

For example, `services/example/.cpp-format` can extend a shared configuration two directories above:

```yaml
Inherit: ../../.cpp-format
ColumnLimit: 100
```

Local scalar keys override inherited scalar keys. Lists of names always merge with inherited entries, retaining exact duplicates once; this applies to every `MacroCategories` category and the [DSL configurations](dsl.md). `IncludeCategories` replaces the inherited list. Nested maps inherit categories that are not specified locally.

## .cpp-format

The `.cpp-format` file uses the formatter's YAML-like subset: blank lines, `---`, `...`, and comments are ignored; comments start with `#` outside single or double quotes; scalars may be unquoted, single quoted, or double quoted; lists use indented `- value` entries. Unknown keys are ignored by the formatter.

Supported top-level keys:

- `Lint`: optional naming rules and enablement; see [lint.md](lint.md). Unknown keys inside this section are errors.

- `Inherit`: optional `Parent` or a configuration file path; see [discovery and inheritance](#discovery-and-inheritance).
- `ColumnLimit`: integer target column for formatter-owned wrapping. The default is `120`.
- `IndentWidth`: integer spaces per indentation level. The default is `4`.
- `TabWidth`: integer tab display width. The default is `4`.
- `SpacesBeforeTrailingComments`: positive integer minimum spaces before trailing `//` comments. The default is `2`; use `1` for a single space. Comment alignment may add further padding.
- `SpaceBeforeListColon`: boolean controlling the space before base-class and constructor initializer list colons. The default is `true`; see [list-prefix colon spacing](format.md#list-prefix-colon-spacing-configurable).
- `CompactFunctionBodies`: boolean allowing eligible code bodies on one line. The default is `true`; `false` always breaks after a body's opening `{`, including empty bodies.
- `PackedSplit`: map of [packed-split layout](format.md#parameter-packing-configurable) settings. `Parameters` is boolean and defaults to `true`.
- `ColonListStyle`: base-class and constructor initializer list style. `Default` (the default) breaks after `:` and `,` according to width; [`ForceBeforeComma`](format.md#forced-comma-first-colon-lists-configurable) forces breaks before commas, with an optional break before the colon for a single item.
- `TernaryStyle`: `Default` (the default) or [`OperatorsFirst`](format.md#operator-first-ternaries-configurable), which puts `?` and `:` at the start of continuation lines when a ternary wraps.
- `IncludeCategories`: optional ordered list of include groups. Each entry requires `Regex`, and may set `Priority`; priorities sort ascending and default to list order. Regexes match the normalized include target with delimiters, such as `'<vector>'` or `'"util/path.h"'`.
- `MainIncludeChar`: `Quote` (the default) considers quoted includes for main-header detection; `AngleBracket` considers angle-bracket includes.
- `IncludeIsMainRegex`: allowed suffix regex for [main-header detection](#main-header-detection). The default is `(Test)?$`.
- `MacroCategories`: macro and macro-like runtime parser roles. See [macro.md](macro.md) for details.
- `StreamShift`: [stream-manipulator roles](dsl.md#stream-manipulators).
- `BuilderChains`: [builder-call profiles](dsl.md#builder-chains).

Example:

```yaml
---
Inherit: Parent
ColumnLimit: 120
IndentWidth: 4
TabWidth: 4

IncludeCategories:
  - Regex: '^<.*>$'
    Priority: 1
  - Regex: '^".*"$'
    Priority: 2
MainIncludeChar: Quote
IncludeIsMainRegex: '(Test)?$'

MacroCategories:
  ExpressionContinuationMacros:
    - BENCHMARK_OPTIONS
  DeclarationModifierMacros:
    - API_EXPORT
  StatementPrefixMacros:
    - DISCARD_RESULT
  MethodDeclarationMacros:
    - MOCK_METHOD
  ItemMacros:
    - DIAGNOSTIC_PUSH
  StatementArgumentMacros:
    - EXPECT_THROW
  TypeSpecifierMacros:
    - TYPE_OF
  PreprocessorArgumentMacros:
    - EXPECT_EXPANSION

StreamShift:
  ConfigurationMethods:
    - std::boolalpha
    - std::setw
```

### Main-header detection

Only the first include run in files ending with `.c`, `.cc`, `.cpp`, `.c++`, `.cxx`, `.m`, or `.mm` is eligible. The first matching include with a positive or unmatched category receives priority `0`; configured nonpositive priorities are retained, and encountering priority `0` ends the search. Header files do not receive main-header priority.

Matching ignores directories and letter case. Append `IncludeIsMainRegex` to the escaped header stem and search the source stem, not the reverse: by default, `"widget.h"` is a main-header candidate in `widget.cpp` and `widgetTest.cpp`. Suffixes match partially unless anchored: `''` permits any suffix, `'$'` requires an exact stem, and `'(_test)?$'` also accepts `widget_test.cpp`. For compound source extensions, match the basename before the first non-leading dot (`widget.h` with `widget.cu.cc`); an exact full-stem match also accepts compound header names (`widget.proto.h` with `widget.proto.cc`).

## .cpp-format-ignore

`.cpp-format-ignore` is a plain line-based ignore file. Blank lines and comments are ignored with the same comment stripping as `.cpp-format`; backslashes are normalized to slashes; repeated leading `./` and trailing slashes are removed; matching is case-insensitive.

An entry without `/` matches any path component below the ignore file directory. An entry with `/` matches that relative path or any child path below it. Glob patterns and negation are not supported.

Example:

```text
vendor
build
```

`vendor` ignores any directory or file component named `vendor`.
