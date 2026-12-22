class TArcanumException: public yexception {};

struct GlobalBase: ::ns::Base {};

struct [[nodiscard]] Attributed: Base {};

struct Derived final
    : public Base<int>
    , virtual protected Other {};

template <class... Bases>
struct Pack: Bases... {
    Pack(): Bases()... {}
};

struct PackedBasesWithAnExtendedName
    : FirstBase
    , SecondBase
    , ThirdBase {};

struct SplitBases
    : FirstExtremelyLongBaseClass
    , SecondExtremelyLongBaseClass
    , ThirdExtremelyLongBaseClass {};

// This compact declaration fits exactly in 60 columns without a space before its colon.
struct FitsAtSixtyCharacters: public BaseWithLonger<int> {};

T::T(int value)
    : Base(value)
    , First_(value)
    , Second_{value}
{
    Use(value);
}
T::T(): T(0) {}
T::T() noexcept: First_(0) {}
T::T() try: First_(0) {}
catch (...) {
    throw;
}
TLong::TLong()
    : FirstFieldWithALongName_(first)
    , SecondFieldWithALongName_(second)
    , ThirdFieldWithALongName_(third) {}
TCallback::TCallback()
    : Callback_([] {
        Work();
        Done();
    })
    , Value_(2) {}

struct Commented /* header */
    : Base
    , Other {};

TCommented::TCommented()  // header
    : First_(1)  // first
    , Second_(2) {}

struct ConditionalBase
    : First
#if ENABLED
    , Second
#endif
{};

TConditional::TConditional()
#if ENABLED
    : First_(1)
    , Second_(2)
#else
    : First_(3)
    , Second_(4)
#endif
{}
#define DECLARE_DERIVED(name) class name: public Base {};
#define DECLARE_RECORD(name) \
    struct name: Base {      \
        name(): Value_(1) {} \
                             \
        int Value_;          \
    }

// Other colon roles retain their spacing.
enum class Mode : unsigned {
    Ready
};

struct Bits {
public:
    unsigned value : 3;
};

void Check(bool condition) {
    label: for (auto value : values) {
        Use(condition ? value : other);
    }
    switch (value) {
        case 1:
            Run();
            break;
        default:
            Stop();
    }
    Use(value.[:member:]);
}
