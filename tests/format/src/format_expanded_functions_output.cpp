class TSession {
public:
    ~TSession() {
        Close();
    }
    bool IsOpen() const {
        return Handle_ != nullptr;
    }
    void Close();

private:
    void* Handle_ = nullptr;
};

int Next(int value) {
    return value + 1;
}
void TSession::Close() {
    Handle_ = nullptr;
}
template <class T>
T Identity(T value) {
    return value;
}

struct Record {
    Record() {}
    explicit Record(int value) : value_(value) {
        Check();
    }
    operator bool() const {
        return value_ != 0;
    }
    int operator()() const {
        return value_;
    }

    int value_;
};

void Empty() {}
void Semicolon() {}
void WithLambda() {
    Run([] {
        Work();
    });
}
void WithLocalType() {
    struct Local {
        int Get() {
            return 1;
        }
    };
}

auto callback = [] {
    return 1;
};
auto empty = [] {};
auto captured = [value = 1](auto increment) mutable -> int {
    return value += increment;
};

void CheckFailure() {
    EXPECT_THROW(
        {
            Work();
        },
        Error
    );
    EXPECT_THROW({}, Error);
}
TEST_CASE(example) {
    Work();
}
#define DEFINE_FUNCTION(name) \
    int name() {              \
        return 1;             \
    }
