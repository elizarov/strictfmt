struct Derived
    : FirstLongBase
    , SecondLongBase
    , ThirdLongBase
{
    Derived()
        : FirstLongBase(1)
        , SecondLongBase(2)
        , ThirdLongBase(3)
    {
    }
    Derived(int value)
        : FirstLongBase(value)
    {
        Use(value);
    }
    ~Derived() {
    }

    int Value{};
};

struct EmptyDerived
    : FirstLongBase
    , SecondLongBase
{
};

Short::Short() : Value_(1) {
}
TCallback::TCallback()
    : Callback_([] {
    })
    , Value_(1)
{
}

auto empty = [] {
};
auto factory = [] {
    return Derived{};
};
