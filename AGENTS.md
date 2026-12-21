# Agent Notes

Keep docs consistent with code in the same change. Specify each rule once, concisely and generally, in its owning document; implement it once. Do not expand the spec for fixes covered by existing rules.

State current behavior directly in the present tense. Omit historical framing and unnecessary language about availability or possibility, such as "remains available", "still", and "now". Keep "may" where it expresses a genuine conditional choice.

References to all docs and their ownership areas; read them only when needed for the task at hand:

- `README.md`: project overview, goals, and doc links.
- `docs/architecture.md`: general architecture and ownership of different code modules.
- `docs/break_solver.md`: break solver implementation details and allowed optimization speedups.
- `docs/build.md`: build scripts and embedding/test options.
- `docs/command_line.md`: strictfmt executable command-line parameters and behavior.
- `docs/lint.md`: naming rules, configuration, suppressions, and compatibility semantics.
- `docs/config.md`: formatter configuration.
- `docs/dsl.md`: configured DSL roles and formatting for streams and builders.
- `docs/format.md`: specifies source layout produced by formatter.
- `docs/glossary.md`: shared terminology used across docs.
- `docs/known_issues.md`: known limitations and planned work.
- `docs/macro.md`: macro categories and macro formatting. 
- `docs/preprocessor.md`: preprocessor directives and conditional compilation. 
- `docs/scanner.md`: custom tree-sitter scanner architecture and external tokens.
- `docs/syntax_ambiguities.md`: syntax ambiguities.
- `docs/tests.md`: test strategy, test file placement, and golden fixtures.
- `vendor/tree-sitter/README.md`: vendored tree-sitter runtime and owned grammar, read it if you are changing `vendor/tree-sitter/tree-sitter-cpp/grammar.js`.

## Validation

On source code changes:

- Use `scripts\build.sh|cmd` to build.
- Use `scripts\test.sh|cmd` to test (includes build).
