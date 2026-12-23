// one or initializer
bool f() {
    return Check({
        first_long_value,
        second_long_value,
        third_long_value
    }) ||
        other;
}

// two ors first initializer
bool f() {
    return Check({
        first_long_value,
        second_long_value,
        third_long_value
    }) ||
        other ||
        third;
}

// two ors middle initializer
bool f() {
    return first ||
        Check({
            first_long_value,
            second_long_value,
            third_long_value
        }) ||
        third;
}

// two ors last initializer
bool f() {
    return first || other || Check({
        first_long_value,
        second_long_value,
        third_long_value
    });
}

// one or call
bool f() {
    return Check(
        first_long_value,
        second_long_value,
        third_long_value
    ) ||
        other;
}

// two ors first call
bool f() {
    return Check(
        first_long_value,
        second_long_value,
        third_long_value
    ) ||
        other ||
        third;
}

// two ors middle call
bool f() {
    return first ||
        Check(
            first_long_value,
            second_long_value,
            third_long_value
        ) ||
        third;
}

// one or lambda
bool f() {
    return Check([] {
        Prepare();
        return value;
    }) ||
        other;
}

// two ors first lambda
bool f() {
    return Check([] {
        Prepare();
        return value;
    }) ||
        other ||
        third;
}

// two ors middle lambda
bool f() {
    return first ||
        Check([] {
            Prepare();
            return value;
        }) ||
        third;
}

// ordinary equals
bool f() {
    return Check({
        first_long_value,
        second_long_value,
        third_long_value
    }) == other;
}

// parenthesized prefix
bool f() {
    return (Check(
        first_long_value,
        second_long_value,
        third_long_value
    )) ||
        other;
}

// two ors parenthesized prefix
bool f() {
    return (Check(
        first_long_value,
        second_long_value,
        third_long_value
    )) ||
        other ||
        third;
}

// two ors first single statement lambda
bool f() {
    return Check([] {
        return first_long_value +
            second_long_value +
            third_long_value;
    }) ||
        other ||
        third;
}

// two ors middle single statement lambda
bool f() {
    return first ||
        Check([] {
            return first_long_value +
                second_long_value +
                third_long_value;
        }) ||
        third;
}

// two ors final lambda
bool f() {
    return first || other || Check([] {
        Prepare();
        return value;
    });
}

// two ors condition
void f() {
    if (
        Check({
            first_long_value,
            second_long_value,
            third_long_value
        }) ||
        other ||
        third
    ) {
        Run();
    }
}

// one or condition
void f() {
    if (
        Check({
            first_long_value,
            second_long_value,
            third_long_value
        }) ||
        other
    ) {
        Run();
    }
}

// two plus first initializer
auto f() {
    return Check({
        first_long_value,
        second_long_value,
        third_long_value
    }) +
        other +
        third;
}

// member receiver
auto f() {
    return Check([] {
        Prepare();
        return value;
    }).Next().Done();
}

// call receiver
auto f() {
    return Check([] {
        Prepare();
        return value;
    })(x)(y);
}

// unrelated sibling chain
void f() {
    Use(
        [] {
            Prepare();
            Finish();
        },
        a || b || c
    );
}

// single or unary
bool f() {
    return !Check({
        first_long_value,
        second_long_value,
        third_long_value
    }) ||
        !other;
}

// single pipe lambda
auto f() {
    return Check([] { return value; }) |
        next;
}

// single and call
bool f() {
    return Check(
        first_long_value,
        second_long_value,
        third_long_value
    ) &&
        other;
}

// raw nonfinal with expanded tail
auto f() {
    return R"(a
b)" +
        Check(
            first_long_value,
            second_long_value,
            third_long_value
        );
}

// nested chain after block
void f() {
    Use(
        Check([] {
            Prepare();
            return value;
        }) ||
            first,
        second || third
    );
}

// first block in parentheses
bool f() {
    return (Check([] {
        Prepare();
        return value;
    })) ||
        other ||
        third;
}

// first requires body
template <class T>
concept C = requires(T x) {
    x.f();
    x.g();
} &&
    Ready<T>;

namespace CommentedChainIndentation {

void Check(
    bool firstCondition,
    bool secondCondition
) {
    if (
        firstCondition &&
        secondCondition /* tail */
    ) {
        return;
    }
    while (
        /* head */ firstCondition ||
        secondCondition /* one */ /* two */
    ) {
        break;
    }
    if (
        firstCondition and
        secondCondition /* tail */
    ) {
        return;
    }
    if (
        firstCondition ||
        secondCondition  // tail
    ) {
        return;
    }
    if (
        /* outer */ (
            /* inner */ firstCondition &&
            secondCondition /* inner tail */
        ) /* outer tail */
    ) {
        return;
    }
    for (
        ;
        firstCondition &&
            secondCondition /* tail */;
    ) {
        break;
    }
    auto consume = [](bool value) {
        return value;
    };
    consume(
        firstCondition &&
            secondCondition /* argument */
    );
    if (consume(
        firstCondition &&
            secondCondition
    )) {
        return;
    }
    if (
        consume(
            firstCondition &&
                secondCondition /* argument */
        ) /* condition */
    ) {
        return;
    }
    if (
        firstCondition = firstCondition &&
            secondCondition /* assignment */
    ) {
        return;
    }
    auto sum = (
        firstCondition +
        secondCondition /* sum */
    );
    (void)sum;
}

}

// A parenthesized callee starts its chain before the first applied argument list.
DEFINE_FIELDS(
    Record,
    (Integer, first_field)
        (String, second_field)
        (Integer, third_field)
        (String, fourth_field)
);
DEFINE_FIELDS(
    Record,
    (Vector<Pair<int, Value>>, items)
        (bool, valid)(String, name)
);
void ParenthesizedCallReceivers() {
    Consume((one)(two)(three));
    Consume(
        (first_value_with_long_name)(
            second_value_with_long_name
        )
    );
    Consume(
        (first_value)
            (second_value)
            (third_value)
            (fourth_value)
    );
    (callable)
        (first_argument)
        (second_argument)
        (third_argument);
    ((callable))
        (first_argument)
        (second_argument);
    (
        Choose(
            first_option, second_option
        )
    )(third_argument)(fourth_argument);
    (FirstFactory()(first_argument))
        (second_argument)
        (third_argument);
    (Choose([] {
        First();
        Second();
    }))
        (first_argument)
        (second_argument);
    callable(first_argument)
        (second_argument)
        (third_argument);
}

// A comment after a redundant null statement participates in its surviving statement's layout.
void NullStatementComment() {
    destination = Read(
        first, second
    );  // Some description
    target[index] = Read(
        first
    );  // Another description
}

// Endif comments stay with the directive inside an expression chain.
bool ConditionalChainComment() {
    return first
#ifndef FEATURE
        && second
#endif  // FEATURE
        && true;
}

// Assignment targets wrap together; the final value has its own wrapping choices.
void AssignmentChains() {
    a = b = c = 0;
    firstTarget =
        secondTarget =
        thirdTarget = 0;
    a = b = c = firstLongValue +
        secondLongValue;
    a = b = c = Build(
        firstArgument, secondArgument
    );
    firstTarget =
        secondTarget =
        thirdTarget = Build(
            firstArgument,
            secondArgument
        );
    int declaredTarget =
        firstTarget =
        secondTarget =
        thirdTarget = 0;
    Consume(
        firstTarget =
            secondTarget =
            thirdTarget = 0,
        tail
    );
    a = (
        firstTarget =
            secondTarget =
            thirdTarget = 0
    );
    firstTarget +=
        secondTarget -=
        thirdTarget *= 2;
    values[firstIndex] =
        values[secondIndex] =
        values[thirdIndex] = 0;
    a =  // first target
        b =
        c = 0;
    a =
        b =  // middle target
        c = 0;
    a = b = c =  // value
        Build(
            firstArgument,
            secondArgument
        );
    a = b =
        // Value starts here.
        Build(
            firstArgument,
            secondArgument
        );
    a = b = c = [] {
        First();
        Second();
    }();
}
void AssignmentDefault(
    int value =
        firstTarget =
        secondTarget =
        thirdTarget = 0
);
#define ASSIGN_ALL(a, b, c)           \
    a = b = c = Build(                \
        firstArgument, secondArgument \
    )
void AssignmentDirective() {
    firstTarget =
#define ASSIGNMENT_VALUE 0
        secondTarget =
        thirdTarget = ASSIGNMENT_VALUE;
}

// Ternary chains.
auto compact = ready ? first : second;

const auto respDataToLog = resp
    .Data.size() >
    MAX_SUCCESS_RESP_DATA_LEN_TO_LOG
        ? resp.Data.substr(
            0,
            MAX_SUCCESS_RESP_DATA_LEN_TO_LOG
        ) +
            "...truncated"
        : resp.Data;

void Choices() {
    return firstConditionWithLongName
        ? firstValueWithLongName
        : secondValueWithLongName;
    auto first = condition
        ? BuildValue(
            firstLongArgument,
            secondLongArgument,
            thirdLongArgument,
            fourthLongArgument
        )
        : fallback;
    auto second = condition
        ? fallback
        : BuildValue(
            firstLongArgument,
            secondLongArgument,
            thirdLongArgument,
            fourthLongArgument
        );
    auto condition = CheckCondition(
        firstLongArgument,
        secondLongArgument,
        thirdLongArgument
    ) ? first : second;
    auto chained = firstCondition
        ? firstChoice
        : secondCondition
            ? secondChoice
            : thirdCondition
                ? thirdChoice
                : fallbackChoice;
    auto nested = firstCondition
        ? secondCondition
            ? firstChoice
            : secondChoice
        : thirdChoice;
    auto grouped = outerCondition
        ? (
            innerCondition
                ? firstLongChoice
                : secondLongChoice
        )
        : fallbackChoice;
    auto nestedCall = Outer(
        ready
            ? First(
                firstLongArgument,
                secondLongArgument
            )
            : Second(
                firstLongArgument,
                secondLongArgument
            ),
        lastArgument
    );
    auto longVariableName =
        ready ? first : second;
}

// Comments before and after each operator.
auto c = r /*t*/ ? /*y*/ a : /*n*/ b;

auto beforeQuestion =
    firstConditionWithLongName /* condition */
        ? firstValueWithLongName
        : secondValueWithLongName;

auto beforeColon =
    firstConditionWithLongName
        ? firstValueWithLongName /* branch */
        : secondValueWithLongName;

auto afterQuestion = condition
    ? /* true branch */ firstValueWithLongName
    : secondValueWithLongName;

auto afterColon = condition
    ? firstValueWithLongName
    : /* false branch */ secondValueWithLongName;

auto commentCondition =
    condition  // condition
    ? firstValue : secondValue;

auto commentTrue = condition
    ? firstValue  // true branch
    : secondValue;

auto commentQuestion = condition
    ?  // true branch
    firstValue
    : secondValue;

auto commentColon = condition
    ? firstValue
    :  // false branch
    secondValue;

// Mandatory boundaries inside every part of a ternary.
auto firstLambda = condition
    ? [] {
        First();
        Second();
        return firstValue;
    }()
    : other;

auto lastLambda =
    condition ? other : [] {
        First();
        Second();
        return secondValue;
    }();
auto conditionLambda = [] {
    First();
    Second();
    return condition;
}() ? firstValue : secondValue;

auto firstList = condition
    ? Value{
        firstLongValue,
        secondLongValue,
        thirdLongValue,
        fourthLongValue
    }
    : other;

auto lastList =
    condition ? other : Value{
        firstLongValue,
        secondLongValue,
        thirdLongValue,
        fourthLongValue
    };

auto raw = condition
    ? R"(first
second)"
    : fallback;

auto conditionalBranch = condition
    ?
#if MODE
    firstValue
#else
    secondValue
#endif
    : fallback;

#define SELECT(              \
    condition, first, second \
)                            \
    ((condition) ? (first) : (second))
#define LONG_CHOICE(value)         \
    (                              \
        (value)                    \
            ? FirstLongFunction(   \
                firstLongArgument, \
                secondLongArgument \
            )                      \
            : SecondLongFunction(  \
                firstLongArgument, \
                secondLongArgument \
            )                      \
    )

// Column-limit boundary, including the final semicolon.
auto fits = ready ? "xxxxxx" : fallback;
auto over =
    ready ? "xxxxxxx" : fallback;

// Mandatory boundaries in nested chains and conditional operands.
auto chainedLambda = firstCondition
    ? firstChoice
    : secondCondition
        ? [] {
            First();
            Second();
            return secondChoice;
        }()
        : fallback;

auto lastConditionalBranch =
    condition ? first :
#if MODE
    secondValue
#else
    thirdValue
#endif
;

auto conditionalCondition =
#if MODE
    firstCondition
#else
    secondCondition
#endif
    ? firstValue : secondValue;

auto interveningDirective = condition
    ?
#define DEFAULT_CHOICE 42
    firstValue
    : DEFAULT_CHOICE;

auto nestedBody =
    condition ? first : Value{[] {
        First();
        Second();
        return secondValue;
    }()};

void WidthBoundary() {
    ready ? "xxxxxxxxxxxxxx" : fallback;
    ready
        ? "xxxxxxxxxxxxxxx"
        : fallback;
}

// Ternary operators follow the final condition indentation, including wrapped operands.
void WrappedConditions() {
    auto direct = FirstCondition() &&
        SecondCondition()
            ? first
            : second;
    auto flags = mask | (
        FirstCondition() &&
            SecondCondition()
                ? first
                : second
    );
    auto chained = FirstCondition() &&
        SecondCondition()
            ? first
            : NextCondition() &&
                FinalCondition()
                    ? second
                    : third;
    auto calls = Check(
        firstLongArgument,
        secondLongArgument
    )
        ? Build(
            firstLongArgument,
            secondLongArgument
        )
        : fallback;
    auto grouped = (
        FirstCondition() &&
        SecondCondition()
    ) ? first : second;
    auto member = object
        .FirstMethod()
        .SecondMethod()
        .FinalMethod() ? first : second;
    auto expanded = FirstCondition() &&
        SecondCondition()
            ? [] {
                Prepare();
                return first;
            }()
            : second;
    auto comment = FirstCondition() &&
        SecondCondition()  // condition
        ? first : second;
    auto directive = FirstCondition() &&
        SecondCondition()
            ?
#define FIRST_CHOICE first
            FIRST_CHOICE
            : second;
    auto conditional =
        FirstCondition() &&
#if MODE
        SecondCondition()
#else
        ThirdCondition()
#endif
        ? first : second;
    auto lambda =
        FirstCondition() && [] {
            Prepare();
            return SecondCondition();
        }() ? first : second;
}

// False-branch chains choose one row layout; true branches keep their nesting.
void TernaryRows() {
    auto value = first ? one
        : second ? two
        : fallback;
    auto expanded = firstCondition
        ? firstVeryLongValue
        : secondCondition
            ? secondVeryLongValue
            : fallback;
    auto trueNested = outer
        ? inner
            ? firstLongValue
            : secondLongValue
        : fallback;
    auto trueChain = outer
        ? first ? one
            : second ? two
            : third ? three
            : fallback
        : other;
    auto groupedFalse = first ? one : (
        second ? two
            : third ? three
            : fallback
    );
    auto nestedCondition = (
        first ? one
            : second ? two
            : fallback
    ) ? result : other;
    auto nestedOperand = first
        ? Build(
            second ? one
                : third ? two
                : fallback,
            lastArgument
        )
        : next
            ? other
            : final;
    auto longFallback = first ? one
        : second ? two
        : Build(
            firstLongArgument,
            secondLongArgument
        );
    auto firstResult = first
        ? Build(
            firstLongArgument,
            secondLongArgument
        )
        : second
            ? two
            : fallback;
    auto middleResult = first
        ? one
        : second
            ? Build(
                firstLongArgument,
                secondLongArgument
            )
            : fallback;
    auto longCondition =
        FirstCondition() &&
            SecondCondition()
                ? first
                : ThirdCondition() &&
                    FourthCondition()
                        ? second
                        : fallback;
    auto compactComments =
        a /*c*/ ? b : c ? /*v*/ d : e;
    auto commentCondition = first
        ? one
        : second  // condition
            ? two
            : fallback;
    auto commentQuestion = first
        ? one
        : second
            ?  // result
            two
            : fallback;
    auto commentColon = first
        ? one
        :  // next case
        second
            ? two
            : fallback;
    auto middleLambda = first
        ? one
        : second
            ? [] {
                Prepare();
                return two;
            }()
            : fallback;
    auto conditionLambda = first
        ? one
        : SecondCondition() && [] {
            Prepare();
            return enabled;
        }()
            ? two
            : fallback;
    auto firstDirective = first
        ?
#define ROW_VALUE one
        ROW_VALUE
        : second
            ? two
            : fallback;
    auto laterDirective = first
        ? one
        : second
            ?
#define NEXT_ROW_VALUE two
            NEXT_ROW_VALUE
            : fallback;
    auto laterCondition = first
        ? one
        : SecondCondition() &&
#if MODE
        ThirdCondition()
#else
        FourthCondition()
#endif
            ? two
            : fallback;
    auto laterQuestion = first
        ? one
        : SecondCondition()
#define ROW_MARKER 1
            ? two
            : fallback;
    auto raw = first
        ? one
        : second
            ? R"(first
second)"
            : fallback;
}

#define ROW_CHOICE(a, b)   \
    (                      \
        (a) ? first        \
            : (b) ? second \
            : fallback     \
    )
auto rowFits = first ? one
    : secondCondition ? "xxxxxxxxxxxxxx"
    : fallback;

auto rowOver = first
    ? one
    : secondCondition
        ? "xxxxxxxxxxxxxxx"
        : fallback;

// Comments around false branches preserve the same chain and row policy.
auto commentRows = first ? one
    : /* next */ second ? two
    : /* fallback */ final;

auto trailingRows = first ? one
    : second ? two
    : third ? three
    : fallback /* end */;

// First conditions and final fallbacks can wrap without expanding the compact middle.
void TernaryEdges() {
    auto head = FirstCondition() &&
        SecondCondition() ? 2 : 1;
    auto call = Check(
        firstLongArgument,
        secondLongArgument
    ) ? 2 : 1;
    auto tail = ready ? 2 : Build(
        firstLongArgument,
        secondLongArgument
    );
    auto both = FirstCondition() &&
        SecondCondition() ? 2 : Build(
            firstLongArgument,
            secondLongArgument
        );
    auto grouped = first ? 3 : (
        ready && (
            FirstCondition() ||
            SecondCondition()
        ) ? 2 : 1
    );
    auto rows = FirstCondition() &&
        SecondCondition() ? one
            : second ? two
            : Build(
                firstLongArgument,
                secondLongArgument
            );
    auto headLambda = [] {
        Prepare();
        return ready;
    }() ? 2 : 1;
    auto tailLambda = ready ? 2 : [] {
        Prepare();
        return result;
    }();
    auto headRaw = Check(R"(first
second)") ? 2 : 1;
    auto tailRaw =
        ready ? "yes" : R"(first
second)";
    auto headComment = Check(
        first,  // first
        second
    ) ? 2 : 1;
    auto tailComment =
        ready ? 2 : Build(
            first,  // first
            second
        );
    auto trueBranch = ready
        ? Build(
            firstLongArgument,
            secondLongArgument
        )
        : 1;
    auto headDirective = Check(
#if MODE
        first
#else
        second
#endif
    ) ? 2 : 1;
    auto tailDirective =
        ready ? 2 : Build(
#if MODE
            first
#else
            second
#endif
        );
}

// Expanded false branches keep each nested question/colon pair at its own indentation.
void NestedTernaries() {
    auto value = firstCondition
        ? firstVeryLongValue
        : secondCondition
            ? secondVeryLongValue
            : thirdCondition
                ? thirdVeryLongValue
                : fallback;
    auto condition = first
        ? one
        : SecondCondition() &&
            ThirdCondition()
                ? two
                : third
                    ? three
                    : fallback;
    auto result = first
        ? one
        : second
            ? Build(
                firstLongArgument,
                secondLongArgument
            )
            : third
                ? three
                : fallback;
    auto body = first
        ? one
        : second
            ? [] {
                Prepare();
                return two;
            }()
            : third
                ? three
                : fallback;
    auto nestedTrue = first
        ? one
        : second
            ? third
                ? Build(
                    firstLongArgument,
                    secondLongArgument
                )
                : other
            : fallback;
}

// Paired indentation survives mandatory boundaries after a wrapped condition.
void NestedTernaryBoundaries() {
    auto body = first
        ? one
        : SecondCondition() &&
            ThirdCondition()
                ? [] {
                    Prepare();
                    return two;
                }()
                : third
                    ? three
                    : fallback;
    auto directive = first
        ? one
        : SecondCondition() &&
            ThirdCondition()
                ?
#define NESTED_VALUE two
                NESTED_VALUE
                : third
                    ? three
                    : fallback;
    auto condition = first
        ? one
        : SecondCondition() &&
            [] {
                Prepare();
                return two;
            }() &&
            ThirdCondition()
                ? two
                : third
                    ? three
                    : fallback;
    auto later = first
        ? one
        : SecondCondition() &&
            ThirdCondition()
                ? two
                : FourthCondition() &&
#if MODE
                FifthCondition()
#else
                SixthCondition()
#endif
                    ? three
                    : fallback;
}

// Selected conditions retain their continuation indentation with compact or split branches.
void SelectedTernaryConditions() {
    auto compact =
#ifdef MODE
        first
#else
        second
#endif
        ? one : two;
    auto expanded =
#if MODE
        first
#elif OTHER_MODE
        second
#else
        third
#endif
        ? FirstVeryLongFunctionName()
        : SecondVeryLongFunctionName();
    auto chain =
#if MODE
        first
#else
        second
#endif
        ? one : next ? two : fallback;
    auto nested = first
        ? one
        :
#if MODE
        second
#else
        third
#endif
            ? two
            : fallback;
    auto body =
#if MODE
        first
#else
        second
#endif
        ? [] {
            Prepare();
            return one;
        }()
        : fallback;
    auto tail =
#if MODE
        first
#else
        second
#endif
        ? one : Build(
#if EXTRA
            extra,
#endif
            fallback
        );
    auto inner =
#if MODE
#if EXTRA
        first
#else
        second
#endif
#else
        third
#endif
        ? one : two;
}

// GNU omitted-middle conditionals retain a single ?: operator boundary.
auto omittedCompact = first ?: second;

auto omittedWrapped =
    firstExpressionWithLongName
        ?: fallbackExpressionWithLongName;

auto omittedRows = firstChoice
    ?: secondChoice
    ?: thirdChoice
    ?: fallback;

auto omittedNested =
    firstExpressionWithLongName
        ?: secondExpressionWithLongName
            ?: fallbackExpressionWithLongName;

auto omittedMixedRows = first ? one
    : secondChoice
    ?: fallbackChoice;

auto omittedMixedHead = firstChoice
    ?: second ? two
    : fallbackChoice;

auto omittedTrueBranch = ready
    ? firstExpressionWithLongName
        ?: secondExpressionWithLongName
    : fallback;

auto omittedGrouped = first
    ?: (second ?: third)
    ?: fallback;

auto omittedCall = Find(
    firstLongArgument,
    secondLongArgument,
    thirdLongArgument
) ?: Fallback(
    firstLongArgument,
    secondLongArgument
);

auto omittedLambdaCondition = [] {
    First();
    Second();
    return value;
}() ?: fallback;
auto omittedLambdaFallback =
    first ?: [] {
        First();
        Second();
        return fallback;
    }();

auto omittedChainedLambda = first
    ?: [] {
        First();
        Second();
        return second;
    }()
        ?: fallback;

auto omittedComment =
    firstExpressionWithLongName
        ? /* omitted */
        : fallbackExpressionWithLongName;

auto omittedTrailingComment = first
    ?  // omitted
    : fallback;

auto omittedBeforeQuestion =
    first  // condition
    ?: fallback;

auto omittedAfterPair =
    first ?:  // fallback
    fallback;

auto omittedDirective = first
    ?
#define FALLBACK_VALUE 42
    : FALLBACK_VALUE;

auto omittedConditional = first ?:
#if MODE
    second
#else
    third
#endif
;

auto omittedSelectedCondition =
#if MODE
    first
#else
    second
#endif
    ?: fallback;
#define OMITTED_DEFAULT(value) \
    (                          \
        (value) ?: Fallback(   \
            firstLongArgument, \
            secondLongArgument \
        )                      \
    )
