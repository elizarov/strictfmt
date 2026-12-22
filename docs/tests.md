# Testing

**This document has been maintained mostly by AI and has not been reviewed by a human for conciseness and clarity of presentation.**

This document owns the general testing strategy and test file placement for `strictfmt`.

## Strategy

`tests/test.py` runs the formatter and lint test groups in one Python suite with
one final report. Both the `strictfmt_tests` CMake target and the `StrictfmtTests`
CTest entry use this runner; the `scripts/test.sh|cmd` wrappers are described in
[build.md](build.md).
The same target runs the UTF-8 utility's [Unicode conformance tests](../vendor/unicode/README.md).
It also runs focused C++ layout-contract tests for stateful internal interfaces
and streaming work-queue tests.
The Python runner uses verbose `unittest` output with compact method names, so
test logs list each test with its pass/fail status instead of dot-only progress.
Text fixtures and subprocess I/O use UTF-8 independently of the host locale.
`tests/cli_test_utils.py` uses binary pipes to preserve explicit input line
endings, then decodes captured output with universal newline handling.

Formatter invocations in the test harness enable `--validate` by default, so
proposed output must parse and format idempotently before a test can succeed.
Dump commands inspect input directly; the golden runner also checks normal
execution without validation.

These are end-to-end tests: cases run the built formatter with real command-line
arguments, formatter configuration, and temporary files when file-system
behavior matters. Golden input/output pairs own source-formatting examples,
including individual regressions. A shared runner checks every pair with and without `--validate`;
control-comment and Unicode fixtures also cover their supported line endings.
Inline snippets exercise CLI behavior, configuration discovery and inheritance,
parser structure, or generated stress cases with time limits. Formatted
golden output fixtures are also reparsed with their owning style and must format
back to the same text. This idempotence check catches formatter output that
looks correct once but cannot be accepted as stable input.

`format_auto_config_input.cpp` and `format_auto_config_output.txt` cover all macro suggestion categories. The complete input is parsed in one pass with empty configuration, with examples in separate top-level declarations so recovery must work across them. The runner checks exact diagnostics and verifies that applying all suggestions makes the complete file parse and format idempotently.

Golden fixtures are not compiled. Use `static_assert` only to exercise its
syntax and layout, not to check types, values, or initialization. Omit library
includes needed only for compilation and macro cleanup `#undef` directives
after completed examples; retain directive formatting, sorting, and grouping
cases and directives embedded in lists or other syntactic constructs.

The project sources under `src/` must already be formatted with the repository
configuration. The suite enforces this invariant with a recursive dry run of the
built formatter.

Every C or C++ fenced code block in the root `README.md` and `docs/*.md` must be
complete enough for `strictfmt` to parse and must already be canonical formatter
output. The suite extracts each block, formats it with the repository
configuration, rejects unsupported-placement warnings, and requires
byte-for-byte equality. Other fence languages, such as `sh`, `bat`, `yaml`, and
`text`, are not source-format examples and are ignored by this check.

A concise example that relies on a different column limit or macro category may
put its `.cpp-format` contents in an HTML comment immediately before the fence:

````markdown
<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
TEST_CASE(
    LongFixtureName,
    LongTestName
) {
    Run();
}
```
````

The comment applies only to the following fence. Keep examples on the default
configuration when they do not need an override.

The suite also invokes the grammar's structure-only validator so an unreviewed
named terminal or external token cannot bypass the structural-genericity rule.

Tests write transient files under `STRICTFMT_TEST_TEMP_ROOT`, defaulting to the
build tree. Golden fixtures are copied before mutation, so tests do not edit
tracked fixtures in place.

External project checks use
`assert_external_project_sources_parse_without_warnings_and_format_idempotently`
in `tests/format/format_test.py`. Each top-level external test points the helper
at an `external/<name>` submodule with its own `.cpp-format`; the harness copies
discovered source files and their formatter configurations to a temporary tree,
formats them in place twice, and
requires successful parsing, no unsupported-placement warnings, and
byte-for-byte idempotence after the first pass. Tests may explicitly add C++
include files with other suffixes and supply enclosing syntax for source
fragments; those fragments are checked in synthetic translation units.

CaseDash is also a formatting golden: the first pass is a dry run and must
report no changes to its committed sources. `external/casedash` tracks CaseDash
`main`, whose Windows CI checks formatting using its embedded strictfmt. When
formatter output changes, update that dependency and reformat CaseDash, pass its
Windows CI, and merge to `main` before advancing this fixture. Initialize only
top-level submodules; CaseDash and strictfmt reference each other as pinned
dependencies.

The YTsaurus check includes its C++ `.inc` and `.incl` files explicitly because
those suffixes also contain build-script fragments. Two `.cpp.in` templates are
valid C++ before substitution and are checked directly. Generated initializer
and function-body headers use enclosing syntax. The numeric placeholders in
`protocol_version_variables.h.in` require build-time substitution; Ragel `.rl6`
and assembly `.S` files are outside the C/C++ formatter's input language.
The external `.cpp-format-ignore` records dependency exclusions and invalid
upstream files.

## File Placement

- `tests/test.py` owns the combined Python runner and report.
- `tests/format/format_test.py` owns formatter, parser, and CLI tests.
- `tests/lint/lint_test.py` owns naming-rule and lint CLI tests.
- `tests/tools/parallel_test.cpp` owns synchronization checks for workers running
  during discovery, concurrency limits, queue draining, and thread failures.
- `tests/format/layout_test.cpp` owns focused internal layout-contract checks,
  including incremental structured/raw macro parsing, physical output state, macro indentation, comment alignment, and
  syntax identity table collisions and growth, persistent layout-owner and region lifetimes,
  lowering without a planner through an explicit writer context,
  deterministic program replay after source-model destruction, resolved indentation across inserted boundaries,
  list and chain ownership across block boundaries, plus immutable choice-history precedence and materialization, candidate pruning, inline/heap value storage,
  and delimiter-stack recognition policies.

Command-line coverage includes the build-time version string: the CMake test
target passes its resolved version to the Python harness, which requires
`strictfmt --version` to print the same value.

- `tests/format/.cpp-format` owns the default test formatter configuration.
- `tests/format/.cpp-format-optimization` owns the 15-column break-selection
  golden configuration.
- `tests/format/.cpp-format-ternaries` owns the operator-first ternary golden configuration.
- `tests/format/.cpp-format-chain` owns the 40-column operator-chain golden configuration.
- `tests/format/.cpp-format-dsl` owns the stream and builder DSL golden configuration.
- `tests/format/.cpp-format-continuations` owns the 40-column continuation golden configuration.
- `tests/format/.cpp-format-non-ascii` owns the 40-column Unicode golden configuration.
- `tests/format/.cpp-format-colon-lists` owns the comma-first base-class and constructor initializer list configuration.
- `tests/format/.cpp-format-expanded-functions` owns the golden configuration disabling compact bodies.
- `tests/format/.cpp-format-expanded-colon-lists` combines disabled compact bodies with comma-first colon lists.
- `tests/format/.cpp-format-signatures` owns the 60-column function-signature golden configuration.
- `tests/format/.cpp-format-unpacked-parameters` disables parameter packing for the parameter-list golden configuration.
- `tests/format/.cpp-format-trailing-comments` owns the single-space trailing-comment golden configuration.
- `tests/format/.cpp-format-macro-roles` owns the configured formatting roles for
  the corpus also checked without macro configuration.
- `tests/format/.cpp-format-userver` owns the userver-oriented test formatter
  configuration.
- `tests/format/src/` owns golden input, formatted output, and diagnostic output
  fixtures.

Add formatting cases to an existing pair under `tests/format/src/` when its
configuration and source context match. Create a new pair for a different style
or a file boundary such as a header prologue or EOF, and register it in
`GOLDEN_FIXTURES`. Keep inline tests for behavior that a source/output pair alone
cannot express.

## Golden Fixtures

- `format_includes_preserve_{pragma,guard}_{input,output}.cpp` and
  `format_includes_sort_{pragma,guard}_{input,output}.cpp`: opening include runs
  after `#pragma once` or an include guard, with the matching
  `.cpp-format-includes-preserve` or `.cpp-format-includes-sort` style.
- `format_macros_{20,22}_{input,output}.cpp`: macro replacement and header
  wrapping at narrow column limits, using `.cpp-format-macros-20` and
  `.cpp-format-macros-22`.
- `format_validation_{input,output}.cpp`: conditional scope, comment, macro,
  template, and pack-expansion regressions using `.cpp-format-validation`.

- `tests/format/src/format_control_comments_input.cpp` -> `tests/format/src/format_control_comments_output.cpp`: clang-format control-comment removal throughout code, directives, structured/raw macros, and sorted include runs; preservation of lookalikes and literal contents.

- `tests/format/src/format_test_input.cpp` ->
  `tests/format/src/format_test_output.cpp`: broad default-configuration
  formatting coverage for ordinary C++ layout core as documented in [format.md].
- `tests/format/src/format_nested_template_calls_input.cpp` -> `tests/format/src/format_nested_template_calls_output.cpp`: nested template calls remain call expressions when formatting introduces statement line breaks.
- `tests/format/src/format_macros_input.cpp` -> `tests/format/src/format_macros_output.cpp`: a deduplicated corpus of service macro definitions and existing golden macro cases for fast structured/raw fallback, formatting, and idempotence checks. Definitions embedded in other fixtures remain there when their placement provides additional syntax coverage.
- `tests/format/src/format_unconfigured_macros_input.cpp` -> `tests/format/src/format_unconfigured_macros_output.cpp`: macro uses checked for parsing alone with an empty configuration and with each category removed independently, and for canonical formatting and idempotence with `.cpp-format-macro-roles`. Unconfigured formatting is intentionally not asserted because ambiguous roles may require configuration.
- `tests/format/src/format_preprocessor_eof_input.cpp` -> `tests/format/src/format_preprocessor_eof_output.cpp`: a structured macro whose final line splice reaches end of input; this boundary has its own fixture so later additions cannot move it away from EOF.
- `tests/format/src/format_main_include_input.cpp` ->
  `tests/format/src/format_main_include_output.cpp`: main-header sorting with
  source filenames supplied by the test harness. Filename, suffix, and header
  eligibility cases also verify idempotence under those same filenames.
- `tests/format/src/format_stdin_main_include_input.cpp` -> `tests/format/src/format_stdin_main_include_output.cpp`: stdin filename discovery and preservation of the main header before a dependent header.
- `tests/format/src/format_optimization_input.cpp` ->
  `tests/format/src/format_optimization_output.cpp`: reduced-width corner cases
  for profiles, delimiter partitions, and suffix-sensitive pruning.
- `tests/format/src/format_chain_input.cpp` ->
  `tests/format/src/format_chain_output.cpp`: operand expansion, closing-line
  continuations, and operator-chain ownership across mandatory block boundaries.
- `tests/format/src/format_ternaries_input.cpp` -> `tests/format/src/format_ternaries_output.cpp`: operator-first ternaries, nested chains, independently wrapped operands, comments, macros, and mandatory boundaries.
- `tests/format/src/format_dsl_input.cpp` -> `tests/format/src/format_dsl_output.cpp`: configured stream manipulators and builder scopes, binding, comments, templates, macros, and multiline arguments, using `.cpp-format-dsl` as specified in [dsl.md](dsl.md).
- `tests/format/src/format_continuations_input.cpp` ->
  `tests/format/src/format_continuations_output.cpp`: header, list, chain, and delimiter context across mandatory blocks, comments, and directives.
- `tests/format/src/format_forced_separators_input.cpp` ->
  `tests/format/src/format_forced_separators_output.cpp`: operators and commas after mandatory boundaries, using `.cpp-format-continuations`.
- `tests/format/src/format_colon_lists_input.cpp` -> `tests/format/src/format_colon_lists_output.cpp`: forced comma-first base-class and constructor initializer lists, optional colon breaks for single items, comments, continued items, and preprocessor branches.
- `tests/format/src/format_expanded_colon_lists_input.cpp` -> `tests/format/src/format_expanded_colon_lists_output.cpp`: expanded bodies combined with comma-first base-class and constructor initializer lists.
- `tests/format/src/format_expanded_functions_input.cpp` -> `tests/format/src/format_expanded_functions_output.cpp`: expanded bodies, including empty constructors, functions, lambdas, statement arguments, control blocks, and type declarations.
- `tests/format/src/format_signatures_input.cpp` -> `tests/format/src/format_signatures_output.cpp`: parameter-first signatures, long-prefix fallback, return-type cohesion, nested parameters, function pointers, qualifiers, and conditional compilation.
- `tests/format/src/format_unpacked_parameters_input.cpp` -> `tests/format/src/format_unpacked_parameters_output.cpp`: disabled parameter packing across functions, function types, lambdas, requires-expressions, method macros, comments, and directives, with ordinary packing in other list contexts.
- `tests/format/src/format_trailing_comments_input.cpp` -> `tests/format/src/format_trailing_comments_output.cpp`: configured spacing before trailing comments, including namespace closers, alignment and continuations, directives, includes, and macros.
- `tests/format/src/format_non_ascii_input.cpp` ->
  `tests/format/src/format_non_ascii_output.cpp`: UTF-8 identifiers, literals, comments, and grapheme-cluster widths.
- `tests/format/src/format_userver_input.cpp` ->
  `tests/format/src/format_userver_output.cpp`: userver-oriented formatting
  coverage using `.cpp-format-userver`, including configured macro categories as documented in [macro.md] and include grouping.
- `tests/format/src/format_ifdef_input.cpp` ->
  `tests/format/src/format_ifdef_output.cpp`: supported conditional compilation
  and preprocessor formatting coverage using `.cpp-format-userver` as documented in [preprocessor.md].
- `tests/format/src/format_unsupported_input.cpp` ->
  `tests/format/src/format_unsupported_output.cpp` and
  `tests/format/src/format_unsupported_output.txt`: current formatting and
  warning output for parsed syntactic shapes whose layout is unsupported. These
  fixtures record observed output only; stable indentation and spacing are not
  guaranteed, but the recorded source output must still reparse and format
  idempotently.
- `tests/format/src/format_error_input.cpp` ->
  `tests/format/src/format_error_output.txt`: golden diagnostics for recovered
  parse errors.
- `tests/format/src/format_directive_token_error_input.cpp` ->
  `tests/format/src/format_directive_token_error_output.txt`: directives cannot
  join a literal to a nonadjacent user-defined suffix.

## Lint tests

`tests/lint/lint_test.py` checks the naming golden pair (`input.cpp` and `output.txt`).
It covers declaration selectors, case patterns, whole-name regex matching, affixes,
and suppressions. Focused CLI/configuration tests cover explicit regex exceptions,
rule isolation, inheritance (including replacing or clearing an ignored regex),
execution modes, and write behavior. See [lint.md](lint.md) for the checked behavior.
