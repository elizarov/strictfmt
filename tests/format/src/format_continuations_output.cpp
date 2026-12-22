namespace ContinuedTypeHeaders {

namespace class_value_base {

struct Derived :
    FirstBase, SecondBase, Base<[] {
        Prepare();
        return 1;
    }()>
{
    void Run();

    int value;
};

}

namespace class_lambda_base {

struct Derived :
    FirstBase,
    SecondBase,
    Base<decltype([] {
        Prepare();
        return Value();
    })>
{
    void Run();

    int value;
};

}

namespace class_comment {

struct Derived :
    FirstBase,  // first
    SecondBase,
    ThirdBase
{
    void Run();

    int value;
};

}

}

namespace ContinuedControlChains {

namespace if_last_two {

void Run() {
    if (
        First() &&
        [] {
            Prepare();
            return Check();
        }() &&
        Last() &&
        Final()
    ) {
        Pass();
        Done();
    }
}

}

namespace call_lambda_chain {

void Run() {
    Consume(
        First() &&
            [] {
                Prepare();
                return Check();
            }() &&
            Last() &&
            Final()
    );
}

}

namespace array_lambda_chain {

void Run() {
    auto value = array[
        First() +
            [] {
                Prepare();
                return Get();
            }() +
            Last()
    ];
}

}

}

namespace DirectiveLists {

namespace initializer_preprocessor {

Record::Record() :
    first_(FirstValue()),
#if ENABLED
    second_(SecondValue()),
#endif
    last_(LastValue())
{
    Check();
    Done();
}

}

namespace ctor_directive {

Record::Record() :
    first_(FirstValue()),
#define TAG 1
    second_(SecondValue()),
    last_(LastValue())
{
    Check();
    Done();
}

}

namespace class_directive {

struct Derived :
    FirstBase,
#define TAG 1
    SecondBase,
    LastBase
{
    void Run();

    int value;
};

}

namespace list_preprocessor_nested {

void Run() {
    Consume(
        first,
        Other(
            second,
#if ENABLED
            third,
#endif
            fourth
        ),
        last
    );
}

}

namespace list_directive {

void Run() {
    Consume(
        first,
#define TAG 1
        second,
        last
    );
}

}

}

namespace DirectiveChains {

namespace chain_directive {

bool ready = FirstCheck() &&
#define TAG 1
    MiddleCheck() &&
    LastCheck() &&
    FinalCheck();

}

namespace chain_comment {

bool ready = FirstCheck() &&  // first
    MiddleCheck() &&
    LastCheck() &&
    FinalCheck();

}

}

namespace BoundaryControls {

namespace lambda_capture {

auto action = [
    value = [] {
        Prepare();
        return Value();
    }(),
    second = SecondValue(),
    third = ThirdValue()
]() -> ReturnType {
    Run();
    Done();
};

}

namespace lambda_parameter_comment {

auto action = [](
    FirstParameter first,
    SecondParameter second
) {  // body
    Run();
    Done();
};

}

namespace lambda_deep_body_comment {

void Run() {
    Consume(
        [](
            FirstParameter first,
            SecondParameter second,
            ThirdParameter third
        ) ->
            VeryLongReturnType
        {  // body
            Check();
            Done();
        },
        last
    );
}

}

namespace param_default_lambda {

void Run(
    Value v = [] {
        Prepare();
        return Get();
    }(),
    int count = 0
) {
    Check();
    Done();
}

}

}

namespace DirectiveEdges {

Record::Record() :
#if ENABLED
    first_(First()),
#endif
    last_(Last())
{
    Check();
    Done();
}

struct Nested {
    Nested() :
        first_(First())
#if ENABLED
        , second_(Second())
#endif
        , last_(Last())
    {
        Check();
        Done();
    }
};

void NestedLists() {
    Consume(
        first,
        Other(
            second,
#define NESTED_MARKER 1
            third
        ),
        last
    );
}

bool final_operand = First() &&
#undef UNUSED_MARKER
    Last();

bool several = First() &&
#define FIRST_MARKER 1
#define SECOND_MARKER 2
    Second() &&
#pragma marker
    Last();

void FlatDirective() {
    if (
        First() &&
#define CONDITION_MARKER 1
        Last()
    ) {
        Pass();
        Done();
    }
}

}
namespace TypeQueryClosers {

using Type = decltype([] {
    Prepare();
    return Value();
});

auto size = sizeof([] {
    Prepare();
    return Value();
});
auto safe = noexcept([] {
    Prepare();
    return Value();
});

}

namespace BodyBoundaries {

Empty::Empty() :
    first_(First())
#if ENABLED
    , second_(Second())
#endif
{}
Nonempty::Nonempty() :
    first_(First())
#if ENABLED
    , second_(Second())
#endif
{
    Check();
    Done();
}

struct Separated {
    void Run() {
        First();
        Second();
    }

};

void NestedOpeningDelimiter() {
    Consume(
        First(),
#define AFTER_CALL 1
        Second()
    );
}

}

namespace ConditionalValueGroups {

constexpr int first[] = {
#if ENABLED
    1,
#else
    2,
#endif
    3
};

constexpr int second[] = {4};

}

namespace CommentedBodySeparator {

auto value = Pack{
    [] {
        First();
        Second();
    },  // item
    [] {
        Third();
        Fourth();
    }
};

auto called = Call(
    [] {
        First();
        Second();
    },  // argument
    Next()
);

auto trailing = Pack{
    [] {
        First();
        Second();
    },  // last
};

auto blockComment = Pack{
    [] {
        First();
        Second();
    }, /* item */
    [] {
        Third();
        Fourth();
    }
};

auto directed = Pack{
    [] {
        First();
        Second();
    },  // item
#define NEXT_ITEM 2
    NEXT_ITEM
};

auto canonical = Call(
    [] {
        First();
        Second();
    },  // argument
    Next()
);

auto labeled = Call(
    [] {
        First();
        Second();
    },
    /*next=*/ Next()
);

struct Initializers {
    Initializers() :
        first(0),  // initializer
        second(0)
#if EXTRA_INITIALIZER
        , third(0)
#endif
    {}
};

}

namespace SelectedValueGroups {

int before;
auto size = sizeof([] {
    Prepare();
    Finish();
});
auto nested = Wrap([] {
    if (Ready()) {
        Prepare();
        Finish();
    }
    return Value();
});
int afterBodies;

// This comment belongs to the multiline value.
constexpr int values[] = {
    1,
#define SELECTED_VALUE 2
    SELECTED_VALUE
#undef SELECTED_VALUE
};

int afterValues;

using Plain = int;

using Target = Wrapper<
    FirstLongArgument,
    SecondLongArgument,
    ThirdLongArgument
>;

using Next = int;

}
void CompactArgumentBodies() {
    CHECK({ Work(); }, Error);
    CHECK(first, { Work(); }, last);
    CHECK(tag, { Work(); });
    CHECK(
        {
            Consume(
                firstArgument,
                secondArgument
            );
        },
        Error
    );
    CHECK(
        tag,
        {
            Consume(
                firstArgument,
                secondArgument
            );
        }
    );
    CHECK(
        {
            ReallyLongFunctionNameThatCannotFitInsideTheInlineBlock();
        },
        Error
    );
    CHECK(
        tag,
        {
            ReallyLongFunctionNameThatCannotFitInsideTheInlineBlock();
        }
    );
    CHECK(
        veryLongFirstArgument,
        { Work(); },
        veryLongLastArgument
    );
    CHECK(
        {
            First();
            Second();
        },
        Error
    );
    CHECK(tag, {
        if (ready) {
            Work();
        }
    });
    CHECK(tag, {
        Work();  // trailing comment
    });
}

// Function signatures survive recursive pointer and reference wrappers.
LongReturnType* longer_function_name(
    int value
);
LongReturnType** longe_function_name(
    int value
);
LongReturnType*** long_function_name(
    int value
);
LongReturnType**& long_function_name(
    int value
);
Result<FirstType, SecondType>*
    LoadFirst(int first, int second);
Result<FirstType, SecondType>**
    LoadNext(int first, int second);
Result<FirstType, SecondType>***
    LoadMore(int first, int second);
Result<FirstType, SecondType>* const*
    LoadConst(int first, int second);
Result<FirstType, SecondType>***
    LoadBody(int first, int second)
{
    Prepare();
    return value;
}

// Initializer spelling preserves the type-side ownership of declarator symbols.
ns::LongTypeName* long_variable_name =
    nullptr;
ns::LongTypeName* long_variable_name{};
ns::LongTypeName**
    long_variable_name{nullptr};
ns::LongTypeName&
    long_variable_name{original};
ns::LongTypeName&&
    long_variable_name{Create()};
ns::LongTypeName* const
    long_variable_name{};
ns::LongTypeName* first_variable_name{},
    * second_variable_name{};

void DirectInitializedLocals() {
    ns::LongTypeName*
        long_variable_name(nullptr);
    ns::LongTypeName&
        long_reference_name(original);
}

// Alias grouping measures targets independently of their declaration spelling.
namespace AliasTargets {

using Before = int;

using A = LongTemplate<
    FirstLongArgument,
    SecondLongArgument,
    ThirdLongArgument
>;

using After = int;
typedef int BeforeTypedef;

typedef LongTemplate<
    FirstLongArgument,
    SecondLongArgument,
    ThirdLongArgument
> B;

typedef int AfterTypedef;

typedef LongTemplate<
    FirstLongArgument,
    SecondLongArgument,
    ThirdLongArgument
>* Pointer;

typedef int AfterPointer;

typedef int Array[
    first_extent +
        second_extent +
        third_extent
];

typedef int AfterArray;

typedef int (*Function)(
    FirstLongArgument first,
    SecondLongArgument second,
    ThirdLongArgument third
);

typedef int AfterFunction;

typedef int (&Reference)(
    FirstLongArgument first,
    SecondLongArgument second,
    ThirdLongArgument third
);

typedef int AfterReference;
typedef Pair<First, Second>
    ALongAliasNameThatNeedsItsOwnLine;
typedef int AfterLongName;

struct Nested {
    typedef LongTemplate<
        FirstLongArgument,
        SecondLongArgument,
        ThirdLongArgument
    > B;

    typedef int AfterNested;
};

}

// Callable prefixes are separated only when they contain a return type.
struct VeryLongClassName {
    explicit VeryLongClassName(
        int value
    );
    constexpr VeryLongClassName(
        double value
    );
    consteval VeryLongClassName(
        long value
    );
    explicit constexpr VeryLongClassName(
        short value
    );
    constexpr VeryLongClassName(
        char value
    ) {
        Prepare();
        Initialize(value);
    }
    consteval VeryLongClassName(
        bool value
    ) : field(value) {}
    virtual ~VeryLongClassName() noexcept;
    explicit operator LongConversionTarget() const;
    constexpr operator LongConversionTarget() const;
    template <typename T>
    constexpr VeryLongClassName(
        T value
    );
    static constexpr LongReturnType
        Create(int value);
};

// Modifier contents use the ordinary recursive delimiter and expression rules.
alignas(
    first_alignment + second_alignment
) int standard_alignment;
__declspec(align(
    first_alignment + second_alignment
)) int compiler_alignment;
alignas(ComputeAlignment(
    first_alignment, second_alignment
)) int nested_standard;
__declspec(align(ComputeAlignment(
    first_alignment, second_alignment
))) int nested_compiler;
__declspec(align(
    Select<
        FirstLongType, SecondLongType
    >()
)) int template_alignment;

__declspec(
    noinline, safebuffers, deprecated(
        "Use the replacement API"
    )
) void Legacy(int first, int second);

struct ModifierMembers {
    __declspec(align(
        first_alignment +
            second_alignment
    )) int member;

    __declspec(
        noinline
    ) static LongReturnType Modified(
        int value
    );
};

// The enclosing list owns trailing expansion, independently of element syntax.
void ListRoleLayouts() {
    Call(Point{1}, Point{
        first_coordinate,
        second_coordinate
    });
    Call((Point{1}), Point{
        first_coordinate,
        second_coordinate
    });
    Rows rows{
        Point{1},
        Point{
            first_coordinate,
            second_coordinate
        }
    };
    Rows wrapped{
        (Point{1}),
        Point{
            first_coordinate,
            second_coordinate
        }
    };
    Config direct(mode, MakeSettings(
        first_option,
        second_option,
        third_option
    ));
    Config aggregate{
        mode,
        MakeSettings(
            first_option,
            second_option,
            third_option
        )
    };
    Config nested{
        mode,
        Wrapper{MakeSettings(
            first_option,
            second_option,
            third_option
        )}
    };
    Config single{MakeSettings(
        first_option,
        second_option,
        third_option
    )};
    Config designated{
        .mode = mode,
        .settings = MakeSettings(
            first_option,
            second_option,
            third_option
        )
    };
    ForEach(xs, [](auto x) {
        Process(x);
        Record(x);
    });
    Config callbacks{
        mode,
        [] {
            Prepare();
            Finish();
        }
    };
    Config nestedCallbacks{
        mode,
        Wrap([] {
            Prepare();
            Finish();
        })
    };
    Config empty{mode, [] {}};
    Config singleton{[] {
        Prepare();
        Finish();
    }};
    Use("prefix", R"text(
line
)text");
    TextPair text{
        "prefix",
        R"text(
line
)text"
    };
    TextPair firstText{
        R"text(
line
)text",
        "suffix"
    };
    Text singleText{R"text(
line
)text"};
}

// Conditional operands share continuation indentation only within the same chain.
namespace ConditionalChainIndentation {

bool Links() {
    return first && second
#if FEATURE
        && Matches(value) &&
        CheckZone(zone)
#endif
    ;
}
bool Operands() {
    return first &&
#if FEATURE
        Matches(value) &&
        CheckZone(zone)
#else
        Fallback(value) &&
        CheckZone(zone)
#endif
    ;
}
bool DifferentOperators() {
    return first ||
#if FEATURE
        Matches(value) &&
            CheckZone(zone)
#else
        Fallback(value) &&
            CheckZone(zone)
#endif
    ;
}

}

namespace ConditionalConstraints {

template <
    typename FirstValue,
    typename SecondValue
>
#if CONSTRAINTS
    requires Readable<FirstValue> &&
        Writable<SecondValue>
#else
    requires(
        sizeof(FirstValue) >
            sizeof(SecondValue)
    )
#endif
struct Pair {
    FirstValue first;
    SecondValue second;
};

}

struct WrappedMethodMacros {
    MOCK_METHOD(
        Result,
        Register,
        (
            int first,
            (Map<Key, Value>) second
        ),
        (override)
    );
    MOCK_METHOD(
        (Map<Key, Value>),
        Lookup,
        ((const Key&) key),
        (const, override)
    );
    MOCK_METHOD(
        Value, VeryLongMethodName, ()
    );
    MOCK_METHOD(
        void (*)(int),
        MakeCallback,
        (((Map<Key, Value>)) value),
        (const)
    );
};

// Split same-line strings keep their boundaries with comments.
auto wrappedFragments =
    "123456789012345" /* no-join */
        "678901234567890123";

auto stringRows =
    "0123456789" /* no-join */
        "abcdefghij"
        "ABCDEFGHIJ" /* no-join */
        "klmnopqrst";

void StringBoundaryComments() {
    Use(
        "123456789012345" /* existing */
            "678901234567890123"
    );
    Use(
        "123456789012345" /* "quoted" */
            "678901234567890123"
    );
}
#define MESSAGE                     \
    "123456789012345" /* no-join */ \
        "678901234567890123"

// Opening-brace comments follow the callable-body boundary preference.
void CallObjectSerialize(
    Value* p
) {  // highest priority
    Run();
}
void MovedHeaderComment(
    Value* p
) {  // highest priority
    Run();
}
void BlockBraceComment(
    Value* p
) { /* highest priority */
    Run();
}
void InlineHeaderComment(
    Value* p
) { /* first */ /* second */
    Run();
}
void InlineBraceComments()
{ /* first */ /* second */
    Run();
}
void Fits() {  // short
    Run();
}

struct CommentedBody : Base
{  // highest priority
    CommentedBody() :
        Base()
    {  // constructor
        Run();
    }
    void Method(
        Value* p
    ) const {  // highest priority
        Run();
    }
};

void CommentedControl() {
    if (ready)
    {  // will be resolved first
        Run();
    } else if (fallback)
    {  // lower priority
        Wait();
    }
    Use(
        [](
            Value* p
        ) {  // highest priority
            Run();
        }
    );
}
namespace CommentedNamespace
{  // highest priority

void Run();

}
extern "C" {  // external linkage API

void Run();

}

// The brace boundary is outside the header, including its return type.
void HeaderFitsButBraceDoesNot(
    Value* p
) {
    Check();
    Run();
}
void FitsWithoutBrace(
    Value* parameter
) {
    Run();
}
void EmptyBodyAtTheWidthLimit(
    Value* p
) {}

struct FitsWithoutBrace : VeryLongBase2
{
    void MemberFitsWithoutBrace(
        int pp
    ) {
        Check();
        Run();
    }
};

void ControlBraceBoundary() {
    if (Ready(firstValue, secondValue))
    {
        Run();
    }
}

// Mandatory macro boundaries include their continuation suffix in the width.
#define CONTINUED_BODY  \
    void LongName() {   \
        RunSomething(); \
    }                   \
    void G();
#define FINAL_BODY \
    void LongName() { RunSomething(); }
#define EXACT_BODY                     \
    void LongName() { RunSomethin(); } \
    void G();
#define CONTINUED_COMMENT        \
    int value =                  \
        first + second; /* xx */ \
    int next;
#define FINAL_COMMENT \
    int value = first + second; /* xx */

// Suffixes participate in the line budget and retain structured arguments.
int LongAccessorName() {
    return Read();
} GUARD;

void WithSuffixArguments() {
    First();
    Second();
} GUARD(first_argument, Build(
    second_argument, third_argument
));

// Null terminators must not change trailing-comment layout on a later pass.
struct NullTerminatorComments {
    int Get() { return value; }  // trailing comment
    int Other() { return value; }  // trailing comment
    int Block() { return value; } /* trailing block comment */
};

int FreeValue() { return value; }  // trailing comment
void CommentedControl() {
    if (Ready()) {
        Run();
    }  // trailing comment
    {
        Run();
    }  // trailing comment
}

struct RequiredTerminator
{};  // required type terminator

enum class RequiredEnum {
    Item
};  // required enum terminator
#define NULL_AFTER_DIRECTIVE \
    {                        \
        Run();               \
    }
// retained after a directive
