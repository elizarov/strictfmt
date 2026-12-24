// case: declaration_modifier
int customConvention Callback(int value) { return value; }
struct Reader {
    template <auto Method, typename... Args>
    static void customConvention Dispatch(void* data, Args... args) noexcept {
        try {
            (static_cast<Reader*>(data)->*Method)(args...);
        } catch (...) {
            Stop();
        }
    }
};
// case: statement_argument
void Check() {
    customCheck(auto value = Read(), Error);
    customCheck(ns::Value value(input), Error);
}
// case: namespace
customNamespace(Store) {
int Helper() { return 1; }
}
// case: class_boundaries
customClassBegin(Store)
public:
    int Read() const { return value_; }
private:
    int value_ = 0;
customClassEnd(Store)
// case: method_declaration
struct Mock {
    customMethod(virtual void, Call, (), (const));
};
// case: if_header
void Run(bool ready) {
    customIf(ready) { Work(); } else { Fallback(); }
}
// case: statement_prefix
void Discard(Message& message) { customDiscard message.Parse(); }
void Use() {
    customDefer { Cleanup(); };
}
// case: expression_prefix
void Fail() {
    customRaise Error() << "first";
    customRaise Error() << "second";
}
auto value = ready ? Read() : customRaise Error();
bool valid = customFields(CHECK) true;
// case: expression_continuation
constexpr auto value = ns::Build customArguments;
// case: item_suffix
void Run(bool ready) {
    if (ready) wrap() {} customSuffix; else {}
}
// case: item
#define customEmit const auto log = Get();
void Emit() {
    customEmit
    log << value;
}
// case: preprocessor_argument
const char* text = customTokens(# value);
// case: type_specifier
customType(T) *value = nullptr;
