auto compact = ready ? first : second;

const auto respDataToLog = resp.Data.size() > MAX_SUCCESS_RESP_DATA_LEN_TO_LOG
    ? resp.Data.substr(0, MAX_SUCCESS_RESP_DATA_LEN_TO_LOG) + "...truncated"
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
    auto condition =
        CheckCondition(firstLongArgument, secondLongArgument, thirdLongArgument)
            ? first
            : second;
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
        ? (innerCondition ? firstLongChoice : secondLongChoice)
        : fallbackChoice;
    auto nestedCall = Outer(
        ready
            ? First(firstLongArgument, secondLongArgument)
            : Second(firstLongArgument, secondLongArgument),
        lastArgument
    );
    auto longNameThatRequiresMovingTheValueToAnotherLine =
        ready ? first : second;
}

// Comments before and after each operator.
auto compactComments = ready /* test */ ? /* yes */ first : /* no */ second;

auto beforeQuestion = firstConditionWithLongName /* condition */
    ? firstValueWithLongName
    : secondValueWithLongName;

auto beforeColon = firstConditionWithLongName
    ? firstValueWithLongName /* branch */
    : secondValueWithLongName;

auto afterQuestion = condition
    ? /* true branch */ firstValueWithLongName
    : secondValueWithLongName;

auto afterColon = condition
    ? firstValueWithLongName
    : /* false branch */ secondValueWithLongName;

auto commentCondition = condition  // condition
    ? firstValue
    : secondValue;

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

auto lastLambda = condition
    ? other
    : [] {
        First();
        Second();
        return secondValue;
    }();

auto conditionLambda = [] {
    First();
    Second();
    return condition;
}()
    ? firstValue
    : secondValue;

auto firstList = condition
    ? Value{firstLongValue, secondLongValue, thirdLongValue, fourthLongValue}
    : other;

auto lastList = condition
    ? other
    : Value{firstLongValue, secondLongValue, thirdLongValue, fourthLongValue};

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

#define SELECT(condition, first, second) ((condition) ? (first) : (second))
#define LONG_CHOICE(value)                                              \
    (                                                                   \
        (value)                                                         \
            ? FirstLongFunction(firstLongArgument, secondLongArgument)  \
            : SecondLongFunction(firstLongArgument, secondLongArgument) \
    )

// Column-limit boundary, including the final semicolon.
auto fits = ready ? "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" : fallback;
auto over =
    ready ? "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" : fallback;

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

auto lastConditionalBranch = condition
    ? first
    :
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
    ? firstValue
    : secondValue;

auto interveningDirective = condition
    ?
#define DEFAULT_CHOICE 42
    firstValue
    : DEFAULT_CHOICE;

auto nestedBody = condition
    ? first
    : Value{[] {
        First();
        Second();
        return secondValue;
    }()};

void WidthBoundary() {
    ready ? "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" : fallback;
    ready
        ? "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
        : fallback;
}
