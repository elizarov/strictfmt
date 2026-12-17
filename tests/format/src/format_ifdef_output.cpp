#ifndef FORMAT_IFDEF_FIXTURE_HPP
#define FORMAT_IFDEF_FIXTURE_HPP

// Golden fixture for allowed conditional preprocessor formatting.
// This project forbids ifdefs, and these examples come from external projects, so the fixture
// is named format_ifdef_* rather than for one project. Keep future external-project examples
// that patch whole declarations, statements, fields, methods, macros, includes,
// comma-separated list items, or another supported placement listed in preprocessor.md
// here. Keep unsupported conditional fragments in format_unsupported_input.cpp.

#include <userver/utils/assert.hpp>
#include <algorithm>
#include <boost/atomic/atomic.hpp>

#include "src/kafka/impl/consumer_impl.hpp"
#include <userver/utest/utest.hpp>
#include <fmt/format.h>
#include <string_view>
#include "userver/chaotic/io/my/custom_object.hpp"

#include <userver/logging/log.hpp>
#include <google/protobuf/descriptor.h>
#include <grpcpp/grpcpp.h>
#include <array>

#if FORMAT_USERVER_USE_SYSTEM_HEADER
#include <format_userver/system.hpp>
#else
#include "format_userver/system.hpp"
#endif

#ifdef FORMAT_WINDOWS_MAIN
#include <tchar.h>

FORMAT_API_ int FormatMain(int argc, TCHAR** argv) {
#else
#include "format_userver/portable_main.hpp"

FORMAT_API_ int FormatMain(int argc, char** argv) {
#endif
    UseMain(argc, argv);
    return 0;
}

#if FORMAT_SELECTED_MACRO_FUNCTION
FORMAT_FIXTURE_DECLARE_OPTION(Primary) {
#else
FORMAT_FIXTURE_DECLARE_OPTION(Fallback) {
#endif
    UseSelectedMacroBody();
}

#ifdef FORMAT_USERVER_PROTECT_ATTR
#define FORMAT_USERVER_PROTECTED_ATTR __attribute__((noinline, flatten))
#else
#define FORMAT_USERVER_PROTECTED_ATTR __attribute__((always_inline, flatten))
#endif

#ifdef FORMAT_USERVER_HAS_ATTRIBUTE
#if FORMAT_USERVER_HAS_NODEBUG
#define USERVER_IMPL_NODEBUG __attribute__((__nodebug__))
#define USERVER_IMPL_NODEBUG_INLINE_FUNC __attribute__((__nodebug__, __always_inline__))
#elif FORMAT_USERVER_HAS_ALWAYS_INLINE
// GCC may have no __nodebug__ attribute.
#define USERVER_IMPL_NODEBUG_INLINE_FUNC __attribute__((__always_inline__))
#endif
#endif

#if FORMAT_USERVER_LEGACY_FMT
#define FORMAT_USERVER_CONST
#else
#define FORMAT_USERVER_CONST const
#endif

#if FORMAT_USERVER_HAS_NAMESPACE_ALIAS
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CURL_FORMAT_USERVER_NAMESPACE fixture::
#else
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CURL_FORMAT_USERVER_NAMESPACE
#endif

namespace format_userver_fixture {

#if FORMAT_USERVER_GUARDED_NAMESPACE_MACRO
GTEST_DISABLE_MSC_WARNINGS_PUSH_(4800)
#elif FORMAT_USERVER_GUARDED_REPEATER_MACRO
GTEST_REPEATER_METHOD_(OnTestProgramStart, UnitTest)
#else
GTEST_REVERSE_REPEATER_METHOD_(OnTestProgramEnd, UnitTest)
#endif

#if FORMAT_USERVER_LEGACY_FMT
template <typename S>
const S& LegacyRuntime(const S& s) { return s; }
#endif

#if defined(FORMAT_USERVER_PLATFORM) && __has_include(<format_userver/header.hpp>)
void HasIncludeGuardedFunction() { UsePlatformHeader(); }
#else
void HasIncludeGuardedFallback() { UseFallbackHeader(); }
#endif

void ConditionalStatementGuard() {
#ifdef SOCK_CLOEXEC
    x &= ~SOCK_CLOEXEC;
#endif
#include "format_userver_statement.inc"
    UseAfterInclude();
}

void ConditionalBlockMacroCalls() {
#ifdef FORMAT_USERVER_GUARDED_BLOCK_MACROS
    RET_NAME(kNull)
#endif
}

void ConditionalLocalDeclaration() {
#ifdef FORMAT_USERVER_LIBCPP
    const std::string expected = "libcpp";
#else
    const std::string expected = "stdlib";
#endif
    Use(expected);
}

constexpr utils::StringLiteral kFormatUserverPrefixes[] = {
#ifdef FORMAT_USERVER_PREFIX
    FORMAT_USERVER_STRINGIZE(FORMAT_USERVER_PREFIX),
#endif
#ifdef FORMAT_USERVER_SOURCE_PREFIX
    FORMAT_USERVER_STRINGIZE(FORMAT_USERVER_SOURCE_PREFIX),
#endif
};

void ConditionalParameters(
    int first,
#ifdef FORMAT_USERVER_EXTRA_PARAMETER
    std::string_view label,
#endif
    int last
);

template <std::size_t I, class T>
constexpr decltype(auto) ConditionalLeadingParameter(
    T& val
#if !FORMAT_USERVER_USE_CPP17 && !FORMAT_USERVER_USE_CPP26
    , std::enable_if_t<std::is_assignable<T, T>::value>* = nullptr
#endif
) noexcept;

template <
    typename Value,
#if FORMAT_USERVER_EXTRA_TEMPLATE_PARAMETER
    typename Allocator,
#endif
    typename Result
>
struct ConditionalTemplateParameters {};

template <
    typename Value
#ifdef FORMAT_USERVER_EXTRA_LEADING_TEMPLATE_PARAMETER
    , typename std::enable_if<!HasStringify<Value>::value, int>::type = 0
#endif
>
struct ConditionalLeadingTemplateParameter {};

void ConditionalDefaultArgument(
    int mode
#ifdef FORMAT_USERVER_EXTRA_PARAMETER
    , const application::configuration::DefaultParameterValue& value =
        application::configuration::DefaultParameterValue::Default
#endif
);

template <
    typename Value
#ifdef FORMAT_USERVER_EXTRA_TEMPLATE_PARAMETER
    , int default_parameter_with_a_long_name =
        application::configuration::DefaultParameterValues::kDefaultValueForTemplateParameter
#endif
>
struct ConditionalDefaultTemplateArgument;

struct ConditionalLeadingFieldInitializers {
    ConditionalLeadingFieldInitializers() :
        size(0),
        sp(0)
#if defined(FORMAT_USERVER_USE_SEGMENTED_STACKS)
        , segments_ctx()
#endif
#if defined(FORMAT_USERVER_USE_VALGRIND)
        , valgrind_stack_id(0)
#endif
    {}

    int size;
    int sp;
    int segments_ctx;
    int valgrind_stack_id;
};

using ConditionalTemplateArgumentChoice = boost::intrusive::link_mode<
#ifdef FORMAT_USERVER_NORMAL_LINK
    boost::intrusive::normal_link
#else
    boost::intrusive::safe_link
#endif
>;

using ConditionalTemplateArgumentList = ::testing::Types<
#ifdef FORMAT_USERVER_HAS_FAST_ENCODER
    FastEncoder,
#endif
    SlowEncoder
>;

int ConditionalSubscript(int (&matrix)[2][2], int row) {
    return matrix[
#if FORMAT_USERVER_SECOND_ROW
        1
#else
        row
#endif
    ][0];
}

enum class ConditionalEnum {
    kOne,
#if FORMAT_USERVER_EXTRA_ENUM
    kTwo,
#endif
    kThree,
};

std::vector<std::string> ConditionalBracedListItems() {
    std::vector<std::string> list{
        "one",
        "two",
#if MORE
        "three",
#endif
#if EVEN_MORE
        "four"
#endif
    };
    return list;
}

std::vector<Row> ConditionalGenericBracedListItems() {
    std::vector<Row> rows{
#if USE_GENERATED_ROW
        Row{MakeKey(first + second), BuildValue(config, path)},
#endif
        Row{FallbackKey(), 0}
    };
    return rows;
}

void ConditionalListNestedCommas() {
    Call(
#if MORE
        [] {
            Prepare();
            Finish();
        },
#endif
        Pair{first, second},
        [](const First& first, const Second& second) { return Call(first, second); },
        last
    );
}

using ConditionalNestedTemplateArgumentList = ::testing::Types<
#if FORMAT_USERVER_HAS_ARRAY_ENCODER
    std::array<int, 4>,
#endif
    std::string
>;

void ConditionalArgumentFragment() {
    Use(
#ifdef FORMAT_USERVER_FAST_ARGUMENT
        FastArgument(),
#else
        SlowArgument(),
#endif
        "argument label"
    );
}

void ConditionalStreamChains(std::ostream& out, std::istream& in, int value, int extra) {
    out
        << "always"
#ifdef FORMAT_STREAM_VALUE
        << "value: " << value << '\n'
#if FORMAT_STREAM_DETAIL
        << "detail: " << Detail()
#endif
#else
        << "fallback"
#endif
#ifndef FORMAT_STREAM_SKIP_LABEL
        << "label"
#endif
        << "done";
    in
        >> value
#ifdef FORMAT_STREAM_EXTRA_INPUT
        >> extra
#endif
    ;
}

auto PreprocessorSelectedListItem() {
    return TimestampToJsonFailureTestParam{
        TimestampMessageData{0, kMaxTimestampNanos + 1},
        PrintErrorCode::kInvalidValue,
        "field1",
        {},
#if FORMAT_USERVER_PROTOBUF_GE_6033000
        false
#else
        true
#endif
    };
}

namespace include_after_comment {}  // namespace include_after_comment

#include "format_userver_after_namespace.inc"

struct ConditionalMembers {
#ifdef FORMAT_USERVER_HAS_FIELD
    int value;
#else
    void Value();
#endif
#ifndef FORMAT_USERVER_DISABLE_METHOD
    void Method();
#endif
};

struct ConditionalMacroMembers {
#if FORMAT_USERVER_GUARDED_CLASS_MACRO
    RAPIDJSON_STRING_(Null, 'n', 'u', 'l', 'l')
#endif
};

#if FORMAT_USERVER_HAS_DECLARATION
constexpr int kConditionalDeclaration = 1;
#else
constexpr int kConditionalDeclaration = 0;
#endif

void PreprocessorSelectedInitializer(DescriptorPool* descriptor_pool, std::string_view file_name) {
    const Descriptor* file_desc =
#if FORMAT_USERVER_PROTOBUF_GE_4022000
        descriptor_pool->FindFileByName(file_name);
#else
        descriptor_pool->FindFileByName(std::string{file_name});
#endif
    Use(file_desc);
}

void PreprocessorSelectedAssignment(Status& status) {
    status =
#if FORMAT_USERVER_HAS_STATUS_FACTORY
        MakeStatus();
#else
        Status{};
#endif
}

using ConditionalAlias =
#if FORMAT_USERVER_HAS_STRING_VIEW
    std::string_view;
#else
    std::string;
#endif

template <typename T>
concept ConditionalRhsConcept =
#if defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE < 13
    requires(T& v) {
        std::from_chars(std::declval<const char*>(), std::declval<const char*>(), v);
    } &&
        // libstdc++ before 13.1 parse long double incorrectly
        !std::same_as<T, long double>;
#else
    requires(T& v) {
        std::from_chars(std::declval<const char*>(), std::declval<const char*>(), v);
    };
#endif

extern "C" {

#ifndef FORMAT_USERVER_CLANG
[[gnu::visibility("default")]] [[gnu::externally_visible]]
#endif
int FormatUserverExternAttribute();

}

template <std::size_t I, class T>
constexpr
#ifdef FORMAT_DOXYGEN_INVOKED
std::string_view
#else
auto
#endif
ConditionalFieldName() noexcept {
    return detail::GetName<T, I>();
}

template <class T>
constexpr
#if FORMAT_DOXYGEN_INVOKED
std::array<std::string_view, tuple_size_v<T>>
#else
auto
#endif
ConditionalFieldNames() noexcept {
    return detail::MakeNames<T>();
}

struct ConditionalMethodReturnType {
    constexpr
#ifndef FORMAT_USE_DEDUCED_METHOD_RETURN_TYPE
    std::string_view
#else
    auto
#endif
    Get() const {
        return "field";
    }
};

void ConditionalLocalConstQualifier() {
#if FORMAT_USERVER_OPENSSL_HAS_CONST_SIGNATURE
    const
#endif
    ASN1_BIT_STRING* signature = nullptr;
    UseSignature(signature);
}

class ConditionalStringLiteral : public utils::zstring_view {
public:
#if defined(__clang__) && __clang_major__ < 18
    // clang-16 and below lose (optimize out) the pointer to `literal` with consteval. Clang-18 is know to work
    constexpr
#else
    consteval
#endif
    ConditionalStringLiteral(const char* literal) noexcept : zstring_view{literal} {
        // data()[size()] == '\0' is guaranteed by std::string_view that calls std::strlen(literal)
    }
};

class ConditionalQueryNameLiteral : public utils::zstring_view {
public:
#if defined(__clang__) && __clang_major__ < 18
    // clang-16 and below lose (optimize out) the pointer to `literal` with consteval. Clang-18 is know to work
    constexpr
#else
    consteval
#endif
    ConditionalQueryNameLiteral(const char* literal) noexcept : zstring_view{literal} {}
};

void FormatterPreprocessorContinuationRegression(const char* base_file) {
#if defined(FORMAT_PREFIX_PATH_BASE) || defined(FORMAT_SOURCE_PATH_BASE) || \
    defined(FORMAT_BUILD_PATH_BASE)
    base_file = base_file + PathBaseSize(base_file);
#endif
}

#ifdef ENONET  // No ENONET in Mac OS
int formatterPreprocessorCommentSpacing;
#endif  // ENONET

}  // namespace format_userver_fixture

#endif  // FORMAT_IFDEF_FIXTURE_HPP

void CommentedConditionalStreams() {
    output
#if OUTER  // directive
        // first
        << first /* second */
        << second
#ifdef INNER
        // nested insertion
        << nested  // nested value
        << value
#endif
#else
        // alternative
        << alternate
#endif
        // shared
        << last;
    input
#ifndef FIRST
        /* read */
        >> first
        >> second
#else
        // alternative
        >> other
#endif
        >> last;
}

template <typename T>
concept ConditionalQualifiedRequirements =
#if FORMAT_FIRST_REQUIREMENT
    std::constructible_from<T, const FirstEnvironmentHolder&, const FirstNamespace::FirstDependencies&>;
#else
    std::constructible_from<T, const SecondEnvironmentHolder&, const SecondNamespace::SecondDependencies&>;
#endif

void ConditionalQualifiedTemplateArguments() {
    Use<
        outer::Container<
#if FORMAT_FIRST_ARGUMENT
            first_namespace::LongTemplate<FirstArgumentWithLongName,SecondArgumentWithLongName>
#else
            second_namespace::LongTemplate<ThirdArgumentWithLongName,FourthArgumentWithLongName>
#endif
        >
    >(value);
}

void GuardedElseBranches(bool first, bool second) {
    if (first) {
        Run();
    }
#ifdef FEATURE
    else {
        Fallback();
    }
#endif
    if (first) {
        Run();
    }
#ifndef FEATURE
    else {
        Fallback();
    }
#endif
    if (first) {
        Run();
    }
#if FIRST_MODE
    else if (second) {
        Second();
    } else {
        Fallback();
    }
#elif SECOND_MODE
    else if (second) {
        Second();
    }
#else
    else {
        Fallback();
    }
#endif
    if (first) {
        Run();
    }
#ifdef OUTER
#ifndef INNER
    else {
        Fallback();
    }
#endif
#endif
}

void GuardedEmptyElse(bool condition) {
    if (condition) {}
#ifdef FEATURE
    else {}
#endif
}

void GuardedElseInNestedControl(bool outer, bool inner) {
    if (outer) {
        if (inner) {
            Run();
        }
#ifdef FEATURE  // guarded alternative belongs to the inner if
        else {
            Fallback();
        }
#endif
    } else {
        Other();
    }
}

bool ConditionalStatementAfterIf(bool condition) {
    if (condition) {
        return false;
    }
#ifdef FEATURE
    return true;
#else
    return false;
#endif
}

void NearestElseBinding(bool outer, bool inner) {
    if (outer) {
        if (inner) {
            Run();
        } else {
            Fallback();
        }
    }
}

void NearestGuardedElseBinding(bool outer, bool inner) {
    if (outer) {
        if (inner) {
            Run();
        }
#ifdef FEATURE
        else {
            Fallback();
        }
#endif
    }
}

void GuardedElseThroughLoops(bool outer, bool inner, bool ready) {
    if (outer) {
        while (inner) {
            if (ready) {
                Run();
            }
#ifdef FEATURE
            else {
                Fallback();
            }
#endif
        }
    }
    if (outer) {
        for (auto item : items) {
            if (ready) {
                Run();
            } else {
                Other();
            }
        }
    }
#ifdef FEATURE
    else {
        Fallback();
    }
#endif
    if (outer) [[likely]] {
        label: if (inner) {
            Run();
        }
#ifdef FEATURE
        else {
            Fallback();
        }
#endif
    }
}

void GuardedElseWithSelectedHeader(bool first, bool second) {
#if FIRST_MODE
    if (first)
#else
    if (second)
#endif
    {
        if (second) {
            Run();
        } else {
            Other();
        }
    }
    if (first) {
#if FIRST_MODE
        if (second)
#else
        if (first)
#endif
        {
            Run();
        } else {
            Other();
        }
    }
#ifdef FEATURE
    else {
        Fallback();
    }
#endif
}

// Conditional linkage wrappers accept expression guards as well as ifdef guards.
#if defined(__cplusplus)
extern "C" {
#endif

int ConditionalLinkage();

#if defined(__cplusplus)
}  // extern C
#endif

// C++ alternative operator spellings also apply in preprocessor conditions.
#if defined(__cpp_lib_concepts) and (__cpp_lib_concepts >= 202002L)
static_assert(FeatureEnabled);
#endif
#if not defined(DISABLE_FEATURE) or (MASK bitand 3) not_eq 0
int alternativeOperators;
#elif (compl MASK bitor 8 xor 3) == 4
int otherOperators;
#endif

// Enum branches may contain multiple entries, nested alternatives, and a final entry without a comma.
enum class InstructionSet {
    Reference = 0,
#ifdef USE_SIMD
    First = 1,
#if USE_ADVANCED
    Second = 2,
    Third = 3
#else
    Fallback = 4
#endif
#else
    Basic = 5
#endif
};

// Constructor initializer groups retain their leading commas under each conditional opener.
struct ConditionalInitializers {
    ConditionalInitializers(int value) :
        first_(value)
#ifndef NDEBUG
        , debug_(value),
        trace_(value)
#endif
        , second_(value)
#ifdef TRACKING
        , tracker_(value)
#endif
        , last_(value) {}
    ConditionalInitializers(int value, int mode) :
        first_(value)
#if FAST_TRACKING
        , tracker_(value, mode)
#elif SLOW_TRACKING
        , tracker_(value),
        slow_(mode)
#else
        , tracker_(0)
#endif
        , last_(value) {}
};

// A directive name must not hide names in its selected function or call.
#ifdef ENABLE_FIRST_CASE
TEST(ConditionalNames, First) {
#else
TEST(ConditionalNames, Second) {
#endif
    Check();
}

void ConditionalCallNames() {
    auto value = Wrapper{
#ifdef ENABLE_LOCATION
        NewWithLocation<State, Location>(source, value),
#else
        New<State>(value),
#endif
        GetInvoker<State>()
    };
}

// Comments at branch endings are not incomplete expression operators.
struct OptionalParameter {
    OptionalParameter(
#ifdef FEATURE
        Location /*location*/
#endif
    ) {}
};

auto commentedEntries = {
#if FEATURE
    first, /*entry*/
#else
    second,  // +
#endif
    last
};

// Conditional logical links have complete operands.
bool ConditionalLogicalLinks() {
    return first && second
#ifndef WINDOWS
        && Matches(value) && CheckZone(zone)
#endif
    ;
}
bool ConditionalLogicalOperand() {
    return first &&
#if FEATURE
        Matches(value)
#else
        Fallback(value)
#endif
    ;
}
void ConditionalLogicalCondition() {
    if (
        ready
#ifdef FEATURE
        || (enabled && active)
#endif
    ) {
        Work();
    }
}

// Conditional compilation retains ordinary expression and statement indentation.
bool ConditionalLogicalContexts(bool first, bool second) {
    first
#if A
        && second
#endif
    ;
    auto value = first
#if A
        && second
#endif
    ;
    for (
        ;
        first
#if A
            && second
#endif
        ;
    ) {
        Work();
    }
    return (
        first
#if A
        && second
#endif
    );
}
bool ConditionalNestedLogicalOperand() {
    return first &&
#if A
        second
#if B
        && third
#endif
#else
        fallback
#endif
        && last;
}
bool ConditionalSharedLogicalLinks() {
    return first
#if A
        && second
#endif
#if B
        || third
#endif
        && last;
}
bool ConditionalLogicalNestedScope() {
    if (outer) {
        return first &&
#if A
            // selected operand
            second
#else
            fallback
#endif
        ;
    }
    return false;
}

// Conditional logical operands in concepts and control conditions.
template <typename T>
concept FormatUserverConvertible = requires(T& value) {
    FormatUserverConvert(value);
} &&
#if FORMAT_USERVER_OLD_LIB
    // Old libraries reject long double here.
    !std::same_as<T, long double>
#else
    true
#endif
;

bool ConditionalLogicalFragment(int error_code) {
    if (
        error_code == kWouldBlock
#if FORMAT_USERVER_HAS_DUPLICATE_WOULD_BLOCK
        || error_code == kAgain
#endif
    ) {
        return true;
    }
    return false;
}

bool ConditionalMultiLineLogicalFragment(Connection* conn) {
    if (
        conn->xactStatus != kInTransaction
#if FORMAT_USERVER_PIPELINE_STATUS
        && (conn->pipelineStatus == kPipelineOff || conn->asyncStatus == kAsyncIdle)
#endif
    ) {
        return true;
    }
    return false;
}

// A conditional call branch can supply multiple complete arguments.
void ConditionalArgumentGroups() {
    Call(
        first,
#if FEATURE
        Select(left) ? left : right,
        Build(1),
#else
        Fallback(),
        {1, 2},
#endif
        last
    );
}

// Conditional initializer groups may own the separator before their first item.
auto leadingInitializers = {
    first
#if FEATURE
    , second,
    third
#else
    , fallback
#endif
    , last
};

auto designatedInitializers = Record{
    .first = 1
#ifndef MINIMAL
    , .second = 2,
    .third = 3
#endif
};

auto conditionalFieldValue = Record{
    .ready = first
#if FEATURE
        && second
#endif
};

// Initializer alternatives include elif branches.
auto selectedInitializers = {
#if LITTLE_ENDIAN
    1,
    2
#elif BIG_ENDIAN
    2,
    1
#else
    0,
    0
#endif
};

auto selectedExtraInitializers = {
    first
#ifdef FEATURE_A
    , second
#elif FEATURE_B
    , third,
    fourth
#endif
};

// An else remains attached when a directive selects the complete if body.
void ConditionalCompleteBody() {
    if (ready) {
#ifdef FEATURE
        value = First();
#elif OTHER
        value = Second();
#endif
    } else {
        value = Fallback();
    }
}
void ConditionalNestedBody() {
    if (ready) {
#if FEATURE
        if (inner) {
            First();
        } else {
            Second();
        }
#else
        Fallback();
#endif
    } else {
        Finish();
    }
}

void ConditionalBodyAfterDeclarations() {
    Value result;
    const Value zeros = {0, 0};
    if (imm < 16) {
#ifdef LITTLE_ENDIAN
        result = Shift((Bytes)a, zeros, imm);
#elif BIG_ENDIAN
        result = Shift(zeros, (Bytes)a, 16 - imm);
#endif
    } else {
        result = zeros;
    }
}

void ConditionalLeadingArguments() {
    if (Load(
        state,
        reader,
        name
#if VERSION>501
        , nullptr,
        Options{}
#else
        , Legacy()
#endif
    )) {
        Fail();
    }
}

void ConditionalAssembly() {
    asm volatile(
#if FEATURE
        "prefix"
#endif
        "body" : "+r"(out) : "r"(in) : "memory"
    );
    asm(
        "first"
#if FEATURE
        "middle"
#else
        "alternate"
#endif
        "last" : : : "cc"
    );
}

struct ConditionalBases :
    Base
#if FEATURE
    , public First,
    protected virtual Second
#else
    , public Alternative
#endif
    , Last {};

struct SelectedBases
#if FIRST
    : public Base<int>
#elif SECOND
    : protected Base<long>
#else
    : private Fallback
#endif
{};

struct ConditionalBaseEntries :
#if FEATURE
    First,
    Second,
#else
    Alternative,
#endif
    Last {};

#ifdef WIDE
static int SelectedHeader(int count, wchar_t** args)
#else
static int SelectedHeader(int count, char** args)
#endif
{
    return count;
}
#if FIRST
void Owner::SelectedHeader(int value)
#elif SECOND
void Owner::SelectedHeader(long value)
#else
void Owner::SelectedHeader(double value)
#endif
{
    Use(value);
}

#if WRAP_ALLOCATOR
static inline void* SelectedReallocate(void* old, size_t size) {
#else
extern "C" void* SelectedReallocate(void* old, size_t size) {
#endif
    return Resize(old, size);
}
#ifdef EXPORT_FUNCTION
extern "C" int SelectedLinkage(int value)
#else
static int SelectedLinkage(int value)
#endif
{
    return value;
}

constexpr auto platform =
#if TARGET_X
    Mode::X
#elif TARGET_Y
    Mode::Y
#else
    Mode::Default
#endif
;

void SelectValue() {
    auto builder =
#ifdef SANITIZED
        false
#else
        options.UseFork
#endif
        ? MakeForked() : MakeThreaded();
    result =
#if TARGET_X
        1
#else
        2
#endif
    ;
}

auto selectedValues =
#ifdef EXTENDED_VALUES
    {Build(first, second), third}
#else
    {fallback}
#endif
;

void ConditionalMemberContinuation() {
#if FORMAT_USERVER_HAS_STATUS_FACTORY
        MakeStatus()
#else
        MakeFallbackStatus()
#endif
        .WithMessage("failed");
}

bool ConditionalWholeCondition(int error_code) {
    if (
#if FORMAT_USERVER_USE_WOULD_BLOCK
        error_code == kWouldBlock
#else
        error_code == kAgain
#endif
    ) {
        return true;
    }
    return false;
}

struct SelectedInitializers {
    SelectedInitializers(int first, int last) noexcept
#if MODERN
        : View(first, last),
        Size(last - first)
#elif LEGACY
        : View(first, Distance(first, last)),
        Size(Distance(first, last))
#else
        : View(),
        Size(0)
#endif
    {}
    SelectedInitializers()
#ifndef INLINE_STORAGE
        : Storage(MakeStorage())
#endif
    {}
};

using GuardedCallback = void (*)(Value*)
#if FEATURE
    noexcept
#endif
    ;

// Guarded type suffixes retain the alias value continuation across nested branches.
using GuardedFunction = void(Value*)
#if FEATURE
    noexcept
#elif LEGACY
    throw (Error)
#endif
    ;

struct GuardedAliases {
    using Callback = void (*)(Value*)
#ifdef SAFE
#if EXPRESSIONS
        noexcept(Check<Value>())
#else
        noexcept
#endif
#else
        throw (Error)
#endif
        ;

    using Member = void (Owner::*)(Value*) const
#if FEATURE
        noexcept(Check<Value>())
#endif
        ;

    int next;
};

void LocalGuardedAlias() {
    using Callback = void (*)(Value*)
#if FEATURE
        noexcept
#endif
        ;
    Consume();
}

struct GuardedExceptions {
    void Execute()
#ifdef SAFE
#if EXPRESSIONS
    noexcept(Check<Value>())
#else
    noexcept
#endif
#elif LEGACY
    throw (Error)
#endif
    ;
};

struct SelectedConstructorHeaders {
#if DECLARATION_WIDE
    SelectedConstructorHeaders(long first, long second)
#else
    SelectedConstructorHeaders(int first, int second)
#endif
    ;
#if WIDE
    explicit SelectedConstructorHeaders(long value)
#else
    SelectedConstructorHeaders(int value)
#endif
    : value_(value) {}
#ifdef CUSTOM
#if CHECKED
    ~SelectedConstructorHeaders() noexcept(Check())
#else
    ~SelectedConstructorHeaders() noexcept
#endif
#elif DEFAULTED
    ~SelectedConstructorHeaders()
#endif
    {
        Release(value_);
    }
};

#if WIDE
SelectedConstructorHeaders::SelectedConstructorHeaders(long value)
#else
SelectedConstructorHeaders::SelectedConstructorHeaders(int value)
#endif
try : value_(value) {
    Initialize();
} catch (...) {
    Recover();
}

#ifdef DEDUCE_WRAPPERS
Wrapper(Value<First>) -> Wrapper<First>;
Wrapper(Value<Second>) -> Wrapper<Second>;
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OpaqueString {
    const char* data;
} OpaqueString;

typedef Result (*WriteCallback)(Size* length);

Result WriteString(Writer * writer, const char* data, Size length);
Result WriteInteger(Writer * writer, Integer value);
Result WriteUnsigned(Writer * writer, Unsigned value);

#ifdef __cplusplus
}
#endif

#ifdef CLANG
__attribute__((optnone))
#endif
void GuardedGNUAttribute(int value) { Consume(value); }

struct GuardedAttributes {
#if GNU
    __attribute__((noinline, unused))
#ifdef OPTIMIZE
    __attribute__((optimize("O1")))
#endif
#else
    [[nodiscard]]
#endif
    int Read() { return 1; }
};

template <class T>
#if CONSTRAINTS
    requires requires(T value) {
        value.Method();
        typename T::value_type;
    }
#endif
void GuardedRequirement(T value) { value.Method(); }

template <class T>
#ifdef CONSTRAINTS
#if STRICT
    requires Strong<T>
#else
    requires Basic<T>
#endif
#elif FALLBACK
    requires(sizeof(T) > 1)
#endif
struct GuardedConstraint {
    T value;
};

// Selected constraints retain template continuation indentation through comments and nesting.
struct ConditionalMemberConstraints {
    template <class T>
#ifndef DISABLED
        // Keep the constraint with the template header.
        requires Strong<T> && Basic<T>
#endif
    static T Build(T value) { return value; }

    template <class T>
#if CONSTRAINTS
#if EXPRESSIONS
        requires requires(T value) {
            value.Method();
        }
#else
        requires Basic<T>
#endif
#endif
    struct Nested {
        T value;
    };

    template <class T>
#if CONSTRAINTS
        requires Basic<T>
#endif
    using Pointer = T*;

    int next;
};

template <class T>
#if FIRST
    requires Strong<T>
#endif
template <class U>
#if SECOND
    requires Basic<U>
#endif
void Outer<T>::Apply(U value) { Use(value); }

void GuardedIfConstexpr() {
    if
#if CONSTEXPR
    constexpr
#endif
    /* keep condition */ (true) {
        First();
    } else {
        Second();
    }
    if
#ifdef CONSTEXPR
#if NESTED
    constexpr
#else
    constexpr
#endif
#elif FALLBACK
    constexpr
#endif
    (false) {
        First();
    } else if (true) {
        Second();
    }
}

void GuardedCaptures(int first, int second) {
    auto capture = [
#ifdef FIRST
        first,
#if SECOND
        second,
#endif
#elif SECOND
        second,
#endif
        value = MakeValue()
    ]() {
        return value;
    };
    auto withDefault = [
        &,
#if FIRST
        copy = first,
#else
        copy = second,
#endif
        value = MakeValue()
    ]() {
        return value + copy;
    };
    auto onlyConditional = [
#if FIRST
        first
#else
        second
#endif
    ]() {
        Run();
    };
}

class AnnotatedConditionalConstructor {
    int value = 0;

public:
    AnnotatedConditionalConstructor() ANNOTATION
#ifdef FEATURE
        : value()
#endif
    {}
    int Read() ANNOTATION
#if FEATURE
    noexcept
#endif
    {
        return value;
    }
};

template <class T>
inline T
#if MODIFIERS
constexpr
#endif
Ceil(T x, T y) noexcept {
    return x / y + (x % y != 0);
}
void Modifiers() {
    int
#ifdef MODIFIERS
#if NESTED
    const
#else
    constexpr
#endif
#elif FALLBACK
    const
#endif
    value = 3;
    (void)value;
}
int ParameterModifier(
    int
#if MODIFIERS
    const
#endif
    value
) {
    return value;
}

struct MemberModifiers {
    int
#if MODIFIERS
    static constexpr
#else
    const
#endif
    value = 3;
};

int ConditionalElseContinuation(int mode) {
    if (mode == 0) {
        return 0;
    }
#ifdef MORE
    else if (mode == 1) {
        return 1;
    }
#endif
    else if (mode == 2) {
        return 2;
    }
#if EXTRA
#if NESTED
    else if (mode == 3) {
        return 3;
    }
#elif FALLBACK
    else if (mode == 4) {
        return 4;
    }
#endif
#else
    else if (mode == 5) {
        return 5;
    }
#endif
    else {
        return -1;
    }
}

int NestedConditionalElse(bool outer, bool first, bool second) {
    if (outer) {
        if (first) {
            return 1;
        }
#ifdef MORE
        else if (second) {
            return 2;
        }
#endif
        else {
            return 3;
        }
    } else {
        return 4;
    }
}

int SelectedIfPrefix(int value) {
#if FIRST
    int limit = 2;
    if (value < limit) {
#elif SECOND
    if (auto condition = value > 2; condition) {
#else
#if NESTED
    if (value == 1) {
#else
    if (value == 0) {
#endif
#endif
        return 1;
    } else {
        return 2;
    }
}
int SelectedIfLambda(int value) {
#if FIRST
    if ([](int x) { return x > 2; }(value)) {
#else
    if (value) {
#endif
        return 1;
    }
    return 2;
}
int NestedSelectedIf(bool outer, bool first, bool second) {
    if (outer) {
#ifdef FIRST
        if (first) {
#else
        if (second) {
#endif
            return 1;
        } else {
            return 2;
        }
    } else {
        return 3;
    }
}

void PreprocessorSelectedBracedIf(Connection* conn, std::string& status) {
#if FORMAT_USERVER_NEW_MONGO
    if (HasReadableServer(conn)) {
#else
    if (HasReadableServer(const_cast<Connection*>(conn))) {
#endif
        status.append("Secondary AVAILABLE");
    } else {
        status.append("Secondary UNAVAILABLE");
    }
}

int SelectedForPrefix(int limit) {
    int total = 0;
#if FIRST
    if (limit < 0) {
        return -1;
    }
    for (int index = 0; index < limit; ++index) {
#elif SECOND
    for (int index : {1, 2, 3}) {
#else
#if NESTED
    for (int index = limit; index > 0; --index) {
#else
    for (int index = 0; index < 2; ++index) {
#endif
#endif
        total += index;
    }
    return total;
}
int NestedSelectedFor(bool ready) {
    int total = 0;
    if (ready) {
#ifdef FIRST
        for (int index = 0; index < 2; ++index) {
#else
        for (int index : {2, 3}) {
#endif
            total += index;
        }
    } else {
        return -1;
    }
    return total;
}

void SelectedForEach(Items items) {
#if MANAGED
    for each (auto item in items) {
#else
    for (auto item : items) {
#endif
        Save(item);
    }
}

void ConditionalStringComma() {
    Call(
        "prefix"
#if FEATURE
        "first",
#else
        "second",
#endif
        Next()
    );
    Call(
        "common"
#ifdef OUTER
#ifdef INNER
        "nested",
#else
        "outer",
#endif
#else
        "fallback",
#endif
        Next()
    );
}

void ConditionalExpressionArguments() {
    Consume(
        Read().Value() + 1
#if FEATURE
        , First(),
        Second()
#endif
        , Last()
    );
}

int GuardedElse(int value) {
    int result = 0;
#if FIRST
    if (value == 1) {
        result = 1;
    } else
#endif
    {
        result += 10;
    }
    return result;
}
int GuardedElseChain(int value) {
    int result = 0;
#if FIRST
    const int selected = value;
    if (selected == 1) {
        result = 1;
    } else if (selected == 2) {
        result = 2;
    } else
#elif SECOND
    if (value == 3) {
        result = 3;
    } else
#else
#ifdef THIRD
    if (value == 4) {
        result = 4;
    } else
#else
    if (value == 5) {
        result = 5;
    } else
#endif
#endif
    {
        result += 10;
    }
    return result;
}
int NestedGuardedElse(int value) {
    int result = 0;
    if (value >= 0) {
#if FIRST
        if (value == 1) {
            result = 1;
        } else
#endif
        {
            if (value == 2) {
                result = 2;
            } else {
                result = 3;
            }
        }
    } else {
        result = 4;
    }
    return result;
}

int ConditionalMemberChain(Chain& builder) {
    return builder.Arg(1)
#if FEATURE
        // Adjust the selected argument.
        .Flags(2)
#endif
        .Build();
}
int NestedConditionalMemberChain(Chain& builder) {
    return builder
#if FIRST
        .Flags(3)[1]
#elif SECOND
#ifdef THIRD
        .Next()
        ->Extra<int>(4)
#else
        .Extra<int>(5)
#endif
#else
        .Flags(6)
#endif
        .Build();
}
int RepeatedConditionalMemberChain(Chain& builder) {
    return builder.Arg(1)
#if FIRST
        .Flags(2)
#endif
#if SECOND
        .Extra(3)
#endif
        .Build();
}
bool NegatedConditionalMember(Chain& builder) {
    return !builder
#if FEATURE
        .Build()
#else
        .Ready()
#endif
    ;
}

#ifdef __cplusplus
namespace Outer {

extern "C" {
#endif

int ReadValue() { return 3; }

#ifdef __cplusplus
}

}
#endif

#if FIRST
namespace Selected {

#if SECOND
inline namespace Version {
#endif

extern "C" {
#elif SECOND
namespace Other {
#else
namespace Fallback {
#endif

int SelectedValue() { return 7; }

#if FIRST
}

#if SECOND
}
#endif

}
#else
}
#endif

namespace Enclosing {

#ifdef FEATURE
namespace [[deprecated]] Old {

namespace Nested {
#endif

int NestedValue() { return 9; }

#ifdef FEATURE
}

}
#endif

}

// Grouping separators belong outside guards, including consecutive nested guards.
#if CPP
#if VERSIONED
namespace GuardedVersion {
#endif
#elif LEGACY
#if VERSIONED
namespace LegacyVersion {
#endif
#else
// No version namespace.
#endif

int VersionedValue();

#if CPP
#if VERSIONED
}  // GuardedVersion
#endif
#elif LEGACY
#if VERSIONED
}  // LegacyVersion
#endif
#else
// No version namespace.
#endif

#if CPP  // linkage guard
extern "C" {  // linkage opener
// Opening guard comment.
#endif  // linkage guard end

// Shared declaration comment.
int CommentedLinkage();

#if CPP  // closing guard
// Closing guard comment.
}  // linkage close
#endif

// Complete scopes retain their internal separators inside a whole-item guard.
#if COMPLETE_SCOPE
namespace CompleteScope {

extern "C" {

int CompleteLinkage();

}

}
#endif

// A guard that also contains declarations is not just a grouping delimiter.
#if API
#if CPP
namespace OptionalApi {
#endif

int OptionalValue();

#if CPP
}
#endif
#endif

// A conditional after a selected if body may be a sibling or its guarded else.
int SelectedIfThenConditional(bool first, bool second) {
    int value = 0;
#if FIRST
    if (first) {
#else
    if (second) {
#endif
        ++value;
    }
#if EXTRA
    value += 10;
#else
    value += 20;
#endif
    return value;
}

int SelectedIfWithGuardedElse(bool first, bool second) {
    int value = 0;
#if FIRST
    if (first) {
#else
    if (second) {
#endif
        value = 1;
    }
#if EXTRA
    else {
        value = 10;
    }
#endif
    return value;
}

// An ordinary else still binds to the nearest selected if.
int NestedSelectedIf(bool outer, bool first, bool second) {
    int value = 0;
    if (outer) {
#if FIRST
        if (first) {
#else
        if (second) {
#endif
            value = 1;
        } else {
            value = 10;
        }
    }
    return value;
}

// Alternative branches close the same shared block before their following statements.
int ConditionalClose(bool active) {
    int value = 0;
    if (active) {
#if FIRST
        value = 1;
    }
    value += 10;
#else
        value = 2;
    }
    value += 20;
#endif
    return value;
}

int NestedConditionalClose(bool active) {
    int value = 0;
    if (active) {
#if FIRST
#if EXTRA
        value = 1;
    }
    value += 10;
#else
        value = 2;
    }
    value += 20;
#endif
#else
        value = 3;
    }
    value += 30;
#endif
    return value;
}

int SelectedHeaderClose(bool first, bool second) {
    int value = 0;
#if FIRST
    if (first) {
#else
    if (second) {
#endif
#if EXTRA
        value = 1;
    }
#else
        value = 2;
    }
#endif
    return value;
}

int SwitchClose(int key) {
    int value = 0;
    switch (key) {
        case 0:
            value = 1;
            break;
#if FIRST
        default:
            value = 2;
            break;
    }
#else
        default:
            value = 3;
            break;
    }
#endif
    return value;
}

int FunctionClose() {
#if FIRST
    return 1;
}
#else
    return 2;
}
#endif

int ConditionalLambdaClose() {
    auto selected = [] {
#if FIRST
        return 1;
    }  // first lambda ending
#elif EXTRA
        return 2;
    }  // second lambda ending
#else
        return 3;
    }
#endif
    ;
    return selected();
}

void ConditionalCloseWithIncludes(bool active) {
    if (active) {
#if FIRST
#include "selected_body.inc"
    }
#else
#include "fallback_body.inc"
    }
#endif
}

int ConditionalElseScope(bool first, bool second) {
    int value = 0;
    if (first) {
        value = 100;
    } else {
        if (second) {
#if FIRST
            value = 1;
        }
        value += 10;
#else
            value = 2;
        }
        value += 20;
#endif
    }
    return value;
}

int ConditionalOuterWithoutFollowingItems(bool first, bool second) {
    int value = 0;
    if (first) {
        if (second) {
#if FIRST
            value = 1;
        }
#else
            value = 2;
        }
#endif
    }
    return value;
}

// Conditional try scopes preserve their handlers and following statements.
int GuardedTry(bool fail) {
    int value = 0;
#if FIRST
    try {
#endif
        if (fail) {
            throw 7;
        }
        value = 1;
#if FIRST
    } catch (int) {
        value = 2;
    }
#endif
    return value;
}

int NestedTryEnd(bool fail) {
    int value = 0;
    try {
        if (fail) {
            throw 7;
        }
#if FIRST
#if EXTRA
        value = 1;
    } catch (int) {
        value = 2;
    }
    value += 10;
#else
        value = 2;
    } catch (int) {
        value = 4;
    }
    value += 20;
#endif
#else
        value = 3;
    } catch (int) {
        value = 6;
    }
    value += 30;
#endif
    return value;
}

int SelectedTryPrefix(bool fail) {
    int value = 0;
#if FIRST
    try {
#else
    try {
#endif
        if (fail) {
            throw 7;
        }
        value = 1;
    } catch (int) {
        value = 2;
    }
    return value;
}

int ConditionalTryInIf(bool active, bool fail) {
    int value = 0;
    if (active) {
        try {
            if (fail) {
                throw 7;
            }
#if FIRST
            value = 1;
        } catch (int) {
            value = 2;
        }
#else
            value = 3;
        } catch (int) {
            value = 4;
        }
#endif
    } else {
        value = -1;
    }
    return value;
}

struct ConditionalTryObject {
    int value;

    ConditionalTryObject(bool fail) try : value(1) {
        if (fail) {
            throw 7;
        }
#if FIRST
        value = 2;
    } catch (int) {
        throw;
    }
#else
        value = 3;
    } catch (int) {
        throw;
    }
#endif
};

// A declaration macro before a conditional is not an incomplete function header.
#define DEFINE_DYNAMIC_ENTRY(name) int name;
DEFINE_DYNAMIC_ENTRY(firstEntry)
#if FIRST
int SelectedFunction();
#else
int OtherFunction();
#endif
DEFINE_DYNAMIC_ENTRY(secondEntry)

int ExhaustiveSelectedTryInIf(bool active, bool fail) {
    int value = 0;
    if (active) {
#if FIRST
        try {
#else
        try {
#endif
            if (fail) {
                throw 7;
            }
            value = 1;
#if EXTRA
        } catch (int) {
            value = 2;
        }
#else
        } catch (int) {
            value = 3;
        }
#endif
    } else {
        value = -1;
    }
    return value;
}

// Aliased statement alternatives must not remove anonymous statement-argument productions.
#define EXECUTE_STATEMENT_BODY(body) body
void AssignmentStatementArgument(int& value) { EXECUTE_STATEMENT_BODY(value = 42;); }

// Conditional do-loop endings keep their while condition with the shared body.
int ConditionalDoEnd(bool active) {
    int value = 0;
    if (active) {
        do {
            ++value;
#if FIRST
#if EXTRA
            value += 1;
        } while (value < 3);
#else
        } while (value < 2);
#endif
#elif EXTRA
            value += 2;
        } while (false);
#else
        } while (value < 4);
#endif
    } else {
        value = -1;
    }
    return value;
}

int ConditionalDoFollowing() {
    int value = 0;
    do {
        ++value;
#if FIRST
    } while (value < 2);
    value += 10;
#else
    } while (value < 3);
    value += 20;
#endif
    return value;
}

// Guarded if/else chains may include the opening brace of their shared final body.
int SelectedBracedElse(bool choice) {
    int result = 0;
#if FIRST
    if (choice) {
        result = 1;
    } else {
#endif
        result = 2;
#if FIRST
    }
#endif
    return result;
}

int SelectedBracedElseAlternatives(bool outer, bool choice) {
    int result = 0;
    if (outer) {
#if FIRST
#if EXTRA
        if (choice) {
            result = 1;
        } else {
#else
        if (choice) {
            result = 2;
        } else {
#endif
#elif EXTRA
        if (choice) {
            result = 3;
        } else {
#else
        if (choice) {
            result = 4;
        } else {
#endif
            result = 5;
        }
    } else {
        result = -1;
    }
    return result;
}

// Conditional initializer branches may finish the statement and contain following source items.
int ConditionalInitializerItems(bool choice) {
    int total = 0;
    int value =
#if FIRST
#if EXTRA
        1;
    if (choice) {
        total += 10;
    }
#else
        2;
#endif
    if (choice) {
        total += 100;
    }
#elif EXTRA
        3;
    total += 20;
#else
        4;
#endif
    value =
#if EXTRA
        value + 1;
    total += 30;
#else
        value + 2;
    if (choice) {
        total += 40;
    }
#endif
    return value + total;
}

int ConditionalInitializerBody(bool active) {
    int value = 0;
    if (active) {
        value =
#if FIRST
            1;
#else
            2;
#endif
    } else {
        value = -1;
    }
    return value;
}

// Conditional if endings retain a complete else clause and any following source items.
int GuardedIfEnd(bool choice) {
    int value = 0;
#if FIRST
    if (choice) {
#endif
        value = 1;
#if FIRST
    } else {
        value = 2;
    }
#endif
    return value;
}

int NestedIfEnd(bool outer, bool choice, bool other) {
    int value = 0;
    if (outer) {
        if (choice) {
#if FIRST
#if EXTRA
            value = 1;
        } else if (other) {
            value = 2;
        } else {
            value = 3;
        }
#else
            value = 4;
        } else {
            value = 5;
        }
#endif
#else
            value = 6;
        } else {
            value = 7;
        }
#endif
    } else {
        value = -1;
    }
    return value;
}

int IfEndFollowing(bool choice) {
    int value = 0;
    if (choice) {
        value = 1;
#if FIRST
    } else {
        value = 2;
    }
    value += 10;
#else
    } else {
        value = 3;
    }
    value += 20;
#endif
    return value;
}

// Conditional branch transitions may share the final body and closing brace.
int ConditionalIfChain(bool first, bool second, bool third) {
    int result = 0;
    if (first) {
        result = 1;
#if FIRST
#if EXTRA
    } else if (second) {
        result = 2;
    } else if (third) {
        result = 3;
#else
    } else if (third) {
        result = 4;
#endif
#elif EXTRA
    } else if (second || third) {
        result = 5;
#endif
    } else {
        result = 6;
    }
    return result;
}

int ConditionalElseSharedBody(bool active, bool choice) {
    int result = 0;
    if (active) {
        if (choice) {
            result = 1;
#if FIRST
        } else {
            result = 2;
#endif
            result += 10;
        }
    }
    return result;
}

int ConditionalElseIfOuter(bool active, bool choice, bool other) {
    int result = 0;
    if (active) {
        if (choice) {
            result = 1;
#if FIRST
        } else if (other) {
            result = 2;
#endif
        } else {
            result = 3;
        }
    } else {
        result = -1;
    }
    return result;
}

int ConditionalTransitionThenSharedElseIf(int value) {
    if (value == 0) {
        return 0;
#if FIRST
    } else if (value == 1) {
        return 1;
#endif
    } else if (value == 2) {
        return 2;
    }
    return 3;
}

int First(int value) { return value + 1; }
int Second(int value) { return value + 2; }
int Sum(int a, int b) { return a + b; }
int CallPrefix(int value) {
    return 10 *
#if FIRST
#if EXTRA
        First(
#else
        Second(
#endif
#else
        First(
#endif
            value
        );
}
int NestedCallPrefix(int value) {
    return Sum(
#if FIRST
        First(  // selected callee
#elif EXTRA
        (Second)(
#else
        Second(
#endif
            value
        ),
        2
    );
}
int LambdaCallPrefix() {
    return
#if FIRST
        [] { return 1; }(
#else
        [] { return 2; }(
#endif
        );
}
int CompleteConditionalCalls(int value) {
    return
#if FIRST
        First(value)
#else
        Second(value)
#endif
    ;
}

void Observe(int a, int& b) { b += a; }
int CompleteCallStatements(int value) {
#if FIRST
    Observe(/* nested complete call */ First(value), value);
#else
    (void)value;
#endif
    return value;
}

#if FIRST
const int values[3] = {  // chosen extent
#elif EXTRA
const int values[4] = {
#else
const int values[5] = {
#endif
    1,
#if EXTRA
    2,
#else
    4,
#endif
    3
};

struct SelectedMembers {
#if FIRST
    int data[3]{
#else
    int data[4] = {
#endif
        1,
        2,
        3
    };
};

int SelectedLocal() {
#if FIRST
#if EXTRA
    const int* pointers[2] = {
#else
    const int* pointers[3]{
#endif
#else
    const int* pointers[4] = {
#endif
        &values[0],
        &values[1]
    };
    return *pointers[1];
}

#if FIRST
const int first = 1, selected[3] = {
#else
const int first = 2, selected[4] = {
#endif
    first,
    2,
    3
}, last = 4;

// Conditional branches preserve authored blank lines after their directive headers.
namespace ConditionalBranchBlankLines {

#if FIRST

bool IsEnabled() noexcept { return true; }
#elif SECOND  // alternate platform

bool IsEnabled() noexcept { return true; }
#else  // _unix_ && ! _darwin_

bool IsEnabled() noexcept { return false; }
#endif

void RunBranch() {
#if FIRST  // primary

    Run();
#else

    Fallback();
#endif
}

struct SelectedFields {
#ifdef FEATURE

    int primary;
#elifdef OTHER

    int alternate;
#elifndef DISABLED  // another alternative

    int fallback;
#else /* final alternative */

    int last;
#endif
};

#ifndef DISABLED

#if NESTED

// This comment belongs to the declaration.
int nested;
#else

int unnested;
#endif

#endif

int values[] = {
    0,
#if FIRST

    1,
#else  // alternate item

    2,
#endif
    3
};

void UnconditionalBody() { Run(); }

}

// Preprocessor comments preserve their contents in every directive path.
#if A
#else  // left  right
#endif
#if A  // first  branch
#elif B /* second  branch */
#else /* fallback  branch */  // last  branch
#endif  // final  comment
#ifdef FLAG  // guarded  branch
#endif /* closing  guard */
#ifndef FLAG /* inverse  guard */
#else  // an unmatched "  quote
#endif  // an unmatched '  quote
#pragma message("https://host  path")  // pragma  comment
#undef UNUSED  // undef  comment
#define RAW_COMMENT ) /* raw  block */ token  // raw  tail
#define RAW_COMMENT_QUOTES ) /* a'  b  c */ token  // trailing  comment
#define RAW_COMMENT_SLASHES ) /* slash //  inside */ token  // trailing  comment

const char* first = "prefix "
#ifdef MODE
    "one";
#else
    "two";
#endif

const char* second = "first " "second "
#if MODE
    "one";
#elif OTHER
    "two";
#else
    "three";
#endif

void Assign() {
    text = "prefix "
#if MODE
        "one";
#else
        "two";
#endif
}
const char* Return() {
    return "prefix "
#if MODE
        "one";
#else
        "two";
#endif
}

const char* nested = "outer "
#if MODE
    "inner "
#if OTHER
    "one";
#else
    "two";
#endif
#else
    "three";
#endif

const char* WithoutPrefix() {
    return
#if MODE
        "one";
#else
        "two";
#endif
}
Task ConditionalCoroutine() {
    co_yield "yield "
#if MODE
        "one";
#else
        "two";
#endif
    co_return "return "
#if MODE
        "one";
#else
        "two";
#endif
}
const char* ConditionalReturnBody(bool ready) {
    if (ready) {
        return "body "
#if MODE
            "one";
#else
            "two";
#endif
    }
    return nullptr;
}

void ConditionalStatementPrefixes() {
#if MODE
    FORMAT_STATEMENT_PREFIX_RAW(omp parallel reduction(+:sum))
#endif
    for (int i = 0; i < count; ++i) {
        Sum(i);
    }
    if (ready) {
#if MODE
        FORMAT_STATEMENT_PREFIX_RAW(omp single)
#else
        FORMAT_STATEMENT_PREFIX_LOOP(items)
#endif
        Run();
    } else {
        Skip();
    }
#if MODE
    FORMAT_STATEMENT_PREFIX_RAW(omp parallel)
#if OTHER
    FORMAT_STATEMENT_PREFIX_RAW(omp single)
#endif
#elif OTHER
    FORMAT_STATEMENT_PREFIX_LOOP(items)
#else
    // No prefix is needed.
#endif
    {
        Process();
    }
    if (ready) {
#if MODE
        FORMAT_STATEMENT_PREFIX_RAW(omp parallel)
#endif
        FORMAT_STATEMENT_PREFIX_LOOP(items) {
            Run();
        }
    } else {
        Skip();
    }
}

void SelectedHeadersWithItems() {
#if MODE
    Before();
    if (first)
#endif
    {
        Run();
    }
#if MODE
    Before();
    if (first)
#elif OTHER
    Before();
    if (second)
#else
    if (third)
#endif
    {
        Run();
    }
#if MODE
    Before();
#if OTHER
    if (first)
#else
    if (second)
#endif
#else
    Before();
    if (third)
#endif
    {
        Run();
    }
}

void ProtectedSelectedHeaders() {
    if (first) {
        Run();
    } else {
#if MODE
        Before();
        if (second)
#else
        if (third)
#endif
        {
            Run();
        }
    }
}

void PreprocessorSelectedIfHeader(Connection* conn) {
#if FORMAT_USERVER_PIPELINE_STATUS
    if (conn->pipelineStatus == kPipelineOff)
#else
    if (Flush(conn) < 0)
#endif
    {
        goto sendFailed;
    }
    sendFailed:;
}

constexpr int A = 1, B = 2, C = 4, D = 8;

int Suffix() {
    return A | B
#if MODE
        | C
#elif OTHER
        | D
#endif
    ;
}
int Prefix() {
    return
#if MODE
        A | B |
#elif OTHER
        C |
#endif
        D;
}
int Middle() {
    return A |
#if MODE
        B | C |
#endif
        D;
}
bool Logical(int value) {
    return value == A ||
#if MODE
        value == B || value == C ||
#endif
        value == D;
}
int Nested() {
    return A
#if MODE
        | B
#if OTHER
        | C
#endif
#endif
    ;
}
int OptionalPrefix() {
    return
#if MODE
        A |
#endif
#if OTHER
        B |
#endif
        D;
}

int ArithmeticLinks(int a, int b, int c) {
    return a
#if MODE
        + b * c
#elif OTHER
        - b
#else
        + c
#endif
    ;
}
bool AlternateLinks(bool a, bool b, bool c) {
    return a
#if MODE
        and b
#else
        or c
#endif
    ;
}
int NestedPrefix() {
    return
#ifdef FEATURE
#if OTHER
        A | B |
#else
        C |
#endif
#elif MODE
#endif
        D;
}
int CommentedLinks() {
    return A |
#if MODE
        // First flags.
        B |  // Include another flag.
            C |
#endif
        D;
}
int AcceptFlags(int flags) { return flags; }
int ArgumentLinks() {
    return AcceptFlags(
#ifdef FEATURE
        A | B |
#else
        C |
#endif
        D
    );
}

int EmptyFirstPrefix() {
    return
#if MODE
#elif OTHER
        A |
#else
        B |
#endif
        C;
}
int EmptyBranches() {
    return
#if MODE
#else
#endif
        D;
}

#define WITH_BASE_FRAGMENT(prefix) (prefix 8)
int PartialArgument() {
    return WITH_BASE_FRAGMENT(
#if MODE
        A | B |
#endif
    );
}

void ExpressionFragment() {
    constexpr int kOptmask = ARES_OPT_FLAGS |
        ARES_OPT_TIMEOUTMS |
        ARES_OPT_TRIES |
        ARES_OPT_DOMAINS |
#if ARES_VERSION < 0x011400
        ARES_OPT_SOCK_STATE_CB |
#endif
        ARES_OPT_LOOKUPS;
}

void ConditionalArgumentExpressionFragment() {
    Open(
#ifdef FORMAT_USERVER_FLAG_A
        kFlagA |
#endif
#ifdef FORMAT_USERVER_FLAG_B
        kFlagB |
#endif
        kBaseFlag
    );
}

void SharedFragmentAssignments(int& value) {
    value = A |
#if MODE
        B |
#endif
        // Shared flags.
        C |
#if OTHER
        D |
#endif
        ~A;
    const int flags =
#if MODE
        A |
#else
        B |
#endif
        (C | D);
    Use(value, flags);
}

int SharedFragmentArguments() {
    return CombineFlags(
        A |
#if MODE
            B |
#endif
            D,
        C
    );
}

// Constructor initializer branches compose across alternatives and nested groups.
struct SelectedConstructorMembers {
    SelectedConstructorMembers(int value) :
        first(value)
#ifdef PLATFORM
        , second(value),
        third(value)
#elif OTHER_PLATFORM
#if NESTED
        , second(1)
#else
        , second(2)
#endif
        , third(value)
#else
        , second(0),
        third(0)
#endif
        , last(value) {}

    SelectedConstructorMembers() :
#if PRIMARY
        first(1),
#ifdef NESTED
        second(2),
        third(3),
#elif OTHER
        second(4),
        third(5),
#else
        second(6),
        third(7),
#endif
#elif SECONDARY
        first(8),
        second(9),
        third(10),
#else
        first(0),
        second(0),
        third(0),
#endif
        last(0) {}

    SelectedConstructorMembers(bool enabled) :
        first(0)
#if OPTIONAL
#if NESTED
        , second(1)
#elif OTHER
        , second(2)
#else
#endif
#else
#endif
        , last(enabled) {}
};

// Stream links support nested alternatives and branches that contribute no links.
void ConditionalStreamAlternatives() {
    stream
        << first
#if PRIMARY
        << Select(a, b)
#elif SECONDARY
#ifdef INNER
        << second
#elif ANOTHER
        << third
#else
#endif
#else
        << fallback
#endif
        << last;
    stream
        >> first
#ifndef PLATFORM
        >> second
#elif OTHER
        >> third
#else
        >> last
#endif
    ;
}

// Conditional plain blocks retain branch-local items and recurse through blocks.
void ConditionalPlainBlocks() {
#ifndef PLATFORM
    Prepare();
    {
#endif
        Work();
#ifndef PLATFORM
        Finish();
    }
    AfterClose();
#endif
    After();
}

void ConditionalPlainBlockAlternatives() {
#if PRIMARY
    BeforeFirst();
#ifdef INNER
    {
#elif OTHER_INNER
    {
#else
    {
#endif
#elif SECONDARY
    BeforeSecond();
    {
#else
    {
#endif
        Work();
#if PRIMARY
#ifdef INNER
    }
#elif OTHER_INNER
    }
#else
    }
#endif
#elif SECONDARY
    }
#else
    }
#endif
    After();
}

void NestedConditionalPlainBlocks() {
#if OUTER
    {
#endif
        OuterWork();
#if INNER
        {
#endif
            InnerWork();
#if INNER
        }
#endif
        AfterInner();
#if OUTER
    }
#endif
    AfterOuter();
}

// Selected blocks remain ordinary statements inside function and lambda bodies.
int ConditionalFunctionBlock(int value) {
#if PRIMARY
    {
#else
    {
#endif
        return value;
    }
}

auto conditionalLambda = [](int value) {
#if PRIMARY
    {
#else
    {
#endif
        return value;
    }
};

void WrappedConditionalPlainBlock(bool outer, bool inner) {
    if (outer) {
        if (inner)
#if PRIMARY
        {
#else
        {
#endif
            Work();
#if PRIMARY
        }
#else
        }
#endif
    }
}

// A selected constructor fragment may own both boundary commas.
struct ConstructorBoundaryCommas {
    ConstructorBoundaryCommas(int value) :
        first(value)
#if PRIMARY
        , second(value),
#elif SECONDARY
#if INNER
        , second(1),
#else
        , second(2),
#endif
#else
        , second(0),
#endif
        last(value) {}
};

// Macro-defined functions can contain selected block statements.
SELECTED_MACRO_BODY(value) {
#if PRIMARY
    {
#else
    {
#endif
        Work();
    }
}

void ConditionalMacroPrefixedBlock() {
    FORMAT_STATEMENT_PREFIX_LOOP(items)
#if PRIMARY
    {
#elif SECONDARY
    {
#else
    {
#endif
        Work();
    }
}

// A class item call can precede a whole-item conditional as well.
class SelectedClassItems {
    ENTRY(One)
    ENTRY(Another)
#if A
    ENTRY(Two)
#endif
    ENTRY(Three)
};

// A following conditional can contain ordinary declarations with default arguments.
namespace ConditionalMacroDeclarations {

DECLARE_ITEM(One)
#ifdef A
int First();
Ptr Last(Ptr p, const std::string& s, const std::optional<std::string>& o = std::nullopt);
#endif

}
