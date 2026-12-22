// Compact signatures stay compact.
Result Short(int mode);
Result Short(int mode) { return Make(mode); }

// Expand parameters before separating the return type.
Result BuildValue(
    const Input& input, const Settings& settings
);
Result BuildValue(
    const Input& input, const Settings& settings
) {
    Check(input);
    return Convert(input, settings);
}
Result BuildMany(
    const FirstLongParameterType& first,
    const SecondLongParameterType& second,
    const ThirdLongParameterType& third
);

// Keep complete template return types together before splitting inside them.
Vector<VeryLongElementTypeName> BuildValue(
    const Input& input, const Settings& settings
);
Vector<FirstLongElementType, SecondLongElementType>
    BuildValue(
        const Input& input, const Settings& settings
    );
Vector<
    FirstVeryLongElementTypeName,
    SecondVeryLongElementTypeName
> BuildValue(const Input& input, const Settings& settings);

// A return type and name that cannot fit still separate.
VeryLongNamespace::ResultWithAnIntentionallyLongName
    BuildValue(
        const Input& input, const Settings& settings
    );
VeryLongNamespace::ResultWithAnIntentionallyLongName
    BuildValue()
{
    Prepare();
    return Finish();
}
VeryLongNamespace::ResultWithAnIntentionallyLongName
    BuildValue(
        const ExtremelyLongAtomicParameterTypeThatCannotPossiblyFitInSixtyColumns&
            input
    );

// Pointer and reference qualifiers stay with the return type.
const Result& BuildReference(
    const Input& input, const Settings& settings
);
Result* BuildPointer(
    const Input& input, const Settings& settings
);
Result** BuildPointerPointer(
    const Input& input, const Settings& settings
);

// Nested indentation and declaration tails.
struct Builder {
    static constexpr Result BuildValue(
        const Input& input, const Settings& settings
    );
    virtual Result BuildValue(
        const Input& input, const Settings& settings
    ) const noexcept = 0;
    Result BuildValue(
        const Input& input, const Settings& settings
    ) const {
        Check(input);
        return Convert(input, settings);
    }
    Result BuildValue(
        const Input& input, const Settings& settings
    ) = delete;
    VeryLongNamespace::ResultWithAnIntentionallyLongName
        BuildValue() const;
    explicit Builder(
        const Input& input, const Settings& settings
    );
    virtual ~Builder() noexcept;
    explicit operator VeryLongNamespace::
        ResultWithAnIntentionallyLongName() const;
};

// Trailing return types and qualified names retain their own breaks.
auto BuildValue(
    const Input& input, const Settings& settings
) -> Result;
Result Builder::BuildValue(
    const Input& input, const Settings& settings
) const;
template <typename First, typename Second>
Vector<First> Builder::BuildSpecialization<First, Second>(
    const Input& input, const Settings& settings
);
Result Constrained(
    const Input& input, const Settings& settings
) requires Valid<Input, Settings>;

// Function pointers, typedefs, and aliases share the signature policy.
Result (*callback)(
    const Input& input, const Settings& settings
);

typedef Result (*Callback)(
    const Input& input, const Settings& settings
);

using Callback = Result (*)(
    const Input& input, const Settings& settings
);

using LongCallback =
    VeryLongNamespace::ResultWithAnIntentionallyLongName
        (*)(const Input& input, const Settings& settings);

Result (Builder::*method)(
    const Input& input, const Settings& settings
) const;

// Parameter-internal breaks retain their structural costs.
Result DefaultValue(
    const Input& input = MakeInput(
        first_long_argument, second_long_argument
    ),
    const Settings& settings = Settings{}
);
Result NestedCallback(
    Result (*callback)(
        const FirstLongParameterType& first,
        const SecondLongParameterType& second
    ),
    const Settings& settings
);
Result NestedType(
    const Vector<
        FirstVeryLongElementTypeName,
        SecondVeryLongElementTypeName
    >& values,
    const Settings& settings
);

// Mandatory boundaries preserve the preference in projected regions.
Result ConditionalParameters(
    const Input& input,
#if EXTRA
    const ExtraSettings& extra,
#endif
    const Settings& settings
);

#if WIDE
Vector<FirstLongElementType, SecondLongElementType>
#else
Result
#endif
BuildValue(const Input& input, const Settings& settings) {
    Check(input);
    return Convert(input, settings);
}

#define DEFINE_BUILD()                               \
    Result BuildValue(                               \
        const Input& input, const Settings& settings \
    ) {                                              \
        Check(input);                                \
        return Convert(input, settings);             \
    }

// Ordinary declarations and lambda prefixes keep their layout rules.
VeryLongNamespace::ResultWithAnIntentionallyLongName
    global_value;

auto action = [](
    const Input& input, const Settings& settings
) {
    Check(input);
    return Convert(input, settings);
};

void Register() {
    Visit([] {
        Result BuildValue(
            const Input& input, const Settings& settings
        );
        Use(BuildValue);
    });
}

// Ambiguous function declarations must not depend on newlines before list closers.
void AmbiguousDeclarations() {
    ValueType value(
        state, New<Element>(), Context (Stamp(now))
    );
    ValueType value(
        state, New<Element>(), Context (Stamp(now))
    );
    ValueType value(
        state, New<Element>(), Context (Stamp(now))
    );
    ValueType initialized(
        state, New<Element>(), (Context(Stamp(now)))
    );
}

// At the width boundary, expand parameters before detaching the opening brace.
int FunctionWithExactlySixtyCharacterSignature(int inputs) {
    Work();
    return inputs;
}
int FunctionWithExactlySixtyCharacterSignature(
    int request
) {
    Work();
    return request;
}
int FunctionWithExactlySixtyCharacterSignature(
    int argument
) {
    Work();
    return argument;
}
int FunctionWithExactlySixtyCharacterSignature(
    int arguments
) {
    Work();
    return arguments;
}
int FunctionWithExactlySixtyCharacterSignature(
    int argument
) {
    return argument;
}
int FunctionWithExactlySixtyCharacterSignature(
    int argument
) {}
int FunctionWithExactlySixtyCharacterSignature(
    int argument
) {
    // A mandatory body boundary does not change the header preference.
    return argument;
}

struct WidthBoundary {
    int FunctionWithExactlySixtyCharacterSignature(
        int data
    ) {
        Work();
        return data;
    }
    WidthBoundary(
        int first, int second, int third, int final
    ) {
        Work();
        Work();
    }
};

// Function qualifiers and lambda headers follow the same preference.
int FunctionWithAQualifiedSignature(int value) noexcept(
    true
) {
    Work();
    return value;
}

auto lambda = [](
    int first, int second, int third, int fourth
) {
    Work();
    return first;
};

void RegisterBoundary() {
    Visit([](int first, int second, int third, int fourth) {
        Work();
        return first;
    });
}

// Parameters in captures and return types do not belong to the enclosing callable.
auto captured =
    [callback = [](int value) { return value; }](
        int first, int second
    ) {
        Work();
        return first;
    };

decltype(Build([](int value) {
    return value;
})) WithReturnLambda(int first, int second) {
    Work();
    return first;
}

// Empty parameter lists retain the brace-break fallback; long parameters wrap internally.
int FunctionWithAnExactlySixtyCharacterSignatureWithoutArgs()
{
    Work();
    return 0;
}
int F(
    AnAtomicParameterTypeThatIsTooLongToFitOnASplitLine
        value
) {
    Work();
    return 0;
}

// Mandatory boundaries preserve the preference across projections and macros.
int ConditionalWidthBoundary(
    int first,
#if MODE
    int second,
#endif
    int final
) {
    Work();
    return 0;
}
#define DEFINE_WIDTH_BOUNDARY()                     \
    int FunctionWithExactlySixtyCharacterSignature( \
        int argument                                \
    ) {                                             \
        Work();                                     \
        return argument;                            \
    }
