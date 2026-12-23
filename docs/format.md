# Source Formatting

This document specifies the source layout produced by `strictfmt`. Wrapping examples use reduced column limits.

## Spacing Rules

- Put one space between a control keyword or [IfHeaderMacros](macro.md#ifheadermacros) name and `(`, e.g. `if (`.
- Put no space between the name and `(` in other [call-like syntax](glossary.md#call-like-syntax), e.g. `Run(`.
- Put no padding inside compact [delimiter groups](glossary.md#delimiter-group), e.g. `call(value)`.
- Put one space before a code-block `{`, e.g. `if (ok) {`.
- Put spaces around trailing-return arrows, e.g. `[]() -> int`.
- Put one space before trailing function qualifiers, e.g. `Run() const`.
- Put one space between `template` and `<`, e.g. `template <typename T>`.
- Keep declaration and statement modifiers attached to the modified syntax with one space, e.g. `alignas(8) int`; their contents follow the ordinary delimiter and expression rules.
- Separate a declaration type from its declarator with one space, e.g. `int value`.
- Put no space between a string or character literal prefix and the literal, e.g. `L"text"`.
- Put no space between a literal and its user-defined literal suffix, e.g. `100ms`.
- Put no padding before braced initializer braces, e.g. `std::string{}`.
- Put one space after commas and no space before commas, e.g. `a, b`.
- Put one space after non-empty `for` header semicolons; put no space before semicolons, e.g. `for (int i = 0; i < n; ++i)`.
- Keep `for (;;)` compact.
- Put spaces around binary and ternary operators, e.g. `a + b`.
- Put no spaces around unary operators, e.g. `!ok`.
- Keep the reflection operator and splice delimiters tight, e.g. `value.[:member:]`.
- Put one space between a structured-binding pack ellipsis and its identifier, e.g. `[first, ... rest]`.
- Bind type declarator symbols to the type, e.g. `int* value`.
- Treat `operator` plus a following symbolic operator or literal operator suffix as one function name, e.g. `operator==(` and `operator""_value(`.
- Separate a terminal `<` or `<<` from a following template-argument opener, e.g. `operator< <T>`.
- Put one space after `operator` for conversion, allocation, and deallocation operators, e.g. `operator bool(`.
- Treat destructor `~` plus the following type name as one function name, e.g. `~Widget(`.
- Put no space between a C-style cast and the expression it prefixes, e.g. `(void)value`.
- Put spaces around range-for colons, e.g. `for (auto item : (*items)->values)`.
- Put one space after list-prefix colons; the space before them follows [list-prefix colon spacing](#list-prefix-colon-spacing-configurable).
- Put no space before access-specifier, label, or `case` colons, e.g. `public:`.
- Put no spaces around qualification or member-access operators, e.g. `std::string`.
- Separate a trailing `//` comment from preceding code according to `SpacesBeforeTrailingComments` in [config.md](config.md), e.g. `value;  // note` with the default configuration.
- Use one space around inline `/* ... */` comments, respecting delimiter and separator spacing.
- Put no space between `#` and any preprocessor directive keyword, e.g. `#include`.
- Put one space after a preprocessor directive keyword before its operand, e.g. `#pragma once`.

## Vertical Alignment

Do not vertically align tokens across lines, with two exceptions:

1. Align a run of trailing `//` comments on consecutive lines in the same syntactic group when the aligned run fits within the line limit. Non-delimiting expression wrappers do not divide an alignment group; a nested delimiter group does.
2. Align continuation backslashes in macro definitions as specified in [Macro Definitions](macro.md#macro-definitions).

A standalone `//` comment immediately following a trailing `//` comment, or its continuation, is a continuation when their `//` tokens start in the same original source column. Align it with the anchor's formatted column. This is the only rule for which an original source column affects formatting.

```cpp
struct Key {
    std::string shard;  // shard key
    int64_t id;         // primary key
                        // within the shard
};

void Check(bool a, bool b, bool c) {
    if (
        a ||      // first alternative
        (b && c)  // second alternative
    ) {
        Run();
    }
}
```

## Line Hygiene

- Remove trailing whitespace from every line.
- Preserve the source [line-ending style](glossary.md#line-ending-style). For mixed line endings, use the current platform default.
- Use spaces for indentation and never emit tabs. `IndentWidth` in [config.md](config.md) selects the number of spaces per indentation level.
- Preserve comments in source order, except for [formatting control comments](#formatting-control-comments). Keep comments that occupy their own source lines on separate lines.
- Preserve source blank-line separators after declarations, statements, list items, or preprocessor directives at the same structural level, including before a closing block delimiter, collapsing each run to one line.
- Do not emit empty lines at the beginning or end of a file or at the beginning of a block.
- Apply the structured and raw replacement whitespace rules specified in [macro.md](macro.md).

## Mandatory Line Breaks

Mandatory line breaks are structural boundaries. The break is always taken before optional wrapping is considered.

- Break between complete statements and declarations, except in eligible compact bodies described under [Declaration And Control Headers](#declaration-and-control-headers).
- Normally put block-opening braces at the end of the introducing line, then break. Move intervening inline or trailing header comments after the opening brace, preserving comment order.
- For an expanded block, if a multiline header ends at body indentation, put `{` on its own line at the block owner's indentation.
- Empty code blocks use the compact `{}` form unless disabled by [`CompactFunctionBodies`](config.md#cpp-format).
- Apply the closing-brace attachment rules under [Declaration And Control Headers](#declaration-and-control-headers).
- Break around preprocessor directives and apply the structured macro breaks and continuation lines specified in [macro.md](macro.md).
- Apply the mandatory separators specified under [Declaration Groups](#declaration-groups).

When a mandatory break precedes an operator or comma, place it at the continuation indentation with the following operand or item, without an optional break immediately after it. Intervening comments retain their order around that separator.

```cpp
constexpr int kExpression = 1
#define FORMAT_LIST_OPERAND 2
    + FORMAT_LIST_OPERAND;
```

## Line Break Opportunities

Optional breaks within a [formatted segment](glossary.md#formatted-segment) occur:

- After assignment or binary operators, and before ternary operators.
- After `->` introducing a trailing return type, with the type indented one continuation level.
- After non-leading `::` in names. Qualification is left-associated.
- After delimiter-group openers and before their matching closers.
- After a list's introducing `:`.
- After commas in any [list](glossary.md#list).
- Between a declaration type and its declarator.
- After semicolons inside control-statement headers.
- At callable-structure boundaries and between adjacent string literals.
- After a [value-owning keyword](glossary.md#value-owning-keyword).
- Before a block-opening brace, at the owner's indentation, with its trailing comment.

## Lists

Comma-separated delimiter groups use compact, packed split, or one-item-per-line layout. Both split forms break after the opener and before the closer, with items indented one level. Packed split keeps the items together on one line that fits.

Single-line layouts of braced initializers and template lists omit existing trailing commas and score their resulting width. After removal, select the best layout for the remaining tokens, even if the list then expands. Preserve all other commas; never add trailing commas.

<!-- .cpp-format
ColumnLimit: 34
-->
```cpp
void Example() {
    compact(first, second);
    packedSplit(
        firstValue, secondValue
    );
    oneItemPerLine(
        firstArgument,
        secondArgument
    );
}
```

Compact and packed lists may expand only the final item into multiple lines. In angle lists and multi-item initializer lists, multiline items require one-item-per-line layout. Nested delimiters follow [Indent Economy](#indent-economy).

<!-- .cpp-format
ColumnLimit: 35
-->
```cpp
auto result = call(first, Point{
    leftCoordinate, topCoordinate
});
```

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
Pair p = {
    {1, 2},
    {
        first_coordinate,
        second_coordinate,
    },
};
```

Enum bodies always split one enumerator per line.

```cpp
enum class Mode {
    Read,
    Write,
};
```

### Parameter packing (configurable)

Setting [`PackedSplit.Parameters`](config.md#cpp-format) to `false` disables packed split for parameter lists in function declarations and definitions, function types, lambdas, requires-expressions, and recognized method macros. Lists stay compact or split one parameter per line; individual parameters follow the ordinary wrapping rules. Other comma-separated lists are unaffected.

<!-- .cpp-format
ColumnLimit: 48
PackedSplit:
  Parameters: false
-->
```cpp
void Short(int x, int y);
void FunctionWithLongName(
    int first,
    int second,
    int third
);
```

## Indent Economy

Broken delimiter groups obey these rules, allowing nested groups to share one body indentation level:

- An opening line ends immediately after an opener. A line that starts with an opener contains only openers.
- Put combined nested closers at the start of their own line. Following syntax may stay attached.

<!-- .cpp-format
ColumnLimit: 26
-->
```cpp
auto r = render(transform(
    firstValue,
    secondValue
));
```

In one-item-per-line layout, a direct close-comma-open boundary may share one line only when both neighboring items use split delimiter expansion.

<!-- .cpp-format
ColumnLimit: 25
-->
```cpp
Point points[] = {
    {
        rect.left,
        rect.top,
    }, {
        rect.right,
        rect.bottom,
    },
};
```

Intrinsic newlines in a literal do not force delimiter expansion.

```cpp
auto text = wrap(R"(first
second)");
```

## Operator Chains

Binary chain operators are the operators whose usual source meaning is a mostly associative aggregation or a repeated separator sequence. Formatting them as a chain avoids implying that the first operand owns a subordinate "rest of expression" branch.

- Binary chains: `+`, `*`, `&`, `|`, `^`, `&&`/`and`, and `||`/`or`.
- Assignment chains: successive assignment targets.
- Comma chains: commas in comma expressions.
- Stream chains: `<<` and `>>`.
- Member-call chains: `.` and `->`.
- Repeated call-application chains: an argument list applied to the result of another call.

Other operators are ordinary operators.

Ordinary binary and assignment breaks indent the right operand one level deeper. This also applies to breaks between a condition declaration's type/pointer prefix and assigned declarator. Unary operators and declarator `*` or `&` do not introduce breaks.

<!-- .cpp-format
ColumnLimit: 28
-->
```cpp
bool same = firstValue ==
    secondValue;
```

Like [lists](#lists), chains stay compact on one line or split one item per line. Split continuations share one extra indentation level, except in explicitly specified fixed-arity contexts; in calls, this distinguishes operands from separate arguments.

<!-- .cpp-format
ColumnLimit: 35
-->
```cpp
int total = (
    firstLongValue +
    secondLongValue
);
```

Compact chains may expand only the final operand.

<!-- .cpp-format
ColumnLimit: 50
-->
```cpp
int total = first + second + BuildValue(
    firstLongerArgument, secondLongerArgument
);
```

Logical-chain parts stay at condition indentation in `if` and `while`; inside a split `for` header part, they use continuation indentation.

<!-- .cpp-format
ColumnLimit: 28
-->
```cpp
void Scan() {
    for (
        int i = 0;
        i < count &&
            IsReady(i);
        ++i
    ) {
        Visit(i);
    }
}
```

### Assignments

Assignment targets stay on one line or split between every pair, sharing one continuation indent. The final value may wrap independently.

<!-- .cpp-format
ColumnLimit: 36
-->
```cpp
void Reset() {
    firstValue =
        secondValue =
        thirdValue = 0;
    a = b = c =
        firstValue + secondValue;
}
```

### Literal pairing

In split `+` chains and stream insertions, a string or character literal binds to the following non-literal value when the pair fits.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto text = first +
    "|" + second +
    "|" + third +
    "|" + fourth;
```

### Comments at operator boundaries

In binary and stream chains, place intervening trailing or standalone comments after operators that break after themselves, and before operators that break before themselves.

```cpp
auto count = items.size() +  // items
    separators.size() +      // separators
    before +
    after;
```

### Streams

Stream chains break before shift operators. A compact shifted tail may occupy one continuation line after the receiver. Otherwise insertions split according to [literal pairing](#literal-pairing). Configured manipulators follow the [stream DSL rules](dsl.md#stream-manipulators).

<!-- .cpp-format
ColumnLimit: 45
-->
```cpp
void Print() {
    output
        << "first=" << firstValue
        << ", second=" << secondValue;
}
```

### Member calls

Member calls have three forms: compact, receiver-separated with one break before the first member operator, or split before every member operator. In the first two forms, all top-level member operators share a physical line: only the receiver or final operand may expand.

Configured builder chains follow the [builder DSL rules](dsl.md#builder-chains).

<!-- .cpp-format
ColumnLimit: 32
-->
```cpp
auto result = Build(source)
    .Validate()
    .Transform()
    .Finish();
```

### Repeated call applications

Repeated call applications use the [member-call layouts](#member-calls), breaking before argument-list openers. The receiver is the parenthesized callee, if present, or the first complete call; each following argument list is one chain item.

<!-- .cpp-format
ColumnLimit: 32
-->
```cpp
void Configure() {
    call(init)(next)(more);
}
```

<!-- .cpp-format
ColumnLimit: 23
-->
```cpp
void Configure() {
    call(initialValue)
        (next)(more);
}
```

<!-- .cpp-format
ColumnLimit: 20
-->
```cpp
void Configure() {
    call(init)
        (nextValue)
        (moreValue);
}
```

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
DEFINE_FIELDS(
    Record,
    (Integer, first_field)
        (String, second_field)
        (Integer, third_field)
        (String, fourth_field)
);
```

### Ternaries

Keep `condition ? value : fallback` together when it fits; otherwise, break before `?` and `:` and indent one level from the end of the condition. The first condition and final fallback can wrap without forcing breaks before the operators.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto value = firstCondition
    ? firstValue
    : secondValue;
```

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto value = Check(
    firstLongArgument,
    secondLongArgument
) ? 1 : Build(
    firstLongArgument,
    secondLongArgument
);
```

Consecutive ternaries in false branches form a chain. When the compact form does not fit, align its colons and keep each `: condition ? value` row together if they all fit.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto value = first ? one
    : second ? two
    : fallback;
```

Otherwise, nest the false branches: indent each `?` and its matching `:` one level beyond its condition's final line. Ternaries in true branches retain their own nesting.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto value = firstCondition
    ? firstVeryLongValue
    : secondCondition
        ? secondVeryLongValue
        : fallback;
```

GNU omitted-middle conditionals use `value ?: fallback`. Keep `?` and `:` together unless an intervening comment or directive requires a break; wrapping and chain rows break before the pair.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto value = preferredValueWithLongName
    ?: fallbackValueWithLongName;
```

### Parenthesized operator pieces

Parentheses always divide an operator chain into separately formatted pieces. Plain non-call parentheses add one body-indentation level to their piece.

<!-- .cpp-format
ColumnLimit: 16
-->
```cpp
auto value =
    one + (
        two +
        three
    );
```

### String fragments

Adjacent strings and macro expansions form an implicit concatenation chain, subject to [string-literal joining](#string-literal-joining). Separate compact fragments that remain distinct by one space. Forced multiline fragments align at expression indentation in single-value contexts and one continuation level deeper in lists.

<!-- .cpp-format
ColumnLimit: 32
-->
```cpp
const char* messages[] = {
    "A longer message "
        "needs two lines.",
    "another message",
};
```

## Source-Controlled Expansion

A `//` comment following a list item or chain part on the same source line, or a standalone comment or a blank line between them, forces split form.

```cpp
auto result = call(
    first,  // keep vertical
    second
);
```

Indent standalone comments between chain parts at the same level as the following part.

```cpp
X Build() {
    return X()
        .A()
        // next group
        .B();
}
```

## Declaration Groups

In declaration scopes, group by declared entity: types (including concepts), callables, objects or fields, and type aliases. Declaration wrappers inherit the kind of the entity they introduce.

- Separate different kinds with one empty line. Within types, isolate definitions with bodies and concepts; group forward declarations and explicit instantiations.
- Isolate an object or alias whose initializer or target takes more than one continuation line. Nested compound scopes do not affect this count.
- Access specifiers and leading standalone comments attach to the following group.

Access labels align with the class; members are indented one level.

```cpp
class Widget {
public:
    void Paint();

private:
    int value;
};
```

Namespaces add no indentation. Separate their contents from the opening and closing lines with one empty line. `extern "C"` blocks follow the same rule.

```cpp
namespace app {

void Paint();

}
```

## Declaration And Control Headers

Functions, lambdas, and statement arguments share compact-body eligibility: one statement, with no comments, directives, or nested compound blocks. A sole macro invocation counts as one statement with or without a semicolon. Unless disabled by [`CompactFunctionBodies`](config.md#cpp-format), keep an eligible body compact when it fits, including explicit argument blocks; a function or lambda must fit together with its header.

```cpp
int Next(int value) { return value + 1; }
```

When a type and its declarator need separation, first break after the complete type and indent the declarator one level. This boundary is preferred to every break inside the type.

<!-- .cpp-format
ColumnLimit: 80
-->
```cpp
struct Dependencies {
    const ::loans::storages::CheckoutRemindersStorageComponent&
        checkout_reminders_storage_component_;
};
```

### Function Signatures

Function signatures prefer expanding parameters before separating the return type from the function name.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
Result Load(
    const Input& input, int mode
);
auto ComputeLongResult() ->
    namespace_name::Result;
```

The return-type break happens when the combined prefix is too long, and indents the declarator one level:

<!-- .cpp-format
ColumnLimit: 60
-->
```cpp
VeryLongNamespace::ResultWithAnIntentionallyLongName
    BuildValue(
        const Input& input, const Settings& settings
    );
```

This is a [break-cost preference](#surcharges-and-discounts): avoiding overflow takes priority, and deeper breaks inside parameters may still favor separating the return type.

Function-pointer aliases, typedefs, and declarations follow the same preference, with a space between the return type and pointer declarator.

```cpp
using Callback = Result (*)(const Request&);
```

Defaulted, deleted, and pure-virtual markers stay with the declaration tail.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
struct Loader {
    virtual Result Load(
        int mode
    ) const = 0;
};
```

### Lambdas

Lambda [headers](glossary.md#callable-header) follow function-header placement; an owner prefix acts like a return-type prefix. Captures belong to the callable prefix and use [list layout](#lists).

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
auto update = [context, options](
    First first, Second second
) {
    Update(first, second);
};
```

### Templates

A template parameter list precedes the declaration on a separate line. Keep `requires` on the template line only when the complete prefix and compact clause fit; otherwise move it one indent deeper and wrap structurally.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
template <typename T>
    requires(Readable<T> && Writable<T>)
void Copy(T& value);
```

```cpp
template <typename T>
concept Sized = requires(T value) {
    value.size();
};
```

### Colon-prefixed lists

By default, comma-separated lists introduced by `:`, such as constructor initializers and base classes, use compact, packed split, or one-item-per-line layout according to width.

Both split forms indent items one level, breaking after `:` and `,`. Keep `:` attached to the preceding syntax; a comment between them moves after the colon and before the first item.

<!-- .cpp-format
ColumnLimit: 48
-->
```cpp
Compact::Compact() : first_(1), second_(2) {}

struct PackedSplit :
    FirstLongBase, SecondLongBase {};

OnePerLine::OnePerLine() :
    firstLongValue_(1),
    secondLongValue_(2),
    thirdLongValue_(3) {}
```

### List-prefix colon spacing (configurable)

[`SpaceBeforeListColon: false`](config.md#cpp-format) removes the space before base-class and constructor initializer list colons. The default is `true`. This setting applies to both `ColonListStyle` layouts; a colon starting a line keeps its normal indentation.

<!-- .cpp-format
SpaceBeforeListColon: false
-->
```cpp
class TArcanumException: public yexception {};

TArcanumException::TArcanumException(): yexception() {}
```

### Forced comma-first colon lists (configurable)

Setting [`ColonListStyle: ForceBeforeComma`](config.md#cpp-format) forces a break before every comma in base-class and constructor initializer lists. Multi-item lists also break before `:`; for a single item, that break remains optional according to width. Indent split lists one level and keep header comments before the list.

<!-- .cpp-format
ColonListStyle: ForceBeforeComma
-->
```cpp
struct Single : Base {};

struct Derived
    : FirstBase
    , SecondBase {};

Derived::Derived()
    : First_(1)
    , Second_(2)
{
    Initialize();
}
```

### Control flow

Outside [macro definitions](macro.md#macro-definitions), brace every [control-statement](glossary.md#control-statement) body and collapse an `else` containing only an `if` into `else if`. A compact empty body ends its line before a following attachment keyword.

When adding braces, keep `likely` and `unlikely` attributes on the new block; other attributes remain on their original statement.

```cpp
void Check() {
    if (ready) [[likely]] {
        Run();
    } else if (pending) {
        Wait();
    } else {
        Stop();
    }
}
```

Control headers use list layout.

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
void Run() {
    if (
        auto item = FindItem(config);
        item && item->ready()
    ) {
        Use(item);
    }
}
```

Break after a non-empty statement or declaration block's closer unless followed by attached punctuation or `else`, `catch`, `finally`, or a do-while `while`.

```cpp
void PollUntilReady() {
    do {
        Poll();
    } while (!ready);
}
```

A declarator following its type-declaration body stays attached to the closing brace.

```cpp
struct Point {
    int x;
} origin{0};
```

## Labels And Switches

Switch labels are indented inside the switch, with statements one level deeper. A scoped case keeps `{` on the label line and aligns `}` with the label.

```cpp
int Select(int value) {
    switch (value) {
        case 1: {
            int local = GetValue();
            return local;
        }
        default:
            return 0;
    }
}
```

## Break Selection

Token widths count Unicode [extended grapheme clusters](https://www.unicode.org/reports/tr29/#Grapheme_Cluster_Boundaries).

### Break Cost

An expansion's raw depth is its construct's structural depth in the formatted segment: zero at the root, increasing by one per nested level. The adjustments that turn raw depth into effective break cost are specified under [Break-Decision Trees](#break-decision-trees).

The break before a block-opening brace is structurally shallower than header breaks, including the break after a function's return type.

Each selected expansion with nonzero effective cost contributes one occurrence to the expansion-depth profile. Cost profiles compare greatest value first: at the greatest value whose occurrence count differs, prefer fewer occurrences. Independent parts combine by adding their counts.

### Optimization

Within each formatted segment, choose a layout satisfying all these rules, minimizing in order:

1. Overflow-size profile, with each overflowing physical line contributing its overflow beyond the column limit.
2. Expansion-depth profile.
3. Total physical line count.

Remaining ties prefer compact choices in source order.

#### Break-Decision Trees

The solver optimizes one cost-region projection per formatted segment. The dump retains tokens, decision nodes (`*`), and some grouping nodes; the trees below also show collapsed syntax layers (`-`) so raw depth can be counted.

##### Surcharges and Discounts

Surcharges and discounts express the relative cohesion of syntax constructs, so optimization favors the expected break locations.

Each adjustment changes only the effective costs of its specified decisions, never their indentation or permitted layouts. An adjustment applies recursively to a subtree where stated; a targeted adjustment changes only the named decisions.

`effective = raw + surcharge - discount`. A decision below is annotated `[raw + surcharge - discount = effective]`.

A **signature-boundary surcharge** raises only the return-type/name decision to at least one level deeper than its parameter-list decision. A **callable-prefix surcharge** then places the prefix's shallowest decision one level deeper than that boundary; lambda prefixes use the parameter-list decision instead.

For `Vector<int> func(int a);`, these surcharges prefer expanding parameters, then separating the return type, then breaking inside it:

```text
0 * FunctionSignature [0 + 5 - 0 = 5]
1 ├─ - return-type Sequence
2 │  ├─ - Token "Vector"
2 │  └─ - TemplateArgumentList syntax
3 │     └─ * Delimited(angle) "<int>" [3 + 3 - 0 = 6]
1 └─ - declarator branch
2    └─ - FunctionDeclarator Sequence
3       ├─ - Token "func"
3       └─ - ParameterList syntax
4          └─ * Delimited(paren) "(int a)" [4 + 0 - 0 = 4]
```

A **callable-body surcharge** places an optional break before a function or lambda's opening `{` one level deeper than its parameter-list decision, preferring parameter expansion when the brace would overflow the signature line. Required brace detachment after an expanded header keeps its original cost.

A **name-prefix surcharge** similarly places name-internal decisions one level deeper than the attached list, including template arguments; the attached list is outside that surcharge, and chain links retain their expression depth. In the statement segment `make<int>(value);`, both lists start at raw depth 2:

```text
0 - expression Sequence
1 ├─ - Token "make"
1 ├─ - TemplateArgumentList syntax
2 │  └─ * Delimited(angle) "<int>" [2 + 1 - 0 = 3]
1 └─ - ArgumentList syntax
2    └─ * Delimited(paren) "(value)" [2 + 0 - 0 = 2]
```

This keeps a qualified template name together before expanding its arguments:

<!-- .cpp-format
ColumnLimit: 40
-->
```cpp
using X = model::Record<
    FirstType, SecondType
>;
```

A **final-lambda discount** equals the body's current cost and applies to the body subtree; the header remains outside it. In `visit(items, [] { return Serialize(); });`:

```text
 0 - expression Sequence
 1 ├─ - Token "visit"
 1 └─ - ArgumentList syntax
 2    └─ * Delimited(paren) outer arguments [2 + 0 - 0 = 2]
 3       ├─ - first-item construction
 4       │  └─ - Token "items"
 3       └─ - final-item construction
 4          └─ * BodyHeader(lambda) [4 + 0 - 0 = 4]
 5             ├─ - header branch
 6             │  └─ - LambdaCaptureSpecifier syntax
 7             │     └─ * Delimited(bracket) capture [7 + 0 - 0 = 7]
 5             └─ - body branch
 6                └─ - CompoundStatement syntax
 7                   └─ * Delimited(brace) body [7 + 0 - 7 = 0]
 8                      └─ - body-item construction
 9                         └─ - ReturnStatement syntax
10                            └─ * Chain(return value) [10 + 0 - 7 = 3]
11                               └─ - ArgumentList syntax
12                                  └─ * Delimited(paren) call arguments [12 + 0 - 7 = 5]
```

## Include Sorting

With configured include groups, sort each include run lexicographically and case-sensitively within groups, order groups by priority, and separate them with one empty line. Preserve the include set, spelling, and comments; comments bound sortable runs. Includes that supply list fragments retain their source order.

Without groups, retain source order and blank-separated blocks. Blank lines before include blocks remain source-authored.

```cpp
#include <algorithm>
#include <vector>

#include "widget.h"
```

## Optional Null Declarations And Statements

Remove structurally optional null declarations and statements.

```cpp
int count;

/*;*/  // would be removed if uncommented

void Example() {
    Work();
    /*;*/  // would be removed if uncommented
}
```

## String-Literal Joining

Treat adjacent string literals as a chain with compact and split layouts. In compact layout, join compatible ordinary string literals only across original physical line breaks that formatting removes. Preserve every boundary between literals originally adjacent on the same physical line. The literals are compatible only when their encoding prefixes and suffixes can be preserved and joining cannot extend an escape. For example, `"\x1" "a"` stays separate even when originally split across lines.

```cpp
const char* encoded = "03000000" "666f6f";
```

In split layout, preserve the original literal tokens and do not join across a selected formatted line break. When splitting literals originally adjacent on the same physical line, insert `/* no-join */` after the preceding literal. Any intervening comment prevents joining, preserving that boundary on later formatter runs.

A literal ending in escaped `\n` or `\r\n` forces a break before the next literal.

```cpp
const char* text =
    "first\n"
    "second\r\n"
    "third";
```

## Formatting Control Comments

Remove clang-format's `clang-format on` and `clang-format off` control comments, including any explanation. Use [clang-format's marker spellings](https://github.com/llvm/llvm-project/blob/main/clang/lib/Format/Format.cpp) exactly.

strictfmt formats all code consistently. When a class of code does not format well, improve the general rules or add generic configuration, such as [DSL call roles](dsl.md), to support that whole class. One-off exclusions in comments hide formatting problems instead of solving them.

For example, this input:

```text
// clang-format off: hand-aligned calls
void Example() { First( 1 ); Second( 2 ); }
// clang-format on
```

becomes:

```cpp
void Example() {
    First(1);
    Second(2);
}
```

## Token Preservation

Only spaces and line breaks change, except for:

- [Include sorting](#include-sorting).
- [Removal of formatting control comments](#formatting-control-comments).
- [Single-line list formatting](#lists).
- [Operator/comment reordering](#comments-at-operator-boundaries).
- [Opening-brace/header-comment reordering](#mandatory-line-breaks).
- [Control-brace normalization](#control-flow).
- [Removal of optional null declarations and statements](#optional-null-declarations-and-statements).
- [String-literal joining](#string-literal-joining).
- [Boundary comments inserted when splitting same-line string literals](#string-literal-joining).

## Further reading

- [config.md](config.md) specifies formatter configuration and ignore files.
- [glossary.md](glossary.md) defines shared terminology.
- [known_issues.md](known_issues.md) tracks known limitations and planned work.
- [macro.md](macro.md) specifies macro configuration and macro formatting.
- [preprocessor.md](preprocessor.md) describes handling of preprocessor directives and conditional compilation.
- [syntax_ambiguities.md](syntax_ambiguities.md) specifies the treatment of C++ syntax ambiguities.
