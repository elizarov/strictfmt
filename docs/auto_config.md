# Macro configuration suggestions

**This document has been maintained mostly by AI and has not been reviewed by a human for conciseness and clarity of presentation.**

Parse errors show the original source line and a caret at the reported location.
Locations are one-based; columns count source bytes, as in tree-sitter.
The caret counts UTF-8 grapheme clusters and preserves tabs in both lines.
When a trial parse succeeds with suggested macro categories, errors point to those macro occurrences instead of recovery nodes.
Otherwise, errors mark the first byte of an error node or the insertion point of a missing token, including EOF; suggestions carry their own source locations.
Recovery can begin before or after the actual cause.

`src/format/impl/format_auto_config.cpp` owns the heuristics.
They run only after a failed parse, use the original syntax tree and source context, and never recognize macro names or capitalization conventions.
Comments, literal contents, C++ keywords, and identifiers bound by intact variable, parameter, or unambiguous function declarations are excluded from candidates.
Explicitly initialized variables also establish type names.
Pointer/reference return types followed by a function body also supply declaration evidence when recovery loses the enclosing syntax node.
Parenthesized initialization alone does not: a prefix macro followed by a constructor can be recovered as a declaration.
Original-source lexical checks exclude quoted words even when recovery has misclassified them as identifiers.

## Context and categories

Candidates come from recovered error spans, nearby source lines, enclosing calls, declaration prefixes, and original block headers, including the header preceding an `else` body.
Declaration prefixes include attributes and the beginning of the declarator, so modifiers around a return type are considered even when recovery starts inside a multiline function's body.
The following contexts determine which categories are tried:

| Context | Candidate categories |
| --- | --- |
| Invocation arguments with declaration or statement evidence and without a nested body | `StatementArgumentMacros`; multi-argument calls also try `MethodDeclarationMacros` |
| Invocation followed by a body | `IfHeaderMacros`, `NamespaceMacros` |
| Invocation followed by a pointer, reference, or declarator | `TypeSpecifierMacros` |
| Identifier or invocation adjacent to a declaration | `DeclarationModifierMacros` |
| Identifier or invocation before an expression or statement | `ExpressionPrefixMacros`, `StatementPrefixMacros` |
| Identifier after an expression | `ExpressionContinuationMacros` |
| Identifier after a complete item | `ItemSuffixMacros` |
| Standalone identifier or invocation | `ItemMacros` |
| Standalone header before an access label | `ClassBeginMacros`, jointly with a later standalone `ClassEndMacros` candidate if needed |
| Invocation containing preprocessing operators | `PreprocessorArgumentMacros` |

Each trial reparses the unchanged source with an added configuration entry.
Its score is the total byte extent of outermost recovery errors plus 16 per error or missing token.
Trial-verified suggestions must strictly reduce that score.
A useful adjacent-token prefix or local-definition match is retained immediately; otherwise the best trial improvement is retained.
Subsequent trials include the retained entries so independent missing configurations can be discovered in the same file.
Ties favor argument/header/type/declaration evidence over expression fragments and generic item interpretations; within a candidate, its original expression or statement context controls the order.
Class boundaries may be tested together because neither addition alone need improve parsing.
Trials stop when parsing succeeds or no candidate improves the score. Missing scope braces carry a larger penalty because an unclosed scope can hide errors in later declarations. Previously inferred roles may be replaced when another role improves recovery; paired class boundaries must align in the original source.
Diagnostic work allows 32 trials per initial candidate occurrence, bounded to 256–2,048 trials and five seconds per source, with a 500 ms timeout for an individual trial parse.
If limits leave syntax unresolved, a note reports this; limits never change the original parse result.
A conservative fallback then recognizes a bare identifier followed on the same line by a block containing direct control-flow statements, excluding directive conditions, class/namespace headers, and quoted text.
It suggests `StatementPrefixMacros` from original-source evidence; the budget note indicates that trial parsing was incomplete.

Diagnostics identify each occurrence of a suggested name separately and give the category under `MacroCategories`, with a concise recommendation, context-specific reason, and source pointer.
They are advisory: inspect the macro definition before changing configuration.
A local definition ending in a statement terminator provides stronger evidence for `ItemMacros` than adjacency alone.
Definition headers are excluded from use-site hints.
After combining suggestions, a removal pass drops entries that no longer improve parsing; this avoids blaming an outer wrapper for independent errors inside its body.
Trials do not format, modify source, write configuration, or turn the original failure into success.
The explicit [`--auto-config <path>` option](command_line.md#configuration) saves the resulting suggestions after processing.
When syntax remains unresolved, broad annotation, type, continuation, suffix, and item guesses are withheld unless supported by a local definition; merely reshaping recovery around an ordinary declaration is insufficient evidence.
Existing exact and prefix-wildcard entries are respected.

## Limits and validation

A successful parse does not establish macro semantics.
An ordinary function call and a macro invocation can have identical source syntax; some configured categories only change layout or resolve an otherwise valid ambiguity.
Those occurrences cannot be identified reliably from source context alone and do not produce speculative warnings on successful parses.
Likewise, reducing recovery errors does not prove that a candidate is a macro or that its expansion has the proposed role.
Genuine syntax errors and unsupported language constructs remain errors when no useful configuration trial exists.
Explicit Objective-C declarations receive a language-support note instead of C++ macro suggestions.

The tests remove configuration from the examples in [macro.md](macro.md), check every failing example, and repeat with renamed macros.
They check per-occurrence hints, paired boundaries, independent failures, declared-variable false positives, unchanged failure status, and reparsing after applying suggestions.
The existing unconfigured-macro corpus remains a successful-parse regression test.
Source-pointer tests cover tabs, UTF-8, LF, CRLF, CR, and EOF; diagnostic fixtures retain exact output checks.
