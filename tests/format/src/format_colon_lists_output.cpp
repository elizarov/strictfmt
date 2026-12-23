TSession::TSession(TString name, int port)
    : Name_(std::move(name))
    , Port_(port)
    , Retries_(3) {}

struct T {
    int X;
    double Y;

    T()  // implementation may also be in a .cpp file
        : X(0)
        , Y(1.0) {}
};

struct TRecord {
    TRecord() : Value_(1) { Check(); }
    TRecord(int value) : TRecord() { Use(value); }
    TRecord(double value) : Value_{value} {}
    TRecord() = default;
    int Get() const { return Value_; }

    int Value_;
};

struct Derived
    : Base
    , Other {};

auto lambda = [] {};

TLong::TLong(int value)
    : Value_(Build(
        firstVeryLongArgument, secondVeryLongArgument, thirdVeryLongArgument
    ))
    , Other_(value) {}
TComments::TComments()
    : First_(1)  // first
    // second
    , Second_(2)
    , Third_(3) {}
TCallback::TCallback()
    : Callback_([] {
        Work();
        Done();
    })
    , Value_(2) {}
TConditional::TConditional()
    : First_(1)
#if ENABLED
    , Second_(2)
#else
    , Second_(3)
#endif
    , Third_(4) {}

class Inherited final
    : public Base<int>
    , virtual protected Other
{
    Inherited()
        : Base<int>(1)
        , Other()
    {
        Work();
    }
};

template <class... Bases>
struct Pack : Bases... {
    Pack() : Bases()... {}
};

struct ConditionalBase
    : Base
#if ENABLED
    , Other
#endif
{
    int Value;
};

TDirectives::TDirectives()
    : First_(1)
    ,
#define VALUE 2
    Second_(VALUE)
    , Third_(3) {}
TEmpty::TEmpty() {}

struct CommentedBase  // class description
    : Base
    , Other
{
    int Field;
};

TSelected::TSelected()
#if ENABLED
    : First_(1)
    , Second_(2)
#else
    : First_(3)
    , Second_(4)
#endif
{}

struct SelectedBases
#if ENABLED
    : First
    , Second
#else
    : Third
    , Fourth
#endif
{
    void Run();
};

struct PackedBasesWithAnExtendedName
    : FirstLongBase
    , SecondLongBase
    , ThirdLongBase {};

struct SplitBases
    : FirstExtremelyLongBaseClass
    , SecondExtremelyLongBaseClass
    , ThirdExtremelyLongBaseClass {};

TFields::TFields()
    : FirstFieldWithALongName_(first)
    , SecondFieldWithALongName_(second)
    , ThirdFieldWithALongName_(third) {}

TPackedCallbackWithExtendedName::TPackedCallbackWithExtendedName()
    : First_(1)
    , Callback_([] {
        Work();
        Done();
    })
    , Last_(3)
{
    Check();
}

struct SingleBase : Base<int, double> {};

struct SingleLongBaseWithAnExtendedName
    : public BaseWithAnExtendedName<FirstType, SecondType> {};

TSingleLongInitializer::TSingleLongInitializer()
    : ValueWithAnExtendedName_(firstArgument, secondArgument) {}
TSingle::TSingle() : Value_(first, second) {}

// Blank lines separate groups before either comma placement.
TGrouped::TGrouped()
    : First(1)
    , Second(2)

    , Third(3)

    , Fourth(4) {}

struct GroupedBases
    : First
    , Second

    , Third

    , Fourth {};

TGroupedTrailing::TGrouped()
    : First(1)
    , Second(2)

    , Third(3)

    , Fourth(4) {}
TGroupedComments::TGrouped()
    : First(1)
    , Second(2)

    // Next group.
    , Third(3)  // third

    , Fourth(4) {}
TGroupedConditional::TGrouped()
    : First(1)
    , Second(2)
#if MODE
    , Third(3)
#else
    , Third(4)
#endif

    , Fourth(5) {}
