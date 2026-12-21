#pragma once

// Golden fixture for userver formatting.
// Keep conditional preprocessor examples that patch whole declarations, statements, fields, methods,
// macros, includes, or comma-separated list items in format_ifdef_input.cpp and
// format_ifdef_output.cpp.
// The guarded extern "C" wrapper stays here because it is a namespace-like file-scope grouping form.
// Mirrors userver .clang-format include setting: IncludeBlocks: Preserve.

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

#define FORMAT_USERVER_DO_WHILE(flag) \
    do {                              \
        if (flag) break;              \
        UseFlag(flag);                \
    } while (false)
#define USERVER_IMPL_FORCE_INLINE __attribute__((always_inline)) inline
#define LOG_FORMAT_USERVER_LIMITED(logger, level, ...)     \
    if (const RateLimiter limiter{[]() -> RateLimitData& { \
            static RateLimitData data;                     \
            return data;                                   \
        }()};                                              \
        !limiter.ShouldLog())                              \
    {                                                      \
    } else                                                 \
        LOG_TO((logger), (level), __VA_ARGS__) << limiter
#define FORMAT_USERVER_COMPLEX_OPTION(FUNCTION_NAME, OPTION_TYPE) \
    inline void FUNCTION_NAME(OPTION_TYPE arg) { UseOption(arg, PP_STRINGIZE(FUNCTION_NAME)); }
#define FORMAT_USERVER_HASH_JOIN(FUNCTION_NAME) \
    private:                                    \
        inline void FUNCTION_NAME##_impl() {}   \
    public:                                     \
        static constexpr bool is_##FUNCTION_NAME##_available = true
#define FORMAT_USERVER_EXPECT_TRY(cmd)                 \
    try {                                              \
        cmd;                                           \
    } catch (const Error& error) {                     \
        EXPECT_EQ(error.Code(), ErrorCode::kExpected); \
    }
#define BENCHMARK_THREAD_ARGS ->Arg(2)->Arg(4)
#define IMPL_UTEST_FORMAT_USERVER(name)             \
    TestLauncher<::testing::Test>::RunTest<name>(); \
    struct FormatUserverForceSemicolon

BENCHMARK_CAPTURE(FormatterBenchmark, Mode, kValue) BENCHMARK_THREAD_ARGS;
BENCHMARK_INSTANTIATE_TEMPLATE_F(FormatterBenchmark, Value, int);
BENCHMARK_DEFINE_TEMPLATE_F(FormatterBenchmark, Value)(benchmark::State& state) { UseBenchmarkState(state); }
BENCHMARK_DEFINE_F(FormatterBenchmark, Inline)(benchmark::State& state) { UseBenchmarkState(state); }

#ifdef __cplusplus
extern "C" {
#endif

int FormatUserverExternCValue(int input);

#ifdef __cplusplus
}
#endif

namespace format_userver_fixture {

void __rseq_percpu * FormatUserverPerCpuIdentity(void __rseq_percpu * pointer) {
    void __rseq_percpu * result = (void __rseq_percpu *)pointer;
    return result;
}

template <typename Output>
USERVER_IMPL_FORCE_INLINE Output FormatUserverInline(Output output) { return output; }

template <typename Enum>
Flags<Enum> FormatUserverFlagsOr(Flags<Enum> lhs) { return Flags<Enum>{lhs} |= lhs; }

namespace macro_boundary_fixture {}

class MockMethodFixture {
public:
    using typename Base::GetFunc;
    MOCK_METHOD(void, PreSendMessage, (Context&, (const CompletionStatus&)), (const, override));
};

class MacroFieldDeclarationHost {
public:
#ifdef FORMAT_USERVER_WINDOWS
    MOCK_METHOD(int, CTNullary, (), (Calltype(STDMETHODCALLTYPE)));
#endif
    MOCK_METHOD(void, SetValue, (std::string_view, std::string&&), (override));
};

template <typename T>
class MacroMethodReturnFixture {
public:
    MOCK_METHOD(const T&, GetTop, (), (const));
    MOCK_METHOD(const T&, GetTopWithCallType, (), (Calltype(STDMETHODCALLTYPE), override, const));
};

class MacroSuffixConstructorFixture {
public:
    MacroSuffixConstructorFixture(MacroSuffixConstructorFixture&& other) RAPIDJSON_NOEXCEPT : value_(other.value_) {}

private:
    int value_ = 0;
};

UTEST_DEATH(FormatterMacroFixture, KeepsBody) { RunDeathTest(); }

UTEST_MT(FormatterMacroFixture, KeepsThreads, 2) { RunThreadedTest(); }

TYPED_UTEST_SUITE_P(FormatterTypedFixture);

TYPED_UTEST_P_MT(FormatterTypedFixture, KeepsTypedThreads, 2) { RunTypedThreadedTest<TypeParam>(); }

TYPED_UTEST_MT(FormatterTypedFixture, KeepsDirectTypedThreads, 2) { RunDirectTypedThreadedTest<TypeParam>(); }

INSTANTIATE_UTEST_SUITE_P(/* no prefix */, FormatterMacroFixture, testing::Values(true));

#define FORMAT_EMPTY_TEST(suite, name) void suite()
FORMAT_EMPTY_TEST(EmptyTestName, /* no name */) {}
FORMAT_EMPTY_TEST(EmptyTestNameWithoutComment, ) {}

FORMAT_API_(, /* empty */) void EmptyPrefix();
void EmptySuffix() FORMAT_USERVER_LIFETIME_BOUND(,, );

TEST_COMMAND(, );
TEST_COMMAND(,, );
TEST_COMMAND(/* first */, /* middle */, /* last */);
TEST_COMMAND(/* only */ /* more */);
TEST_COMMAND(, value,, other, );
TEST_COMMAND(
    value,  // empty final argument
);

void EmptyMacroArguments() {
    GTEST_DISABLE_DEPRECATED_PUSH_(, /* empty */)
    TEST_COMMAND(, TEST_COMMAND(value,, ), TEST_COMMAND(TEST_COMMAND(, )), );
    TEST_COMMAND(
        firstArgumentWithAnIntentionallyLongNameToForceWrapping,
        secondArgumentWithAnIntentionallyLongNameToForceWrapping,
        ,
    );
    UEXPECT_THROW(Work(), /* empty */, Error,, );
    UEXPECT_THROW(, Error);
    UASSERT_NO_THROW(/* empty */);
    UASSERT_NO_THROW(UEXPECT_THROW(, Error));
}

#define FORWARD_EMPTY_ARGUMENTS(value) TEST_COMMAND(value,, /* empty */)
#define NESTED_EMPTY_ARGUMENTS(value) TEST_COMMAND(, TEST_COMMAND(value,, ), TEST_COMMAND(TEST_COMMAND(, )), )

BENCHMARK_TEMPLATE(FormatterBenchmark, std::string)->Range(1, 8);

void DependentTemplateMemberCall(DependentStorage& storage) { storage.template Emplace(tag, MakeValue()); }

void GeneratedDependentTemplateMemberCall(Value value) {
    VariableTypeRaw res{
        .timeout_ms = value["timeout_ms"].template As<std::optional<USERVER_NAMESPACE::chaotic::WithType<
            USERVER_NAMESPACE::chaotic::Primitive<
                std::int64_t,
                USERVER_NAMESPACE::chaotic::Minimum<
                    ::dynamic_config::feature_flags::VariableTypeRaw::kTimeout_MsMinimum
                >
            >,
            std::chrono::milliseconds
        >>>(),
    };
}

void DecltypeBracedSentinel(Iterator it) {
    for (; it != decltype(it){}; ++it) {}
}

void MacroConcatenatedString() { throw Error("prefix " FORMAT_USERVER_VERSION " suffix"); }

void QualifiedTemplateCompoundLiteral(Token token, Writer& writer) {
    WriteToStream(
        fixture::chaotic::Primitive<std::string, fixture::chaotic::MinLength<128>, fixture::chaotic::MaxLength<128>>{
            *token
        },
        writer
    );
}

auto BracedLambdaCapture(std::vector<int> inputs, CaptureSettings settings) {
    return
        [inputs{std::move(inputs)}, settings{std::move(settings)}]() mutable { return inputs.size() + settings.count; };
}

FORMAT_USERVER_NODEBUG_FUNC inline decltype(auto) PrefixedInlineFunction(Function&& function) { return function(); }

class PrefixedAttributeMethodFixture {
public:
    template <typename T>
    FORMAT_USERVER_PROTECTED_ATTR bool Compare(T& value) noexcept { return value.Compare(); }
};

Metric* ContextualRefIdentifier(Storage& storage) {
    auto ref = storage.Find();
    if (ref) {
        return &ref->metric;
    }
    return nullptr;
}

extern template class ExplicitTemplateInstantiation<ExplicitOptions>;
template class ExplicitTemplateInstantiation<RuntimeOptions>;

struct MacroInitializerFixture {
    std::atomic_flag started FORMAT_USERVER_ATOMIC_INIT;
};

static const std::size_t gnu_attribute_value __attribute__((used)) = FormatterTraits::page_size();

void DeclarationMacroArgument(Source& source) {
    UEXPECT_THROW([[maybe_unused]] auto bytes_read = source.ReadSome(kBuffer, kDeadline), IoTimeout);
}

void SplitConstDeclarationMacroArgument(Source& source) {
    EXPECT_THROW(
        [[maybe_unused]] const auto bytes_read =
            source.ReadSome(kVeryLongBufferNameForFormatterFixture, kVeryLongDeadlineNameForFormatterFixture),
        IoTimeout
    );
}

void ThrowExpressionMacroArgument() { UEXPECT_THROW(throw ErrorType(), ErrorType); }

void PlainDeclarationMacroArgument() {
    UEXPECT_THROW(auto future = Client().SayHello(request), std::runtime_error);
    UEXPECT_NO_THROW(const auto stream = Client().ReadMany(request));
}

void DirectInitializedDeclarationMacroArgument() {
    UASSERT_NO_THROW(ydb::TopicWriter writer("test-writer", MakeWriterSettings(topic)));
    UASSERT_NO_THROW(ydb::TopicWriter braced_writer{"test-writer", MakeWriterSettings(topic)});
}

GTEST_DISABLE_DEPRECATED_PUSH_()
void DeprecatedCallSyntaxMacroLines() {
    GTEST_DISABLE_DEPRECATED_PUSH_(/* getenv: deprecated */)
    UseDeprecatedApi();
    GTEST_DISABLE_DEPRECATED_POP_()
}
GTEST_DISABLE_DEPRECATED_POP_()

void StreamedStatementArgumentMacro() {
    UEXPECT_NO_THROW(client = CreateClient()) << "Connect to in-memory database" << request_id;
}

void NestedStatementArgumentMacro() {
    EXPECT_NONFATAL_FAILURE(UEXPECT_NO_THROW(throw std::runtime_error("what")) << "Blah", "Blah");
}

void NestedOrdinaryCallStatementArgumentMacro() {
    EXPECT_FATAL_FAILURE(
        ASSERT_THAT(n, Gt(10)),
        "Value of: n\n"
            "Expected: is > 10\n"
            "  Actual: 5" +
            OfType("unsigned short")
    );
}

MATCHER_P(
    ParenthesizedConditionalDescription,
    rhs,
    (negation ? "is greater than " : "is less than or equal to ") + PrintToString(rhs)
) {
    return arg <= rhs;
}

void SameLineStatementArgumentMacros(bool enabled) {
    if (enabled) {
        EXPECT_THROW(ThrowNothing(), bool);
    }
    if (enabled) {
        EXPECT_NO_THROW(ThrowNothing());
    }
}

void NestedStatementSequenceMacro() {
    UEXPECT_NO_THROW(
        EXPECT_NO_THROW(first());
        EXPECT_NO_THROW(second())
    );
}

void StatementSequenceMacroArgument() {
    UEXPECT_THROW(
        crypto::SslCtx context = MakeContext();
        static_cast<void>(UseContext(context)),
        IoException
    );
}

Value ConditionalThrowExpression(bool enabled) { return enabled ? throw ErrorType() : Value{}; }

void ThrowFoldExpression(ErrorContext context, std::size_t processed_bytes) {
    throw (IoCancelled(/*bytes_transferred =*/ processed_bytes) << ... << context);
}

void QualifiedOperatorCall(Task& task) { task.TaskBase::operator=(Task{}); }

void CapitalizedHelperCall() { SetHttpProxy(target, channel_args, factory.GetAuthType(), proxy_address); }

DateParts OperatorConversionCall(DatePartsParts ymd) {
    return {ymd.year().operator int(), ymd.month().operator unsigned int()};
}

template <typename T>
concept HasNonEmptyName = requires {
    requires !std::string_view{T::kName}.empty();
};

template <typename T>
struct DetectedBufferCategory : decltype(DetectBufferCategory<T>()) {};

template <
    typename RedisRequestType,
    typename... Args,
    typename M = RedisRequestType (storages::redis::Client::*)(Args..., const redis::CommandControl&)
>
HedgedRedisRequest<RedisRequestType> MakeHedgedRedisRequestAsync(M method, Args... args);

template <typename StringViews, typename DistanceFunc = std::size_t (*)(std::string_view, std::string_view)>
std::optional<std::string_view> GetNearestString(const StringViews& strings, DistanceFunc distance_func);

template <typename StorageTag>
void TemplateVariableAssignment(std::size_t alignment) {
    data_offset<StorageTag> += (alignment - (data_offset<StorageTag> % alignment)) % alignment;
    count<StorageTag>++;
}

class DeletedConversionOperator {
public:
    /*implicit*/ operator bool() const = delete;
};

void MacroCompoundArgument() {
    UEXPECT_THROW_MSG(
        {
            GetConn()->SetParameter("invalid", "parameter", Scope::kSession);
            auto res = GetConn()->Execute("select 1");
        },
        pg::AccessRuleViolation,
        "invalid parameter"
    );
    UEXPECT_NO_THROW({
        const auto result = coll.Distinct("type", mongo::options::Comment("test distinct operation"));
        EXPECT_EQ(2, result.size());
    });
}

void MacroTypedDeclarationArgument(Pool& pool) {
    UEXPECT_THROW(const pg::detail::ConnectionPtr conn2 = pool.Acquire(MakeDeadline()), pg::PoolError);
    ASSERT_THROW([[maybe_unused]] auto foo = value.foo(), proto_structs::OneofAccessError);
}

void MacroTrailingCommaArgument() {
    TEST_COMMAND("assert_matches('(running.*){1,4}', tasks_list_output)\n", test_in_coredump = True, );
}

LockedChannelProxy<AMQP::Channel> GetChannel(engine::Deadline deadline) { return DoGetChannel(channel, deadline); }

LockedChannelProxy<AmqpConnection::ReliableChannel> GetReliableChannel(engine::Deadline deadline) {
    return DoGetChannel(*reliable, deadline);
}

PostgresChaosProxy::PostgresChaosProxy(engine::TaskProcessor& task_processor) :
    task_processor_(task_processor), task_storage_() {}

PostgresChaosProxy::~PostgresChaosProxy() {}

ATTRIBUTE_NO_SANITIZE_UNDEFINED std::size_t AttributePrefixedFunction(const BoundsBlock& block, float value) noexcept {
    return block.Find(value);
}

template <typename T>
USERVER_IMPL_NODEBUG T NodebugPrefixedTemplate() { return T{}; }

template <IsRange T>
using IteratorType USERVER_IMPL_NODEBUG = decltype(begin(std::declval<T&>()));

template <class... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};

FORMAT_USERVER_ALWAYS_INLINE_SIMD std::size_t PrefixMacroFunction(const BoundsBlock& block, float value) noexcept {
    return block.Find(value);
}

Value DependentTypenameBraced(Payload payload) { return typename Value::Builder{payload.value}.ExtractValue(); }

Value DependentTypenameCall(Item item) { return typename Value::Builder(T{item}); }

auto DecltypeValueInitialization(Func& func) { return decltype(func())(); }

using MemberFunctionPointerArray = std::array<void (FieldSubparser::*)(), Count>;

using GenericPrepareUnaryCall =
    std::unique_ptr<grpc::ClientAsyncResponseReader<grpc::ByteBuffer>> (grpc::GenericStub::*)(
        grpc::ClientContext*, const grpc::string&
    );

using AuthCheckerFactoryFactory = utils::UniqueRef<AuthCheckerFactoryBase> (*)(const components::ComponentContext&);

PrepareUnaryCallProxy(GenericPrepareUnaryCall, const grpc::string&) ->
    PrepareUnaryCallProxy<grpc::GenericStub, grpc::ByteBuffer, grpc::ByteBuffer>;

Data& operator*() & FORMAT_USERVER_LIFETIME_BOUND { return data_; }

using std::chrono::duration, std::chrono::nanoseconds;

enum class [[nodiscard]] FormatStatus : bool {
    kNo = false,
    kYes = true
};

enum CurlNamespaceStatus {
    kOptional = CURL_FORMAT_USERVER_NAMESPACE kOptionalValue
};

void Consumer::RunConsuming(ConsumerScope::Callback callback) {
    consumer_ = std::make_unique<ConsumerImpl>(name_, conf_, topics_, execution_params_, rebalance_callback_, stats_);
    consumer_->StartConsuming();

    LOG_INFO("Started messages polling");

    while (!engine::current_task::ShouldCancel()) {
        auto polled_messages = consumer_->PollBatch(
            execution_params_.max_batch_size, engine::Deadline::FromDuration(execution_params_.poll_timeout)
        );

        if (engine::current_task::ShouldCancel()) {
            LOG_DEBUG("Stopping consuming because of cancel");
            break;
        }
        if (polled_messages.empty()) {
            continue;
        }
        const engine::TaskCancellationBlocker cancelation_blocker;

        TESTPOINT(fmt::format("tp_{}_polled", name_), {});

        auto batch_processing_task =
            utils::Async(main_task_processor_, "messages_processing", callback, utils::span{polled_messages});
        const utils::ScopeGuard
            callback_duration_notifier{CreateDurationNotifier(execution_params_.max_callback_duration)};

        try {
            batch_processing_task.Get();

            consumer_->AccountMessageBatchProcessingSucceeded(polled_messages);
            TESTPOINT(fmt::format("tp_{}", name_), {});
        } catch (const std::exception& e) {
            LOG_ERROR("Messages processing failed in consumer into client callback: {}", e.what());
            consumer_->AccountMessageBatchProcessingFailed(polled_messages);

            using Key = std::pair<utils::zstring_view, std::uint32_t>;
            std::map<Key, std::uint64_t> min_offset_by_partition;
            for (const auto& msg : polled_messages) {
                Key key{msg.GetTopic(), static_cast<std::uint32_t>(msg.GetPartition())};
                const auto offset = static_cast<std::uint64_t>(msg.GetOffset());
                auto it = min_offset_by_partition.find(key);
                if (it == min_offset_by_partition.end()) {
                    min_offset_by_partition[key] = offset;
                } else {
                    it->second = std::min(it->second, offset);
                }
            }
            std::vector<SeekParams> seek_params;
            seek_params.reserve(min_offset_by_partition.size());
            for (const auto& [key, offset] : min_offset_by_partition) {
                seek_params.push_back({key.first, key.second, offset});
            }
            constexpr auto kSeekAfterFailureTimeout = std::chrono::seconds(20);
            MultiSeek(seek_params, kSeekAfterFailureTimeout);
            LOG_WARNING("Sought back to reprocess failed batch");
            CallErrorTestpoint(fmt::format("tp_error_{}", name_), e.what());
        }
    }
}

template <class T>
using CommentPreservingAlias = std::conditional_t<
    std::is_same_v<T, A>,
    A,
    std::conditional_t<  // keep
        std::is_same_v<T, B>,
        B,
        std::conditional_t<std::is_convertible_v<T, std::string_view>, std::string_view, T>
    >
>;

}  // namespace format_userver_fixture

FORMAT_USERVER_NAMESPACE_BEGIN
void FormatUserverBareMacroItem();

UTEST_MT(TEST_COMMAND, BareCallMacroName, 1) { Run(); }
UTEST_MT(UTEST_MT, BareSameMacroName, 1) { Run(); }
UTEST_MT(EXPECT_THROW, BareStatementMacroName, 1) { Run(); }
UTEST_MT(GTEST_DISABLE_DEPRECATED_PUSH_, BareSemicolonlessMacroName, 1) { Run(); }
UTEST_MT(FORMAT_USERVER_TYPE, BareTypeMacroName, 1) { Run(); }
UTEST_MT(FORMAT_USERVER_TOKENS, BareTokenMacroName, 1) { Run(); }
#define FORMAT_CALL_MACRO_ALIAS TEST_COMMAND
void MacroNamesAsValues() {
    Use(TEST_COMMAND, EXPECT_THROW, GTEST_DISABLE_DEPRECATED_PUSH_, FORMAT_USERVER_TYPE, FORMAT_USERVER_TOKENS);
    auto callback = TEST_COMMAND;
    TEST_COMMAND /* before call */ (Run());
    TEST_COMMAND(Run());
    TEST_COMMAND(Run());
    TEST_COMMAND  // before arguments
        (Run());
    EXPECT_NO_THROW /* before statement */ (int value = Make());
    FORMAT_USERVER_TYPE /* before type */ (int) value;
    Use(FORMAT_USERVER_TOKENS /* before tokens */ (x +));
}

#define FORMAT_USERVER_COMPLETE_STATEMENT(value) ++value;
constexpr int MixedMacroTerminators() {
    int count = 0;
    FORMAT_USERVER_COMPLETE_STATEMENT(count);
    FORMAT_USERVER_COMPLETE_STATEMENT(count)
    FORMAT_USERVER_COMPLETE_STATEMENT(count);
    FORMAT_USERVER_COMPLETE_STATEMENT(count)

    FORMAT_USERVER_COMPLETE_STATEMENT(count);
    if (false) {
        FORMAT_USERVER_COMPLETE_STATEMENT(count);
    }
    FORMAT_USERVER_COMPLETE_STATEMENT(count);
    if (true) {
        FORMAT_USERVER_COMPLETE_STATEMENT(count)
    } else {
        FORMAT_USERVER_COMPLETE_STATEMENT(count)
    }
    return count;
}

// Namespace macros contain declarations recursively, including test helpers.
FORMAT_TEST_SUITE(Outer) {

template <class T>
T Identity(T value) { return value; }
FORMAT_TEST_SUITE_NESTED(Inner) {

int Helper() { return 1; }
TEST(Example, CallsHelper) {
    auto value = Helper();
    Check(value);
}

}

}

// Configured preprocessing arguments preserve token adjacency throughout each argument.
#define FORMAT_USERVER_TOKENS(...) #__VA_ARGS__
const char* comparison = FORMAT_USERVER_TOKENS(count > 0);
const char* operators = FORMAT_USERVER_TOKENS(a*b + c > d && e & f);
const char* nested = FORMAT_USERVER_TOKENS((int * value), (a && b), (Pair<A, B>));
const char* strings = FORMAT_USERVER_TOKENS("left" "right");
const char* angles = FORMAT_USERVER_TOKENS((T<U<V>>), (T<U<V> >), (left > > right));
auto fragments = FORMAT_USERVER_TOKENS(2, field, .SinceVersion(1));

#define FORWARD_TOKENS(x) FORMAT_USERVER_TOKENS(x > 0, (x * x), .Flag())
auto wideTokens = FORMAT_USERVER_TOKENS(
    (firstLongValue + secondLongValue > thirdLongValue), .SinceVersion(1), (anotherLongValue + finalLongValue > 0)
);

const char* spliced = FORMAT_USERVER_TOKENS(value>0);
const char* braces = FORMAT_USERVER_TOKENS({ }, { int * value; if (ready) { Run(); } });
const char* blankLines = FORMAT_USERVER_TOKENS({ first(); second(); });

// Semicolonless sentinels in unbraced switch cases.
void WarningSentinelsAfterUnbracedSwitchCases() {
    GTEST_DISABLE_MSC_WARNINGS_PUSH_(4065)
    switch (0) {
        default:
            UseDefault();
            switch (0) {
                case 0:
                    UseCase();
                    GTEST_DISABLE_MSC_WARNINGS_POP_()
            }
    }
}

// Line hygiene applies to comments and directives, preserving literal bytes.
#pragma once
// note
int hygieneValue;
/* first
 * second
 */
int hygieneOther;  // trailing

// a    b
#pragma message("keep 	 inside")
const char* hygieneRaw = R"(keep 	
inside 	
)";
#pragma message(R"tag(first 	
second 	
)tag")
#define RAW_HYGIENE ) R"tag(first 	
second 	
)tag" /* tail
 end */
