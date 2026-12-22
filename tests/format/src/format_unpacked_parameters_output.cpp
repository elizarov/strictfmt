// Compact parameter lists retain their ordinary layout.
void Short(int x, int y);
void Empty();
void SingleParameterWithLongName(int parameter);
void VariadicFunctionWithLongName(
    const char* fmt,
    ...
);

// Declarations, definitions, members, and constructors.
void FunctionWithLongName(
    int first,
    int second,
    int third
);
int FunctionDefinitionWithLongName(
    int first,
    int second,
    int third
) {
    return first + second + third;
}

struct Example {
    Example(
        int first,
        int second,
        int third,
        int fourth
    );
    virtual void MemberWithLongName(
        int first,
        int second,
        int third
    ) const noexcept = 0;
};

// Function types, pointers, references, and nested parameter lists.
using LongFunctionTypeName = void(
    int first,
    int second,
    int thirdParameter
);

using LongPointerTypeName = void (*)(
    int first,
    int second,
    int thirdValue
);

using LongMemberPointerName = void (Example::*)(
    int first,
    int second,
    int third
);

typedef void (*LongCallbackTypeName)(
    int first,
    int second,
    int third
);

void (*LongFunctionPointerName)(
    int first,
    int second,
    int third
);
void (&LongFunctionReferenceName)(
    int first,
    int second,
    int third
);

void WithNestedCallback(
    void (*callback)(
        int first,
        int second,
        int third
    ),
    int value
);

// Lambdas, including generic lambdas and ordinary captures.
auto longLambdaName = [](
    int first,
    int second,
    int third
) {
    return first + second + third;
};

auto genericLambda =
    []<class First, class Second>(
        First first,
        Second second,
        int third
    ) {
        return first + second + third;
    };

auto captureExample =
    [firstCapture, secondCapture, thirdCapture](
        int first,
        int second,
        int third
    ) {
        return first + second + third;
    };

// Requires-expression parameters use the same setting.
template <class T>
concept LongConceptName = requires(
    T firstValue,
    T secondValue,
    T third
) {
    firstValue + secondValue + third;
};

template <class T>
concept ShortConcept = requires(T a, T b) {
    a + b;
};

// Only the recognized parameter list inside a method macro is affected.
struct Mock {
    MOCK_METHOD(
        void,
        LongMethodName,
        (int first, int second, int third),
        (const, override)
    );
    MOCK_METHOD(void, Short, (int x, int y));
    MOCK_METHOD(void, WithNestedCallback, (
        int value,
        void (*callback)(
            int second,
            int third,
            int fourth
        )
    ));
};

// Comments, conditional parameters, and macro replacements.
void WithParameterComments(
    int first,  // first
    int second,
    int third
);

void WithConditionalParameters(
    int first,
#if MODE
    int second,
    int third,
#endif
    int fourth,
    int fifth
);

#define DECLARE_FUNCTION  \
    void FunctionInMacro( \
        int first,        \
        int second,       \
        int third         \
    );

// Final items can expand independently, and call arguments keep packing.
void WithDefaultValue(
    int first,
    int second =
        BuildDefault(firstValue, secondValue)
);
void WithFinalCallback(
    int first,
    void (*callback)(
        int second,
        int third,
        int fourth
    )
);
void CallSites() {
    FunctionWithLongName(
        firstValue, secondValue
    );
    auto value = MakeLongNamedValue(
        firstValue, secondValue
    );
    auto items = LongInitializerName{
        firstValue, secondValue
    };
    UNRECOGNIZED_MACRO(firstValue, secondValue);
}

template <
    class First, class Second, class Third
>
struct LongTemplateName {};

using TemplateType =
    LongTemplateName<FirstType, SecondType>;

#define MACRO_PARAMETERS(first, second, third) \
    first + second + third

// The brace-boundary surcharge also applies when parameter packing is disabled.
int FunctionWithWidthBoundary(
    int a,
    int b,
    int c
) {
    Work();
    return a;
}

auto boundaryLambda = [](
    int a,
    int b,
    int c,
    int d
) {
    Work();
    return a;
};
