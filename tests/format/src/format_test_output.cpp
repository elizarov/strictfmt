#pragma once
#pragma strictfmt_fixture

#include <winsock2.h>
#include <ws2tcpip.h>

#include <windows.h>

#include <algorithm>
#include <chrono>  // formatter spacing regression include
#include <module/ITEMS.hpp>
#include <module/ITEM_ONE.hpp>
#include <module/items.hpp>
#include <string>
#include <string_view>
#include <vector>

#include "vendor/library.h"

#include "Alpha/thing.h"
#include "Zebra/thing.h"
#include "alpha/thing.h"
#include "format_test_fixture.h"
#include "zeta/thing.h"

#define FORMAT_FIXTURE_SUM(firstValue, secondValue, thirdValue) \
    ((firstValue) + (secondValue) + (thirdValue) + (firstValue) + (secondValue) + (thirdValue))
#define FORMAT_FIXTURE_SHORT_MACRO(value) (value)
#define FORMAT_FIXTURE_MUCH_LONGER_MACRO(value) (value)
#define FORMAT_FIXTURE_STATEMENT_ARGUMENT(MethodName, ParamType, ParamName, ...) \
    auto& MethodName(ParamType ParamName) { __VA_ARGS__ return *this; }
#define FORMAT_FIXTURE_STRUCTURED_LAMBDA \
    []() {                               \
        a();                             \
        b();                             \
    }
#define FORMAT_FIXTURE_DECLARE_OPTION(name, type) void name(type)
#define FORMAT_FIXTURE_LOAD_OPTIONAL(function, name) \
    function = reinterpret_cast<decltype(function)>(GetProcAddress(module_, name))
#define FORMAT_FIXTURE_ITEMS(X) \
    X(Alpha, "alpha")           \
    X(Beta, "beta")             \
    X(Gamma, "gamma")
#define FORMAT_FIXTURE_ENUM_ITEMS(X) \
    X(First, "first")                \
    X(Second, "second")
#define FORMAT_FIXTURE_COMMENT_CONTINUATION(callback) \
    callback();                                       \
    /* cold testing path: */                          \
    callback();
#define FORMAT_FIXTURE_TOKEN_PASTE(prefix, suffix) prefix##suffix
#define FORMAT_PASTED_FN(name) inline int Get##name##Value() { return 0; }
#define FORMAT_PASTED_INIT(name) {(name), Get##name##Value()}
#define FORMAT_PASTED_NUMBER(suffix) 10##suffix
#define FORMAT_FIXTURE_STRINGIZE(value) \
    #value
#define FORMAT_FIXTURE_FILEPATH FORMAT_NAMESPACE::logging::impl::CutFilePath(__builtin_FILE())
#define FORMAT_FIXTURE_REGISTER_TYPE(Type, Index)                                          \
    constexpr std::size_t TypeToId(FormatFixtureIdentity<Type>) noexcept { return Index; } \
    constexpr Type IdToType(FormatFixtureSize<Index>) noexcept { return FormatFixtureConstruct<Type>(); }
#define ENUM_STRING_DECLARE(EnumType, ItemsMacro)                                                              \
    enum class EnumType {                                                                                      \
        ItemsMacro(ENUM_STRING_DECLARE_ENUMERATOR)                                                             \
    };                                                                                                         \
    template <>                                                                                                \
    struct EnumStringTraits<EnumType> {                                                                        \
        static constexpr auto names = std::to_array<std::string_view>({ItemsMacro(ENUM_STRING_DECLARE_NAME)}); \
    }

ENUM_STRING_DECLARE(FormatFixtureEnum, FORMAT_FIXTURE_ENUM_ITEMS);
FORMAT_FIXTURE_REGISTER_TYPE(unsigned char, 1)
FORMAT_FIXTURE_CREATE_METRIC(
    Metrics,
    Tag,
    "path",
    (first, "First")    //
    (second, "Second")  //
    (third, "Third")    //
)
#define FORMAT_FIXTURE_TEMP_MACRO(value) (value)
#undef FORMAT_FIXTURE_TEMP_MACRO

namespace format_fixture {

class LayoutEditWidgetIdentity {};

namespace std_fixture {

template <typename T>
class vector {};

class string {};

}

constexpr auto kGeneratedFixtureValue =
#include "format_fixture_value.inc"
    ;

constexpr wchar_t kFilterCueText[] = L"Filter settings";

constexpr auto kFixtureSyntaxKindMappings = std::to_array<SyntaxKindMapping>({
    Kind(SyntaxNodeKind::Tree, Bit(SyntaxNodeClass::Tree)),

    Tree(SyntaxNodeKind::TranslationUnit, "translation_unit"),
    Tree(SyntaxNodeKind::IncludeRun, "include_run"),
    Tree(SyntaxNodeKind::MacroReplacementList, "macro_replacement_list"),
    Tree(SyntaxNodeKind::Declaration, "declaration", Bit(SyntaxNodeClass::MacroDeclarationFragment)),
    Tree(SyntaxNodeKind::FieldDeclaration, "field_declaration", Bit(SyntaxNodeClass::MacroDeclarationFragment))
});

constexpr auto kFixtureCommentedSyntaxKindMappings = std::to_array<SyntaxKindMapping>({
    Kind(SyntaxNodeKind::Tree, Bit(SyntaxNodeClass::Tree)),

    // tree nodes

    Tree(SyntaxNodeKind::TranslationUnit, "translation_unit"),
    Tree(SyntaxNodeKind::IncludeRun, "include_run")
});

class FormattingExample {
public:
    int* pointer;

    int& reference;
    mutable ID2D1RenderTarget* cachedD2DBitmapTarget_ = nullptr;
    mutable RenderState& cachedRenderState_;

    FormattingExample(int* pointerValue, int& referenceValue) : pointer(pointerValue), reference(referenceValue) {}

private:
    int value;
};

class MacroSeparatedMethodHost {
#define FORMAT_FIXTURE_METHOD_MARKER(value) (value)

    void MethodAfterMacro() {}

    int fieldAfterMethod;
};

class MacroStatementArgumentHost {
    FORMAT_FIXTURE_STATEMENT_ARGUMENT(
        SetValue,
        int,
        value,
        value_ = value;
        if (value < 0) {
            value_ = 0;
        }
    );

    int value_;
};

class MacroSemicolonStatementArgumentHost {
    FORMAT_FIXTURE_STATEMENT_ARGUMENT(SetSingle, int, value, value_ = value;);
    FORMAT_FIXTURE_STATEMENT_ARGUMENT(
        SetPair,
        int,
        value,
        first_ = value;
        second_ = value;
    );
    FORMAT_FIXTURE_STATEMENT_ARGUMENT(SetMiddle, value_ = value;, int, value);
    FORMAT_FIXTURE_STATEMENT_ARGUMENT(
        SetAfterControl,
        int,
        value,
        if (value < 0) {
            value = 0;
        }
        value_ = value;
    );
    FORMAT_FIXTURE_DECLARE_OPTION(SetOrdinary, int);
};

class DashboardShellHost {
public:
    virtual ~DashboardShellHost() = default;
    virtual std::optional<FilePath> PromptDiagnosticsSavePath(
        std::string_view defaultFileName, std::string_view filter, std::string_view defaultExtension
    ) const = 0;
    virtual ::Renderer& Renderer() = 0;
    virtual const ::Renderer& Renderer() const = 0;
    virtual DashboardOverlayState& LayoutDashboardOverlayState() = 0;
    virtual void Draw(::Renderer& renderer, const WidgetAnimationState& state) const = 0;
    virtual void ResolveLayoutState(const WidgetHost& renderer, const RenderRect& rect);
    virtual void Draw(WidgetHost& renderer, const struct WidgetLayout& widget, const MetricSource& metrics) const;
};

class DialogRedrawScope {
public:
    DialogRedrawScope(const DialogRedrawScope&) = delete;
    DialogRedrawScope& operator=(const DialogRedrawScope&) = delete;
};

__declspec(noinline) bool DashboardController::FinishConfigMutation(
    DashboardShellHost& shell, bool refreshThemedIcons
) {
    return refreshThemedIcons;
}

struct FormatTableRow {
    const char* name;
    int labelControl;
    int editControl;
    int flags;
};

struct FormatBitFields {
    unsigned shortBits : 1;
    unsigned muchLongerBits : 2;
};

struct AlignedStorage {
    alignas(void*) unsigned char storage_[sizeof(void*)]{};
};

// Defaulted operator fixture.
struct ColorMixExpression {
    std::string target;
    double amount = 0.0;

    bool operator==(const ColorMixExpression& other) const = default;
};

namespace forward_declaration_grouping {

class Client;
struct Request;
template <typename T>
class Box;

class Definition {};

class AfterDefinition;

struct ElaboratedObject* object;

}

struct FirstTopLevelDeclarationGroupingType {};

enum class SecondTopLevelDeclarationGroupingType {
    Only,
};

int topLevelDeclarationGroupingObject;

void TopLevelDeclarationGroupingCallable();

template <class T>
struct DeclarationWrapperOwner {
    template <class U>
    static void Twice(U);

    template <class U>
    struct Nested {
        template <class V>
        static void ThreeTimes(V);
    };
};

int beforeOnce;

template <class T>
void Once(T) {}

int beforeTwice;

template <class T>
template <class U>
void DeclarationWrapperOwner<T>::Twice(U) {}

int beforeThreeTimes;

template <class T>
template <class U>
template <class V>
void DeclarationWrapperOwner<T>::Nested<U>::ThreeTimes(V) {}

int afterThreeTimes;

class DeclarationGroupingRules {
    int firstField;

    int secondField;

    void FirstMethod();

    void SecondMethod();

    int functionPointerFactoryNeighborBefore;

    void (*FunctionPointerFactory())();

    int functionPointerFactoryNeighborAfter;

    friend void DeclarationGroupingFriend();

    int fieldFollowingDeclarationGroupingFriend;

    operator bool() const = delete;
    bool operator==(const DeclarationGroupingRules&) const = delete;

    int fieldFollowingDeletedOperators;

    struct FirstNestedType {
        int nestedField;
    };

    struct FirstNestedType* nestedTypePointerField;
    int fieldFollowingNestedTypePointer;

    struct SecondNestedType {
        void NestedMethod();
    };

    VeryLongDeclarationGroupingValueTypeName wrappedOnlyMovesInitializerToContinuation =
        declarationGroupingInitializerValueWithLongName;
    int fieldFollowingWrappedInitializer;
    int fieldBeforeLargeOperatorInitializer;

    int largeOperatorInitializer = firstVeryLongDeclarationGroupingOperand +
        secondVeryLongDeclarationGroupingOperand +
        thirdVeryLongDeclarationGroupingOperand +
        fourthVeryLongDeclarationGroupingOperand +
        fifthVeryLongDeclarationGroupingOperand +
        sixthVeryLongDeclarationGroupingOperand;

    int fieldAfterLargeOperatorInitializer;

    std::array<DeclarationGroupingValue, 5> isolatedValues = {
        firstDeclarationGroupingValue,
        secondDeclarationGroupingValue,
        thirdDeclarationGroupingValue,
        fourthDeclarationGroupingValue,
        fifthDeclarationGroupingValue
    };

    int fieldFollowingIsolatedValues;

    using CompactDeclarationGroupingAlias = int;

    using IsolatedDeclarationGroupingAlias = std::variant<
        FirstDeclarationGroupingAlternative, SecondDeclarationGroupingAlternative, ThirdDeclarationGroupingAlternative
    >;

    using FollowingDeclarationGroupingAlias = int;

    template <typename T>
    using IsolatedTemplatedDeclarationGroupingAlias = std::variant<
        T,
        FirstDeclarationGroupingAlternative,
        SecondDeclarationGroupingAlternative,
        ThirdDeclarationGroupingAlternative
    >;

    using AliasFollowingIsolatedTemplate = int;
};

using BoolFunctionSignature = std::function<bool(const Value&, const Event&)>;
using ShortFunctionSignature = std::function<short(const Value&)>;

void UseFundamentalFunctionalCasts(int value) {
    Use(signed(value), unsigned(value), short(value), long(value));
    Use(signed{value}, unsigned{value}, short{value}, long{value});
}

void FormatAlphaNibble(char* text, unsigned int alpha) {
    constexpr char kHex[] = "0123456789ABCDEF";
    text[2] = kHex[(alpha >> 4) & 0x0Fu];
    text[3] = kHex[alpha & 0x0Fu];
}

void IncrementSnapshotVersion(FrameState& frame) {
    frame.versions.snapshotVersion = ++snapshotVersion_;
    frame.versions.previousVersion = --snapshotVersion_;
}

template <std::size_t I, typename T>
consteval decltype(auto) ReferenceByIndex(T& value) noexcept {
    return value.[:nonstatic_data_members_of(^^T, std::meta::access_context::current()).at(I):];
}

template <class T>
constexpr decltype(auto) StructuredBindingPackAt(T&& value) {
    auto&& [... members] = std::forward<T>(value);
    return members...[0];
}

void WriteTraceStringFragments(TraceLog& trace) {
    trace.WriteFmt(
        TracePrefix::Diagnostics,
        RES_STR("layout_guide_sheet stats selected_cards=%zu callouts=%zu"),
        stats.selectedCards,
        stats.callouts
    );
}

void ExpectJoinedHexEscapeFragment() {
    EXPECT_THAT(output, testing::HasSubstr("gpu.temp = 100,\xC2\xB0" "C,Core Temp\r\n"));
}

void JoinAdjacentStringLiterals() {
    ThrowError("The operation could not be completed because the selected calculation is missing");
    Use("first second third");
    Use(L"wide text");
    Use("view text"sv);
    Use("\x41" "B");
    Use("\x41G");
    Use("\1" "7");
    Use("\1237");
    Use(R"(raw)" "tail");
}

void WriteLongTraceStringFragments(TraceLog& trace, const char* adapterName) {
    trace.WriteFmt(
        TracePrefix::GpuVendor,
        RES_STR(
            "adapter_candidate index=%u vendor_id=0x%04X device_id=0x%04X subsystem_id=0x%08X "
                "luid=0x%08x:0x%08x pci=%04X:%02X:%02X.%u vendor=%s match_rank=%d dedicated_gb=%.2f "
                "name=\"%s\""
        ),
        adapterIndex,
        adapterName
    );
}

std::string FormatLayoutEditTraceText(const LayoutEditTraceState& state, const char* captureText) {
    std::string trace = FormatText(
        "layout=\"%s\" editing=%s moving=%s modal_depth=%d tooltip_visible=%s tooltip_suppressed=%s "
            "tooltip_rect_valid=%s mouse_tracking=%s drag_active=%s capture=\"%s\"",
        state.config.display.layout.c_str(),
        Trace::BoolText(state.isEditingLayout),
        Trace::BoolText(state.isMoving),
        layoutEditModalUiDepth_,
        Trace::BoolText(dashboardTooltipOwner_ == DashboardTooltipOwner::LayoutEdit && dashboardTooltip_.Visible()),
        Trace::BoolText(layoutEditTooltipRefreshSuppressed_),
        Trace::BoolText(
            dashboardTooltipOwner_ == DashboardTooltipOwner::LayoutEdit && dashboardTooltip_.TargetRectValid()
        ),
        Trace::BoolText(layoutEditMouseTracking_),
        Trace::BoolText(layoutEditController_.HasActiveDrag()),
        captureText
    );
    return trace;
}

void ReportUnknownBenchmark(const std::string& firstArg, std::istream& input) {
    std::cerr
        << "unknown benchmark \"" << firstArg << "\"; supported benchmarks: " << SupportedBenchmarkNames() << "\n";
    input
        >> firstBenchmarkName
        >> secondBenchmarkNameWithLongName
        >> thirdBenchmarkNameWithLongName
        >> fourthBenchmarkNameWithLongName;
    std::cout
        << std::left << std::setw(18) << name
        << " total_ms=" << std::fixed << std::setprecision(2) << result.total.count()
        << " per_iter_ms=" << result.perIteration.count()
        << "\n";
}

void ReportTariffRetrieval() {
    LOG_INFO()
        << "Start retrieving cargo_tariffs for " << zone_name
        << ' ' << tariff
        << " and corp_client_id=" << corp_client_id
        << " using experiment=" << pricing_experiment_name;
    LOG_INFO()
        << "Detailed cargo tariff retrieval payload="
        << cargoTariffRetrievalResultWithAllFallbackAttributesAndMetadataIncludingExperimentOverrides;
}

void ExpectRectNoOverlap(RECT* rects) {
    if (check) {
        if (ready) {
            EXPECT_FALSE(IntersectRect(&intersection, &rects[i], &rects[j]))
                << "rect " << i << " overlapped rect " << j;
        }
    }
}

void ReserveGroupedRegionCount(LayoutEditActiveRegions& regions) {
    regions.Reserve(
        layoutResolver_->resolvedLayout_.cards.size() * 4 +
            layoutResolver_->layoutEditGuides_.size() +
            containerChildTargetCount +
            layoutResolver_->gapEditAnchors_.size() +
            layoutResolver_->widgetEditGuides_.size() +
            (
                layoutResolver_->staticEditableAnchorRegions_.size() +
                layoutResolver_->dynamicEditableAnchorRegions_.size()
            ) *
                2 +
            layoutResolver_->staticColorEditRegions_.size() +
            layoutResolver_->dynamicColorEditRegions_.size()
    );
}

void WriteMetricConfig() {
    const FilePath path = WriteTestConfig(
        "[metrics]\n"
            "nothing = 7,ignored,Overridden Placeholder\n"
            "cpu.load = *,%,Processor Load\n"
    );
}

void WriteInitialConfigText() {
    const std::string initialText =
        "[display]\r\n"
        "monitor_name = TL160ADMP03-0\r\n"
        "position = 258,117\r\n"
        "scale = 2\r\n"
        "\r\n"
        "[network]\r\n"
        "adapter_name = Wi-Fi\r\n"
        "\r\n"
        "[storage]\r\n"
        "drives = C\r\n";
}

struct OklabColor {
    double l;
    double a;
    double b;
};

OklabColor MixOklab(OklabColor from, OklabColor to, double amount) {
    return OklabColor{
        from.l + (to.l - from.l) * amount, from.a + (to.a - from.a) * amount, from.b + (to.b - from.b) * amount
    };
}

OklchColor NormalizeOklch(
    const double* lightnessOverrideWithLongName,
    const double* chromaOverrideWithLongName,
    const double* hueOverrideWithLongName
) {
    return OklchColor{
        std::clamp(*lightnessOverrideWithLongName, 0.0, 1.0),
        std::max(0.0, *chromaOverrideWithLongName),
        std::clamp(*hueOverrideWithLongName, 0.0, 360.0),
    };
}

enum class RuntimeConfigFieldValueKind {
    HexColor,
    Integer
};

enum class ValueFormat : std::uint8_t {
    String,
    Integer,
    FloatingPoint,
    ColorHex,
    FontSpec,  // text values
    FontSmall,
    FontFooter,
    FontClockTime,
    FontClockDate,

    // Card style anchors
    CardRadius,
    CardBorder,
};

enum class NestedEnumCommaValue {
    FromParen = MakePair(1, 2).value,
    FromBrace = MakePair{1, 2}.value,
    FromTemplate = Pick<int, double>::value,
};

enum RuntimeMode {
    Default
};

struct RuntimeConfigFieldDescriptor {
    RuntimeConfigFieldValueKind kind;
    const char* key;
    int keyLength;
};

bool RuntimeConfigFieldEquals(const RuntimeConfigFieldDescriptor& field, const void* owner, const void* compareOwner);
std::span<const RuntimeConfigSectionDescriptor> RuntimeConfigSectionDescriptors();

std::vector<std::string> ParseIndentedStringList(
    const std::vector<ConfigLine>& lines, size_t& index, int parentIndent
) {
    return {};
}

std::vector<std::string> ParseIndentedStringListDeclaration(
    const std::vector<ConfigLine>& lines, size_t& index, int parentIndent
);

VeryLongNamespace::VeryLongReturnTypeNameWithNoTemplateArgumentsAndExtraSuffixBeyondLimit
    ParseLongNonTemplateReturnTypeWithExtremelyLongFunctionName(
        const std::vector<ConfigLine>& linesWithLongNameForFormatterFixture,
        size_t& indexWithLongNameForFormatterFixture
    );

std::vector<VeryLongReturnTypeNameWithTemplateArgumentsAndExtraSuffixBeyondLimit>
    ParseLongTemplateReturnTypeWithExtremelyLongFunctionName(
        const std::vector<ConfigLine>& linesWithLongNameForFormatterFixture,
        size_t& indexWithLongNameForFormatterFixture
    );

std::vector<std::string> ParseIndentedStringListWithSplitParameters(
    const std::vector<ConfigLine>& linesWithLongNameForFormatterFixture,
    size_t& indexWithLongNameForFormatterFixture,
    int parentIndentWithLongNameForFormatterFixture
) {
    return {};
}

struct IncludeGroup {
    int priority;
};

void SortIncludeGroups(std::vector<IncludeGroup>& groups) {
    std::sort(groups.begin(), groups.end(), [](const IncludeGroup& left, const IncludeGroup& right) {
        return left.priority < right.priority;
    });
}

std::set<std::string> RequireSuffixGroup(
    const std::map<std::string, std::set<std::string>>& suffixGroups,
    std::string_view configPath,
    std::string_view groupName
) {
    return {};
}

struct ColorConfig {};

template <typename UpdateKeyFn>
void SaveBoardSectionDifferences(
    const BoardConfig& board, const BoardConfig* compareBoard, const std::string& sectionName, UpdateKeyFn& updateKey
) {
    DynamicSectionSaveContext<UpdateKeyFn> context{&board, compareBoard, &updateKey};
    updateKey(board, compareBoard, sectionName);
    const auto
        saveBoardKey = [&](const std::string& key, const std::string& currentValue, const std::string& compareValue) {
            if (compareBoard == nullptr || currentValue != compareValue) {
                updateKey(sectionName, key, currentValue);
            }
        };
}

template <
    typename FirstTemplateParameter,
    typename SecondTemplateParameter,
    typename ThirdTemplateParameter,
    typename FourthTemplateParameter
>
struct LongTemplateParameterHost {};

template <typename Result, typename... Args>
class FunctionRef<Result(Args...)> {
public:
    template <typename Callable>
        requires(
            !std::is_same_v<std::remove_cvref_t<Callable>, FunctionRef> &&
            std::is_invocable_r_v<Result, Callable&&, Args...>
        )
    FunctionRef(Callable&& callable) :
        context_(const_cast<void*>(static_cast<const void*>(std::addressof(callable)))),
        invoke_([](void* context, Args... args) -> Result {
            return (*static_cast<std::remove_reference_t<Callable>*>(context))(std::forward<Args>(args)...);
        }) {}

    Result operator()(Args... args) const { return invoke_(context_, std::forward<Args>(args)...); }

private:
    void* context_ = nullptr;
    Result (*invoke_)(void*, Args...) = nullptr;
};

template <typename... Args>
void Forward(Args&&... args);

struct InitializerGeneralityWidget {
    InitializerGeneralityWidget(int value, int other);
    InitializerGeneralityWidget(int value, int other, int third);
    void Touch();

    int first_ = 0;
    int second_ = 0;
    int third_ = 0;
};

class FetcherWithGroupingImplementation {
public:
    explicit FetcherWithGroupingImplementation(
        const two_phase::PrivateTicket& private_ticket, mem::SPtr<IRequester> shared_requester
    ) :
        ExtremelyLongBaseInterfaceNameForFetcher{private_ticket},
        shared_requester_with_grouping_and_caching_(std::move(shared_requester)) {}
};

struct DirectInitializedDeclarationGenerality {
    ExtremelyLongDirectInitializerTypeNameForFormatterGeneralityAndMemberCoverage
        fieldWithBracedDirectInitializerName{value};

    ResultType memberFunctionWithParenthesizedDeclarator(value);
};

void DirectInitializedDeclarationGeneralityLocals() {
    ExtremelyLongDirectInitializerTypeNameForFormatterGeneralityAndMemberCoverage
        localWithBracedDirectInitializerName{value};
    ExtremelyLongDirectInitializerTypeNameForFormatterGeneralityAndMemberCoverage
        localWithExtraParenDirectInitializerName((value));
}

void RepeatedCallApplications() {
    call(init)(next)(more);
    ConfigureWithModeratelyLongReceiverName(initialValue)
        (firstOptionWithModeratelyLongName)(secondOptionWithModeratelyLongName);
    desc.add_options()
        ("help,h", "produce this help message")
        ("print-config-schema", "print config.yaml YAML Schema")
        ("print-dynamic-config-defaults", "print JSON object with dynamic config defaults")
        (
            "config-vars,config_vars",
            po::value<std::string>(),
            "path to config_vars.yaml; if set, config_vars in config.yaml are ignored"
        )
        (
            "config-vars-override,config_vars_override",
            po::value<std::string>(),
            "path to an additional config_vars.yaml, which overrides vars of config_vars.yaml"
        );
}

void PackedCommaSeparatedLists() {
    const auto corp_clients_counter = std::unordered_map<std::optional<CorpClientId>, std::size_t>{
        {std::nullopt, 1}, {CorpClientId{"corp1"}, 1}, {CorpClientId{"corp2"}, 2}
    };
    const mem::SPtr<FetcherFromSlotUnusedOracle> fetcher = mem::MakeSPtr<impl::FetcherFromSlotUnusedOracle>(
        fetcher_from_slot, TwoPhaseFetcherCollector::CreateUnsafeNoneTwoPhase(fetcher_from_oracle)
    );
    auto called = MakeGenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
        firstArgument, secondArgument
    );
    auto constructed = GenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>{
        firstArgument, secondArgument
    };
    auto allocated = new GenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
        firstArgument, secondArgument
    );
    MakeGenericCallable<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(firstArgument)
        (secondArgument, thirdArgument);
    Widget anExtremelyLongDirectInitializedVariableName(
        MakeFirstValueWithLongName(), MakeSecondValueWithLongName(), thirdValue
    );
    Widget anExtremelyLongDirectInitializedVariableName{
        firstValueWithLongName, secondValueWithLongName, thirdValueWithLongName
    };
    receiver
        .MakeGenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
            firstArgument, secondArgument
        )
        .Use();
    receiver
        ->MakeGenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
            firstArgument, secondArgument
        )
        ->Use();
    Outer(
        MakeGenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
            firstArgument, secondArgument
        ),
        other
    );
    receiver
        .MakeGenericResult<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
            firstArgument, [](auto value) {
                Prepare(value);
                return Finish(value);
            }
        )
        .Use();
    AnExceptionallyLongCallableNameWhoseFinalIdentifierHasExactlyTheWidthNeededToLeaveNoSpaceForAnEmptyArgumentListRightHere();
    AnExceptionallyLongTypeNameWhoseFinalIdentifierHasExactlyTheWidthNeededToLeaveNoSpaceForAnEmptyBracedInitializerRightHere{};
}

auto PackedListReturnTailExpansion() {
    return TwoPhaseFetcher::Create<impl::TwoPhaseFetcherImpl>(
        common::exp_utils::Experiments3{deps.experiments3},
        pricing_handle,
        std::move(slot_discounts),
        std::move(requester)
    );
}

bool CallableNameWithLongParameterList(
    const FirstParameterType& firstParameter, const SecondParameterType& secondParameter
) {
    Prepare();
    return Finish();
}

class PackedConstructorInitializers {
    PackedConstructorInitializers() :
        GenericBase<FirstTemplateParameterWithLongName, SecondTemplateParameterWithLongName>(
            firstArgument, secondArgument
        ),
        anExtremelyLongDirectInitializedMemberName{
            firstValueWithLongName, secondValueWithLongName, thirdValueWithLongName
        } {}
};

using PackedTemplateArguments = GenericContainerWithAnEspeciallyLongNameForTestingPackedTemplateArguments<
    FirstModeratelyLongTemplateArgument, SecondModeratelyLongTemplateArgument
>;

void PackedListKindsAndBarriers() {
    auto lambdaWithLongVariableName = [
        firstCapturedValueWithLongNameForPackedLayouts, secondCapturedValueWithLongName, thirdCapturedValueWithLongName
    ] {
        return firstCapturedValueWithLongNameForPackedLayouts;
    };
    auto longCommaExpressionVariableName = (
        firstCommaValueWithAnExtendedNameToPack, secondCommaValueWithAnExtendedName, thirdCommaValueWithAnExtendedName
    );
    auto designatedValueWithLongVariableName = DesignatedValues{
        .first = firstValueWithLongName, .second = secondValueWithLongName, .third = thirdValueWithLongName
    };
    CallWithCommentBarrier(
        firstArgument,  // keep items separate
        secondArgument,
        thirdArgument
    );
    CallWithOpenerCommentBarrier(  // keep items separate
        firstArgument,
        secondArgument,
        thirdArgument
    );
    CallWithMultilineNonFinalItem(
        [] {
            Prepare();
            Finish();
        },
        secondArgument,
        thirdArgument
    );
    CallWithOperatorOnlyFinalItem(
        firstArgument,
        secondArgument,
        firstValueWithLongName + secondValueWithLongName + thirdValueWithLongName + fourthValueWithLongName
    );
    CallWithPackedListTooWideToFit(
        firstArgumentWithExtremelyLongNameForThePackedListWidthTest,
        secondArgumentWithExtremelyLongNameForThePackedListWidthTest,
        thirdArgument
    );
    CallWithUnavoidablyOverflowingItem(
        firstArgument,
        AnUnavoidablyLongAtomicArgumentWhoseSpellingAloneExceedsTheConfiguredColumnLimitAndMustNotBecomeAPackedSplitEvenWithAShortFirstItem
    );
}

void DeferredListCommaOwnership() {
    Call(
        [] {
            Prepare();
            Finish();
        },
        [](auto first, auto second) { return first + second; },
        MakePair<First, Second>(first, second),
        Pair{first, second},
        (first, second),
        third
    );
}

auto DeferredListNestedLambdaBodies() {
    return ExtraParams{
        .first = [] {
            Prepare();
            Finish();
        },
        .service_fee_percent = extra_params.service_fee().and_then([](const auto& service_fee) {
            return variant::Visit(
                service_fee,
                [](const tariff::ServiceFeePercent& percent) -> std::optional<double> { return percent.fee_percent(); },
                [](const auto&) -> std::optional<double> { return std::nullopt; }
            );
        }),
        .last = Call(first, second)
    };
}

void DeferredCommaExpressionOwnership() {
    (
        [] {
            Prepare();
            Finish();
        }(),
        [] { return Call(first, second); }(),
        MakePair<First, Second>(first, second),
        Pair{first, second},
        (first, second),
        third
    );
}

void FinalBlockItemWithNestedCommaSuffix() {
    Call(first, [] {
        Prepare();
        return Build();
    }(second, third));
}

void DesignatedInitializerAssignmentBreak() {
    auto deps = Dependencies{{
        .delivery_corp_client_traits_fetcher =
            internal::delivery_corp_client_traits::MakeDeliveryCorpClientTraitsFetcher(dependencies)
    }};
    Use(deps);
}

auto CompactDesignatedInitializerList() { return DesignatedPair{.first = Convert(first), .second = Convert(second)}; }

auto DesignatedInitializerMultilineLiteral() {
    return TextPair{
        .first = "prefix",
        .second = R"q7(
line
)q7"
    };
}

auto SplitDesignatedInitializerListAtFieldBoundaries() {
    return DesignatedPair{
        .first = Convert(first),
        .second = ConvertLongValue(
            secondDesignatedInitializerArgument, designatedInitializerConfiguration, designatedInitializerContext
        )
    };
}

auto SingleDesignatedInitializerTailExpansion() {
    return SingleDesignatedValue{.value = ConvertLongValue(
        firstSingleDesignatedInitializerArgument,
        secondSingleDesignatedInitializerArgument,
        thirdSingleDesignatedInitializerArgument
    )};
}

auto PositionalInitializerTailExpansion() {
    return PositionalPair{
        Convert(first),
        ConvertLongValue(
            firstPositionalInitializerArgument, secondPositionalInitializerArgument, thirdPositionalInitializerArgument
        )
    };
}

void SiblingInitializerRecordContexts() {
    Use(Point{1, 2}, Point{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    });
    Use(model::Point<int>{1, 2}, model::Point<int>{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    });
    Use(context, Point{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    });
    Use(MakeOptions({1, 2}), Point{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    });
    Use(Options{}, [] {
        Prepare();
        Finish();
    });
    Use([] { return 1; }, Point{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    });
    Use(Point{1, 2}, Wrap(Point{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    }));
    Use(Point{1, 2}, Point{
        first,
        [] {
            Prepare();
            Finish();
        },
        last
    });
    Use(Point{1, 2}, Point{{
        firstInitializerRecordCoordinateWithLongName,
        secondInitializerRecordCoordinateWithLongName,
        thirdInitializerRecordCoordinateWithLongName
    }});
}

void InitializerRecordDefaultArguments(Point first = Point{}, Point second = Point{
    firstInitializerRecordCoordinateWithLongName,
    secondInitializerRecordCoordinateWithLongName,
    thirdInitializerRecordCoordinateWithLongName
});

defs::internal::psp_pricer::BatchedOrderRoutePriceCorrectionRequirementNames
    ConvertRoutePriceCorrectionRequirementNames(
        const experiments3::cargo_pricing_batched_order_route_price_correction::
            BatchedOrderRoutePriceCorrectionRequirementNames& exp_value
    )
{
    return {};
}

void UseGlobalQualifiedName(
    const ::first_global_qualification_namespace_with_long_name::second_global_qualification_namespace_with_long_name::
        FinalGlobalQualifiedTypeName& value
);
void UseQualifiedTemplateName(
    const first_template_qualification_namespace_with_long_name::
        second_template_qualification_namespace_with_long_name::QualifiedTemplate<FirstTemplateArgument>& value
);
void UseMultipleQualifiedBreaks(
    const first_qualification_namespace_with_extremely_long_name::
        second_qualification_namespace_with_extremely_long_name::
        third_qualification_namespace_with_extremely_long_name::FinalType& value
);

using QualifiedMemberPointerAlias =
    int FirstMemberPointerNamespaceWithLongName::SecondMemberPointerClassWithLongName::*;

void UseSingleQualifiedName(
    const NamespaceWithAnIntentionallyLongNameForSingleQualificationCoverage::
        TypeWithAnIntentionallyLongNameForSingleQualificationCoverage& value
);

using GlobalSingleQualifiedName = ::NamespaceWithAnIntentionallyLongNameForSingleQualificationCoverage::
    TypeWithAnIntentionallyLongNameForSingleQualificationCoverage;

void UseLeadingGlobalScope(
    const ::GlobalTypeWithAnIntentionallyLongNameToVerifyThatLeadingScopeResolutionNeverCreatesAnIndependentBreakOpportunity&
        value
);
void UseSingleQualifiedCall() {
    NamespaceWithAnIntentionallyLongNameForSingleQualificationCoverage::
        FunctionWithAnIntentionallyLongNameForSingleQualificationCoverage();
}

int MemberPointerClassWithAnIntentionallyLongNameForSingleQualificationCoverage::
    * memberPointerWithAnIntentionallyExtendedName;
int FirstMemberPointerNamespaceWithLongName::SecondMemberPointerClassWithLongName::
    * memberPointerWithAnIntentionallyExtendedName;
int ::FirstMemberPointerNamespaceWithLongName::SecondMemberPointerClassWithLongName::
    * memberPointerWithAnIntentionallyExtendedName;

using LongScopedMemberPointerAlias = int MemberPointerNamespaceWithAnIntentionallyLongNameForQualification::
    MemberPointerClassWithAnIntentionallyLongNameForQualification::*;

using SingleMemberPointerTarget =
    int MemberPointerClassWithAnExtendedNameForSingleAbstractQualificationWhoseScopeFitsExactlyAtConfiguredColumnLimit::
        *;

int (
    FirstMemberPointerNamespaceWithLongName::SecondMemberPointerClassWithLongName::
        *memberFunctionPointerWithAnExtendedName
)(int, int);
int MemberTemplate<FirstTemplateArgumentWithLongName, SecondTemplateArgumentWithLongName>::
    * memberPointerWithAnIntentionallyExtendedName;

using CompactMemberPointer = int Object::*;

int Object::* compactMember;

struct QualifiedTypeDeclaratorBreaks {
    const ::loans::storages::CheckoutRemindersStorageComponent&
        loan_checkout_reminders_subscriptions_storage_component_;

    virtual yango_wallet::agreements::AgreementSignEntry
        InsertAgreementWithAnIntentionallyLongNameThatRequiresBreakingAfterTheReturnType() const = 0;
    ProviderResult<model::providers::TransferDoc> ExecuteTransfer(
        const model::providers::ServiceTransferParams& service_transfer
    ) const override;
    void SetCommunications(
        communication_namespaces::with_a_long_name::CommunicationCollectionType
            communications_by_name_with_an_intentionally_long_name
    );

    const ::first_global_qualification_namespace_with_long_name::second_global_qualification_namespace_with_long_name::
        FinalGlobalQualifiedTypeName& fallback_value;
};

typedef std::function<std::optional<double>(const TransformParams&, const double, const double)>
    ConfigurationTransformFunction;

struct QualifiedTypedefDeclaratorBreaks {
    typedef const ::loans::storages::CheckoutRemindersStorageComponent*
        LoanCheckoutRemindersStorageComponentPointerAlias;
    typedef ::loans::storages::CheckoutRemindersStorageComponent
        QualifiedCheckoutRemindersStorageComponentArrayAliasWithExtent[10];
    typedef ::loans::storages::CheckoutRemindersStorageComponent
        FirstCheckoutRemindersStorageAlias, SecondCheckoutRemindersStorageAlias;
};

void QualifiedLocalDeclaratorBoundary() {
    std::vector<application::configuration::ValueType>
        configured_values(configuration_values.size(), application::configuration::ValueType{});
    Use(configured_values);
}

void DefaultQualifiedReference(
    int mode,
    const application::configuration::DefaultParameterValue& value =
        application::configuration::DefaultParameterValue::Default
);
void DefaultQualifiedPointer(
    application::configuration::DefaultParameterValue* value = application::configuration::FindDefaultParameterValue()
);
void DefaultQualifiedUnnamed(
    const application::configuration::DefaultParameterValue& =
        application::configuration::DefaultParameterValue::Default
);
void DefaultCallback(
    void (*callback)(int) =
        application::configuration::CreateCallback(first_configuration_value, second_configuration_value)
);

void NestedDefaultArguments() {
    auto callback = [](
        int mode,
        const application::configuration::DefaultParameterValue& value =
            application::configuration::DefaultParameterValue::Default
    ) {
        return value;
    };
    Use(callback);
}

template <typename Struct, typename Descriptor, typename Descriptor::Value (Struct::*member)>
struct MemberPointerTemplateParameter;

namespace NamespaceWithAnIntentionallyLongNameForSingleQualificationCoverage::
    NamespaceWithAnIntentionallyLongNameForNestedNamespaceCoverage
{

void Function();

}

void TemplatedCallArgumentOverflow() {
    mock.SetConfigValue<
        experiments3::CargoPricingBatchedOrderRoutePriceCorrectionWithSpecificExtendedExperimentConfiguration
    >({
        .requirement_names =
            experiments3::BatchedOrderRoutePriceCorrectionRequirementParamsWithSpecificExtendedConfiguration{}
    });
}

auto CommentAnnotatedAggregateItems() {
    return {
        {
            .a = Make([] {
                First();
                Second();
                Third();
            }),
            .b = value
        },
        /*client_tariff_prices=*/ client_tariff_prices,
        /*performer_tariff_prices=*/ performer_tariff_prices,
        /*client_pricing_rules_exps=*/ client_pricing_rules_exps
    };
}

struct Duration {
    constexpr Duration(const std::chrono::seconds& seconds, const std::chrono::nanoseconds& nanos) :
        seconds_(seconds), nanos_(nanos) {}
};

struct CommentedDuration {
    CommentedDuration(int seconds, int nanos) :
        // NOLINTNEXTLINE(test-check)
        seconds_(seconds),
        nanos_(nanos) {}
};

struct SourceLocation {
    constexpr SourceLocation(
        std::uint_least32_t line, std::string_view file_name, std::string_view function_name
    ) noexcept : line_(line), line_digits_(DigitsBase10(line)), file_name_(file_name), function_name_(function_name) {
        FillLineString();
    }
};

InitializerGeneralityWidget::InitializerGeneralityWidget(int value, int other) : first_(value), second_(other) {
    Touch();
}

InitializerGeneralityWidget::InitializerGeneralityWidget(int value, int other, int third) :
    first_(value), second_(other), third_(third)
{
    Touch();
}

ConstructorBodyEconomyWidget::ConstructorBodyEconomyWidget(
    FirstExtremelyLongParameterType first, SecondExtremelyLongParameterType second
) : first_(first), second_(second) {
    Use(first_, second_);
}

Widget::Widget(int first, int second, int third, int fourth) :
    first_(first), second_(second), third_(third), fourth_(fourth)
{
    Use();
}

PackedBracedInitializers::PackedBracedInitializers(int first, int second, int third) noexcept :
    first_{first}, second_{second}, third_{third}
{
    Initialize();
    Verify();
}

CommentedInitializers::CommentedInitializers(int first, int second) :
    first_(first),  // preserve split
    second_(second)
{
    Use();
}

PrefixCommentInitializers::PrefixCommentInitializers(int first, int second) :  // preserve split
    first_(first),
    second_(second)
{
    Use();
}

WideConstructorInitializers::WideConstructorInitializers() :
    first_(firstInitializerValueWithAnExtremelyLongName),
    second_(secondInitializerValueWithAnExtremelyLongName),
    third_(thirdInitializerValueWithAnExtremelyLongName) {}

PackedInitializerBodySuffix::PackedInitializerBodySuffix() :
    firstValue_(firstInitializerValueWithAnExtremelyLongName),
    secondId_(secondInitializerValueWithAnExtremelyLongName) {}

ExpandedFinalInitializer::ExpandedFinalInitializer(int first) :
    first_(first),
    second_(BuildValue(
        firstArgumentWithAnExtremelyLongNameForTheConstructorFixture,
        secondArgumentWithAnExtremelyLongNameForTheConstructorFixture
    ))
{
    Use();
}

CrossBlockInitializerList::CrossBlockInitializerList(const Dependencies& deps, const Account& account) :
    first_initializer_with_long_name_(deps.first),
    second_initializer_with_long_name_(deps.second),
    account_([](const Account& value) -> const Detail& {
        Validate(value);
        return GetDetail(value);
    }(account)),
    following_initializer_with_long_name_(deps.following),
    final_initializer_(deps.final) {}

StringColumn::StringColumn(ColumnRef column) :
    ClickhouseColumn{impl::GetTypedColumn<StringColumn, NativeTyp>(column)} {}

struct OverflowDeclaration {
    FunctionPtr
        destroy, writev, readv, setsockopt, get_base_stream, check_closed, poll, failed, timed_out, should_retry;
};

void FormatOverflowStream() {
    LOG()
        << "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" /* no-join */
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbcccccccccccccccccccc";
}

void FormatMultilineLiteralTail() {
    const auto source = std::string{R"q4(
line one
line two
)q4"};
    Use(prefix, std::string{R"q4(
final tail
)q4"});
    Use(
        R"q4(
non-final
)q4",
        suffix
    );
    auto nested = ((R"q4(
nested
)q4"));
}

void FormatRawStringDelimiterBoundaries() {
    auto empty = R"(text)";
    auto fifteen = R"abcdefghijklmno(text)abcdefghijklmno";
    auto sixteen = R"abcdefghijklmnop(text)abcdefghijklmnop";
    auto wide = LR"abcdefghijklmnop(text)abcdefghijklmnop";
    auto utf8 = u8R"abcdefghijklmnop(text)abcdefghijklmnop";
    auto utf16 = uR"abcdefghijklmnop(text)abcdefghijklmnop";
    auto utf32 = UR"abcdefghijklmnop(text)abcdefghijklmnop";
    auto suffix = R"abcdefghijklmnop(text)abcdefghijklmnop"sv;
    auto multiline = R"abcdefghijklmnop(
)abcdefghijklmno" is not the closing delimiter
)abcdefghijklmnop";
}

void FormatOverflowRawString() {
    EXPECT_EQ(
        formats::json::FromString(utils::statistics::ToSolomonFormat(GetStorage(), {})), formats::json::FromString(R"(
aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
)")
    );
}

enum class OverflowEnum {
    kAaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa,  //!< x
    /** @name Class 27 — Triggered Data Change Violation */
    kTriggeredDataChangeViolation = static_cast<std::int64_t>(SqlStateClass::kTriggeredDataChangeViolation),  //!< 27000
    /** @name Class 28 — Invalid Authorization Specification */
    kInvalidAuthorizationSpecification = static_cast<std::int64_t>(
        SqlStateClass::kInvalidAuthorizationSpecification
    ),  //!< 28000
};

template <typename T> requires(HasValue<T>)
void UseShortRequires(T& value) { value.Use(); }

template <typename ExtremelyLongTemplateParameterNameForFormatterRequires>
    requires(ExtremelyLongConceptNameWithoutLogicalOperatorsThatStillNeedsSubordinateLine<
        ExtremelyLongTemplateParameterNameForFormatterRequires
    >)
void UseLongRequires(ExtremelyLongTemplateParameterNameForFormatterRequires& value) { value.Use(); }

template <typename RevertedEvent>
    requires std::is_same_v<RevertedEvent, ::handlers::PaymentAuthorizationRevertFullSucceededEvent> ||
        std::is_same_v<RevertedEvent, ::handlers::PaymentAuthorizationRevertPartialSucceededEvent>
FlowMetadata OnReverted(const FlowMetadata& flow_metadata, const Event& event) { return {}; }

template <typename T> requires C<T>
void CompactRequiresPrefix();

template <typename T>
    requires requires {
        typename T::type;
    }
struct ForcedRequiresPrefix;

template <typename T>
bool RequiresTernaryContinuation = requires {
    typename T::value_type;
} ? Enabled<T> : false;

template <typename T>
auto RequiresCallContinuation = requires {
    typename T::value_type;
}(value);

template <typename T>
bool RequiresNestedContinuation = outer
    ? requires {
        typename T::value_type;
    } ? Enabled<T> : false
    : fallback;

template <typename T>
bool RequiresParenthesizedContinuation = (requires {
    typename T::value_type;
});

template <typename T>
bool EmptyRequiresTernaryContinuation = requires {} ? Enabled<T> : false;

void ConsumeMultilineRequiresItem() {
    Consume(
        first,
        requires {
            first + second;
            typename Type::value_type;
        },
        third
    );
}

void InvokeEmptyAndNonemptyLambdas() {
    []() {}();
    []() {
        First();
        Second();
    }();
}

struct EmptyDeclaredType {} emptyDeclaredType;

enum class EmptyDeclaredEnum {} emptyDeclaredEnum;

struct NonemptyDeclaredType {
    int value;
} nonemptyDeclaredType;

struct FirstDeclaredStruct {};

struct SecondDeclaredStruct {};

union FirstDeclaredUnion {};

union SecondDeclaredUnion {};

struct DeclaredStructValue {
    int number;
} declaredStructValue;

union DeclaredUnionValue {
    int number;
    float decimal;
} declaredUnionValue;

using BeforeGroupedConcept = int;

template <typename T>
concept GroupedConcept = true;

using AfterGroupedConcept = int;

template <typename T>
concept HasEnvironmentAndDependenciesConstructor =
    std::constructible_from<T, const EnvironmentHolder&, const handlers::Dependencies&>;

template <typename T>
concept HasQualifiedRequirements =
    std::same_as<typename T::template Rebind<Value>, ExpectedReboundValue> && requires(T value) {
        value.First();
        value.Second();
    };

template <typename T>
concept HasCommentedRequirements =
    /* constraint */ std::constructible_from<T, const EnvironmentHolder&, const handlers::Dependencies&>;

namespace ExplicitNamespaceAssignmentBoundary =
    ::first_namespace::second_namespace::third_namespace::fourth_namespace::last_namespace;

void QualifiedTemplatePrefixCohesion() {
    Prepare();
    AddFetcherHelpers<route_fetchers::ImpreciseTransportMotionModelFetcher<
        ::clients::contractor_transport::TransportType::kPedestrian
    >>(fetcher_helpers);
    Use<
        outer::Container<FirstArgument, SecondArgument>::template Rebind<AnotherArgument, YetAnotherArgument>::
            NestedType<LastArgument>
    >(first_argument, second_argument);
    auto value = qualified_models::Container<
        FirstTemplateArgumentWithLongName, SecondTemplateArgumentWithLongName, ThirdTemplateArgumentWithLongName
    >{first_value, second_value};
}

using QualifiedTemplateAlias = qualified_models::Container<
    FirstTemplateArgumentWithLongName, SecondTemplateArgumentWithLongName, ThirdTemplateArgumentWithLongName
>;

using DependentQualifiedTemplateAlias =
    typename outer::Container<FirstTemplateArgumentWithLongName, SecondTemplateArgumentWithLongName>::template Rebind<
        ThirdTemplateArgumentWithLongName, FourthTemplateArgumentWithLongName
    >::type;

void QualifiedTemplateParameter(
    const std::variant<
        first_namespace::FirstAlternativeTypeWithLongName, second_namespace::SecondAlternativeTypeWithLongName
    >& value
);

void PreserveSiblingBlankLines(int value) {
    First();

    Second();
    switch (value) {
        case 1:
            First();

            Second();
            break;
    }
}

void PreserveFinalBlockBlankLines(bool ready) {
    if (ready) {
        First();

    }
    try {
        Second();

    } catch (...) {
        Third();

    }
    auto callback = [] {
        Fourth();

    };

}

template <typename T>
concept PreserveRequirementBlankLines = requires {
    typename T::first;

    typename T::second;
};

ExtremelyLongQualifiedNamespace::ExtremelyLongTemplate<
    FirstLongTemplateArgument, SecondLongTemplateArgument, ThirdLongTemplateArgument
> storedSignatureComparisonValue;

ExtremelyLongQualifiedNamespace::ExtremelyLongTemplate<
    FirstLongTemplateArgument, SecondLongTemplateArgument, ThirdLongTemplateArgument
> BuildSignatureComparisonValue();

static const auto kPricesTransformsToSkip = std::unordered_map<std::string, std::unordered_set<std::string>>{
    {"price1", {"transform1", "transform2"}}, {"price2", {}}, {"price3", {"transform3", "unexisting"}}
};

using ConfigMetricAvailabilityResolver = bool (*)(std::string_view metricRef);
using RuntimeConfigDynamicItemVisitor = void (*)(void* context, std::string_view key, const void* item);
using RuntimeConfigEnsureDynamicItem = void* (*)(AppConfig& config, std::string_view key);
using RuntimeConfigFindDynamicItem = const void* (*)(const AppConfig& config, std::string_view key);
using MemberPointerAlias = ns::Value (ns::Owner::*);
using QualifiedFunctionTypeAlias = ns::Result(ns::Argument);
using TemplateFunctionTypeAlias = box::Result<int>(deep::ns::Argument);
using RuntimeConfigForEachDynamicItem =
    void (*)(const AppConfig& config, void* context, RuntimeConfigDynamicItemVisitor visitor);
using ZesDriver = void*;
using ZesInitFn = ZeResult (__cdecl*)(std::uint32_t);
using SlowPathCompilerCallModifierSpacingReproducer =
    VeryLongLevelZeroResultTypeName (__cdecl*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
typedef PDH_STATUS (*PdhAddEnglishCounterAFn)(PDH_HQUERY, LPCSTR, DWORD_PTR, PDH_HCOUNTER*);

typedef VeryLongReturnTypeNameForFunctionPointerGenerality (*VeryLongTypedefCallbackNameForFunctionPointerGenerality)(
    const Config& config, std::string_view name, RuntimeConfigDynamicItemVisitor visitor
);

using DumpValues = std::vector<std::pair<std::string, std::string>>;
using LayoutEditParameter = ::LayoutEditParameter;
using TextLayoutResult = ::TextLayoutResult;

using LayoutEditActiveRegionPayload = std::variant<
    LayoutEditCardRegion,
    LayoutEditWidgetRegion,
    LayoutEditGuide,
    LayoutEditContainerChildReorderRegion,
    LayoutEditGapAnchor,
    LayoutEditWidgetGuide,
    LayoutEditAnchorRegion,
    LayoutEditColorRegion
>;

struct LayoutEditAnchorKey {
    LayoutEditWidgetIdentity widget;
    std::variant<
        LayoutEditParameter,
        LayoutMetricEditKey,
        LayoutCardTitleEditKey,
        LayoutNodeFieldEditKey,
        LayoutContainerChildOrderEditKey
    > subject = LayoutEditParameter::MetricListBarHeight;
    std::variant<
        LayoutEditParameter,
        LayoutMetricEditKey,
        LayoutCardTitleEditKey,
        LayoutNodeFieldEditKey,
        LayoutContainerChildOrderEditKey
    > fallbackSubject;
    int anchorId = 0;
};

std::variant<
    LayoutEditParameter,
    LayoutMetricEditKey,
    LayoutCardTitleEditKey,
    LayoutNodeFieldEditKey,
    LayoutContainerChildOrderEditKey
> DefaultLayoutEditSubject();
void UseLayoutEditSubject(
    std::variant<
        LayoutEditParameter,
        LayoutMetricEditKey,
        LayoutCardTitleEditKey,
        LayoutNodeFieldEditKey,
        LayoutContainerChildOrderEditKey
    > subject
);

struct LayoutEditAnchorBinding {
    LayoutEditAnchorKey key;
    int value = 0;
    AnchorShape shape = AnchorShape::Circle;
    std::optional<LayoutEditAnchorDragSpec> drag =
        LayoutEditAnchorDragSpec{AnchorDragAxis::Vertical, AnchorDragMode::AxisDelta, 1.0};
};

AppConfig LoadConfig(const FilePath& path, bool includeOverlay = true, const ConfigParseContext& context = {});

ColorConfig& MutableColorField(void* owner, const RuntimeConfigFieldDescriptor& field) {
    return *reinterpret_cast<ColorConfig*>(static_cast<char*>(owner) + field.offset);
}

void StartLenovoSnapshot(void* contextPtr) {
    // Parenthesized initializer ambiguity: this parser shape formats as a function declaration.
    ResultType functionDeclaration(FirstType* first, SecondType& second);
    // Use extra parentheses around expression operands when parenthesized initialization is intended.
    std::unique_ptr<LenovoServiceSnapshotThreadContext> context(
        static_cast<LenovoServiceSnapshotThreadContext*>(contextPtr)
    );
}

// Expression/template ambiguity: parenthesize value template arguments that could parse as type-like arguments.
using TemplateValueWorkaround = Box<(Size(A * B))>;

bool TemplateExpressionWorkaround() { return (a < b) > (c); }

bool RecursiveCallableTemplateDefault(X a, X b, X c, X d, X e, X f) {
    return (a + b)<Outer<Inner<c>>>(d);
    return (a + b)<c>(d)<e>(f);
}

bool ParenthesizedCallableExpression(X a, X b, X c, X d) { return ((a + b) < c) > (d); }

void DeclarationTemplateDefault() {
    box<a, b> c;
    (box < a), (b > c);
}

void QualifiedLiteralTemplateDeclarations() {
    ns::Box<1, 2, true, false> object;
    ns::Box<1, 2, true, false>* pointer = nullptr;
    ns::Box<1, 2, true, false>& reference = object;
    ns::Outer<1, ns::Middle<2, ns::Inner<3, 4>>> nested;
    ns::Box<
        111111111111111111111111111111111111,
        222222222222222222222222222222222222,
        333333333333333333333333333333333333,
        444444444444444444444444444444444444
    > expanded;
}

HRESULT CreateWriteFactory(ComPtr<IDWriteFactory>& dwriteFactory_) {
    return DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(dwriteFactory_.ReleaseAndGetAddressOf())
    );
}

void GatewayAddress(const Gateway* gateway) {
    const sockaddr* address = gateway->Address.lpSockaddr;
    Use(address);
}

void ClearHistoryKeyIndexes(SystemSnapshot& snapshot) {
    for (uint16_t& encodedIndex : snapshot.retainedHistoryIndexByKey) {
        encodedIndex = 0;
    }
}

void test() {
    for (SpeexPreprocessState* state : preprocessStates) {
        speex_preprocess_state_destroy(state);
    }
}

void ManagedForEachLoop() {
    for each (SpeexPreprocessState* state in preprocessStates) {
        speex_preprocess_state_destroy(state);
    }
}

void ManagedReferenceSpacing(
    NativeType& nativeRef,
    NativeType&& nativeRvalueRef,
    NativeType*& pointerRef,
    NativeType*&& pointerRvalueRef,
    NativeType** pointerPointer,
    ManagedWidget^ managedHandle,
    ManagedWidget^% managedTrackingRef,
    ManagedWidget% managedReference
) {
    Use(
        nativeRef,
        nativeRvalueRef,
        pointerRef,
        pointerRvalueRef,
        pointerPointer,
        managedHandle,
        managedTrackingRef,
        managedReference
    );
}

ResultType NamespaceDeclaratorReferenceSpacing(FirstType* first, SecondType& second);

void LocalDeclaratorReferenceSpacing() {
    int directProduct((a * b), (c & d));
    ResultType local(FirstType* first, SecondType& second);
}

void RegisterStaticTextAnchor(
    const RenderRect&,
    const std::string&,
    TextStyleId,
    const TextLayoutOptions&,
    const LayoutEditAnchorBinding&,
    std::optional<LayoutEditParameter>,
    LayoutEditTargetOutline
) override {}

struct NetworkFooterWidgetConfig {
    int bottomGap{};  // config_meta: policy=non_negative_int

    bool operator==(const NetworkFooterWidgetConfig& other) const = default;
};

ColorConfig EmptyColor() { return {}; }

std::string_view LayoutNodeFieldEditTitle(const LayoutNodeFieldEditKey& key) {
    const LayoutNodeFieldEditDescriptor* descriptor = FindLayoutNodeFieldEditDescriptor(key);
    return descriptor != nullptr ? FindLocalizedText(descriptor->titleKey) : std::string_view{};
}

void TrackCoveredParameters() {
    std::array<bool, static_cast<size_t>(LayoutEditParameter::Count)> coveredColorParameters{};
    Use(coveredColorParameters);
}

void TrackFeatureLevels() {
    const std::array<D3D_FEATURE_LEVEL, 4> preferredFeatureLevels{
        D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
    };
    const std::array<D3D_FEATURE_LEVEL, 3>
        fallbackFeatureLevels{D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    const std::array<VeryLongTemplateArgumentNameForDirectInitialization, 3>
        bracedFeatureLevels{D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    std::vector<int> lengthInitializedValues((featureLevelCount));
    Use(preferredFeatureLevels, fallbackFeatureLevels, bracedFeatureLevels, lengthInitializedValues);
}

DashboardApp::DashboardApp(const DiagnosticsOptions& diagnosticsOptions, bool bringToFrontOnRun) :
    renderer_(trace_),
    diagnosticsOptions_(diagnosticsOptions),
    layoutEditController_(*this),
    shellUi_(std::make_unique<DashboardShellUi>(*this)),
    bringToFrontOnRun_(bringToFrontOnRun)
{
    renderer_.SetLiveAnimationEnabled(true);
}

TraceTimingScope::TraceTimingScope(TraceTimingScope&& other) noexcept :
    collector_(std::exchange(other.collector_, nullptr)),
    trace_(std::exchange(other.trace_, nullptr)),
    operation_(std::exchange(other.operation_, nullptr)),
    startedAt_(std::exchange(other.startedAt_, 0)) {}

int CardChromeWidget::PreferredHeight(const WidgetHost&) const { return 0; }

HANDLE OpenProbe(FilePath probePath) {
    HANDLE probe = CreateFileA(
        probePath.string().c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        CREATE_NEW,
        FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
        nullptr
    );
    return probe;
}

HBITMAP CreateBitmap(BITMAPINFOHEADER header) {
    void* bits = nullptr;
    HBITMAP colorBitmap =
        CreateDIBSection(nullptr, reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS, &bits, nullptr, 0);
    return colorBitmap;
}

void AttachCalloutBubble(Callout& callout, LayoutGuideSheetExitSide side) {
    callout.bubbleAttachment = RenderPoint{
        side == LayoutGuideSheetExitSide::Left ? callout.bubbleRect.right : callout.bubbleRect.left,
        callout.bubbleRect.Center().y
    };
}

double MaxSegmentGap(double totalSweep, double minSegmentSweep, int segmentCount) {
    const double maxSegmentGap = (std::max)(
        0.0,
        (totalSweep - (minSegmentSweep * static_cast<double>(segmentCount))) / static_cast<double>(segmentCount - 1)
    );
    return maxSegmentGap;
}

bool HasIdentifier(std::string identifier) { return !identifier.empty(); }

unsigned int PackedRgb(ColorConfig color) { return (color.rgba >> 8) & 0xFFFFFFu; }

void ReturnOnly() { return; }

void BuildSearchContext() {
    struct SearchContext {
        const AppConfig* config = nullptr;
        const std::optional<TargetMonitorInfo>* configuredMonitor = nullptr;
        DisplayMenuOption* options = nullptr;
        size_t capacity = 0;
        size_t count = 0;
        bool hasConfiguredWallpaper = false;
        bool isConfiguredAtOrigin = false;
    } context{&config, &configuredMonitor, options, capacity, 0, hasConfiguredWallpaper, isConfiguredAtOrigin};
    Use(context);
}

void StandaloneLockBlock(LightweightMutex& mutex, TelemetryUpdate update, HWND hwnd) {
    {
        const LightweightMutexLock lock(mutex);
        pendingTelemetryUpdate_ = update;
        hasPendingTelemetryUpdate_ = true;
    }

    if (hwnd != nullptr) {
        PostMessageA(hwnd, kTelemetryUpdateMessage, 0, 0);
    }
}

int UnarySigns(int value) {
    int negative = -value;
    int positive = +value;
    return value - -negative + +positive + (-negative) + (+positive);
}

void DiscardServiceResult(Service& service) { (void)StopServiceIfRunning(service.Get()); }

void StructuredBindingLoop(const BoardSelections& resolvedSelections) {
    auto [parameterLine, descriptionLine] = SplitTooltipLines(tooltipText);
    for (const auto& [logicalName, sensorName] : resolvedSelections.boardFanSensorNames) {
        Use(logicalName, sensorName);
    }
}

void SelectFocusedMetric(const FocusKey* focusKey) {
    if (const auto* metricCandidate = std::get_if<LayoutMetricEditKey>(&*focusKey)) {
        metricKey = *metricCandidate;
    }
}

LayoutEditTreeLeaf* FindFocusedLeaf(LayoutEditTreeNode& node, const FocusKey& focusKey) {
    if (node.leaf.has_value() && MatchesLayoutEditFocusKey(node.leaf->focusKey, focusKey)) {
        return &(*node.leaf);
    }
    return nullptr;
}

double NormalizeAngleCandidate(double angleDegrees) {
    for (double candidate : {angleDegrees - 360.0, angleDegrees + 360.0}) {
        Use(candidate);
    }
    return angleDegrees;
}

void PreserveWin32BooleanMacros() {
    int falseValue = FALSE;
    int trueValue = TRUE;
    bool standardFalse = false;
    bool standardTrue = true;
}

auto CompactEmptyBraceTernary(bool empty, std::string value) { return empty ? std::string{} : value; }

bool InitializerPaddingInSplitContext(const LayoutEditOverlayOwner& owner, const DragState& drag) {
    return owner.childIndex == drag.currentIndex && MatchesLayoutContainerEditKey(
        LayoutContainerEditKey{owner.key.editCardId, owner.key.nodePath},
        LayoutContainerEditKey{drag.key.editCardId, drag.key.nodePath}
    );
}

const auto noLookup = [](std::string_view) -> std::optional<ColorConfig> { return std::nullopt; };

const auto handled = [&result](INT_PTR value) {
    result = value;
    return true;
};

const auto appendTrialLeaders = [&](
    std::vector<TrialLeader>& leaders,
    const std::vector<size_t>& plannedIndexes,
    LayoutGuideSheetExitSide side,
    const LayoutGuideSheetCardPlacement& placement,
    const BlockLayout& block
) {
    Use(leaders, plannedIndexes, side, placement, block);
};

const auto appendEmbeddedRect = [&](
    const RenderRect& rect,
    const std::vector<LayoutEditOverlayOwner>* owners,
    LayoutEditOverlayAffordanceLayer artifactLayer
) {
    if (rect.IsEmpty()) {
        return;
    }
    Use(owners, artifactLayer);
};

const auto preserveLambdaSeparator = []() {
    FirstStep();

    SecondStep();
};

const auto findSectionIndex = [&lines](const std::string& sectionName) -> size_t {
    for (size_t i = 0; i < lines.size(); ++i) {
        if (Trim(lines[i]) == sectionName) {
            return i;
        }
    }
    return lines.size();
};

const auto ensureSection = [&lines, &findSectionIndex, shape](const std::string& sectionName) -> size_t {
    const size_t existingIndex = findSectionIndex(sectionName);
    if (existingIndex < lines.size()) {
        return existingIndex;
    }
    return lines.size();
};

const auto updateKey = [&lines, &ensureSection, &ensureSectionAfter, &findSectionEnd, shape](
    const std::string& sectionName, const std::string& key, const std::string& value
) {
    Use(sectionName, key, value);
};

const auto ensureSectionAfter = [&lines, &findSectionIndex, shape](
    const std::string& sectionName, const std::string& afterSectionName
) -> size_t {
    const size_t existingIndex = findSectionIndex(sectionName);
    if (existingIndex < lines.size()) {
        return existingIndex;
    }

    const size_t afterIndex = findSectionIndex(afterSectionName);
    return afterIndex;
};

const auto
    guideSheetLookup = [&config, activeTheme, &colorsSection](std::string_view name) -> std::optional<ColorConfig> {
        if (std::optional<ColorConfig> themeColor = FindThemeToken(*activeTheme, name); themeColor.has_value()) {
            return themeColor;
        }
        return FindColorFieldByKey(RuntimeConfigFields(colorsSection), &config.layout.colors, name);
    };

void LambdaGeneralityCases(int left, int right) {
    auto twoParameterLambda = [](int left, int right) { return left + right; };
    auto twoCaptureLambda = [left, right](int value) { return left + right + value; };
    auto splitParameterSingleStatementLambda = [](
        int firstParameterNameThatForcesTheLambdaHeaderToSplit,
        int secondParameterNameThatForcesTheLambdaHeaderToSplit,
        int thirdParameterNameThatForcesTheLambdaHeaderToSplit
    ) {
        return 1;
    };
    Call(
        firstVeryLongArgumentName,
        [](int value) {
            Prepare(value);
            return value + 1;
        },
        secondVeryLongArgumentName
    );
    std::array callbacks{
        firstVeryLongArgumentName,
        [](int value) {
            Prepare(value);
            return value + 1;
        },
        secondVeryLongArgumentName
    };
    Use(twoParameterLambda, twoCaptureLambda, splitParameterSingleStatementLambda, callbacks);
}

void LambdaCapturePrefixDepthPreference() {
    Visit([&](
        const VeryLongQualifiedCalculationTypeForLambdaCaptureBreakPreferenceWithAdditionalSuffixMoreId& calculation
    ) {
        Use(calculation);
    });
    Visit([&context](
        const VeryLongQualifiedCalculationTypeForLambdaCaptureBreakPreferenceWithAdditionalSuffixMoreId& calculation
    ) {
        Use(calculation);
    });
}

void TrailingReturnTypeBreaks() {
    Use([first_capture_with_long_name, second_capture_with_long_name, third_capture_with_long_name]() ->
        namespace_name::Result
    {
        Prepare();
        return {};
    });
    Use([first_capture_with_long_name, second_capture_with_long_name, third_capture_with_long_name]() noexcept ->
        const namespace_name::Result&
    {
        Prepare();
        return result;
    });
    auto callback =
        [first_capture_with_long_name, second_capture_with_long_name, third_capture_with_long_name]<class T>(
            T value
        ) -> namespace_name::Result<T> {
            Prepare();
            return value;
        };
}

auto ComputeResultForCurrentEnvironmentAndConfiguration() noexcept ->
    const application::dispatch::DeliveryCalculationResult&
{
    Prepare();
    return result;
}
auto ComputeResultForCurrentEnvironmentAndConfiguration() noexcept ->
    const application::dispatch::DeliveryCalculationResult&;

struct TrailingReturnMembers {
    virtual auto ComputeResultForCurrentEnvironmentAndConfiguration() const noexcept ->
        const application::dispatch::DeliveryCalculationResult& = 0;
    auto ComputeResultForCurrentEnvironmentAndConfiguration() & ->
        const application::dispatch::DeliveryCalculationResult& = delete;
};

template <class T>
auto ComputeResultForCurrentEnvironmentAndConfiguration(
    T value
) -> typename application::dispatch::Result<T> requires C<T> {
    Prepare();
    return value;
}
template <class T>
auto ComputeResultForCurrentEnvironmentAndConfiguration() noexcept ->
    typename application::dispatch::Result<T> requires C<T>
{
    Prepare();
    return value;
}

void LongLambdaCapturePrefixMaySplit() {
    Visit([
        firstVeryLongLambdaCaptureName,
        secondVeryLongLambdaCaptureName,
        thirdVeryLongLambdaCaptureName,
        fourthVeryLongLambdaCaptureName
    ](int value) {
        Use(value);
    });
}

void LambdaHeaderCompactTailIsDepthIndependent() {
    Visit(first, [](
        const IntentionallyLongParameterTypeForLambdaHeaderScoring& first,
        const IntentionallyLongParameterTypeForLambdaHeaderScoring& second
    ) {
        Use(first, second);
    });
    Visit(first, Wrapper(([](
        const IntentionallyLongParameterTypeForLambdaHeaderScoring& first,
        const IntentionallyLongParameterTypeForLambdaHeaderScoring& second
    ) {
        Use(first, second);
    })));
}

auto FinalLambdaHeaderBreakSelectedByScore(const handlers::PriceFor& priceFor) -> const Sequence& {
    return variant::Visit(
        plan,
        [](const Sequence& sequence) -> const Sequence& { return sequence; },
        [&](const AgentPlan& agentPlan) -> const Sequence& {
            switch (priceFor) {
                case handlers::PriceFor::kPerformer: {
                    return agentPlan.performerSequence;
                }
                case handlers::PriceFor::kClient: {
                    return agentPlan.clientSequence;
                }
            }
        }
    );
}

bool NestedLambdaContinuationIndent() {
    return firstOperandWithAnExtremelyLongNameThatNearlyConsumesTheEntireConfiguredLineWidthAllByItselfAndKeepsGoing !=
        nullptr &&
        call(firstArgumentWithEnoughLength, secondArgumentWithEnoughLength, [&](const Node& node) {
            return node.member != nullptr;
        });
}

void PreferRootBreakBeforeNestedLambda() {
    const bool found = model.nodes != nullptr &&
        std::any_of(model.nodes->begin(), model.nodes->end(), [&](const FormatBreakNode& node) {
            return node.declarationValueOwner != nullptr && DeclarationScopeItem(node.declarationValueOwner) == item;
        });
    const bool matched = context.currentValue == expectedValue ||
        std::any_of(context.values->begin(), context.values->end(), [&](const FormatBreakNode& node) {
            return node.declarationValueOwner != nullptr && DeclarationScopeItem(node.declarationValueOwner) == item;
        });
}

bool StructuralLogicalBreak() {
    return node.kind == SyntaxNodeKind::PreprocCall &&
        SyntaxNodeKindFromPreprocessorDirectiveLine(TrimLeadingWhitespace(node.text)) ==
            SyntaxNodeKind::PreprocessorDirectivePragma;
}

void StructuralAssignmentBreak() {
    if (condition) {
        chain->chainKind = (operatorKind == SyntaxNodeKind::LessLess || operatorKind == SyntaxNodeKind::GreaterGreater)
            ? FormatBreakChainKind::StreamBeforeOperator
            : FormatBreakChainKind::AfterOperator;
    }
}

void StructuralMemberChainBreak() {
    if (condition) {
        bucket
            .events
            .erase(bucket.events.begin(), bucket.events.begin() + static_cast<std::ptrdiff_t>(bucket.firstEvent));
    }
}

auto CrossBlockMemberChain(auto source) {
    return source
        .and_then([&](auto kind) {
            switch (kind) {
                case 1:
                    return 1;
                default:
                    return 0;
            }
        })
        .value_or(0);
}

auto CrossBlockBinaryChain(auto first, auto last) {
    return first +
        Invoke([&] {
            switch (first) {
                case 1:
                    return 1;
                default:
                    return 0;
            }
        }) +
        last;
}

void CrossBlockStreamChain(auto& stream, auto tail) {
    stream
        << Invoke([&] {
            switch (tail) {
                case 1:
                    return 1;
                default:
                    return 0;
            }
        })
        << tail;
}

auto CrossBlockNestedTernaryChain(bool firstCondition, bool secondCondition, auto second, auto last) {
    return firstCondition
        ? Invoke([&] {
            switch (second) {
                case 1:
                    return 1;
                default:
                    return 0;
            }
        })
        : secondCondition
            ? second
            : last;
}

auto CrossBlockSingleTernary(bool condition, auto last) {
    return condition
        ? Invoke([&] {
            switch (last) {
                case 1:
                    return 1;
                default:
                    return 0;
            }
        })
        : last;
}

auto CrossBlockCommaChain(auto first, auto last) {
    return (
        first,
        Invoke([&] {
            switch (last) {
                case 1:
                    return 1;
                default:
                    return 0;
            }
        }),
        last
    );
}

constexpr int kPrimaryFlag = 1;
constexpr int kSecondaryFlag = 2;
constexpr int kTertiaryFlag = 4;
// Shared telemetry update cadence and live animation duration.
inline constexpr auto kTelemetryRefreshInterval = std::chrono::milliseconds(250);
inline constexpr double kTelemetryRefreshIntervalSeconds =
    static_cast<double>(kTelemetryRefreshInterval.count()) / 1000.0;

constexpr std::string_view kRuntimePlaceholderMetricId = "nothing";

const MetricDefinitionConfig kRuntimePlaceholderMetricDefinition{
    std::string(kRuntimePlaceholderMetricId), MetricDisplayStyle::Scalar, false, 1.0, "", "Nothing"
};

constexpr FormatTableRow kFormatRows[] = {
    {
        "alpha.metric.row.with.extra.detail.and.column.limit.coverage",
        100,
        200,
        kPrimaryFlag | kSecondaryFlag | kTertiaryFlag
    },
    {"beta.metric.row.with.extra.detail", 300, 400, kPrimaryFlag | kTertiaryFlag},
    {"gamma.metric.row", 500, 600, kSecondaryFlag}
};

constexpr FormatTableRow kInitializerChainRows[] = {{
    "chain.metric.row.with.extra.detail",
    100,
    200,
    firstInitializerFlagWithVeryLongName |
        secondInitializerFlagWithVeryLongName |
        thirdInitializerFlagWithVeryLongName |
        fourthInitializerFlagWithVeryLongName
}};

static constexpr OutputPath kOutputPaths[] = {
    {
        &DiagnosticsOptions::trace,
        &DiagnosticsOptions::tracePath,
        &DiagnosticsSession::tracePath_,
        kDefaultTraceFileName
    },
    {&DiagnosticsOptions::dump, &DiagnosticsOptions::dumpPath, &DiagnosticsSession::dumpPath_, kDefaultDumpFileName},
    {
        &DiagnosticsOptions::screenshot,
        &DiagnosticsOptions::screenshotPath,
        &DiagnosticsSession::screenshotPath_,
        kDefaultScreenshotFileName
    }
};

void DiagnosticsSession::ResolveOutputPathMember(const OutputPath& outputPath, const FilePath& workingDirectory) {
    this->*outputPath.resolvedPath =
        ResolveDiagnosticsOutputPath(workingDirectory, options_.*outputPath.configuredPath, outputPath.defaultFileName);
}

inline constexpr std::array<ColorDialogControls, 4> kColorDialogControls = {{
    {IDC_LAYOUT_EDIT_COLOR_RED_LABEL, IDC_LAYOUT_EDIT_COLOR_RED_EDIT, IDC_LAYOUT_EDIT_COLOR_RED_SLIDER, "red"},
    {IDC_LAYOUT_EDIT_COLOR_GREEN_LABEL, IDC_LAYOUT_EDIT_COLOR_GREEN_EDIT, IDC_LAYOUT_EDIT_COLOR_GREEN_SLIDER, "green"},
    {IDC_LAYOUT_EDIT_COLOR_BLUE_LABEL, IDC_LAYOUT_EDIT_COLOR_BLUE_EDIT, IDC_LAYOUT_EDIT_COLOR_BLUE_SLIDER, "blue"},
    {IDC_LAYOUT_EDIT_COLOR_ALPHA_LABEL, IDC_LAYOUT_EDIT_COLOR_ALPHA_EDIT, IDC_LAYOUT_EDIT_COLOR_ALPHA_SLIDER, "alpha"}
}};

int kAlignedAssignment = 1;
int kMuchLongerAlignedAssignment = 2;
int kTrailingComment = 1;            // short
int kMuchLongerTrailingComment = 2;  // long

using AlignedTrailingCommentTypes = TypeList<  //
    ShortType,                                 //
    MuchLongerType                             //
>;

auto kAlignedTrailingCommentRows = RowList{
    {1, 2},     // first
    {100, 200}  // second
};

int kSingleTrailingComment = 0;  // single

int kTrailingCommentOverflowAnchorWithAnIntentionallyLongDeclarationName = 1;  // x
int kTrailingCommentOverflowShort = 2;  // this explanation prevents alignment within the line limit

class BenchmarkLikeHost {
    bool ApplyMetricListOrder(
        const LayoutEditWidgetIdentity& widget, const std_fixture::vector<std_fixture::string>& metricRefs
    ) override {
        return true;
    }
};

int ShortNonEmpty() { return 1; }

int CompactSingleStatementFunction() { return 1; }

struct CompactCallableBodyFixture {
    CompactCallableBodyFixture(int value) : value_(value) { Initialize(); }
    ~CompactCallableBodyFixture() { Cleanup(); }
    int Value() const { return value_; }

    int value_;
};

int VeryLongSingleStatementFunctionNameThatCannotKeepItsCompleteCallableHeaderAndBodyOnOnePhysicalLine(int value) {
    return value;
}

void MultiStatementFunctionBody() {
    First();
    Second();
}

void BlockBearingSingleStatementFunctionBody(bool ready) {
    if (ready) {
        Run();
    }
}

void CommentedSingleStatementFunctionBody() {
    // body comment
    Run();
}

auto compactSingleStatementLambda = []() { return 1; };
auto blockBearingSingleStatementLambda = []() {
    if (ready) {
        Run();
    }
};

namespace CompactMacroBodies {

#define MANY_STEPS(value) \
    First(value);         \
    Second(value);
void UnconfiguredCall() { MANY_STEPS(value) }
void ConfiguredCall() { FORMAT_SEMILESS_INC(value) }
void ConfiguredBare() { FORMAT_ITEM_RESET }

auto callback = [] { MANY_STEPS(value) };
auto configured_callback = [] { FORMAT_ITEM_RESET };

struct Methods {
    Methods() { MANY_STEPS(value) }
    ~Methods() { FORMAT_ITEM_RESET }
    void Run() { FORMAT_SEMILESS_INC(value) }
};

void LongSingleMacroBodyWithAHeaderAndArgumentThatCannotFitOnOneLine() {
    MANY_STEPS(argument_with_a_deliberately_long_descriptive_name)
}
void MultipleMacros() {
    MANY_STEPS(first)
    MANY_STEPS(second)
}
void CommentedMacro() {
    // Keep the comment inside the expanded body.
    MANY_STEPS(value)
}
void ConditionalMacro() {
#if ENABLE_MACRO
    MANY_STEPS(value)
#endif
}
void NestedLambda() {
    Invoke([] { MANY_STEPS(value) });
}
void LoopBody() {
    while (ready) {
        FORMAT_SEMILESS_INC(value)
    }
}
#define GENERATED_MACRO_BODY(Name) void Name() { FORMAT_SEMILESS_INC(value) }

}

void EmptyFunction() {}
void EmptyFunctionPairA() {}
void EmptyFunctionPairB() {}

std::string FormatNamedMenuLabel(std::string_view name, std::string_view description) {
    return description.empty() ? std::string(name) : FormatText(
        "%.*s - %.*s",
        static_cast<int>(name.size()),
        name.data(),
        static_cast<int>(description.size()),
        description.data()
    );
}

void PreferOuterCallBreakForSingleArgument() {
    UseAVeryLongCallNameThatPushesPastLimit(
        DecorateValueWithLongName(firstValueWithLongName && SingleArgumentCallWithLongName(secondValueWithLongName))
    );
}

void BuildLayoutEditTargetMenuLabel(const LayoutEditTarget* layoutEditTarget) {
    if (layoutEditTarget != nullptr) {
        if (layoutEditTarget->payload.kind == TooltipPayloadKind::LayoutEdit) {
            std::string label;
            const auto focusKey = TooltipPayloadFocusKey(layoutEditTarget->payload);
            if (label.empty() && focusKey.has_value() && std::holds_alternative<LayoutCardTitleEditKey>(*focusKey)) {
                label = BuildLayoutEditMenuLabel("card title");
            } else if (
                label.empty() && focusKey.has_value() && std::get_if<LayoutNodeFieldEditKey>(&*focusKey) != nullptr
            ) {
                label = BuildLayoutEditMenuLabel("node field");
            } else if (
                label.empty() && focusKey.has_value() && std::holds_alternative<LayoutContainerEditKey>(*focusKey)
            ) {
                label = BuildLayoutEditMenuLabel("layout container");
            }
        }
    }
}

void BuildTitlebarTooltipControls() {
    const struct {
        DashboardTitlebarTooltipControl control;
        const RECT& rect;
    } controls[] = {
        {DashboardTitlebarTooltipControl::Close, closeRect},
        {DashboardTitlebarTooltipControl::Display, displayRect},
        {DashboardTitlebarTooltipControl::EditLayout, editLayoutRect},
        {DashboardTitlebarTooltipControl::Layout, layoutComboRect},
        {DashboardTitlebarTooltipControl::Theme, themeComboRect},
        {DashboardTitlebarTooltipControl::AppMenu, appMenuRect}
    };
}

const char* SelectRevertLabel(bool isFontsSection, bool isThemeSection, bool isLayoutSection, bool isMetricsSection) {
    return isFontsSection ? "Revert Font Changes"
        : isThemeSection ? "Revert Theme"
        : isLayoutSection ? "Revert Layout"
        : isMetricsSection ? "Revert Metrics"
        : "Revert Field";
}

std::string SelectCurrentSensorName(const BoardConfig& board, const std::string& logicalName) {
    auto currentIt = board.temperatureSensorNames.find(logicalName);
    const std::string currentValue =
        currentIt != board.temperatureSensorNames.end() && !currentIt->second.empty() ? currentIt->second : logicalName;
    return currentValue;
}

const char* LayoutGuideAxisSizingKey(const LayoutGuide* guide) {
    return guide->axis == LayoutGuideAxis::Horizontal
        ? "overview_horizontal_sizing_guide"
        : "overview_vertical_sizing_guide";
}

std::optional<double> LayoutEditAnchorValue(const LayoutEditAnchor* anchor) {
    return LayoutEditAnchorParameter(anchor->key).has_value()
        ? std::optional<double>(static_cast<double>(anchor->value))
        : std::nullopt;
}

size_t SelectConfigSectionStart(const std::string& sectionName) {
    size_t sectionStart = sectionName == "[gpu]" ? ensureSectionAfter(sectionName, "[display]")
        : sectionName == "[network]" ? ensureSectionAfter(sectionName, "[gpu]")
        : sectionName == "[storage]" ? ensureSectionAfter(sectionName, "[network]")
        : sectionName == "[board]" ? ensureSectionAfter(sectionName, "[storage]")
        : sectionName == "[metrics]" ? ensureSectionAfter(sectionName, "[board]")
        : ensureSection(sectionName);
    return sectionStart;
}

bool IsNamedColorField(const RuntimeConfigFieldDescriptor& field, std::string_view name) {
    if (
        field.kind == RuntimeConfigFieldValueKind::HexColor &&
        std::string_view(field.key, field.keyLength) == name &&
        field.keyLength > 0
    ) {
        return true;
    }
    return false;
}

void EnumerateUninstallChildren(HKEY uninstallKey) {
    while (
        RegEnumKeyExA(uninstallKey, index, childName, &childNameLength, nullptr, nullptr, nullptr, nullptr) ==
            ERROR_SUCCESS
    ) {
        ++index;
    }
}

bool HasMissingReflectionMembers(const ReflectionContext* context) {
    if (
        context->initializeMethod == nullptr ||
        context->getCurrentMethod == nullptr ||
        context->titleProperty == nullptr ||
        context->valueProperty == nullptr
    ) {
        return true;
    }
    return false;
}

void CollectLayoutEditHighlights(const DashboardOverlayState& overlayState, const LayoutEditAnchorRegion& region) {
    const auto* special = std::get_if<LayoutEditSelectionHighlightSpecial>(&*overlayState.selectedTreeHighlight);
    if (MatchesLayoutEditSelectionHighlight(*overlayState.selectedTreeHighlight, region.key) || (
        special != nullptr &&
        *special == LayoutEditSelectionHighlightSpecial::AllTexts &&
        LayoutEditAnchorParameter(region.key).has_value() &&
        IsFontEditParameter(*LayoutEditAnchorParameter(region.key))
    )) {
        appendHighlight(region, true);
    }
}

void SplitOperatorChainPartsLineByLine() {
    const int metricValue = firstValue + builder.WithSource(sourceValue).BuildMetricValue(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    );
    const int chainedMetricValue = firstValue +
        builder.WithSource(sourceValue).BuildMetricValue(
            firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
        ) +
        finalValueWithLongName;
    const bool found = currentKey == layoutLookupTable[ComputeLayoutKeyIndex(
        firstKeyPartWithLongName,
        secondKeyPartWithLongName,
        thirdKeyPartWithLongName,
        fourthKeyPartWithLongName,
        fifthKeyPartWithLongName
    )];
    const RenderRect bounds = baseBounds | RenderRect{
        leftValueWithLongName,
        topValueWithLongName,
        rightValueWithLongName,
        bottomValueWithLongName,
        extraValueWithLongName,
        finalValueWithLongName
    };
    const bool loaded = !LoadString(values, DumpKey(historyPrefix, ".series_ref"), history.seriesRef, error) ||
        !LoadDoubleArrayField(values, DumpKey(historyPrefix, ".samples"), history.samples, error) ||
        !LoadDoubleArrayField(
            values, DumpKey(historyPrefix, ".throughput_live_samples"), history.throughputLiveSamples, error
        ) ||
        !LoadDouble(values, DumpKey(historyPrefix, ".throughput_bucket_total"), history.throughputBucketTotal, error) ||
        !LoadUnsigned(
            values,
            DumpKey(historyPrefix, ".throughput_bucket_sample_count"),
            history.throughputBucketSampleCount,
            error
        );
}

void GoogletestMemberCallChains() {
    value_pos = thread_local_values
        .insert(std::make_pair(
            thread_local_instance,
            std::shared_ptr<ThreadLocalValueHolderBase>(thread_local_instance->NewValueForCurrentThread())
        ))
        .first;
    ::testing::UnitTest::GetInstance()
        ->parameterized_test_registry()
        .GetTestSuitePatternHolder<test_suite_name>(
            GTEST_STRINGIFY_(test_suite_name), ::testing::internal::CodeLocation(__FILE__, __LINE__)
        )
        ->AddTestPattern(
            GTEST_STRINGIFY_(test_suite_name),
            GTEST_STRINGIFY_(test_name),
            new ::testing::internal::TestMetaFactory<GTEST_TEST_CLASS_NAME_(test_suite_name, test_name)>(),
            ::testing::internal::CodeLocation(__FILE__, __LINE__)
        );
}

bool TernaryBranchCommentIndent(bool a, bool b, bool c) {
    bool value = a
        ?
        // true case
        b
        : c;
    return value;
}

bool TernaryFalseBranchCommentIndent(bool a, bool b, bool c) {
    bool value = a ? b :
    // false case
    c;
    return value;
}

void UniversalBreakSelectionCases() {
    const int singleBinaryValue = firstValue + BuildValue(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    );
    const int tailCallChainValue = firstValue + secondValue + BuildValue(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    );
    const int sameOperatorChainValue = firstValue +
        BuildValue(
            firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
        ) +
        finalValueWithLongName;
    const int nestedTieValue = OuterValue(
        FirstValue(firstArgumentWithLongName, secondArgumentWithLongName),
        SecondValue(thirdArgumentWithLongName, fourthArgumentWithLongName),
        finalArgumentWithLongName
    );
    const int singleTernaryValue = conditionWithLongName
        ? BuildValue(firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName)
        : fallbackValueWithLongName;
    const int ternaryChainValue = firstConditionWithLongName
        ? firstValueWithLongName
        : secondConditionWithLongName
            ? BuildValue(firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName)
            : fallbackValueWithLongName;
    const int tailTernaryChainValue = firstConditionWithLongName ? firstValueWithLongName : BuildValue(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    );
    const int ternaryTrueBranchChainValue = firstConditionWithLongName
        ? secondConditionWithLongName ? firstValueWithLongName : secondValueWithLongName
        : fallbackValueWithLongName;
    UseTemplate<
        FirstTemplateArgumentWithLongName, SecondTemplateArgumentWithLongName, ThirdTemplateArgumentWithLongName
    >();
    AppConfig config = extraTemplate.empty()
        ? LoadConfig(GetRuntimeConfigPath(), !options.defaultConfig, context)
        : LoadConfigWithExtraTemplate(GetRuntimeConfigPath(), !options.defaultConfig, context, extraTemplate);
}

const char* PickParenthesizedTernary(const State& state) {
    return (!state.first_value.has_value() ? "First value" : (!state.second_value.has_value() ? "Second value" : (
        !state.third_value.has_value()
            ? "Third value"
            : (!state.fourth_value.has_value() ? "Fourth value" : throw Error())
    )));
}

int ParenthesizedOperatorPieces() {
    return firstLongOuterOperandForParenthesizedOperatorPieces + (
            secondExtraLongInnerOperandForParenthesizedOperatorPieces +
            thirdExtraLongInnerOperandForParenthesizedOperatorPieces
        ) +
        fourthLongOuterOperandForParenthesizedOperatorPieces;
}

void TrailingListExpansionCases() {
    UseTrailingListExpansion(firstValue, secondValue, BuildValue(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    ));
    UseTrailingListExpansion(firstValue, secondValue, FormatTableRow{
        "tail.list.row.with.extra.detail",
        100,
        200,
        firstInitializerFlagWithVeryLongName |
            secondInitializerFlagWithVeryLongName |
            thirdInitializerFlagWithVeryLongName |
            fourthInitializerFlagWithVeryLongName
    });
    UseTrailingListExpansion(firstValue, secondValue, conditionWithLongName ? firstValueWithLongName : BuildValue(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    ));
    UseTrailingListExpansion(
        firstValue,
        secondValue,
        firstReallyLongEqualityOperandForTrailingListExpansion ==
            secondReallyLongEqualityOperandForTrailingListExpansion
    );
    const int compactMaxTailExpansion = std::max(0, ComputeTrailingMaximumCandidate(
        firstArgumentWithLongName, secondArgumentWithLongName, thirdArgumentWithLongName, fourthArgumentWithLongName
    ));
}

ColorMixParseResult ParseColorMixParts(const std::vector<std::string>& parts) {
    ColorMixParseResult parsed{};
    if (parts.size() != 2) {
        return std::nullopt;
    }
    const double amount = ParseDoubleOrDefault(parts[0], std::numeric_limits<double>::quiet_NaN());

    if (!std::isfinite(amount) || amount < 0.0 || amount > 1.0) {
        return std::nullopt;
    }
    parsed.mix = ColorMixExpression{parts[1], amount};
    return parsed;
}

bool EqualStringVectors(const void* address, const void* compareAddress) {
    return *reinterpret_cast<const std::vector<std::string>*>(address) ==
        *reinterpret_cast<const std::vector<std::string>*>(compareAddress);
}

[[noreturn]] void FailWithAttribute(const char* message) { throw Error(message); }

void FormatterSelfBreakCases() {
    if (
        tokens[statementStart].text == "for" ||
        tokens[statementStart].text == "while" ||
        tokens[statementStart].text == "switch"
    ) {
        return;
    }
    if (next < tokens.size() && tokens[next].kind == TokenKind::Word && (
        tokens[next].text == "else" ||
        tokens[next].text == "catch" ||
        tokens[next].text == "finally" ||
        (tokens[next].text == "while" && closedBlock.kind == BlockKind::DoStatement)
    )) {
        return;
    }
    if (
        pendingTokens_.empty() &&
        pendingPrefix_.empty() &&
        IsTrailingCommentAfterEmittedClose(tokens, index) &&
        !outputLines_.empty()
    ) {
        return;
    }
}

void ApplyLayoutEditColorExpression(AppConfig& config, const LayoutEditParameter* parameter) {
    if (parameter == nullptr) {
        return;
    } else if (
        const auto currentColor = FindLayoutEditParameterColorConfigValue(config, *parameter);
        currentColor.has_value() && *currentColor != nullptr
    ) {
        colorExpressionValue = TooltipColorExpression(**currentColor);
    }
}

bool ConfigureDisplayGuard(
    DisplayState& state, DisplayOption option, DashboardShellHost& shell, UpdatedConfig updatedConfig
) {
    if (!::ConfigureDisplay(
        updatedConfig, state.telemetryUpdate.dump, option.fittedScale, shell.TraceLog(), shell.WindowHandle()
    )) {
        return true;
    }
    return false;
}

void GenericNestedCallDelimiterCombining() {
    CallA(CallB(
        firstNestedCallArgumentWithLongName,
        secondNestedCallArgumentWithLongName,
        thirdNestedCallArgumentWithLongName,
        fourthNestedCallArgumentWithLongName,
        fifthNestedCallArgumentWithLongName
    ));
}

int MeasureHexLabelWidth(HWND hwnd) {
    const int hexLabelWidth = MeasureTextWidthForControl(
        hwnd, IDC_LAYOUT_EDIT_COLOR_HEX_LABEL, ReadDialogControlText(hwnd, IDC_LAYOUT_EDIT_COLOR_HEX_LABEL)
    ) +
        8;
    return hexLabelWidth;
}

int MeasureTextBlockRight(const RenderRect& measureRect, const std::wstring& wideText, const TextStyle& style) {
    const int width = std::max(0, static_cast<int>(
        MeasureTextBlockD2D(
            measureRect,
            wideText,
            style,
            TextLayoutOptions::SingleLine(TextHorizontalAlign::Leading, TextVerticalAlign::Center),
            nullptr
        ).textRect.right
    ));
    return width;
}

size_t CountLeftCards(
    const std::vector<int>& cardPlanned,
    const std::vector<Callout>& plannedCalloutDetails,
    const std::vector<CardPlacement>& cardPlacements,
    size_t cardIndex
) {
    const size_t leftCount = cardPlanned.size() == 1
        ? (
            plannedCalloutDetails[cardPlanned.front()].target.Center().x <
                cardPlacements[cardIndex].sourceRect.Center().x ? 1 : 0
        )
        : cardPlanned.size() / 2;
    return leftCount;
}

RenderRect BuildGuideSheetTargetRect(
    const PlannedCallout& planned, const std::vector<CardPlacement>& cardPlacements, double dx, double dy
) {
    const RenderRect targetRect = cardPlacements[planned.cardIndex].overview
        ? TransformRect(
            planned.target, cardPlacements[planned.cardIndex].sourceRect, cardPlacements[planned.cardIndex].destRect
        )
        : OffsetRenderRect(planned.target, dx, dy);
    return targetRect;
}

double ComputeBackgroundWeight(const Geometry& geometry, double sampleX, double sampleY, double denom) {
    const double backgroundWeight = (
        (geometry.topY - geometry.bottomY) * (sampleX - geometry.bottomX) +
        (geometry.bottomX - geometry.rightX) * (sampleY - geometry.bottomY)
    ) / denom;
    return backgroundWeight;
}

double SampleSupersampledX(int x, int sx, int iconSize) {
    const double sampleX = (static_cast<double>(x) + (static_cast<double>(sx) + 0.5) / kSupersample) * 256.0 /
        static_cast<double>(iconSize);
    return sampleX;
}

void BuildTrianglePoints(const RECT& rect, const Geometry& geometry) {
    POINT points[] = {
        {
            rect.left + static_cast<LONG>(std::lround(geometry.leftX)),
            rect.top + static_cast<LONG>(std::lround(geometry.topY))
        }, {
            rect.left + static_cast<LONG>(std::lround(geometry.rightX)),
            rect.top + static_cast<LONG>(std::lround(geometry.topY))
        }, {
            rect.left + static_cast<LONG>(std::lround(geometry.bottomX)),
            rect.top + static_cast<LONG>(std::lround(geometry.bottomY))
        }
    };
    Use(points);
}

void AddWidgetAnimation(PresentationAnimation animation, TargetState targetState) {
    WidgetAnimationsForLayer(currentWidgetAnimationLayer_).push_back(
        DashboardPresentationAnimation{std::move(animation), std::move(targetState), currentWidgetAnimationTranslation_}
    );
}

void AddMetricDefinition(MetricsConfig& metrics) {
    metrics
        .definitions.push_back(MetricDefinitionConfig{"gpu.load", MetricDisplayStyle::Percent, true, 0.0, "%", "Load"});
}

int BracedReceiverChain(
    int firstCoordinateWithLongName,
    int secondCoordinateWithLongName,
    int thirdCoordinateWithLongName,
    int y,
    int deltaX,
    int deltaY
) {
    return RenderPoint{firstCoordinateWithLongName + secondCoordinateWithLongName + thirdCoordinateWithLongName, y}
        .OffsetBy(deltaX, deltaY).x;
}

void DrawGuideDot(RenderHost& renderer, int x, int y, int dotLength, int right, int strokeWidth) {
    renderer
        .Renderer()
        .FillSolidRect(RenderRect{x, y, std::min(x + dotLength, right), y + strokeWidth}, RenderColorId::LayoutGuide);
}

void DrawGuideDotFromAdapter(
    RenderHost& renderer, RenderState& state, int x, int y, int dotLength, int right, int strokeWidth
) {
    RenderHostAdapter{renderer, state}
        .Renderer()
        .FillSolidRect(RenderRect{x, y, std::min(x + dotLength, right), y + strokeWidth}, RenderColorId::LayoutGuide);
}

void RegisterStaticEditAnchor(
    RenderHost& renderer,
    Widget& widget,
    const RenderRect& barRect,
    const RenderRect& anchorRect,
    const Config& config,
    int rowIndex,
    int anchorCenterX,
    int anchorCenterY
) {
    renderer.EditArtifacts().RegisterStaticEditAnchor(LayoutEditAnchorRegistration{
        .key = LayoutEditAnchorKey{
            LayoutEditWidgetIdentity{widget.cardId, widget.editCardId, widget.nodePath},
            WidgetHost::LayoutEditParameter::MetricListBarHeight,
            rowIndex
        },
        .targetRect = barRect,
        .anchorRect = anchorRect,
        .shape = AnchorShape::Circle,
        .value = config.barHeight,
        .drag = LayoutEditAnchorDrag::AxisDelta(AnchorDragAxis::Horizontal, RenderPoint{anchorCenterX, anchorCenterY})
    });
}

void AddThemeColorLeaf(
    Theme* theme, std::string token, LayoutEditTreeNode& leafNode, const LayoutEditTreeNode& sectionNode
) {
    leafNode.leaf.emplace(LayoutEditTreeLeaf{
        ThemeColorEditKey{theme->name, token},
        sectionNode.label,
        token,
        leafNode.descriptionKey,
        configschema::ValueFormat::ColorHex,
    });
}

void AssignCompactBracedConstructor(LayoutEditGapAnchor& outerMarginAnchor) {
    outerMarginAnchor.key.widget =
        LayoutEditWidgetIdentity{"", "", {}, LayoutEditWidgetIdentity::Kind::DashboardChrome};
}

void PlaceEmptyLambdaCallout() {
    const LayoutGuideSheetPlacementResult result = PlaceLayoutGuideSheetCallouts(
        cardPlacements,
        callouts,
        LayoutGuideSheetPlacementStyle{10, 12, 4, 20, 0, 1},
        [](LayoutGuideSheetPlacementCallout&, int) {},
        nullptr
    );
}

void AssignedSingleStatementLambdaContext() {
    const auto shortAssignedLambda = [](int value) { return value + 1; };
    const auto
        extremelyLongAssignedLambdaNameThatConsumesEnoughColumnsToForceTheAssignmentPrefixAwayFromTheLambdaHeaderBeforeTheSingleStatementBody =
        [](int value) { return value + 1; };
}

auto ReturnedLambdaWithSplitOwner() {
    return [](
        const ExtremelyLongEventNameForLambdaReturnGeneralization& event,
        const ExtremelyLongContextNameForLambdaReturnGeneralization& context
    ) {
        Handle(event, context);
        Finish(event, context);
    };
}

const char* ReturnForcedAdjacentString() {
    return
        "first line\n" /* no-join */
        "second line";
}

const char* ActiveAdjacentNewlineEscape =
    "first\n" /* no-join */
    "second";

const char* ActiveAdjacentCrLfEscape =
    "first\r\n" /* no-join */
    "second";

const char* EscapedAdjacentNewlineText = "first\\n" "second";
const char* EscapedAdjacentCrLfText = "first\\r\\n" "second";

Task CoReturnForcedAdjacentString() {
    co_return
        "first line\n" /* no-join */
        "second line";
}

void ThrowForcedAdjacentString() {
    throw
        "first line\n" /* no-join */
        "second line";
}

Generator CoYieldForcedAdjacentString() {
    co_yield
        "first line\n" /* no-join */
        "second line";
}

Task KeywordOwnedCoReturnSpacing() {
    co_return (value);
    co_return []() { return value; };
    co_return ::qualifiedValue;
}

void KeywordOwnedThrowSpacing() {
    throw (failure);
    throw ::qualifiedFailure;
}

Generator KeywordOwnedCoYieldSpacing() {
    co_yield (item);
    co_yield [] { return item; }();
    co_yield ::qualifiedItem;
}

void CallForcedAdjacentString() {
    Log(
        "first line\n" /* no-join */
            "second line"
    );
}

void SnapGaugeWidth() {
    const bool snapped = layout_snap_solver::FindNearestSnapWeight(
        kCurrentGaugeWeight,
        kCombinedWeight,
        kThreshold,
        {layout_snap_solver::SnapCandidate{targetExtent, targetExtent - startExtent, 0}},
        [](int firstWeight, int& extent) -> bool {
            extent = ComputeCpuGaugeWidth(firstWeight);
            return true;
        },
        snappedWeight
    );
}

int CountPlusAnchors(RenderHost& renderer) {
    return static_cast<int>(std::count_if(
        renderer.editArtifacts.staticAnchors.begin(),
        renderer.editArtifacts.staticAnchors.end(),
        [](const LayoutEditAnchorRegion& region) { return region.shape == AnchorShape::Plus; }
    ));
}

void TraceCaptureChanged(HWND hwnd, LPARAM lParam, bool handled) {
    TraceLayoutEditUiEventFmt(
        TracePrefix::LayoutEditUi,
        "wm_capturechanged",
        "new_owner=\"%s\" handled=\"%s\"",
        reinterpret_cast<HWND>(lParam) == nullptr
            ? "none"
            : (reinterpret_cast<HWND>(lParam) == hwnd ? "dashboard" : "other"),
        firstValueWithLongName +
            secondValueWithLongName +
            thirdValueWithLongName +
            fourthValueWithLongName +
            fifthValueWithLongName,
        handled ? "true" : "false"
    );
}

int ManyParameters(
    int* firstPointerWithLongName,
    int& firstReferenceWithLongName,
    int secondValueWithLongName,
    int thirdValueWithLongName,
    int fourthValueWithLongName,
    int fifthValueWithLongName,
    int sixthValueWithLongName
) {
    int localValueWithLongName = firstPointerWithLongName ? *firstPointerWithLongName : 0;  // trailing
    bool combinedValue = firstReferenceWithLongName > 0 &&
        secondValueWithLongName > 0 &&
        thirdValueWithLongName > 0 &&
        fourthValueWithLongName > 0 &&
        fifthValueWithLongName > 0 &&
        sixthValueWithLongName > 0;
    if (localValueWithLongName) {
        return firstReferenceWithLongName;
    }
    while (localValueWithLongName < secondValueWithLongName) {
        ++localValueWithLongName;
    }
    for (int index = 0; index < thirdValueWithLongName; ++index) {
        localValueWithLongName += index;
    }
    switch (localValueWithLongName) {
        case 1: {
            int scopedValue = localValueWithLongName + fourthValueWithLongName;
            localValueWithLongName = scopedValue;
            break;
        }
        case 2:
            return fourthValueWithLongName;
        default:
            break;
    }
    return VeryLongFunctionCall(
        firstReferenceWithLongName,
        secondValueWithLongName,
        thirdValueWithLongName,
        fourthValueWithLongName,
        fifthValueWithLongName,
        sixthValueWithLongName,
        localValueWithLongName,
        123456789,
        987654321
    );
}

int NestedSwitchIndent(int message, int wParam) {
    switch (message) {
        case WM_WTSSESSION_CHANGE:
            switch (wParam) {
                case WTS_SESSION_LOCK:
                    return 1;
                default:
                    return 0;
            }
        case WM_ERASEBKGND:
            return 1;
        default:
            return 0;
    }
}

int CharacterCaseSpacing(char value) {
    switch (value) {
        case '\n':
            return 1;
        case '\\':
            return 2;
        default:
            return 0;
    }
}

void LongForCondition() {
    for (
        int rowIndex = 0;
        rowIndex < layoutState_.visibleRows &&
            rowIndex < static_cast<int>(layoutState_.rowBarRects.size()) &&
            rowIndex < static_cast<int>(layoutState_.rowBarAnchorRects.size());
        ++rowIndex
    ) {
        Use(rowIndex);
    }
}

bool ReviewLogNumericLimits(long value) {
    return value < (std::numeric_limits<int>::min)() || value > (std::numeric_limits<int>::max)();
}

bool ReviewLogLayoutMove(int fromIndex, int toIndex, LayoutNodeConfig* node) {
    return fromIndex < 0 ||
        toIndex < 0 ||
        fromIndex >= static_cast<int>(node->children.size()) ||
        toIndex >= static_cast<int>(node->children.size());
}

bool ReviewLogChoiceFor(int nodeId, const FormatBreakSolution& solution) {
    if (nodeId < 0 || static_cast<size_t>(nodeId) >= solution.choices.size()) {
        return false;
    }
    return true;
}

void ReviewLogJsonDigit() {
    while (position_ < text_.size() && text_[position_] >= '0' && text_[position_] <= '9') {
        ++position_;
    }
}

void ReviewLogMetricDrag() {
    if (
        draggedIndex < 0 ||
        draggedIndex >= static_cast<int>(metricRefs_.size()) ||
        draggedIndex >= static_cast<int>(layoutState_.rowRects.size())
    ) {
        return;
    }
}

std::optional<BoardVendorTelemetrySample> ReviewLogBoardSensorsResponse() {
    if (
        !ReadString(cursor, remaining, payloadHeader.boardManufacturerBytes, sample.boardManufacturer) ||
        !ReadStringVector(
            cursor, remaining, payloadHeader.requestedTemperatureCount, sample.requestedTemperatureNames
        ) ||
        !ReadStringVector(
            cursor, remaining, payloadHeader.availableTemperatureCount, sample.availableTemperatureNames
        ) ||
        remaining != 0
    ) {
        return std::nullopt;
    }
    return sample;
}

void ControlFlowVariety(int* values, int count) {
    if (count > 0) {
        values[0] += 1;
    } else {
        values[0] = 0;
    }
    if (count == 0) {
        values[0] = 0;
    } else if (count == 1) {
        values[0] = 1;
    } else if (count == 2) {
        values[0] = 2;
    }

    if (values != nullptr) {
        values[0] = count;
    }
    while (count > 0) {
        --count;
    }

    for (int outer = 0; outer < count; ++outer) {
        if (values[outer] % 2 == 0) {
            values[outer] += outer;
        } else {
            values[outer] -= outer;
        }
    }
    for (int simple = 0; simple < count; ++simple) {
        values[simple] += 1;
    }
    switch (count) {
        default:
            values[0] = count;
    }
    int index = 0;
    for (;;) {
        break;
    }
    while (index < count) {
        values[index] += index;
        ++index;
    }
    do {
        ++index;
    } while (index < count);
    do {
        --index;
    } while (index > 0);
}

void AttributedCompoundControlBodies(int count) {
    if (count < 0) [[unlikely]] {
        Use(count);
    } else [[likely]] {
        Use(-count);
    }
    while (count > 0) [[likely]] {
        --count;
    }
    for (int index = 0; index < count; ++index) [[likely]] {
        Use(index);
    }
    do [[unlikely]] {
        ++count;
    } while (count < 0);
    switch (count) [[likely]] {
        default:
            break;
    }
}

void AttributedUnbracedControlBodies(int count) {
    if (count < 0) [[unlikely]] {
        Use(count);
    } else [[likely]] {
        Use(-count);
    }
    while (count > 0) [[likely]] {
        --count;
    }
    for (int index = 0; index < count; ++index) [[likely]] {
        Use(index);
    }
    do [[unlikely]] {
        ++count;
    } while (count < 0);
    if (count) [[likely]] {}
    if (count) {
        [[custom::hint]] Use(count);
    }
    if (count) [[unlikely]] {
        [[custom::hint]] Use(count);
    }
    if (count) [[unlikely]] {
        [[custom::hint]] Use(count);
    }
    if (count) [[unlikely]] {
        [[custom::hint]] Use(count);
    }
    if (count) [[unlikely]] {
        [[first::hint, last::hint]] Use(count);
    }
    if (count) {
        [[custom::unlikely]] Use(count);
    }
    if (count) {
        [[likely(1)]] Use(count);
    }
    if (count) /* body comment */ [[unlikely]] {
        Use(count);
    }  // trailing comment
    if (count) [[/* hint */ unlikely]] {
        Use(count);
    }
#define FORMAT_UNBRACED_HINT(value) if (value) [[unlikely]] Use(value);
}

void AttributedElseIfCollapse(bool first, bool second, bool third) {
    if (first) {
        Use(first);
    } else [[likely]] if (second) {
        Use(second);
    }
    if (first) {
        Use(first);
    } else [[likely]] if (second) {
        Use(second);
    } else [[likely]] [[likely]] if (third) {
        Use(third);
    }
}

void CommentedControlBodyBoundaries(bool first, bool second, int count) {
    if (first) { /* if body */
        Use(first);
    } else { /* else body */
        Use(second);
    }
    if (first) {
        Use(first);
    } else /* braced else-if */ if (second) {
        Use(second);
    } else { /* nested else body */
        Use(count);
    }
    if (first) {
        Use(first);
    } else /* else-if */ if (second) {
        Use(second);
    }
    if (first) {
        Use(first);
    } else { /* unbraced else */
        Use(second);
    }
    if (first) {
        Use(first);
    } /* before else */ else {
        Use(second);
    }
    if (first) {
        Use(first);
    } /* first before else */ /* second before else */ else {
        Use(second);
    }
    if (first) {} /* before empty else */
    else {
        Use(second);
    }
    if (second) {} /* first empty */ /* second empty */
    else {
        Use(first);
    }
    if (first) {
        Use(first);
    } else { /* first */ /* second */
        Use(second);
    }
    while (count > 0) { /* while body */
        --count;
    }
    for (int i = 0; i < count; ++i) { /* for body */
        Use(i);
    }
    do { /* do body */
        ++count;
    } /* before while */ while (count < 0);
    do {} /* before empty while */
    while (count < 0);
    switch (count) { /* switch body */
        default:
            break;
    }
}

void CommentedBlockAttachments(bool first, int count) {
    try {
        Use(first);
    } /* before catch */ catch (...) {
        Use(count);
    }
    try {
        Use(first);
    } /* before finally */ finally {
        Use(count);
    }
    Consume([&] { Use(first); } /* before comma */, count);
    Consume([&] { Use(first); } /* before close */);
    auto action = [&] { Use(first); } /* before semicolon */;
    auto result = [&] { return count; } /* before call */ ();
    auto constrained = []<typename T> /* before lambda requires */ requires C<T>(T value) { return value; };
}

template <typename T> /* before requires */ requires C<T>
void CommentedRequiresAttachment();

struct CommentedLabels {
public /* before access colon */ :
    void Use();
};

void CommentedCaseLabels(int value) {
    switch (value) {
        case 1: { /* before case block */
            Use(value);
            break;
        }
        default /* before default colon */ :
            break;
    }
    retry /* before label colon */ : Use(value);
}

void EmptyElseIfSpacing(bool first, bool second, bool third) {
    if (first) {}
    else if (second) {}
    else if (third) {
        Use(third);
    }
}

void EmptyDoWhile(bool running) {
    do {}
    while (running);
}

void TryFinallyCleanup() {
    const auto originalDirectory = Environment::CurrentDirectory;
    try {
        RunWithTemporaryDirectory();
    } finally {
        Environment::CurrentDirectory = originalDirectory;
    }
}

void TryCatchAfterComment() {
    try {
        Work();
    }  // keep note
    catch (...) {
        Recover();
    }
}

namespace trailing_comment_fixture {

void UseNamespaceTrailingComment() {}

}  // namespace trailing_comment_fixture

namespace trailing_semicolon_fixture {

void UseNamespaceTrailingSemicolon();

}  // namespace trailing_semicolon_fixture

namespace {

void UseAnonymousNamespaceTrailingSemicolon();

}

extern "C" {

void UseLinkageTrailingSemicolon();

}  // extern "C"

int nullDeclarationTerminator = 0;

int commentedNullDeclarationTerminator = 0;  // optional terminator

void FunctionNullDeclarationTerminator() { Run(); }

struct RepeatedDeclarationTerminator {
    int value;
};

void NullStatementTerminators(bool ready) {
    Run();
    if (ready) {
        Run();
    }
    {
        Run();
    }
    switch (ready) {
        case true: {
            Run();
        }
        case false:
            Run();
    }
}

void LeadingNullStatement() { Run(); }

void OnlyNullStatement() {}

namespace only_null_declaration_fixture {}

void RequiredNullStatementBodies(bool ready) {
    if (ready) {}
    while (ready) {}
}

void LongComment() {
    // This deliberately long comment should remain as one physical line because ReflowComments is false even though it is beyond the configured column limit for the fixture.
}

bool ParenthesizedEqualityOperator() {
    return (
        firstReallyLongParenthesizedEqualityOperandForOrdinaryBinaryOperatorSplit ==
            secondReallyLongParenthesizedEqualityOperandForOrdinaryBinaryOperatorSplit
    );
}

unsigned int ParenthesizedBitwiseAndChain() {
    return (
        firstReallyLongParenthesizedBitwiseAndOperandForFormatterOwnedChainSplit &
        secondReallyLongParenthesizedBitwiseAndOperandForFormatterOwnedChainSplit
    );
}

unsigned int ParenthesizedXorOperator() {
    return (
        firstReallyLongParenthesizedXorOperandForOrdinaryBinaryOperatorSplit ^
        secondReallyLongParenthesizedXorOperandForOrdinaryBinaryOperatorSplit
    );
}

unsigned int SplitXorOperator() {
    return firstReallyLongXorLeftOperandForOrdinaryBinaryOperatorSplit ^
        secondReallyLongXorRightOperandForOrdinaryBinaryOperatorSplit;
}

unsigned int SplitXorChainOperator() {
    return firstReallyLongXorFirstOperandForFormatterOwnedChainSplit ^
        secondReallyLongXorSecondOperandForFormatterOwnedChainSplit ^
        thirdReallyLongXorThirdOperandForFormatterOwnedChainSplit ^
        fourthReallyLongXorFourthOperandForFormatterOwnedChainSplit;
}

int ParenthesizedDivisionOperator() {
    return (
        firstReallyLongParenthesizedDivisionOperandForOrdinaryBinaryOperatorSplit /
            secondReallyLongParenthesizedDivisionOperandForOrdinaryBinaryOperatorSplit
    );
}

int ParenthesizedSubtractionOperator() {
    return (
        firstReallyLongParenthesizedSubtractionOperandForOrdinaryBinaryOperatorSplit -
            secondReallyLongParenthesizedSubtractionOperandForOrdinaryBinaryOperatorSplit
    );
}

int ParenthesizedRemainderOperator() {
    return (
        firstReallyLongParenthesizedRemainderOperandForOrdinaryBinaryOperatorSplit %
            secondReallyLongParenthesizedRemainderOperandForOrdinaryBinaryOperatorSplit
    );
}

int SplitDivisionOperator() {
    return firstReallyLongNumeratorValueForOrdinaryDivisionOperatorSplit /
        secondReallyLongDivisorValueForOrdinaryDivisionOperatorSplit;
}

int SplitRemainderOperator() {
    return firstReallyLongDividendValueForOrdinaryRemainderOperatorSplit %
        secondReallyLongDivisorValueForOrdinaryRemainderOperatorSplit;
}

int SplitSubtractionOperator() {
    return firstReallyLongMinuendValueForOrdinarySubtractionOperatorSplit -
        secondReallyLongSubtrahendValueForOrdinarySubtractionOperatorSplit;
}

void AllocateBitmapPixels() { std::vector<DisplayPlacementMenuBitmapPixel> pixels((kBitmapSize * kBitmapSize)); }

struct CompactBaseList : First, Second {};

class PackedBaseListWithLongClassName final :
    public FirstInterfaceWithLongName, protected SecondInterfaceWithLongName, private ThirdBase
{
    void Run();
};

template <class... Bases>
struct PackedTemplateBaseListWithLongClassName final :
    public GenericBase<FirstArgument, SecondArgument>, protected virtual Interface, Bases... {};

struct InheritanceListHost {
    struct PackedNestedBaseListWithLongClassName :
        FirstInterfaceWithLongName, SecondInterfaceWithLongName, ThirdInterfaceWithLongName {};
};

struct WideBaseList :
    FirstInterfaceWithNameTooLongToShareALineWithTheOtherBaseClasses,
    SecondInterfaceWithNameTooLongToShareALineWithTheOtherBaseClasses,
    ThirdInterface {};

struct PrefixCommentBaseList :  // preserve split
    First,
    Second {};

template <class Base>
class CommentedBaseList :  // keep this declaration comment
    public First,
    public Base
{
public:
    void Run();
};

class CommentedClassBrace { /* public for compatibility */
public:
    void Raise();
};

struct ExpandedTemplateBaseList :
    SimpleBase,
    GenericBase<
        FirstTemplateArgumentWithAnExtremelyLongNameForTestingBaseListExpansion,
        SecondTemplateArgumentWithAnExtremelyLongNameForTestingBaseListExpansion
    > {};

class BaseClassListCommentDerived :
    public BaseClassListCommentRootA,  // primary
    public BaseClassListCommentRootB,
    public BaseClassListCommentRootC {};

struct Derived final :
    FormatterReviewExtremelyLongBaseClassNameThatForcesTheInheritanceClauseToRemainBrokenAcrossLines<Derived>
{
    using Request = int;
};

void AssemblyPrefixLists() {
    asm volatile("op" : "=r"(firstOutput), "=r"(secondOutput) : "r"(firstInput), "r"(secondInput) : "memory", "cc");
    asm(
        "instruction" :
            "=r"(firstOutputOperandWithLongDescriptiveName), "=r"(secondOutputOperandWithLongDescriptiveName)
    );
    asm(
        "another longer instruction" : :
            "r"(firstInputOperandWithLongDescriptiveName), "r"(secondInputOperandWithLongDescriptiveName)
    );
    asm(
        "instruction" : : :
            "first_clobbered_register_with_a_long_descriptive_name",
            "second_clobbered_register_with_a_long_descriptive_name"
    );
    asm goto(
        "jmp %l0; nop; nop; nop" : : : :
            firstDestinationLabelWithLongDescriptiveName, secondDestinationLabelWithLongDescriptiveName
    );
    asm(
        "instruction" :
            "=r"(firstOutputOperandWithAnExtremelyLongDescriptiveNameForTestingPrefixListWrapping),
            "=r"(secondOutputOperandWithAnExtremelyLongDescriptiveNameForTestingPrefixListWrapping)
    );
    asm volatile(
        "instruction" :  // preserve split
            "=r"(firstOutput),
            "=r"(secondOutput)
    );
    asm volatile(
        "instruction" : :
            "r"(firstInput),  // preserve split
            "r"(secondInput)
    );
    asm volatile("op" : : :);
    firstDestinationLabelWithLongDescriptiveName: Use();
    secondDestinationLabelWithLongDescriptiveName: Use();
}

void RegisterSubscriptListComment() {
    value = matrix[
        firstReallyLongIndexForFormatterGenerality,  // selected row
        secondReallyLongIndexForFormatterGenerality,
        thirdReallyLongIndexForFormatterGenerality
    ];
}

bool AttachedOpenChainKeepsFollowingOperator(const PrintToken* previous, KnownToken prev, const PrintToken& current) {
    if (
        previous->kind == PrintTokenKind::Known && (
            prev == KnownToken::RightParen ||
            prev == KnownToken::RightBracket ||
            prev == KnownToken::RightBrace ||
            prev == KnownToken::Greater
        ) &&
        IsWordLike(current)
    ) {
        return true;
    }
    return false;
}

struct BracedMacroInitializerStressEntry {};

enum class BracedMacroInitializerStressKind {
    Value
};

constexpr BracedMacroInitializerStressEntry BracedMacroInitializerStressValues[] = {
    BRACED_MACRO_INITIALIZER_STRESS("field1", BracedMacroInitializerStressKind::Value, source.path1),
    BRACED_MACRO_INITIALIZER_STRESS("field2", BracedMacroInitializerStressKind::Value, source.path2),
    BRACED_MACRO_INITIALIZER_STRESS("field3", BracedMacroInitializerStressKind::Value, source.path3),
    BRACED_MACRO_INITIALIZER_STRESS("field4", BracedMacroInitializerStressKind::Value, source.path4),
    BRACED_MACRO_INITIALIZER_STRESS("field5", BracedMacroInitializerStressKind::Value, source.path5),
    BRACED_MACRO_INITIALIZER_STRESS("field6", BracedMacroInitializerStressKind::Value, source.path6),
    BRACED_MACRO_INITIALIZER_STRESS("field7", BracedMacroInitializerStressKind::Value, source.path7),
    BRACED_MACRO_INITIALIZER_STRESS("field8", BracedMacroInitializerStressKind::Value, source.path8),
    BRACED_MACRO_INITIALIZER_STRESS("field9", BracedMacroInitializerStressKind::Value, source.path9),
    BRACED_MACRO_INITIALIZER_STRESS("field10", BracedMacroInitializerStressKind::Value, source.path10),
    BRACED_MACRO_INITIALIZER_STRESS("field11", BracedMacroInitializerStressKind::Value, source.path11),
    BRACED_MACRO_INITIALIZER_STRESS("field12", BracedMacroInitializerStressKind::Value, source.path12),
    BRACED_MACRO_INITIALIZER_STRESS("field13", BracedMacroInitializerStressKind::Value, source.path13),
    BRACED_MACRO_INITIALIZER_STRESS("field14", BracedMacroInitializerStressKind::Value, source.path14),
    BRACED_MACRO_INITIALIZER_STRESS("field15", BracedMacroInitializerStressKind::Value, source.path15),
    BRACED_MACRO_INITIALIZER_STRESS("field16", BracedMacroInitializerStressKind::Value, source.path16),
    BRACED_MACRO_INITIALIZER_STRESS("field17", BracedMacroInitializerStressKind::Value, source.path17),
    BRACED_MACRO_INITIALIZER_STRESS("field18", BracedMacroInitializerStressKind::Value, source.path18)
};

int DelimiterStackThresholdGenerality(
    int firstReallyLongOperandName,
    int secondReallyLongOperandName,
    int thirdReallyLongOperandName,
    int fourthReallyLongOperandName
) {
    int seven = (((((((
        firstReallyLongOperandName +
        secondReallyLongOperandName +
        thirdReallyLongOperandName +
        fourthReallyLongOperandName
    )))))));
    int eight = ((((((((
        firstReallyLongOperandName +
        secondReallyLongOperandName +
        thirdReallyLongOperandName +
        fourthReallyLongOperandName
    ))))))));
    return seven + eight;
}

int DeepDelimiterStressCase(int y) {
    int x = ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
        ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
            ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                    ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                        ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                            ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                                ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                                    ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                                        ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((
                                            ((((((((((((((((((((((((((((y))))))))))))))))))))))))))))
                                        ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
                                    ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
                                ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
                            ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
                        ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
                    ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
                ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
            ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
        ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))
    ))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))));
    return x;
}

// Delimiter-boundary coalescing generalizes only direct close-comma-open boundaries:
// bare-brace items coalesce at `}, {`, bare-paren items coalesce at `), (`, and
// prefixed template-id items keep separate item lines.
void DelimiterBoundaryCoalescingGenerality() {
    Widget braceBoundaryRows[] = {
        {
            firstBraceElementValueForCoalescingGenerality,
            secondBraceElementValueForCoalescingGenerality,
            thirdBraceElementValueForCoalescing
        }, {
            fourthBraceElementValueForCoalescingGenerality,
            fifthBraceElementValueForCoalescingGenerality,
            sixthBraceElementValueForCoalescing
        }
    };
    int parenBoundaryValues[] = {
        (
            firstParenElementValueForCoalescingGenerality +
            secondParenElementValueForCoalescingGenerality +
            thirdParenElementValueForCoalescing
        ), (
            fourthParenElementValueForCoalescingGenerality +
            fifthParenElementValueForCoalescingGenerality +
            sixthParenElementValueForCoalescing
        )
    };
    OuterAngleContainerForCoalescingGenerality<
        FirstAngleElementTemplateForCoalescingGenerality<
            firstAngleArgumentValueNameForCoalescing, secondAngleArgumentValueNameForCoalescing
        >,
        SecondAngleElementTemplateForCoalescingGenerality<
            thirdAngleArgumentValueNameForCoalescing, fourthAngleArgumentValueNameForCoalescing
        >
    > angleBoundaryValue;
}

struct FormatterOperatorSpacingRegression {
    explicit operator bool() const;
    operator std::shared_ptr<const T>();
    void* operator new(std::size_t);
};

template <typename T>
struct FormatterConversionOperatorDefinitionSpacing {
    constexpr operator T() const;
};

template <typename T>
constexpr FormatterConversionOperatorDefinitionSpacing<T>::operator T() const { return T{}; }

struct FormatterPureVirtualRegression {
    virtual ~FormatterPureVirtualRegression() = 0;
};

struct RefQualifiedNoexceptSpacing {
    void Lvalue() & noexcept;
    void Rvalue() && noexcept(false);
};

struct FormatterMacroTrailingCommentRegression {
    FORMAT_FIXTURE_DECLARE_OPTION(set_ssh_key_function, void*);  // TODO curl_sshkeycallback?
};

int DumpFormatModelText(
    std::string_view sourceText,
    const FormatterConfig& config,
    FILE* output,
    FILE* errorOutput,
    std::string_view commandName
);

FormatBreakNode* BuildTemplatePrefix(
    const ConstSyntaxChildList& templateHeadChildren, const SyntaxNode* requiresNode, int depth
) {
    return nullptr;
}

void IifeCallSplit() {
    auto value = []() { return 1; }();
    Use(value);
}

auto CompactLambdaNestedInitializer(int x) {
    return [x]() { return T{x}; };
}

void TemplateAngleSpacing() {
    chaotic::Validate<Validators...>(arr, value);
    return std::get<0>(key_or_result_);
}

template <typename... T>
void AmbiguousTemplateIdSpacing(Json& json, Stream& stream) {
    utils::SmallString<10> str;
    auto decimal = Decimal<10>::FromBiased(1);
    std::tuple<T...> tuple;
    detail::StaticQueryParameters<sizeof...(T)> params;
    StaticQueryParameters<3> directParams;
    json.ParseStream<Flags::kOne | Flags::kTwo>(stream);
}

auto QualifiedCallableTemplateInNestedCall(const Item& item) {
    return decimal64::ToStringTrailingZeros(decimal64::Decimal<3>(item.weight()) / kGramInKgInt);
}

bool AlternativeBinaryOperatorSpacing(bool first, bool second, bool third) { return first and (!second or third); }

bool AlternativeBinaryOperatorBeforeUnary(bool first, bool second) { return first and !second; }

bool AlternativeLogicalOperatorChain() {
    return FirstConditionWithAnIntentionallyLongNameForAlternativeOperatorCoverage() or
        SecondConditionWithAnIntentionallyLongNameForAlternativeOperatorCoverage() or
        ThirdConditionWithAnIntentionallyLongNameForAlternativeOperatorCoverage();
}

using TemplateArgumentBinary = A<N + 1>;
template <class... T>
using TemplateArgumentFold = A<(T::value && ...)>;
using TemplateArgumentPointer = A<T*>;
using TemplateArgumentReference = A<T&&>;
using TemplateArgumentUnary = A<-1>;
using TemplateArgumentQualifiedAddress = A<&::T::value>;
using TemplateArgumentPointerDereference = A<*::pointer>;

void FallthroughSpaceBeforeSemicolon(int value) {
    switch (value) {
        case 0:
            [[fallthrough]];
        case 1:
            break;
    }
}

formats::json::Value SerializeWithUnnamedParameter(
    const CallCenterTariffSettings& data, const formats::serialize::To<formats::json::Value>& /*to*/
) {}

void ForEmptyInitSpacingOrBody(size_t count) {
    size_t len = 0;
    for (; (1UL << len) < count; ++len) {}
}

void StandaloneOrTrailingCommentsMoved(int command) {
    switch (command) {
        case 67: /* command complete */
            Complete();
            break;
    }
}

void StandaloneCommentBeforeSwitchLabel(int value) {
    switch (value) {
        case 1:
            Use();
            break;

        // fallback
        case 2:
            break;
    }
}

void EnumDeclaratorDetached() {
    enum {
        kChar,
        kPercent,
        kKey
    } state = kChar;
    Use(state);
}

struct FormatterEmptyBlockBreakRegression {
    FormatterEmptyBlockBreakRegression() {}

    int value;
};

template <typename T>
void FormatterSuspiciousDiffRegressionCases() {
    auto duration = 100ms;
    auto negativeDuration = -50ms;
    if constexpr (FormatterCondition<T>) {
        Use(duration);
    } else if constexpr (FormatterOtherCondition<T>) {
        Use(negativeDuration);
    }
    Call(1 /*count*/, "x" /*name*/);
    auto lambda = [] {  // starts
        Work();
    };
    auto binary = T{} + i;
    auto fold = (spans.size() + ...);
    void* allocated = ::operator new(4);
    StartFormattingCallbacks(
        ready,
        [this](const std::string& consumer_tag) { Use(consumer_tag); },
        // message callback
        [this](const FormatterMessage& message, uint64_t delivery_tag, bool) {
            if (!stopped_) {
                OnMessage(message, delivery_tag);
            }
        },
        start_deadline
    );
}

// Compact-list prefix pruning: every non-final nested call must remain on the opener line.
auto CompactListPrefixPruningRegression() {
    return make_tuple_of_references(
        workaround_cast<T, decltype(field01)>(field01),
        workaround_cast<T, decltype(field02)>(field02),
        workaround_cast<T, decltype(field03)>(field03),
        workaround_cast<T, decltype(field04)>(field04),
        workaround_cast<T, decltype(field05)>(field05),
        workaround_cast<T, decltype(field06)>(field06),
        workaround_cast<T, decltype(field07)>(field07),
        workaround_cast<T, decltype(field08)>(field08),
        workaround_cast<T, decltype(field09)>(field09),
        workaround_cast<T, decltype(field10)>(field10),
        workaround_cast<T, decltype(field11)>(field11),
        workaround_cast<T, decltype(field12)>(field12)
    );
}

void ControlInitializerDeclaratorBinding() {
    if (T* pointer = g()) {}
    if (T& reference = g()) {}
    if (T&& rvalueReference = g()) {}
}

void ControlInitializerTemplateType() {
    if (A<B> value = g()) {}
}

void ControlInitializerContinuationIndent() {
    while (ready) {
        if (
            FormatBreakNode*
                templated = BuildAdjacentTemplateDeclaration(children, index, end, depth + 1, afterTemplate)
        ) {
            Use(templated);
        }
    }
    if (
        veryLongAssignmentTargetNameThatMustStayWithItsOperator =
            BuildAdjacentTemplateDeclaration(children, index, end, depth + 1, afterTemplate)
    ) {
        Use(veryLongAssignmentTargetNameThatMustStayWithItsOperator);
    }
}

}

template <typename T>
void operator==(T, T) = delete;
template <typename T>
void operator!=(T, T) = delete;

struct FriendOperators {
    [[maybe_unused]] friend bool operator==(const char* lhs, FriendOperators) { return *lhs == '\0'; }
    [[maybe_unused]] friend bool operator!=(const char* lhs, FriendOperators) { return *lhs != '\0'; }
};

int CommentedValues[] = {
    /** one */
    1,
};

void TrailingBlockComment() {
    if (Ready()) {  // keep
        Run();
    }
}

X CommentSeparatedChain() {
    return X()
        .A()
        // next group
        .B();
}

auto rawStringSuffix = R"(value)"sv;

struct DesignatedBraceInner {
    int value;
};

struct DesignatedBraceOuter {
    int first;
    DesignatedBraceInner inner;
};

DesignatedBraceOuter MakeDesignatedBraceOuter() { return {.first{1}, .inner{.value{2}}}; }

void PreferShallowBreakOverFewerLines() {
    const auto same_point_pickup_coefficients =
        pickup_settings.same_point_pickup_coefficients | ranges::MapTo<std::vector>([](const auto& settings) {
            return psp_defs::PickupCoefficient{.coef = settings.ToDoubleInexact()};
        });
}

void WeightedExpansionExamples() {
    optional::Map(request.cargo_options(), [&](const auto& cargo_options) {
        builder[fields::kCargoOptions] = json::Serialize(cargo_options);
    });
    auto result = BuildResult(request, TransformCargoOptions(request.cargo_options(), [&](const auto& cargo_options) {
        return json::Serialize(cargo_options);
    }));
    DispatchCargoOptions(
        [&](const auto& cargo_options) {
            PrepareCargoOptions(cargo_options);
            return SerializeCargoOptions(cargo_options);
        },
        request
    );
    auto& component_block = wb_utils::AddCollapsible(builder, component_text)
        .SetValue<wb::BlockList>(/*orientation=*/ wb::Orientation::kVertical);
    output << firstLabel << BuildDetailedCargoOptions(request, [](const auto& cargo_options) {
        return json::Serialize(cargo_options);
    });
}

auto ExpansionCostArgumentList() {
    return BuildResult(
        firstLongValue,
        secondLongValue,
        thirdLongValue,
        fourthLongValueWithSuffix,
        BuildFinalValue(firstArgument, secondArgument)
    );
}

auto ExpansionCostInitializerList() {
    return Result{
        firstLongValue,
        secondLongValue,
        thirdLongValue,
        fourthLongValueWithSuffix,
        BuildFinalValue(firstArgument, secondArgument)
    };
}

auto ExpansionCostBinaryChain() {
    return firstLongValue +
        secondLongValue +
        thirdLongValue +
        fourthLongValue +
        BuildFinalValue(firstArgument, secondArgument);
}

auto ExpansionCostCommaList() {
    return (
        firstLongValue,
        secondLongValue,
        thirdLongValue,
        fourthLongValueWithSuffix,
        BuildFinalValue(firstArgument, secondArgument)
    );
}

auto ExpansionCostMemberChain() {
    return CreateFirstValue()
        .ApplyFirstOption()
        .ApplySecondOptionWithSuffix()
        .ApplyThirdOption()
        .FinalizeResult(firstArgument, secondArgument);
}

void ExpansionCostStreamChain() {
    output
        << firstLongValue
        << secondLongValue
        << thirdLongValue
        << fourthLongValue
        << BuildFinalValue(firstArgument, secondArgument);
}

auto ExpansionCostTernaryChain() {
    return firstCond ? firstVal
        : secondCond ? secondVal
        : thirdCond ? thirdVal
        : fourthCond ? fourthVal
        : BuildFinalValue(firstArgument, secondArgument);
}

auto ExpansionCostStringChain() {
    return Log(
        firstLongValue,
        secondLongValue,
        "This first fragment is part of a longer message. " /* no-join */
            "This second fragment continues the same message. " /* no-join */
            "This final fragment completes the message."
    );
}

auto SingleLambdaArgumentKeepsTemplateName() {
    return abstract_future::MakeSharedFutureFromCallOnceFunc<mem::SPtr<ExperimentsMap>>(
        [used_tariff, request, avalon_tags_fut, opt_edges_fut, deps = deps_] {
            const auto avalon_tags = avalon_tags_fut.transform([](const auto& fut) { return fut.WaitAndGet(); });
            const auto opt_edges = opt_edges_fut.transform([](const auto& fut) { return fut.WaitAndGet(); });
            const auto opt_router_distance_meter = opt_edges.transform([](const auto& edges) {
                const auto shortest_route = edges.at(routing::GetMinimalDistanceRouteIdx(edges));
                return static_cast<std::int64_t>(routing::GetRouteDistanceMeter(shortest_route));
            });
            return FetchPriceModificationsExperimentMap(
                used_tariff, request, /*driver_tags*/ std::nullopt, avalon_tags, opt_router_distance_meter, deps
            );
        }
    );
}

auto SingleLambdaInitializerKeepsTemplateName() {
    return DeferredPriceModificationsCallback<mem::SPtr<ExperimentsMap>>{
        [used_tariff, request, avalon_tags_fut, opt_edges_fut, deps = deps_] {
            Prepare();
            return Fetch();
        }
    };
}

auto NestedSingleLambdaArgumentGroups() {
    return WrapCallback((abstract_future::MakeSharedFutureFromCallOnceFunc<mem::SPtr<ExperimentsMap>>(
        [used_tariff, request, avalon_tags_fut, opt_edges_fut, deps = deps_] {
            Prepare();
            return Fetch();
        }
    )));
}

auto RecursiveFinalLambdaDiscountKeepsTemplateName() {
    if (!IsBatchSizePredictionRequestEnabled(exp3)) {
        return subrequests | ranges::MapTo<std::unordered_map<SlotId, std::optional<mem::SPtr<BatchSizePrediction>>>>(
            [](const auto& subrequest) {
                return std::make_pair(
                    subrequest.slot_params.slot().slot_id, std::optional<mem::SPtr<BatchSizePrediction>>{}
                );
            }
        );
    }
}

void PreferCompactWrappersAroundExpandedFinalLambda() {
    Outer(Middle(Async(task_name, [first, second] {
        UpdateAnIntentionallyLongValue(first, second, third, fourth, fifth, sixth);
    })));
}

void FinalLambdaDiscountExamples() {
    optional::Map(
        [&](const auto& cargo_options) { builder[fields::kCargoOptions] = json::Serialize(cargo_options); },
        request.cargo_options()
    );
    CallbackConfig config{
        request.cargo_options(),
        [&](const auto& cargo_options) { builder[fields::kCargoOptions] = json::Serialize(cargo_options); }
    };
    CallbackConfig commented{
        request.cargo_options(),
        [&](const auto& cargo_options) { builder[fields::kCargoOptions] = json::Serialize(cargo_options); },
        /* callback */
    };
    optional::Map(request.cargo_options(), [&](
        const VeryLongCargoOptionsTypeName& cargo_options, const SerializationContextWithAdditionalCargoOptions& context
    ) {
        return Serialize(cargo_options, context);
    });
    optional::Map(request.cargo_options(), [&](const auto& cargo_options) {
        return SerializeCargoOptionsWithContext(
            cargo_options, serialization_context, additional_serialization_options, serialization_fallback_policy
        );
    });
    auto callback = [&](const auto& cargo_options) { builder[fields::kCargoOptions] = json::Serialize(cargo_options); };
}

void BraceListTrailingCommaLayout() {
    auto compact = BraceValues{first, second};
    auto fullSplit = BraceValues{
        firstValueWithAnExtremelyLongNameForBraceListTrailingComma,
        secondValueWithAnExtremelyLongNameForBraceListTrailingComma
    };
}

void PackedBraceListInRangeFor() {
    for (auto value : RangeContainerWhoseTypeNameMakesOnlyTheInitializerDelimitersSplit{
        firstValue, secondValue, thirdValue
    }) {
        Use(value);
    }
}

namespace post_namespace_first_fixture {

class First;

}  // namespace post_namespace_first_fixture
namespace post_namespace_second_fixture {

class Second;

}  // namespace post_namespace_second_fixture

// after adjacent namespaces

struct PureVirtualDeclarationTails {
    virtual void ExtendArgsWithRelativeTiming(
        LocalizerArgs& args, const std::string& key, int relative_minutes
    ) const = 0;
    virtual Result* BuildActionParams(
        const State& state, const DataProviderStoragePtr& storage, const Options& options
    ) const = 0;

    struct Nested {
        virtual Result& BuildActionParams(
            const State& state, const DataProviderStoragePtr& storage, int mode
        ) const = 0;
    };

    virtual Result CopyActionParams(const State& state, const DataProviderStoragePtr& storage, int mode) const = delete;

    int initial_value =
        ComputeInitialValue(first_argument, second_argument, third_argument, fourth_argument, fifth_argument);
};

void QualifiedTemplateCallWrapping() {
    value = Record{.cancel_price = decimal64::Decimal<4>::FromStringPermissive(
        laundry_tariff_estimating_result.paid_cancel_in_driving.value().cancel_price
    ),};
    auto nested = units::Scale<2>::Ratio<3>::ConvertWithOriginalPrecision(
        source.original_value_with_unit_metadata_and_conversion_options
    );
    auto mixed = container::Map<Key, units::Scale<4>>::template Rebind<Value>::Create(source.value);
    bool ordered = (first < second) > ::third;
}

void StreamLiteralBindingWithSuffixes() {
    Prepare();
    LOG_INFO()
        << "[DubaiLaundryOffers] Built request tariffs"
        << ", mappings_count=" << state_to_request_tariff_mapping.size();
    Consume(
        LOG_INFO()
            << "[DubaiLaundryOffers] Built request tariffs"
            << ", mappings_count=" << state_to_request_tariff_mapping.size()
    );
    auto values = Values{
        LOG_INFO()
            << "[DubaiLaundryOffers] Built request tariffs"
            << ", mappings_count=" << state_to_request_tariff_mapping.size()
    };
}

void ChainedLambdaInDesignatedInitializer() {
    record = Record{
        .price = Find(input)
            .and_then([](const Doc& doc) -> std::optional<Price> {
                Prepare(doc);
                return Extract(doc);
            })
            .transform([](const Price& price) { return Format(price); }),
    };
}

auto BlankLinesBetweenMultilineListItems() {
    return visit(
        Overloaded{
            [](const A& a) {
                Check(a);
                return a.value;
            },

            [](const B& b) {
                Check(b);
                return b.value;
            },
        },
        value
    );
}

template <typename R>
auto GenericLambdaInTemplate() {
    return std::visit(
        []<typename T>(const T& value) -> std::optional<R> {
            if constexpr (std::is_same_v<T, R>) {
                return value;
            }
            return std::nullopt;
        },
        variant
    );
}

template <typename R>
auto ConstrainedGenericLambdaInTemplate() {
    return Visit(
        []<typename T>(T value) requires(Accepts<T>) {
            Prepare(value);
            return value;
        },
        value
    );
}

template <template <typename> class Container, typename Value>
struct TemplateTemplateParameterOwner;

void RangeForExpressionSpacing() {
    for (const auto& item : (*items)->values) {
        Use(item);
    }
    for (const auto& item : [](auto source) { return source; }(items)) {
        Use(item);
    }
    for (int item : {1, 2, 3}) {
        Use(item);
    }
    for (const auto& item : ::Items()) {
        Use(item);
    }
    auto value = flag ? (left) : (right);
}

void PreserveListBlankLines() {
    Consume(
        first,

        second,
        third
    );
    auto values = Values{
        first,

        second
    };
    Consume(
        [] {
            Prepare();
            Finish();
        },

        value
    );
}

void PreserveParameterBlankLines(
    int first,

    int second
);

void PreserveFinalParameterBlankLine(
    int first,
    int second

);

struct PreserveBaseListBlankLines :
    First,

    Second {};

void StreamPairsRequireNonLiteralValues() {
    output
        << "message"
        << "continued " "message"
        << "number="
        << 42
        << "boolean="
        << true
        << false
        << "empty="
        << nullptr
        << "duration="
        << 12_ms
        << "text="
        << "hello"s
        << 'x'
        << ':'
        << "name=" << name
        << ' ' << total;
    output
        << "message"
        << "hex="
        << std::hex << 42
        << "value=" << std::hex << std::setw(8) << value
        << "literal="
        << std::hex << "tail"
        << "unfinished="
        << std::hex;
}

auto VisitWithCompetingLambdaHeaders() {
    return std::visit(
        Overloaded{
            [context](
                const RequestConfiguration& config, const ResponseParameters& response_parameters
            ) -> std::optional<Result> {
                Prepare();
                return {};
            }
        },
        value
    );
}

void InlineBlockCommentSpacing() {
    Configure(/* mode = */ "default", /* options = */ {}, /* enabled = */ true);
    Consume(/* number = */ 42, /* character = */ 'x', /* null = */ nullptr);
    Consume(/* wide = */ L"text", /* raw = */ R"(raw)", /* suffix = */ "text"sv);
    Consume(/* first */ /* second */ "value");
    Consume(value /* explanation */, other);
    Consume(/* no arguments */);
    auto index = items[/* index = */ 0 /* last */];
    auto grouped = (/* first */ value /* last */);
    auto values = Values{/* first */ 1, /* second */ 2 /* last */};
    auto empty = Values{/* no values */};
    auto constructed = Type /* explanation */ {};
    auto initialized = Type /* explanation */ {1};
    auto lambda = [/* capture */ value /* last */] { return /* explanation */ value; };
    bool negated = ! /* explanation */ ready;
    bool inversion = /* explanation */ !ready;
    auto dereferenced = * /* explanation */ pointer;
    auto indirect = /* explanation */ *pointer;
    auto address = /* explanation */ &value;
    auto negative = /* explanation */ -value;
    auto member = object /* explanation */ .member;
    auto pointerMember = pointer /* explanation */ ->member;
    auto memberPointer = object /* explanation */ .*member;
    auto pointerMemberPointer = pointer /* explanation */ ->*member;
    auto selected = object. /* explanation */ member;
    auto pointed = pointer-> /* explanation */ member;
    auto qualified = ns:: /* explanation */ value;
    auto scope = ns /* explanation */ ::value;
    auto invoked = Run /* explanation */ (value);
    auto sum = left /* explanation */ + right;
    auto difference = left - /* explanation */ right;
    auto lesser = left < /* explanation */ right;
    auto greater = left /* explanation */ > right;
    value /* explanation */ ++;
    value++ /* explanation */;
    output++ = value;
    ++output = value;
    for (int i = 0 /* initial */; i < count /* condition */; ++i) {
        Use(i);
    }
    return /* explanation */ result;
}

struct CommentContinuationLayout {
    int count;  // Number of active items
                // including pending ones.
    bool ready;

    int multiple;  // first line
                   // second line
                   // third line
    bool after_multiple;

    int independent;  // describes independent
    // Describes the next field, not independent.
    bool next;

    int shifted;  // spacing-normalized anchor
                  // follows the formatted anchor
    bool after_shifted;

    int aMuchLongerName;  // first
    int x;                // anchor moved by trailing-comment alignment
                          // follows the moved anchor
    bool after_alignment;
};

void TrailingCommentAlignmentGroups(bool a, bool b, bool c, bool d) {
    if (
        a ||      // first
        b ||      // second
        (c && d)  // third
    ) {
        Run();
    }
    Use(
        a +            // first operand
            b +        // second operand
            Nested(c)  // third operand
    );
    Use(
        Nested(
            a  // nested group
        ),  // outer group
        b
    );
}

void UnnamedCommentedParameter(Type& /* unused */);

template </* parameter */ typename T /* last */>
struct CommentedTemplateArguments {
    using Type = Container</* argument */ T /* last */>;
    using Compared = Container<(left /* before */ < /* after */ right), (left /* before */ > /* after */ right)>;

    bool operator< /* name */ (const T&);
    bool operator /* name */ >(const T&);
};

[[/* attribute */ maybe_unused /* last */]] int commentedAttribute;

#define COMMENTED_ARGUMENTS(value) Configure(/* mode = */ "default", /* options = */ {}, /* value = */ value)

void BlockCommentLineBoundaries() {
    /* standalone */
    Use(); /* trailing */
    Finish();  // trailing line comment
    Call( /* arguments */
        value
    );
    auto values = Values{ /* items */
        1
    };
    Call(
        /* first */ value, /* more */
        other
    );
}

void CommentedBinaryOperators() {
    const auto count = items.size() +  // items
        separators.size() +            // separators
        before +
        after;
    const auto already = items.size() +  // items
        separators.size() +              // separators
        before +
        after;
    auto blocks = first + /* first */
        second +
        third;
    auto standalone = first +
        // next term
        second +
        third;
    auto mixedComments = first +  // first term
        // next term
        second +
        third;
    auto bothSides = first +  // first term
        // operator note
        second +
        third;
    auto product = first *  // first factor
        second *
        third;
    auto bits = (
        first &  // mask
        second
    ) |
        (third ^ fourth);
    if (
        enabled &&  // feature
        ready &&    // readiness
        available
    ) {
        Run();
    }
    if (
        enabled and  // feature
            ready or
        fallback
    ) {
        Run();
    }
    auto nested = (
        first +  // inner term
        second
    ) *
        factor +  // outer term
        third;
    Consume(
        first +  // argument term
            second,
        third
    );
    auto inlineComment = first /* inline */ + second;
}

void CommentedStreamOperators() {
    output        // first value
        << first  // second value
        << second
        << third;
    output        // first value
        << first  // second value
        << second
        << third;
    input /* first value */
        >> first
        >> second;
    output
        // next insertion
        << first
        << second;
    output
        // next insertion
        << first
        << second;
    output  // receiver
        // first insertion
        << first
        << second;
    output
        << "name="  // name
        << name
        << "count=" << count;
    output
        << std::hex  // hexadecimal value
        << value
        << other;
    output
        << "value="
        << std::hex  // hexadecimal value
        << value
        << "tail=" << tail;
    Consume(
        output  // argument insertion
            << value,
        other
    );
    output
        << (
            first +  // sum term
            second
        )
        << third;
    auto result = first + (
        output  // nested insertion
            << value
    );
    output << /* inline */ value;
}

#define COMMENTED_SUM(first, second) \
    (                                \
        first + /* first term */     \
        second                       \
    )
#define COMMENTED_STREAM(out, value) \
    out /* insertion */              \
        << value

void CommentedOperatorsAcrossBlocks() {
    auto sum = Make([] {
        First();
        Second();
    }) +  // term
        value +
        other;
    output
        << Make([] {
            First();
            Second();
        })  // final
        << value
        << other;
}

void CommentedOperatorsWithBlankLines() {
    auto sum = first +  // first
        second +
        third;
    output  // first
        << first
        << second;
}

void MultilineOperatorComments() {
    auto sum = first + /* first term
continued */
        second +
        third;
    output /* first insertion
continued */
        << first
        << second;
}

auto JoinLabelAtoms() {
    return first_attribute_label +
        "|" + second_attribute_label +
        "|" + third_attribute_label +
        "|" + fourth_attribute_label;
}

void AdditionLiteralPairs() {
    auto compact = "name=" + value;
    auto forward = first +  // first
        "name=" + value +
        "count=" + count;
    auto startsWithLiteral = "name=" + value +
        other +  // other
        last;
    auto literalFollowers = first +  // first
        "one" +
        "two" + value +
        ':' +
        'x' + next +
        "number=" +
        42 +
        last;
    auto otherLiterals = first +  // first
        42 +
        value +
        true +
        ready +
        nullptr +
        tail;
    auto stringKinds = first +  // first
        L"wide=" + wide +
        u8"utf8=" + utf8 +
        R"(raw=)" + raw +
        "owned="s + owned;
    auto fragments = first +  // first
        "longer " "label=" + value +
        '\n' + tail;
    auto expressions = first +  // first
        "call=" + Build(value) +
        "field=" + object.member +
        "nested=" + (left + right);
    auto configuredName = first +  // first
        "hex=" + std::hex +
        value;
    auto mixed = first +  // first
        "product=" + value * factor +
        "difference=" + (left - right);
    auto otherOperators = first *  // first
        "factor=" *
        value *
        "next=" *
        other;
    auto logical = first ||  // first
        "value=" ||
        value ||
        "next=" ||
        other;
}

void AdditionPairsWithComments() {
    auto trailing = first +
        "label=" +  // label
        value +
        "tail=" + tail;
    auto followerComment = first +  // first
        "label=" +
        value +  // value
        "tail=" + tail;
    auto standalone = first +
        "label=" +
        // value
        value +
        "tail=" + tail;
    auto blocks = first +  // first
        "label=" /* label */ +
        value +
        "tail=" + tail;
}

void NestedAdditionPairs() {
    Use(
        first +  // first
            "label=" + value +
            "tail=" + tail,
        other
    );
    auto nested = outer + (
        first +  // first
        "label=" + value +
        "tail=" + tail
    );
    output << "joined=" << (
        first +  // first
        "label=" + value +
        "tail=" + tail
    );
    auto callback = first +  // first
        "value=" +
        Make([] {
            First();
            Second();
        }) +
        "tail=" + tail;
}

void LiteralPairsWithBodiesAndNewlines() {
    auto empty = first +  // first
        "value=" + Make([] {}) +
        "tail=" + tail;
    auto single = first +  // first
        "value=" + Make([] { return value; }) +
        "tail=" + tail;
    output
        << "value="
        << Make([] {
            First();
            Second();
        })
        << "tail=" << tail;
    auto multiline = first +  // first
        R"(first
second)" +
        value +
        "tail=" + tail;
    output
        << R"(first
second)"
        << value
        << "tail=" << tail;
    auto fragments =
        first +  // first
            "line\n" /* no-join */
            "next" +
            value +
            "tail=" + tail;
}

void CompactBodiesStartingWithGlobalScope() { ::RunGlobal(); }

auto compactGlobalLambda = [] { ::RunGlobal(); };

struct ExplicitOperatorIterator {
    int& operator*();
    int* operator->() { return &(this->operator*()); }
};

template <typename T>
void ExplicitOperatorMemberCalls(T& object, T* pointer) {
    object.operator*();
    pointer->operator*();
    object.operator+(object);
    pointer->operator+=(object);
    object.operator()(1);
    pointer->operator[](2);
    object.operator->()->operator*();
    pointer->operator->()->operator->()->operator*();
    (pointer->operator++()).operator*();
    object.operator<<(1);
    pointer->operator>>=(2);
    object.operator<=>(object);
    object.operator not();
    pointer->operator and_eq(object);
    object.T::operator*();
    pointer->T::operator*();
    object.template operator()<T>();
    pointer->template operator()<T>();
}

struct ExplicitOperatorCallable {
    template <typename T>
    T operator()(T value);
};

int ExplicitOperatorTemplateCall(ExplicitOperatorCallable& callable) { return callable.operator()<int>(1); }

struct EmptyMemberBodies {
    virtual void Run() {}
    void Stop() {}
    void AlreadyCanonical() {}
    void Qualified() const & noexcept override {}
    int* PointerResult() {}
    int& ReferenceResult() {}
    ns::Result QualifiedResult() {}
    auto TrailingResult() -> ns::Result {}
    void operator()() {}
    void (Parenthesized)() {}
    int (*Factory())() {}
    template <class T>
    T Convert(T value) {}
    EmptyMemberBodies() {}
    ~EmptyMemberBodies() {}
    operator bool() const {}
    void Commented() { /* empty */}
    void NullOnly() {}
    void NonEmpty() { Work(); }
    void Defaulted() = default;
    void Deleted() = delete;
    virtual void Abstract() = 0;

    int value{};
    ns::Result object{};
    int values[2]{};
    void (*callback)(){};
    void (EmptyMemberBodies::*member)(){};
    int& reference{value};
};

void EmptyFreeFunction() {}
int (*EmptyFactory())() {}
void LocalEmptyBodies() {
    struct Local {
        void Run() {}

        int value{};
    };
}

struct RecursiveEmptyBodies {
    int (* (*RecursiveFactory())())() {}
    int (&ArrayReference())[3] {}
    void ((NestedName))() {}
    int* const* QualifiedPointer() {}

    ns::T (*qualified_callback)(){};
    ns::T (*callbacks[2])(){};
    ns::T (RecursiveEmptyBodies::*member_callback)(){};
};

void HeaderCommentBlocks() {  // function body
    try {  // may throw
        Work();
    } catch (...) {  // recover
        Recover();
    }
    if (ready) {  // condition
        Run();
    } else {  // fallback
        Wait();
    }
    for (auto item : items) {  // iteration
        Use(item);
    }
    while (ready) {  // repeat
        Poll();
    }
    do {  // at least once
        Poll();
    } while (ready);
    switch (mode) {  // dispatch
        case 1:
            Run();
            break;
    }
    auto callback = [] {  // lambda body
        return value;
    };
    Use(
        [] {  // nested lambda
            Run();
        }
    );
}

namespace header_comments {  // namespace body
                             // namespace continuation

struct Holder {  // type body
    void Empty() {  // empty body
    }
};

enum class Mode {  // enum body
    First,
    Second
};

}

void HeaderCommentSequence() {  // header explanation
                                // continued explanation
    // standalone explanation
    Work();
}

void StandaloneHeaderComment()
// keep standalone
{ Work(); }

extern "C" {  // linkage body

void Linked();

}

void BlockHeaderComment() { /* explanation */
    Work();
}

struct Serialization {
    template <class T, typename = decltype(std::declval<T*>()->T::operator&(std::declval<IBinSaver&>()))>
    void CallObjectSerialize(
        T* p, NBinSaverInternals::TOverloadPriority<2>
    ) {  // highest priority - will be resolved first if enabled
        p->T::operator&(*this);
    }
};

void StatementBeforeBlock() {
    Work();  // belongs to Work
    {
        Next();
    }
    switch (mode) {
        case 1: {  // scoped case
            Run();
            break;
        }
    }
}

void CommentsInsideValues() {
    request.destination =
        // coordinates
        MakePoint(lat, lon);
    auto value =
        // initializer
        Build();
    count +=
        // increment
        step;
    bool equal = value ==
        // comparison
        expected;
    auto quotient = total /
        /* divisor */
        count;
    outer = inner =
        // nested assignment
        Build();
    Use(
        value =
            // argument assignment
            Build()
    );
    auto nested = (
        left ==
            // nested comparison
            right
    );
    value =
        // callable value
        [] {
            First();
            Second();
        };
    return
        // return value
        value;
}

struct CommentedMemberInitializer {
    int value =
        // default value
        Build();
};

void CommentAfterValue() {
    value = Build();
    // next statement
    Use(value);
}

auto preservedDirectLambda = [] {
    Work();  // direct body

    Finish();
};

auto preservedArgumentLambda = Wrap([] {
    result.reason = "";  // no reason

    return result;
});

void NestedBodyCommentSeparators() {
    Use([] {
        if (ready) {
            Work();  // nested block

            Finish();
        }
        Use([] {
            Work(); /* nested callable */

            Finish();
        });
        Work();
        // standalone body comment

        Finish();  // before closing brace

    });
}

auto callbackRecords = Callbacks{
    [] {
        Work();  // first record

        Finish();
    },
    [] {
        Work();  // second record

        Finish();
    },
};

void LambdaInitCaptures() {
    Use([value(Make())](auto& target) mutable { Store(target, value); });
    Use([values = {1, 2, 3}] { return values; });
    Use([&, value{Make()}, &reference(Get())] { return value + reference; });
    Use([callback([nested(Make())] { return nested; })] { return callback(); });
}

template <class... T>
auto LambdaPackInitCaptures(T&&... args) {
    return [... values(std::forward<T>(args)), &... references(args)] { return Use(values..., references...); };
}

namespace StaticAssertSyntax {

static_assert(true);
static_assert(true, "message");
static_assert(
    true,
    "This diagnostic deliberately makes the static assertion exceed the line limit so its condition and message must be formatted on separate lines."
);

}

#define FORMAT_NAMESPACE_TRAITS(Type) \
    namespace format_macro {          \
                                      \
    namespace detail {                \
                                      \
    template <>                       \
    struct Traits<Type> {             \
        using type = Type;            \
    };                                \
                                      \
    }                                 \
                                      \
    }
#define FORMAT_NESTED_NAMESPACE_TRAITS(Type) \
    namespace format_macro::nested {         \
                                             \
    inline namespace version {               \
                                             \
    template <>                              \
    struct Traits<Type> {                    \
        static_assert(Check<Type>());        \
    };                                       \
                                             \
    }                                        \
                                             \
    }
#define FORMAT_MIXED_NAMESPACE_DECLARATIONS(Type) \
    namespace format_macro {                      \
                                                  \
    Type Get();                                   \
                                                  \
    }                                             \
    void After();
#define FORMAT_ANONYMOUS_NAMESPACE(Type) \
    namespace {                          \
                                         \
    namespace detail {                   \
                                         \
    Type value;                          \
                                         \
    }                                    \
                                         \
    }

#define FORMAT_ALIGN_LONG_LINE() \
    void LongMacroLine() {       \
        Use(                     \
            "This indivisible string literal deliberately exceeds the configured column limit and must not push the other continuation backslashes to the right." \
        );                       \
        Short();                 \
    }
#define FORMAT_ALIGN_RAW_STRING()                \
    void RawMacroLine() {                        \
        Use(R"text(raw string content ending in a backslash \
this line is still inside the raw string)text"); \
        Short();                                 \
    }

#define FORMAT_PRIMITIVE_DECLARATION int value;
#define FORMAT_PRIMITIVE_DECL_SEQUENCE \
    int first;                         \
    unsigned long second;              \
    T named;
#define FORMAT_PRIMITIVE_FUNCTIONS \
    void F();                      \
    int G(int value);
#define FORMAT_RECURSIVE_PRIMITIVE_FUNCTIONS \
    int (*Factory())();                      \
    int (&Array())[3];
#define FORMAT_PRIMITIVE_INITIALIZER static const int value = Make();
#define FORMAT_DECLARATION_NAMESPACE_SEQUENCE \
    void Before();                            \
    namespace format_macro {                  \
                                              \
    int value;                                \
                                              \
    }                                         \
    void After();

namespace MemberPointerExpressions {

struct Record {
    int value;

    int Read() const { return value; }
};

int Read(Record& object, Record* pointer, int Record::* member) {
    object.*(member) = 1;
    pointer->*&Record::value = object.*member;
    auto address = &Record::Read;
    auto first = (object.*address)();
    auto second = (pointer->*(address))();
    return object.*member + pointer->*(member) + first + second;
}

template <int Value>
struct Constant {};

constexpr Record kRecord{3};
Constant<kRecord.*&Record::value> constant;

int Precedence(Record& object, Record* pointer, int Record::* member) {
    return 2 * object.*member + (*pointer).*member + (Record&)object.*member + pointer->*member;
}

struct Link {
    Record* next;
};

int Chain(Link* link) { return link->*&Link::next->*&Record::value; }
template <class... Members>
int Sum(const Record& object, Members... members) { return (0 + ... + (object.*members)); }

}

namespace BracedInitializerPackExpansion {

struct Pair {
    int first;
    int second;
};

template <int Size>
struct Array {
    Pair values[Size];
};

template <int... Values>
constexpr Array<sizeof...(Values)> Make() { return {{{Values, Values + 1}...}}; }

constexpr auto pairs = Make<1, 2>();

constexpr int Add(Pair first, Pair second) { return first.first + second.second; }
template <int... Values>
constexpr int ExpandArguments() { return Add({Values, Values + 1}...); }

template <int... Values>
struct Holder {
    Array<sizeof...(Values)> array;

    Holder() : array{{{Values, Values + 1}...}} {}
};

template <int... Values>
constexpr auto Conditional() {
    return Array<sizeof...(Values)>{
        {
#if USE_SECOND_VALUE
            {Values, Values + 1}...,
#else
            {Values, Values}...,
#endif
        }
    };
}

}

void EmptyCompoundStatements(bool condition) {
    if (condition) {
        {}
    }
}

namespace LiteralAssignmentReceivers {

struct Argument {
    int value;

    constexpr Argument operator=(int n) const { return {n}; }
    constexpr Argument operator+=(int n) const { return {value + n}; }
};

constexpr Argument operator""_arg(const char*, decltype(sizeof(0))) { return {}; }
constexpr Argument operator""_arg(const wchar_t*, decltype(sizeof(0))) { return {}; }
constexpr Argument operator""_arg(const char16_t*, decltype(sizeof(0))) { return {}; }
constexpr Argument operator""_arg(const char32_t*, decltype(sizeof(0))) { return {}; }
constexpr Argument operator""_arg(unsigned long long value) { return {static_cast<int>(value)}; }
constexpr Argument operator""_arg(char value) { return {value}; }
constexpr int Get(Argument arg) { return arg.value; }
void AssignLiterals() {
    Get("field"_arg = 3);
    Get(u8"field"_arg += 4);
    Get(L"field"_arg = 5);
    Get(u"field"_arg = 6);
    Get(U"field"_arg = 7);
    Get(R"(field)"_arg = 8);
    Get("first" "second"_arg = 9);
    Get("first"_arg "second" = 10);
    Get(1_arg += 2);
    Get('x'_arg = 11);
}

}

namespace ConditionInitStatements {

constexpr int InitializedConditions() {
    int total = 0;
    if (int left = 1, right = 2; left < right) {
        total += left + right;
    }
    if (int first(4), second{5}; first < second) {
        total += first + second;
    }
    if (int& left = total, & right = total; &left == &right) {
        ++total;
    }
    switch (int selector = 1, increment = 2; selector) {
        case 1:
            total += increment;
            break;
    }
    if (typedef int Number; Number{0} == 0) {
        ++total;
    }
    if (using Number = int; Number{1} == 1) {
        ++total;
    }
    return total;
}

}

namespace QualifiedConditionExpressions {

struct Flags {
    static constexpr int first = 1, second = 2;
};

constexpr bool Evaluate() {
    if constexpr (Flags::first & Flags::second) {
        return false;
    }
    if constexpr (Flags::first && Flags::second) {
        return true;
    }
    return false;
}

}

namespace NestedLambdaReferenceCapture {

template <class F>
struct Wrapper {
    F call;
};

template <class F>
Wrapper(F) -> Wrapper<F>;
constexpr bool Check() {
    int value = 2;
    auto first = Wrapper{[&alias = value]() { return ++alias; }};
    auto second = Wrapper{[&alias = (value)] { return ++alias; }};
    auto third = Wrapper{[copy = 1, &alias = value] { return alias + copy; }};
    return first.call() == 3 && second.call() == 4 && third.call() == 5 && value == 4;
}

constexpr int offset = 1;
int designated[4] = {[offset + 1] = 7};

}

namespace DeclarationCommentContinuations {

const int value = 1;  // first comment
                      // second comment
                      // third comment

void AfterValue();

struct Item {
    int member;
};  // trailing type comment
    // continued type comment

int after_type;

class Container {
    int member;  // trailing field comment
                 // continued field comment

    void Method();
};

}

namespace QualifiedMacroFunctions {

namespace detail {

struct Value {
    int number = 1;
};

}
#define FORMAT_QUALIFIED_PROTOTYPES(type)                                \
    detail::Value First(const type& value);                              \
    ::QualifiedMacroFunctions::detail::Value& operator<<(                \
        ::QualifiedMacroFunctions::detail::Value& value, const type& arg \
    );
#define FORMAT_QUALIFIED_SINGLE detail::Value First() { return {}; }
#define FORMAT_QUALIFIED_SEQUENCE         \
    detail::Value Second() { return {}; } \
    int Third() { return 3; }             \
    detail::Value Fourth() { return {}; }
#define FORMAT_QUALIFIED_CONSTEXPR                 \
    constexpr detail::Value Fifth() { return {}; } \
    constexpr int Sixth() { return 6; }            \
    constexpr detail::Value Seventh() { return {}; }
#define FORMAT_QUALIFIED_MODIFIERS \
    [[nodiscard]] inline const detail::Value& Ref(const detail::Value& value) { return value; }
#define FORMAT_QUALIFIED_TEMPLATE \
    template <class T>            \
    detail::Value Convert(T value) { return {static_cast<int>(value)}; }
#define FORMAT_QUALIFIED_CONSTANT constexpr detail::Value constant{};
#define FORMAT_QUALIFIED_VARIABLE_NAME(name) name
#define FORMAT_QUALIFIED_HEADER static detail::Value FORMAT_QUALIFIED_VARIABLE_NAME(variable)
#define FORMAT_QUALIFIED_RECURSIVE detail::Value (*Factory())() { return First; }
FORMAT_QUALIFIED_SINGLE;
FORMAT_QUALIFIED_SEQUENCE;
FORMAT_QUALIFIED_CONSTEXPR;
FORMAT_QUALIFIED_MODIFIERS;
FORMAT_QUALIFIED_TEMPLATE;
FORMAT_QUALIFIED_RECURSIVE;
FORMAT_QUALIFIED_CONSTANT;
FORMAT_QUALIFIED_HEADER;

}

namespace LeadingListBlankLines {

void Use(int, int);
void BlankCalls() {
    Use(1, 2);
    Use(
        1,
        2

    );
}

struct Empty {};

struct Value {
    Empty empty;
    int count;
};

Value valuesWithAnIntentionallyLongNameToForceWrappingTheNestedInitializer[] =
    {{Empty{}, 1}, {Empty{}, 2}, {Empty{}, 3}, {Empty{}, 4}};

template <int N>
struct Number {};

Number<1> number;

void Parameter(int);
void Parenthesized(int* values) {
    int value = (values[0]);
    Use(value, 0);
    Use(

        // Keep the leading comment.
        1,
        2
    );
    Use(
        1,

        2
    );
}

struct Base {
    explicit Base(int) {}
};

struct Derived : Base {
    Derived() : Base(1) {}
};

}

namespace MacroStatementSequences {

#define FORMAT_MACRO_NESTED_DECLARATORS \
    int (((*Factory())))(int);          \
    int (((&Array())))[3];
FORMAT_MACRO_NESTED_DECLARATORS;
#define FORMAT_MACRO_IF(value) \
    if (value) {               \
        result += value;       \
    }
#define FORMAT_MACRO_FOR(values) \
    for (auto value : values) {  \
        result += value;         \
    }
#define FORMAT_MACRO_BLOCK(value) \
    {                             \
        int local = value;        \
        result += local;          \
    }
#define FORMAT_MACRO_MIXED(value) \
    int local = value;            \
    if (local) {                  \
        result += local;          \
    }                             \
    ++result;
#define FORMAT_MACRO_WHILE(value) \
    while (value > 0) {           \
        result += value;          \
        --value;                  \
    }
#define FORMAT_MACRO_SWITCH(value) \
    switch (value) {               \
        case 1:                    \
            ++result;              \
            break;                 \
        default:                   \
            result += 2;           \
    }
#define FORMAT_MACRO_DO(value) \
    do {                       \
        result += value;       \
    } while (false)
#define FORMAT_MACRO_UNBRACED_DO(value) do result += value; \
    while (false)
#define FORMAT_MACRO_COMPLETE_DO(value) \
    do {                                \
        result += value;                \
    } while (false);
#define FORMAT_MACRO_FINAL_DO(value) \
    ++result;                        \
    do {                             \
        result += value;             \
    } while (false)
#define FORMAT_MACRO_TRY(value) \
    try {                       \
        throw value;            \
    } catch (int amount) {      \
        result += amount;       \
    }
constexpr int Count() {
    int result = 0;
    int values[] = {1, 2};
    FORMAT_MACRO_IF(1);
    FORMAT_MACRO_FOR(values);
    FORMAT_MACRO_BLOCK(2);
    {
        FORMAT_MACRO_MIXED(3);
    }
    int value = 2;
    FORMAT_MACRO_WHILE(value);
    FORMAT_MACRO_SWITCH(1);
    FORMAT_MACRO_DO(1);
    FORMAT_MACRO_UNBRACED_DO(1);
    FORMAT_MACRO_COMPLETE_DO(1);
    FORMAT_MACRO_FINAL_DO(2);
    return result;
}
int Catch() {
    int result = 0;
    FORMAT_MACRO_TRY(3);
    return result;
}

}

namespace EmptyCallableBodyLayout {

template <class F>
void Invoke(F) {}

struct Base {
    explicit Base(int) {}
};

struct Derived : Base {
    Derived(int firstParameterWithLongName, int secondParameterWithLongName, int thirdParameterWithLongName) :
        Base(firstParameterWithLongName + secondParameterWithLongName + thirdParameterWithLongName) {}
};

void Call() {
    Invoke([](int firstParameterWithLongName, int secondParameterWithLongName, int thirdParameterWithLongName) {});
}

void BlankOnly(int firstParameterWithLongName, int secondParameterWithLongName, int thirdParameterWithLongName) {}
void PreserveComment(int firstParameterWithLongName, int secondParameterWithLongName, int thirdParameterWithLongName) {
    // Keep this comment.
}
void PreserveControl(bool condition) {
    if (condition) {}
}

struct BlankClass {};

struct NullClass {};

namespace BlankNamespace {}
void PreserveStatement() { return; }

}

namespace PastedNames {

struct Record {
    int value;

    constexpr bool Hasvalue() const { return value != 0; }
    constexpr int get_value() const { return value; }
    template <class T>
    constexpr T as_value() const { return T(value); }
};

constexpr int k_value = 7;

#define SELECT_VALUE(record, field) ((record).Has##field() ? (record).field : k_##field)
#define READ_VALUE(record, field) ((record)->get_##field())
#define ASSIGN_VALUE(record, field, result) (record).field##ue = result
#define CONVERT_VALUE(record, field, Type) ((record).template as_##field<Type>())
#define CHAIN_VALUE(record, part, rest) ((record).get_##part##rest())
#define COMPUTE_VALUE(field) (k_##field + 2 * k_##field)
using Int = int;

constexpr Record record{3};

void Assign(Record& target) { ASSIGN_VALUE(target, val, 2); }

}

namespace DirectInitializers {

namespace Scope {

struct Owner {
    int value;

    int Method() const { return value; }
};

}
using Member = int Scope::Owner::*;
using ConstantMember = int Scope::Owner::* const;

void AcceptMember(int Scope::Owner::* const);

using GlobalMember = int ::DirectInitializers::Scope::Owner::*;
using MemberFunction = int (Scope::Owner::*)() const;

int Compute(int value) { return value; }
int (*Factory(int))(int) { return &Compute; }
void Initialize() {
    int value = 1;
    int array[2] = {1, 2};
    int Scope::Owner::* member_pointer(&Scope::Owner::value);
    int Scope::Owner::* const constant_member(&Scope::Owner::value);
    int Scope::Owner::* volatile volatile_member(&Scope::Owner::value);
    int (Scope::Owner::*member_function_pointer)() const(&Scope::Owner::Method);
    int* pointer(&value);
    int* const constant(&value);
    int** pointer_to_pointer(&pointer);
    int* const* pointer_to_constant(&pointer);
    const int& reference((value));
    int& indirect_reference((*pointer));
    int(&array_reference)[2](array);
    int(*array_pointer)[2](&array);
    int (*function_pointer)(int)(&Compute);
    int (* (*nested_function_pointer)(int))(int)(&Factory);
    if (int* test(&value); test) {
        *test = 2;
    }
    for (int* current(array); current != array + 2; ++current) {
        *current = 3;
    }
}

}

namespace ConstructorGuard {

namespace Types {

struct View {};

template <class...>
struct List {};

template <class, class>
struct Pair {};

}
class Sort {
    enum Direction {
        Up,
        Down
    };

    Sort(Types::List<Types::Pair<Types::View, Direction>>);
};

}

namespace NullItemFirst {

int value;

}  // namespace NullItemFirst
namespace NullItemSecond {

int value;

}
void NullItemFunction() { return; }  // function
namespace NullItemThird {

int value;

}

struct RequiredClassTerminator {
    int value;
};  // class
namespace NullItemFourth {

int value;

}

enum RequiredEnumTerminator {
    Item
};  // enum
namespace NullItemFifth {

int value;

}

namespace PastedDeclarationNames {

struct ResultAlpha {
    int value;
};
namespace GroupAlpha {

struct Result {
    int value;
};

}
#define FORMAT_PASTED_DECL_FUNCTION(Suffix) constexpr int Get##Suffix() { return 7; }
#define FORMAT_PASTED_DECL_VARIABLE(Suffix) constexpr int k##Suffix = 9;
#define FORMAT_PASTED_DECL_RESULT(Suffix) Result##Suffix Build##Suffix() { return {}; }
#define FORMAT_PASTED_DECL_QUALIFIED(Suffix) Group##Suffix::Result Qualified##Suffix() { return {}; }
#define FORMAT_PASTED_DECL_TEMPLATE(Suffix) \
    template <class T>                      \
    T Convert##Suffix(T value) { return value; }
#define FORMAT_PASTED_DECL_POINTER(Suffix) int (*Pointer##Suffix())(int) { return &Convert##Suffix<int>; }
FORMAT_PASTED_DECL_FUNCTION(Alpha);
FORMAT_PASTED_DECL_VARIABLE(Alpha);
FORMAT_PASTED_DECL_RESULT(Alpha);
FORMAT_PASTED_DECL_QUALIFIED(Alpha);
FORMAT_PASTED_DECL_TEMPLATE(Alpha);
FORMAT_PASTED_DECL_POINTER(Alpha);

}

namespace TerminalInitializerComments {

struct Triple {
    int first;
    int second;
    int third;
};

Triple valuesWithAnIntentionallyExtendedNameToMakeTheWholeInitializerExceedTheColumnLimit{
    1 /* first */, 2 /* second */, 3 /* third */
};

Triple designated{.first = 1 /* first */, .second = 2 /* second */, .third = 3 /* third */};
int array[]{1 /* first */, 2 /* last */};
Triple expanded{1, 2, 3 /* last */};
Triple commaBeforeComment{1, 2, 3 /* last */};
Triple commaAfterComment{1, 2, 3 /* last */};
Triple multipleComments{1, 2, 3 /* last */ /* extra */};
Triple multipleCommentsAfterComma{1, 2, 3 /* last */ /* extra */};

Triple lineComment{
    1,
    2,
    3,  // trailing
};

Triple standaloneComment{
    1,
    2,
    3,
    /* standalone */
};

int conditional[] = {
#if 1
    1 /* first */,
#else
    2 /* second */,
#endif
};

}

namespace MacroTypeDeclarations {

#define FORMAT_TYPE_DECLARATIONS(Name)   \
    struct Name##Tag {};                 \
    class Name##Forward;                 \
    union Name##Union {                  \
        int value;                       \
        double other;                    \
    };                                   \
    using Name = Name##Tag;              \
    typedef Name Name##Alias;            \
    using Name##Callback = int (*)(int); \
    using Name##Function = int(int);
FORMAT_TYPE_DECLARATIONS(Value);
struct Owner {
    int member;
};
#define FORMAT_TYPE_MEMBER_ALIAS(Name) using Name = int Owner::*;
FORMAT_TYPE_MEMBER_ALIAS(Member);
#define FORMAT_TYPE_NAMESPACE(Name) \
    namespace Name {                \
                                    \
    using Number = int;             \
                                    \
    }                               \
    namespace Name##Alias = Name;   \
    using Name::Number;
FORMAT_TYPE_NAMESPACE(Numbers);
#define FORMAT_TYPE_TEMPLATE(Name) \
    template <class T>             \
    struct Name {                  \
        T value;                   \
    };                             \
    template <class T>             \
    using Name##Alias = Name<T>;
FORMAT_TYPE_TEMPLATE(Holder);
#define FORMAT_TYPE_CONCEPT(Name) \
    template <class T>            \
    concept Name = sizeof(T) > 0;
FORMAT_TYPE_CONCEPT(Nonempty);
#define FORMAT_TYPE_EXTERN(Name) \
    extern "C" {                 \
                                 \
    int Name(int);               \
                                 \
    }
FORMAT_TYPE_EXTERN(External);
#define FORMAT_TYPE_INSTANTIATION(Name) template struct Name<int>;
FORMAT_TYPE_INSTANTIATION(Holder);
#define FORMAT_TYPE_CLASS(Name)                      \
    class Name##Derived final : public Owner {       \
    public:                                          \
        Name##Derived(int value) { member = value; } \
    };

FORMAT_TYPE_CLASS(Example);
ValueAlias value;
Member member = &Owner::member;
Number number = 1;

}

namespace VariadicDeclarators {

struct Owner {
    int first;
    long second;
};

template <class... Fields>
constexpr auto Sum(Owner& owner, Fields Owner::*... fields) { return (0 + ... + (owner.*fields)); }
template <class... Fields>
void Members(Fields Owner::* const... fields);
template <class... Fields>
void UnnamedMembers(Fields Owner::*...);
template <class... Types>
constexpr auto Pointers(Types*... pointers) { return (0 + ... + *pointers); }
template <class... Types>
void PointerReferences(Types* const&... pointers);
template <class... Types>
void UnnamedPointers(Types*..., Types const&...);
template <class... Types>
void References(Types&... refs);
template <class... Types>
void Forwarding(Types&&... refs);
template <class... Types>
void Arrays(Types (&... arrays)[3]);
template <class... Types>
void ArrayPointers(Types (*... arrays)[3]);
template <class... Types>
void Functions(Types (*... functions)(int));
template <class... Types>
void FunctionReferences(Types (&... functions)(int));
template <class... Types>
void MemberFunctions(Types (Owner::*... functions)(int) const);

template <auto Owner::*... Fields>
struct Selected {};

template <class T, auto T::value_type::*... Fields>
struct DependentSelected {};

constexpr int Check() {
    Owner owner{1, 2};
    return Sum(owner, &Owner::first, &Owner::second) + Pointers(&owner.first, &owner.second);
}

}

namespace StatementPrefix {

#define FORMAT_STATEMENT_PREFIX_THROW throw
#define FORMAT_STATEMENT_PREFIX_DISCARD (void)
#define FORMAT_STATEMENT_PREFIX_FOR(count) for (int index = 0; index < count; ++index)
#define FORMAT_STATEMENT_PREFIX_TRACE() if (true)
constexpr int Step() { return 1; }
constexpr int Exercise(bool enabled) {
    int count = 0;
    if (enabled) {
        FORMAT_STATEMENT_PREFIX_DISCARD Step();
    } else {
        ++count;
    }
    if (enabled) {
        FORMAT_STATEMENT_PREFIX_THROW 1;
    }
    FORMAT_STATEMENT_PREFIX_FOR(3) ++count;
    FORMAT_STATEMENT_PREFIX_FOR(2) {
        count += 2;
    }
    FORMAT_STATEMENT_PREFIX_TRACE() FORMAT_STATEMENT_PREFIX_DISCARD Step();
    FORMAT_STATEMENT_PREFIX_FOR(2) if (enabled) {
        ++count;
    }
    while (enabled) {
        FORMAT_STATEMENT_PREFIX_DISCARD Step();
    }
    FORMAT_STATEMENT_PREFIX_DISCARD(Step());
    return count;
}

struct Error {
    Error& operator<<(int);
};

void Raise(bool enabled) {
    if (enabled) {
        FORMAT_STATEMENT_PREFIX_THROW Error{} << 1 << 2;
    }
}
void DiscardLambda() {
    FORMAT_STATEMENT_PREFIX_DISCARD [] { return 1; }();
}

}

namespace InlineSemicolonless {

#define FORMAT_SEMILESS_INC(value) ++value;
#define FORMAT_SEMILESS_RETURN(value) return value;
#define FORMAT_SEMILESS_DECLARE(name) constexpr int name = 2;
#define FORMAT_SEMILESS_RELAY(value) \
    FORMAT_SEMILESS_INC(value)       \
    FORMAT_SEMILESS_INC(value)
#define FORMAT_SEMILESS_TEXT() "part"
#define FORMAT_SEMILESS_CONCAT() FORMAT_SEMILESS_TEXT() FORMAT_SEMILESS_TEXT() "end"
constexpr const char* text = FORMAT_SEMILESS_CONCAT();

FORMAT_SEMILESS_DECLARE(first)
FORMAT_SEMILESS_DECLARE(second)
constexpr int Exercise(bool enabled) {
    int value = 0;
    if (enabled) {
        FORMAT_SEMILESS_INC(value)
    } else {
        FORMAT_SEMILESS_INC(value)
    }
    while (value < 3) {
        FORMAT_SEMILESS_INC(value)
    }
    switch (value) {
        case 3:
            FORMAT_SEMILESS_INC(value)
            break;
        default:
            FORMAT_SEMILESS_RETURN(-1)
    }
    FORMAT_SEMILESS_RELAY(value)
    FORMAT_SEMILESS_RETURN(value)
}
constexpr int BareName() {
    const int FORMAT_SEMILESS_INC = 3;
    return FORMAT_SEMILESS_INC;
}

}

namespace AnonymousEnumBases {

namespace Types {

using Byte = unsigned char;

}
enum : bool {
    Bad = false,
    Good = true
};

enum : unsigned long {
    Limit = 255
};

enum : Types::Byte {
    First = 1,
    Second = 2
};

struct Result {
    enum : bool {
        No,
        Yes
    };
};

enum class Forward : short;

enum class Forward : short {
    Value = 1
};
#define FORMAT_ANON_ENUM(name) \
    enum : bool {              \
        name = true            \
    };
FORMAT_ANON_ENUM(Generated);
#define FORMAT_ANON_ATTR_ENUM(name)    \
    enum [[maybe_unused]] : unsigned { \
        name = 3                       \
    };
FORMAT_ANON_ATTR_ENUM(Annotated);

}

namespace EnumDeclarations {

enum class Flag : bool {
    Off [[deprecated]] = false,
    On = true
};

enum Status : unsigned long {
    Old [[deprecated("use Current")]] = 0,
    Current = 1
};

enum class Character : char {
    A [[maybe_unused]] = 'a',
    B = 'b'
};

enum Attributes {
    Repeated [[maybe_unused]] [[deprecated("use Current")]] = 2
};
#define FORMAT_ENUM_ATTR(Name)             \
    enum Name {                            \
        Old##Name [[deprecated]],          \
        Current##Name [[maybe_unused]] = 1 \
    };
FORMAT_ENUM_ATTR(Generated);

}

namespace DeclarationComments {

using Value = int;

inline const Value  // type
    first = 1,      // first
    second = 2,     // second
    third = 3;

void Values() {
    const auto first = 1,  // one
        second = 2;
}
void Several() {
    const int firstValueWithAnIntentionallyLongName = 1,
        secondValueWithAnIntentionallyLongName = 2,
        thirdValueWithAnIntentionallyLongName = 3,  // final item on this source line
        fourth = 4;
    int inlineFirst = 1, /* inline */ inlineSecond = 2;
    int standaloneFirst = 1,
    // standalone
    standaloneSecond = 2;
    int emptyFirst = 1,  //
        emptySecond = 2;
}

struct Fields {
    int first = 1,
        // field
        second = 2;
};

}

namespace nested_terminal_comments {

struct Context {
    Context Depots() const;
    int size() const;
};
namespace helpers {

bool IsRetailPresented(int revision);

}

bool Check(int revision, const Context& stores_context) {
    if (
        !helpers::IsRetailPresented(revision) &&
        stores_context.Depots().size() <= 1 /* Check if solo Depot without extra */
    ) {
        return true;
    }
    for (int i = 0; i < revision; ++i /* advance */) {
        break;
    }
    while (revision > 0 /* continue */) {
        --revision;
    }
    auto captured = [revision /* saved */] { return revision; };
    int array[2 /* size */]{};
    auto grouped = (revision + array[0] /* result */);
    int(*pointer /* declarator */)[2] = &array;
    (void)captured;
    (void)grouped;
    (void)pointer;
    if (revision > 0 /* inline at closer */) {
        return true;
    }
    if (
        revision > 0  // trailing line comment
    ) {
        return true;
    }
    if (
        revision > 0
        /* standalone block comment */
    ) {
        return true;
    }
    return false; /* preserve block trailing comment */
}

}

namespace DiscardedExpressionBlankLines {

struct Position {
    Position(int, int);
};

template <typename T>
struct Optional {
    Optional(T);
};

Optional<Position> fallback{Position(0, 0)};

Optional<Position> Choose(bool contractor_has_position, int latitude_with_a_long_name, int longitude_with_a_long_name) {
    const auto application_position_opt{
        contractor_has_position
            ? Optional<Position>{Position(latitude_with_a_long_name, longitude_with_a_long_name)}
            : fallback
    };
    return application_position_opt;
}
int Alternatives(bool condition, int first, int second) {
    int value = condition ? first : second;
    value += condition ? first : second;
    value += condition ? first : second;
    value += condition ? first : second;
    value += condition
        ? first  // keep branch comment
        : second;
    value += condition ? first :  // keep alternative comment
        second;
    value += condition
        ? first
        /* keep standalone comment */
        : second;
    return value;
}

}

namespace LambdaListBlankLine {

template <typename T>
struct Optional {
    Optional(T);
};

template <typename Callback>
auto Async(const char*, Callback callback) { return callback(); }
template <typename Callback>
auto Visit(Callback callback) { return callback(); }

struct InsuranceProductSpecificIdentity {};

auto Work(int maybe_product_specific, int specifics_storage_client, int idempotency_token) {
    return Async(
        "store product specific if needed",
        [&maybe_product_specific, &specifics_storage_client, idempotency_token]() ->
            Optional<InsuranceProductSpecificIdentity>
        {
            if (!maybe_product_specific) {
                return InsuranceProductSpecificIdentity{};
            }
            return Visit([&specifics_storage_client, &idempotency_token] {
                return InsuranceProductSpecificIdentity{};
            });
        }

    );
}
template <typename... Callbacks>
void Consume(Callbacks...) {}
void Guards() {
    Consume(
        [] {
            return Visit([] { return 0; });
        }

    );
    Consume(
        [] {
            return Visit([] { return 0; });
        },

        [] {
            return Visit([] { return 1; });
        }

    );
    Consume(
        [] {
            return Visit([] { return 0; });
        }
        // retain the standalone comment

    );
    int(*callbacks[])() = {
        +[] {
            return Visit([] { return 0; });
        }

    };
    (void)callbacks;
}

}

namespace MacroCommaSequences {

#define FORMAT_COMMA_STRINGS "one", "two", "three"
#define FORMAT_COMMA_VALUES(value) 1, (value), 3, ((value) + 1)
#define FORMAT_COMMA_TRAILING(value) (value), ((value) + 1),
#define FORMAT_COMMA_EXPRESSIONS(flag, value) (flag) ? (value) : 1, (value) + 2
#define FORMAT_COMMA_SINGLE(value) (value),
#define FORMAT_COMMA_PARENTHESIZED(value) ((value), ((value) + 1))
const char* words[]{FORMAT_COMMA_STRINGS};
constexpr int values[]{FORMAT_COMMA_VALUES(4)};
constexpr int trailing[]{FORMAT_COMMA_TRAILING(5)};
constexpr int expressions[]{FORMAT_COMMA_EXPRESSIONS(false, 4)};

}

namespace MacroCommaSequences {

namespace data {

struct Text {};

template <typename T>
struct Box {};

}
template <typename...>
struct Types {};

#define FORMAT_COMMA_QUALIFIED data::Text, data::Box<int>, data::Box<data::Box<bool>>
using QualifiedTypes = Types<FORMAT_COMMA_QUALIFIED>;

}

namespace FunctionReferenceAliases {

struct Result {};

template <typename T>
struct Box {};

using Primitive = int (&)(int);
using Named = Result (&)(int);
using Qualified = FunctionReferenceAliases::Result (&)(int);
using Templated = Box<Result> (&)(int);
using Rvalue = Result (&&)(int);
using ConstPointer = Result (*const)(int);
using Nested = Result (* (&)(int))(double);
using ArrayReference = Result (&)[2];
using Pointer = Result (*)(int);

struct Owner {};

using Member = Result (Owner::*)(int) const;
using QualifiedPointer = FunctionReferenceAliases::Result (*const)(int) noexcept;
using QualifiedNested = FunctionReferenceAliases::Result (* (&)(int))(double);
using QualifiedMember = Box<Result> (Owner::*)(int) const;
using QualifiedMemberReference = Box<Result> (Owner::*&)(int) const;
using QualifiedArrayReference = Box<Result> (&)[2];
using QualifiedRvalueArray = Box<Result> (&&)[2];
using QualifiedDataMember = Box<Result> (Owner::*);
#define FORMAT_DECLARATOR_MODIFIER
#define FORMAT_DECLARATOR_ATTRIBUTE(...)
using AnnotatedAlias = Box<Result> (FORMAT_DECLARATOR_MODIFIER *)(int);
using AnnotatedReference = Box<Result> (FORMAT_DECLARATOR_ATTRIBUTE(unused) &)(int);

Box<Result> (FORMAT_DECLARATOR_MODIFIER *annotated_pointer)(int);
Box<Result> (FORMAT_DECLARATOR_ATTRIBUTE(unused) *another_pointer)(int);

}

namespace MacroInitializerClauses {

struct Pair {
    int first;
    int second;
};

struct Record {
    Pair pair;
};

#define FORMAT_INITIALIZER_FIELD(name, value) .name = (value)
#define FORMAT_INITIALIZER_FIELDS(first_value, second_value) .first = (first_value), .second = (second_value)
#define FORMAT_INITIALIZER_BRACED(name, ...) .name{__VA_ARGS__}
#define FORMAT_INITIALIZER_RECORDS(value) {(value), (value) + 1}, {(value) + 2, (value) + 3},
#define FORMAT_INITIALIZER_NESTED(value) .pair = {FORMAT_INITIALIZER_FIELDS(value, (value) + 1)},
#define FORMAT_INITIALIZER_PASTE(name, value) .name##st = (value),
constexpr Pair fields{FORMAT_INITIALIZER_FIELD(first, 1), FORMAT_INITIALIZER_FIELD(second, 2)};
constexpr Record braced{FORMAT_INITIALIZER_BRACED(pair, 3, 4)};
constexpr Pair records[]{FORMAT_INITIALIZER_RECORDS(5)};
constexpr Record nested{FORMAT_INITIALIZER_NESTED(9)};
constexpr Pair pasted{FORMAT_INITIALIZER_PASTE(fir, 11).second = 12};

}

namespace BitfieldInitializers {

constexpr unsigned width = 3;

struct Bits {
    bool enabled : 1 = true;
    unsigned count : 3{5}, spare : 2 = 1;
    unsigned : 0;
    unsigned reserved : 2;
    unsigned : 2, remaining : 3{6};
    bool expression : (1 + 0) = false;
    unsigned named_width : width = 4;
    [[maybe_unused]] unsigned attributed : 2 = 2;
};

constexpr Bits bits{};
namespace data {

enum class Mode : unsigned {
    One = 1,
    Two = 2
};

}

struct Modes {
    data::Mode mode : 2{data::Mode::Two};
};

}

namespace BitfieldWidthGuard {

inline int alternative = 1;

struct Bits {
    unsigned greedy : true ? 3 : alternative = 2;
    unsigned bounded : (true ? 3 : alternative) = 2;
};

constexpr Bits bits{};

}

namespace EmptyAttributes {

[[]] int value = 1;

struct [[]] Record {
    [[]] unsigned field : 2 = 1;
};

[[]] int Read([[]] int input) {
    [[]];
    [[]] int result = input;
    return []([[]] auto value) { return value + 1; }(result);
}

using Value [[]] = int;

[[]] [[maybe_unused]] Value another = Read(1);

}
namespace EmptyAttributeEntries {

[[, maybe_unused,, ]] int value = 1;
[[, ]] int another = 2;
[[maybe_unused, ]] int third = 3;

struct [[, maybe_unused, ]] Record {};

int Read([[, maybe_unused,, ]] int input) { return input; }

}

namespace CompoundRequirementCommas {

template <class T>
concept Integer = requires(T value) {
    value + 1;
};

template <class T>
concept Fields = requires(T value) {
    {value.first, value.second} -> Integer;
    {value.first, value.second, 1} noexcept -> Integer;
    {(value.first, value.second)};
    {value.first};
    value.first, value.second;
};

struct Pair {
    int first;
    int second;
};

}

namespace MacroAttributeSpecifiers {

#define FORMAT_ATTRIBUTE_GNU_INLINE __attribute__((always_inline, pure))
#define FORMAT_ATTRIBUTE_GNU_COLD __attribute__((noinline)) __attribute__((cold))
#define FORMAT_ATTRIBUTE_GNU_ALTERNATE __attribute((unused))
#define FORMAT_ATTRIBUTE_MIXED [[maybe_unused]] __attribute__((unused))
#define FORMAT_ATTRIBUTE_MS_NOINLINE __declspec(noinline)
FORMAT_ATTRIBUTE_GNU_INLINE inline int Read(int value) { return value; }
FORMAT_ATTRIBUTE_GNU_COLD int Slow(int value) { return Read(value); }

FORMAT_ATTRIBUTE_GNU_ALTERNATE int unused = 1;
FORMAT_ATTRIBUTE_MIXED int another = 2;

FORMAT_ATTRIBUTE_MS_NOINLINE int External(int value) { return value; }

}

namespace SemicolonlessPreprocessorMacros {

void Consume(int);

#define FORMAT_TOKEN_ITEM(name, ...) static constexpr int name = 1;
#define FORMAT_TOKEN_STATEMENT(...) Consume(1);
#define FORMAT_TOKEN_WRAPPER(name, ...) FORMAT_TOKEN_ITEM(name, __VA_ARGS__)
FORMAT_TOKEN_ITEM(global, +, (one, two)(three, four))
FORMAT_TOKEN_ITEM(adjacent, *, )
FORMAT_TOKEN_WRAPPER(wrapped, =, <> malformed_cpp)
struct Values {
    FORMAT_TOKEN_ITEM(member, +, (left, right))
    FORMAT_TOKEN_WRAPPER(other, /, [])
};

void Run(bool condition) {
    FORMAT_TOKEN_ITEM(local, +, (one, two))
    FORMAT_TOKEN_STATEMENT(+, )
    if (condition) {
        FORMAT_TOKEN_STATEMENT(+, (x, y))
    } else {
        FORMAT_TOKEN_STATEMENT(*, (z))
    }
    while (condition) {
        FORMAT_TOKEN_STATEMENT(++, <>);
    }
    for (; condition;) {
        FORMAT_TOKEN_STATEMENT(/, [])
    }
    FORMAT_TOKEN_STATEMENT(, +);
    Consume(local);
}

}

namespace ContextualModule {

namespace library {

struct Value {};

}
namespace module = library;

module::Value Make() {
    module::Value result;
    result = module::Value{};
    return result;
}

template <class>
struct Box {};

using Wrapped = Box<module::Value>;
namespace import {

struct Value {};

}
using Imported = Box<import::Value>;

}

namespace ContextualKeywordNames {

struct module {
    int import;
};

module Make() {
    module result{1};
    return result;
}
int import(module value) { return value.import; }
namespace final {

struct override {};

}

template <class>
struct Box {};

using Wrapped = Box<final ::override>;

}
namespace ContextualTemplateAndCaptureNames {

template <class module, class import = int>
struct Values {
    module first;
    import second;
};

int Capture(int module, int import, int final, int override) {
    auto sum = [module, &import, final, override] { return module + import + final + override; };
    return sum();
}

using Selected = Values<int>;

}
namespace ContextualBindings {

int Read() {
    int values[]{1, 2};
    auto [module, import] = values;
    auto sum =
        [module = module, import = import, final = 3, override = 4] { return module + import + final + override; };
    return sum();
}
template <class... T>
int CapturePack(T... module) {
    auto sum = [module...] { return (0 + ... + module); };
    return sum();
}

}

namespace ContextualRoles {

enum class Items {
    module,
    import
};

template <class module>
concept import = true;

struct Record {
    int module;
    int import;
};

int Run() {
    int module = 1;
    goto import;
    import: module += 1;
    goto finish;
    module: return 0;
    finish: return module;
}

}

namespace ContextualNestedMethod {

namespace types {

struct Text {};

template <class>
struct List {};

template <class>
struct Optional {};

struct Storage {};

}
struct Config {
    const Config& operator[](const char*) const;
    template <class T>
    T As() const;
};

template <class T, class U>
int Make(U);

struct Owner {
    Owner(const Config&, const Config&);

    int storage;
};

Owner::Owner(const Config& config, const Config&) :
    storage(Make<types::Storage>(config["key"].As<types::Optional<types::List<types::Text>>>())) {}

}

#
# /* empty directive */
namespace NullDirectives {

#
constexpr int value = 1;

void Run() {
#
    int local = value;
#  // empty directive inside a function
    (void)local;
}
#if 1
#
int guarded = value;
#else
#
#endif

}
#

namespace TemplateDestructors {

template <class T>
struct Item {
    ~Item<T>();
};

template <class T>
Item<T>::~Item<T>() {}

template <class T>
struct InlineItem {
    ~InlineItem<T>() = default;
};

void Destroy() {
    Item<int> item;
    InlineItem<int> other;
}
void DestroyNested(Item<Item<int>>* value) { value->~Item<Item<int>>(); }

struct module {
    ~module() = default;
};

}

// Destructor names have the same leading spacing as other function names.
namespace DestructorSpecifiers {

struct InlineDestructor {
    inline ~InlineDestructor() = default;
};

struct ConstexprDestructor {
    constexpr ~ConstexprDestructor() = default;
};

struct VirtualDestructor {
    inline virtual ~VirtualDestructor() = default;
};

struct ReverseSpecifiers {
    virtual inline ~ReverseSpecifiers() = default;
};

struct AnnotatedDestructor {
    __declspec(noinline) ~AnnotatedDestructor();
};

struct AttributedDestructor {
    [[deprecated]] ~AttributedDestructor();
};

struct MacroDestructor {
    FORMAT_ATTRIBUTE_INLINE ~MacroDestructor();
};

struct ExternalDestructor {
    ~ExternalDestructor();
};

inline ExternalDestructor::~ExternalDestructor() = default;

struct UnaryOperators {
    int operator~() const;
};

void Destroy(InlineDestructor* pointer, InlineDestructor& value) {
    pointer->~InlineDestructor();
    value.~InlineDestructor();
    auto inverse = ~mask;
    auto twice = ~~mask;
    auto overloaded = object.operator~();
}

}

namespace ParameterSuffixMacros {

#define FORMAT_PARAMETER_SUFFIX [[maybe_unused]]
#define FORMAT_PARAMETER_SUFFIX_CALL(...) [[maybe_unused]]
int Read(int value FORMAT_PARAMETER_SUFFIX) { return value; }
int Called(int value FORMAT_PARAMETER_SUFFIX_CALL(value)) { return value; }
template <class T>
void Default(T value FORMAT_PARAMETER_SUFFIX_CALL(T) = {}) { (void)value; }
int& Identity(int& value FORMAT_PARAMETER_SUFFIX) { return value; }
void Pointer(int* pointer FORMAT_PARAMETER_SUFFIX, int array FORMAT_PARAMETER_SUFFIX [2]) {}
void Capture() {
    auto identity = [](auto value FORMAT_PARAMETER_SUFFIX) { return value; };
    (void)identity(1);
}

struct Values {
    int member FORMAT_PARAMETER_SUFFIX = 1;

    int Method(int value FORMAT_PARAMETER_SUFFIX) const { return value; }
};

}

namespace MacroQualifierSequences {

#define FORMAT_TYPE_METHOD(Return, Name, Parameters, Qualifiers)
struct Values {
    FORMAT_TYPE_METHOD(int, Single, (), (const));
    FORMAT_TYPE_METHOD(int, Adjacent, (), (const override));
    FORMAT_TYPE_METHOD(int, Mixed, (int), (const volatile, noexcept(true) override final));
    FORMAT_TYPE_METHOD(int, Calls, (), (Calltype(__stdcall) const, ref(&), override));
    FORMAT_TYPE_METHOD(int, Empty, (), ());
};

}

namespace ParenthesizedMacroParameters {

#define FORMAT_TYPE_METHOD(Return, Name, Parameters, Qualifiers)
template <class, class>
struct Pair {};

struct Values {
    FORMAT_TYPE_METHOD(int, Named, ((const Pair<int, int>& value)), (const));
    FORMAT_TYPE_METHOD(int, Nested, ((((const Pair<int, int>& value)))), ());
    FORMAT_TYPE_METHOD(int, TypeOnly, ((Pair<int, int>) value), ());
    FORMAT_TYPE_METHOD(int, NestedType, (((Pair<int, int>)) value), ());
    FORMAT_TYPE_METHOD(int, Abstract, (((Pair<int, int>))), ());
    FORMAT_TYPE_METHOD(int, Mixed, (int, (int* value), ((int (&array)[2])), (int (*callback)(int))), ());
};

}

namespace DecltypeMemberPointers {

struct Data {
    bool flag;
};

struct Context {
    Data data;
};

using Flag = bool;

template <class T>
bool Read(const T& object, bool decltype(T::data)::* member) { return object.data.*member; }
template <class T>
bool Named(const T& object, Flag decltype(T::data)::* member) { return object.data.*member; }

using Member = bool decltype(Context::data)::*;
typedef bool decltype(Context::data)::* TypedefMember;

struct Holder {
    bool decltype(Context::data)::* member;
    Flag decltype(Context::data)::* named;
};

Flag decltype(Context::data)::* member = &Data::flag;
namespace constraints {

template <class>
concept Any = true;

template <class, class>
concept Matches = true;

}
constraints::Any auto number = 1;
constraints::Any decltype(auto) other = number;
constraints::Matches<int> auto third = 2;

auto ReadValue(constraints::Any auto value) -> constraints::Any auto { return value; }

auto identity = [](constraints::Any auto value) -> constraints::Any auto { return value; };

}

namespace ElaboratedReturnTypes {

class Value {};

struct Record {};

union Number {
    int value;
};

enum Choice {
    First
};

auto ClassLambda() {
    return []() -> class Value { return {}; };
}
auto StructLambda() {
    return []() -> struct Record { return {}; };
}
auto UnionLambda() {
    return []() -> union Number { return {1}; };
}
auto EnumLambda() {
    return []() -> enum Choice { return First; };
}
namespace detail {

class Value {};

}
auto Qualified() {
    return [](auto) -> class detail::Value { return {}; };
}
template <class T>
auto Dependent() -> class T::Value { return {}; }
template <class T>
auto DependentLambda() {
    return []() -> class T::Value { return {}; };
}
auto Function() -> struct Record { return {}; }
auto Reference(Record& value) -> struct Record& { return value; }
auto Pointer() -> class Value* { return nullptr; }
auto FunctionPointer() -> struct Record (*)(int) { return nullptr; }

using InlineRecord = struct {
    int value;
};
using InlineChoice = enum {
    FirstInline
};

struct Owner {
    auto Method() -> class Value { return {}; }
};
#define FORMAT_SEMILESS_RECORD_FUNCTION(Name) auto Name() -> struct Record { return {}; }
FORMAT_SEMILESS_RECORD_FUNCTION(Generated)

}

namespace SharedTemplateNames {

template <class... T>
struct Group {};
namespace memory {

template <class T>
struct Pointer {};

}
namespace future {

template <class T>
struct Shared {};

}
namespace values {

template <class T>
struct Optional {};

}
namespace tasks {

template <class T>
T Make(int) { return {}; }

}

auto NestedCall() { return tasks::Make<future::Shared<values::Optional<memory::Pointer<int>>>>(0); }

struct Key {};

struct Data {};

struct Construct {
    Construct(Key&& first, Group<Data, Key>&& second, Group<Key, future::Shared<values::Optional<Data>>>&& third) :
        first_{first}, second_{second}, third_{third} {}

    Key first_;
    Group<Data, Key> second_;
    Group<Key, future::Shared<values::Optional<Data>>> third_;
};

void Iterate() {
    for (const auto& [index, name, pairs] : std::vector<std::tuple<int, int, std::vector<std::pair<int, int>>>>{
        {1, 2, {{3, 4}}}
    }) {
        (void)index;
        (void)name;
        (void)pairs;
    }
}

template <class T>
struct Never : std::false_type {};

template <class... Args>
constexpr bool Fold() { return !(Never<std::remove_const_t<std::remove_reference_t<Args>>>::value || ...); }

}

namespace IncludedInitializers {

constexpr int assignment[] = {
#include "format_initializer_values.inc"
};

constexpr int direct[]{
#include "format_initializer_value.inc"
};

constexpr int mixed[]{
    1,
#include "format_initializer_values.inc"
    3
};

constexpr int multiple[]{
#include "format_initializer_values.inc"
#include "format_initializer_value.inc"
};

constexpr int nested[][2]{
    {
#include "format_initializer_values.inc"
        3
    },
    {
#include "format_initializer_value.inc"
    }
};

constexpr int conditional[]{
#if defined(FORMAT_INCLUDE_ALTERNATIVE)
    1,
#include "format_initializer_values.inc"
#else
#include "format_initializer_value.inc"
#endif
};

constexpr int guarded[]{
    0,
#ifdef FORMAT_INCLUDE_ALTERNATIVE
#include "format_initializer_values.inc"
#endif
    4
};

constexpr int conditionalMultiple[]{
#if defined(FORMAT_INCLUDE_ALTERNATIVE)
#include "format_initializer_values.inc"
#include "format_initializer_value.inc"
#else
    4,
    5,
#endif
};

constexpr int nestedConditional[]{
#if defined(FORMAT_INCLUDE_ALTERNATIVE)
#ifdef FORMAT_NESTED_INCLUDE
#include "format_initializer_values.inc"
#endif
#include "format_initializer_value.inc"
#else
    4,
#endif
};

constexpr int commented[]{
#include "format_initializer_values.inc"
    // The included fragment owns its final comma.
};

}

namespace TerminatedMacroDeclarations {

#define FORMAT_STATEMENT_DECLARATIONS(Statement, Tag) \
    do {                                              \
        Statement;                                    \
    } while (false)
#define FORMAT_TYPE_SIZE(Type) sizeof(Type)
#define FORMAT_TYPE_WORDS(...) ((void)0)
#define FORMAT_TYPE_ALIAS(Name, ...) using Name = __VA_ARGS__;
struct Value {
    int value;
};
namespace detail {

struct Result {};

}

template <class T, class U>
struct Pair {};

Value MakeValue() { return {1}; }
void Check() {
    FORMAT_STATEMENT_DECLARATIONS(const auto value = MakeValue();, int);
    FORMAT_STATEMENT_DECLARATIONS([[maybe_unused]] const auto value = MakeValue();, int);
    FORMAT_STATEMENT_DECLARATIONS(
        int first = 1;
        [[maybe_unused]] int second = first + 1;,
        int
    );
    FORMAT_STATEMENT_DECLARATIONS([[maybe_unused]] Value value{1};, int);
    FORMAT_STATEMENT_DECLARATIONS(
        Value value = MakeValue();
        [[maybe_unused]] auto& reference = value;,
        int
    );
    FORMAT_STATEMENT_DECLARATIONS([[maybe_unused]] auto [value] = MakeValue();, int);
    FORMAT_STATEMENT_DECLARATIONS(
        int value;
        value = 1;,
        int
    );
    FORMAT_STATEMENT_DECLARATIONS(
        Value value;
        value.value = 2;,
        int
    );
    FORMAT_STATEMENT_DECLARATIONS(Value value{1};, int);
    FORMAT_TYPE_WORDS(alpha beta gamma);
    FORMAT_TYPE_ALIAS(ReferenceResult, Value(const int&));
    FORMAT_TYPE_ALIAS(QualifiedResult, detail::Result(int, bool));
    FORMAT_TYPE_ALIAS(TemplateResult, Pair<int, Value>(int));
    auto memberSize = FORMAT_TYPE_SIZE(int Value::*);
    auto methodSize = FORMAT_TYPE_SIZE(int (Value::*)() const);
}

}

namespace OperatorTemplateInstantiations {

struct Transform {
    template <class T>
    T operator()(T value) const { return value; }
    template <class T>
    T operator+(T value) const { return value; }
    template <class T>
    bool operator==(T value) const { return value == T{}; }
    template <class T>
    bool operator<(T value) const { return value < T{}; }
    template <class T>
    T operator<<(T value) const { return value; }
    template <class T>
    Transform& operator=(T) { return *this; }
    int operator[](int value) const { return value; }
    int Again(int value) const { return operator()(value); }
    int Explicit(int value) const { return operator()<int>(value); }
    int Either(bool flag, int value) const { return flag ? value : operator()<int>(value); }
    int Indexed(int value) const { return operator[](value); }
    bool Equal(int value) const { return operator==(value); }
    template <class T>
    auto Relay(T value) const -> decltype(operator()(value)) { return operator()(value); }
};

template int Transform::operator()<int>(int) const;
template int Transform::operator+<int>(int) const;
template bool Transform::operator==<int>(int) const;
template bool Transform::operator< <int>(int) const;
template int Transform::operator<< <int>(int) const;
template Transform& Transform::operator=<int>(int);
template <>
long Transform::operator+<long>(long value) const { return value; }
auto Invoke() { return Transform{}.operator()<int>(1); }
auto Compare() { return Transform{}.operator< <int>(1); }
auto Address() { return &Transform::operator()<int>; }

struct Record {
    int value;

    friend bool operator==(Record a, Record b) { return a.value == b.value; }
    friend bool operator!=(Record a, Record b) { return !operator==(a, b); }
};

}

namespace NamedConversionCalls {

namespace geometry {

struct Position {};

template <class T>
struct Box {};

}
struct Point {
    geometry::Position position;

    operator geometry::Position() const { return position; }
    operator geometry::Box<int>() const { return {}; }
    operator int() const { return 1; }
    operator unsigned long() const { return 2; }
};

auto Global(Point& point) { return point.operator ::NamedConversionCalls::geometry::Position(); }
auto Qualified(Point& point) { return point.operator geometry::Position(); }
auto Arrow(Point* point) { return point->operator geometry::Position(); }
auto Template(Point& point) { return point.operator geometry::Box<int>(); }

using Position = geometry::Position;

auto Alias(Point& point) { return point.operator Position(); }
auto Deduced(Point& point) { return point.operator decltype(point.position)(); }
auto Primitive(Point& point) { return point.operator int(); }
auto Sized(Point& point) { return point.operator unsigned long(); }
template <class Target, class Source>
Target Convert(Source& source) { return source.operator Target(); }
template <class Traits, class Source>
auto Dependent(Source& source) { return source.operator typename Traits::Type(); }
template <class Traits, class Source>
auto DependentTemplate(Source& source) { return source.operator typename Traits::template Type<int>(); }

}

namespace TransparentDirectives {

enum class Value {
#define FORMAT_LIST_VALUE 1
    One = FORMAT_LIST_VALUE,
#undef FORMAT_LIST_VALUE
#define FORMAT_LIST_VALUE 2
    Two = FORMAT_LIST_VALUE
#undef FORMAT_LIST_VALUE
};

constexpr int kValues[] = {
#define FORMAT_LIST_VALUE 1
    FORMAT_LIST_VALUE,
#undef FORMAT_LIST_VALUE
#define FORMAT_LIST_VALUE 2
    FORMAT_LIST_VALUE
#undef FORMAT_LIST_VALUE
};

constexpr int kSeparatorGap[] = {
    1
#define FORMAT_LIST_VALUE 2
    , FORMAT_LIST_VALUE
#undef FORMAT_LIST_VALUE
    ,
};

constexpr int kConditional[] = {
#if defined(FORMAT_LIST_ALTERNATIVE)
#define FORMAT_LIST_VALUE 3
    FORMAT_LIST_VALUE,
#undef FORMAT_LIST_VALUE
#else
#define FORMAT_LIST_VALUE 4
    FORMAT_LIST_VALUE,
#undef FORMAT_LIST_VALUE
#endif
    5
};

constexpr int kExpression = 1
#define FORMAT_LIST_OPERAND 2
    + FORMAT_LIST_OPERAND
#undef FORMAT_LIST_OPERAND
;

using Integer = int;

constexpr int Sum(
    int first,
#define FORMAT_LIST_PARAMETER Integer
    FORMAT_LIST_PARAMETER second
#undef FORMAT_LIST_PARAMETER
) {
    return first + second;
}

constexpr int kCall = Sum(
#define FORMAT_LIST_ARGUMENT 3
    FORMAT_LIST_ARGUMENT,
#undef FORMAT_LIST_ARGUMENT
    4
);

constexpr int kNested[][2] = {
    {
#define FORMAT_LIST_ARGUMENT 1
        FORMAT_LIST_ARGUMENT,
        2
#undef FORMAT_LIST_ARGUMENT
    },
    {3, 4}
};

#if 0
#error #define THIS_IS_DIAGNOSTIC_TEXT 1
#warning #undef THIS_IS_DIAGNOSTIC_TEXT
#endif
constexpr const char* kDefinitionText = "#define UNEXPANDED 1\n";
constexpr const char* kControlText = "#undef UNEXPANDED\n";

constexpr const char* kRawText = R"tag(
#define UNEXPANDED 2
#undef UNEXPANDED
)tag";

#define FORMAT_LIST_RAW_TEXT \
    R"tag(
#define UNEXPANDED 3
#undef UNEXPANDED
)tag"
constexpr unsigned long long operator""_quantity(unsigned long long value) { return value; }
constexpr int operator""_code(char value) { return value; }
constexpr decltype(sizeof(0)) operator""_length(const char*, decltype(sizeof(0)) size) { return size; }

constexpr auto quantity = 1_quantity;
constexpr auto code = 'a'_code;
constexpr auto length = R"(raw)"_length;
constexpr auto splicedQuantity = 1_quantity;

}

namespace DirectiveBoundaries {

#define FORMAT_TYPE_RECORD(name) \
    struct name {                \
        using Value = int;       \
                                 \
        Value value;             \
    }
#define FORMAT_TYPE_CHOICE(name) \
    union name {                 \
        int number;              \
        char letter;             \
    }
#define FORMAT_TYPE_ENUM(name)   \
    enum class name : unsigned { \
        First,                   \
        Second                   \
    }
FORMAT_TYPE_RECORD(Record);
FORMAT_TYPE_CHOICE(Choice);
FORMAT_TYPE_ENUM(Enum);
#define FORMAT_PRIMITIVE_TYPE unsigned long
using Size = FORMAT_PRIMITIVE_TYPE;
#define FORMAT_TYPE_TAG \
    struct NamedType {  \
        int value;      \
    }
FORMAT_TYPE_TAG;
#define FORMAT_SEMILESS_NAMESPACE_COMMENT() \
    namespace Outer {                       \
                                            \
    namespace Inner {                       \
                                            \
    int value = 1;                          \
                                            \
    } /* Inner */                           \
                                            \
    } /* Outer */

FORMAT_SEMILESS_NAMESPACE_COMMENT()
template <class Callback>
void Invoke(const char*, int value, Callback callback) { callback(value); }
#define FORMAT_LAMBDA_CALLBACK(value)                                                         \
    do {                                                                                      \
        Invoke(                                                                               \
            "a callback argument that makes the invocation exceed the configured line width", \
            value,                                                                            \
            [](int argument) {                                                                \
                if (argument) {                                                               \
                    ++argument;                                                               \
                }                                                                             \
            }                                                                                 \
        );                                                                                    \
    } while (false)
void Check() { FORMAT_LAMBDA_CALLBACK(1); }

}

namespace GeneratedListFragments {

#define FORMAT_SEMILESS_GENERATE(X) \
    X(First, 2)                     \
    X(Second, 3)
#define FORMAT_SEMILESS_EMPTY(X)
#define FORMAT_SEMILESS_SINGLE(X) X(Third, 4)
#define FORMAT_LIST_ENUM(name, value) name = value,
enum class Generated {
    Zero = 0,
    FORMAT_SEMILESS_EMPTY(FORMAT_LIST_ENUM)
    FORMAT_SEMILESS_GENERATE(FORMAT_LIST_ENUM)
    FORMAT_SEMILESS_SINGLE(FORMAT_LIST_ENUM)
    Last = 5
};

constexpr int kValues[] = {
    0,
#define FORMAT_LIST_ENTRY(name, value) value,
    FORMAT_SEMILESS_EMPTY(FORMAT_LIST_ENTRY)
    FORMAT_SEMILESS_GENERATE(FORMAT_LIST_ENTRY)
    FORMAT_SEMILESS_SINGLE(FORMAT_LIST_ENTRY)
#undef FORMAT_LIST_ENTRY
    5
};

#define FORMAT_ITEM_LIST 6, 7,
#define FORMAT_ITEM_EMPTY
constexpr int kBare[] = {
    0,
    FORMAT_ITEM_LIST
    FORMAT_ITEM_EMPTY
    8
};

constexpr int kBareFinal[] = {
    FORMAT_ITEM_LIST
};

#define FORMAT_ITEM_VALUE 9
constexpr int kExplicitComma[] = {
    FORMAT_ITEM_VALUE,
};

constexpr int kExpression[] = {FORMAT_ITEM_VALUE + 1};

#define FORMAT_SEMILESS_VALUE() 10
constexpr int kCallComma[] = {
    FORMAT_SEMILESS_VALUE(),
};

constexpr int kCallExpression[] = {FORMAT_SEMILESS_VALUE() + 1};

constexpr int kConditional[] = {
#if defined(FORMAT_GENERATOR_ALTERNATIVE)
    FORMAT_ITEM_LIST
#else
    FORMAT_ITEM_LIST
#endif
    8
};

#define FORMAT_ITEM_ENUM One, Two,
enum class BareEnum {
    FORMAT_ITEM_ENUM
    Last
};

enum class ConditionalEnum {
#if defined(FORMAT_GENERATOR_ALTERNATIVE)
    FORMAT_ITEM_ENUM
#else
    FORMAT_ITEM_ENUM
#endif
    Last
};

constexpr int kNested[][3] = {
    {
        FORMAT_ITEM_LIST
        8
    }, {
        FORMAT_ITEM_LIST
        9
    }
};

constexpr int kNegative[] = {FORMAT_ITEM_LIST - 1};
#define FORMAT_SEMILESS_TEXT() "x"
constexpr const char* kText[] = {FORMAT_SEMILESS_TEXT() "y"};
#define FORMAT_TYPE_GENERATED(name) \
    enum class name {               \
        FORMAT_ITEM_ENUM            \
        Last                        \
    }
FORMAT_TYPE_GENERATED(MacroEnum);

}

namespace TemplateArgumentOpenAngles {

template <bool Condition, class T>
struct Select {
    using type = T;
};

template <int N>
struct Value {
    static constexpr int value = N;
};

template <unsigned I, class... Types>
using BeforeEnd = typename Select<I < sizeof...(Types), int>::type;

template <unsigned I, class... Types>
constexpr typename Select<I < sizeof...(Types), int>::type Read() { return I; }
template <unsigned I, class... Types>
constexpr typename Select<(I + 1) < sizeof...(Types) && I != 0, int>::type Next() { return I + 1; }

struct Rank {
    int value;
};

constexpr int operator<=>(Rank left, Rank right) { return left.value - right.value; }

using ThreeWay = Value<Rank{4} <=> Rank{1}>;
using Ordered = Value<Rank{4} <=> Rank{1} == 3>;
using Less = Value<1 < 2>;
using Shift = Value<1 << 3>;
using Chain = Value<(1 << 2) < 5>;
using Nested = Select<(1 < 2), Select<2 < 3, Value<1 << 4>>>;

template <bool Condition>
constexpr bool Compare() { return Condition; }
template <int N>
constexpr int Bits() { return N; }

using Tight = Value<1 < 2>;
using TightShift = Value<1 << 3>;

constexpr auto compared = Compare<1 < 2>();
constexpr auto shifted = Bits<1 << 3>();

}

namespace TemplateArgumentNameRegressions {

template <class T, unsigned... Indices>
auto Make(std::integer_sequence<unsigned, Indices...>) {
    return std::tuple<std::optional<std::tuple_element_t<Indices, T>>...>();
}

using Options = decltype(Make<std::tuple<int, char>>(std::integer_sequence<unsigned, 0, 1>{}));

template <class Signature>
struct Action {};

template <class Initial, class Base>
struct Combined {
    template <class T>
    using InitialArg = typename std::conditional<std::is_scalar<T>::value, T, const T&>::type;

    template <
        class R,
        class... Args,
        typename std::enable_if<
            std::conjunction<
                std::is_convertible<Initial, Action<void(InitialArg<Args>...)>>,
                std::is_convertible<Base, Action<R(Args...)>>
            >::value,
            int
        >::type = 0
    >
    operator Action<R(Args...)>() && { return {}; }
};

struct First {};

struct Second {};

template <class T>
struct Primitive {};

template <auto Settings, class... Types>
struct Variant {};

struct Data {
    static constexpr int kSettings = 1;
};

struct Node {
    template <class T>
    T As() { return {}; }
};

auto Parse(Node node) {
    return node.template As<
        std::optional<Variant<&::TemplateArgumentNameRegressions::Data::kSettings, Primitive<First>, Primitive<Second>>>
    >();
}

}

namespace TemplateArgumentRecursiveConversions {

template <class Signature>
struct Action {};

template <class Signature>
struct OnceAction {};

template <class... Types>
using conjunction = std::conjunction<Types...>;
template <class Type>
using negation = std::negation<Type>;

template <typename InitialAction, typename Base>
class Combined {
private:
    template <typename T>
    using InitialActionArgType = T;

public:
    template <
        typename R,
        typename... Args,
        typename std::enable_if<
            conjunction<
                negation<std::is_convertible<InitialAction, OnceAction<void(InitialActionArgType<Args>...)>>>,
                std::is_convertible<InitialAction, Action<void(InitialActionArgType<Args>...)>>,
                std::is_convertible<Base, OnceAction<R(Args...)>>
            >::value,
            int
        >::type = 0
    >
    operator OnceAction<R(Args...)>() && { return {}; }

};

}

namespace TemplateArgumentValueNames {

struct Item {
    int value;
};

constexpr int operator+(Item item) { return item.value; }
template <class T>
constexpr int operator-(Item item) { return item.value; }
template <auto Function>
constexpr int Invoke() { return Function(Item{4}); }
void InvokeOperators() {
    Invoke<TemplateArgumentValueNames::operator+>();
    Invoke<TemplateArgumentValueNames::operator-<int>>();
    Invoke<operator-<int>>();
    Invoke<TemplateArgumentValueNames::template operator-<int>>();
}

template <int N>
struct Value {
    static constexpr int value = N;
};
namespace limits {

constexpr int low = 1;
template <class T>
constexpr int high = 4;

}

using Qualified = Value<limits::low < 2>;
using Variable = Value<(limits::high<int>) < 5>;
using ValueSum = Value<limits::high<int> + 1>;
using Shift = Value<limits::low << 3>;

}

namespace TemplateArgumentWideLists {

struct First {};

struct Second {};

struct Third {};

template <class T>
struct Task {};

template <class T>
struct Result {};

void Collect(
    int& count,
    std::optional<Task<Result<First>>>& first,
    std::optional<Task<Result<Second>>>& second,
    std::optional<Task<Result<Third>>>& third,
    std::optional<Task<Result<First>>>& fourth,
    std::optional<Task<Result<std::vector<First>>>>& list
) {}
auto Debts() {
    std::vector<Task<std::tuple<std::optional<First>, std::optional<Second>, std::optional<Third>>>> values;
    return values;
}
auto Results() {
    std::vector<
        Task<std::tuple<std::vector<First>, std::string, std::optional<std::string>, std::optional<std::string>>>
    > values{};
    return values;
}

struct Rows {
    template <class T>
    T AsContainer(int) { return {}; }
};

struct Connection {
    Rows Execute(int) { return {}; }
};

auto Fetch(Connection connection) {
    auto rows = connection
        .Execute(0)
        .AsContainer<std::vector<std::tuple<First, std::optional<Second>, std::optional<Third>, std::optional<Third>>>>(
            0
        );
    return rows;
}

template <class... T>
struct Dependency {};

template <class... T>
struct Wrapper {};

template <template <class...> class Template, class Bound>
struct Bind {
    template <class... Args>
    using First = Template<Bound, Args...>;
};

template <template <class...> class... Gates>
struct Fusion {};

using Gate = Fusion<Bind<Dependency, Wrapper<First>>::template First, Dependency>;
namespace kit {

namespace framework {

template <class... T>
using Dependencies = Dependency<T...>;
template <class... T>
using Wrapped = Wrapper<T...>;
template <template <class...> class... T>
using Fused = Fusion<T...>;

}
template <template <class...> class T, class U>
using Bound = Bind<T, U>;

}
namespace gates = kit::framework;
using ScopedGate =
    gates::Fused<kit::Bound<gates::Dependencies, kit::framework::Wrapped<First>>::template First, gates::Dependencies>;

}

namespace TemplateArgumentConversionPair {

template <class Signature>
struct OnceAction {};

template <class... Types>
using conjunction = std::conjunction<Types...>;

template <class InitialAction, class Base>
struct Combined {
    template <typename T>
    using InitialActionArgType = typename std::conditional<std::is_scalar<T>::value, T, const T&>::type;

    template <
        typename R,
        typename... Args,
        typename std::enable_if<
            conjunction<
                std::is_convertible<InitialAction, OnceAction<void(InitialActionArgType<Args>...)>>,
                std::is_convertible<Base, OnceAction<R(Args...)>>
            >::value,
            int
        >::type = 0
    >
    operator OnceAction<R(Args...)>() && { return {}; }
};

}

namespace TemplateArgumentAngleBoundaries {

template <class T>
constexpr int Value = 16;
constexpr auto greater = Value<int> > 1;
constexpr auto shifted = Value<int> >> 1;
constexpr auto greaterOrEqual = Value<int> >= 16;
constexpr auto shiftedGreater = Value<int> >> 1 > 2;

template <class T>
struct Box {
    static constexpr int value = 16;
};

constexpr auto nestedShift = Box<Box<int>>::value >> 1;

template <int N>
struct Number {
    static constexpr int value = N;
};

constexpr auto argumentShift = Number<(Value<int> >> 1)>::value;

constexpr int Shift(int value) {
    value >>= 1;
    return value >> 1;
}

}

namespace BareClassGenerators {

#define FORMAT_ITEM_FIELD int first = 1;
#define FORMAT_ITEM_EXTRA int second = 2;
#define FORMAT_ITEM_EMPTY
#define FORMAT_ITEM_COMBINED \
    FORMAT_ITEM_FIELD        \
    FORMAT_ITEM_EXTRA
struct Plain {
    FORMAT_ITEM_FIELD
    int last = 3;
};

struct Combined {
    FORMAT_ITEM_COMBINED
    FORMAT_ITEM_EMPTY
    int last = 3;
};

class Access {
    FORMAT_ITEM_EMPTY
public:
    FORMAT_ITEM_FIELD;
    FORMAT_ITEM_EXTRA
    FORMAT_ITEM_EMPTY
    int last = 3;
};

struct Nested {
    struct Inner {
        FORMAT_ITEM_COMBINED
    };
    FORMAT_ITEM_FIELD
};

template <class T>
struct Generic {
    FORMAT_ITEM_COMBINED
    using Value = T;
};

#define FORMAT_ITEM_UNION_FIELD int number;
union Storage {
    FORMAT_ITEM_UNION_FIELD
    char character;
};
#define FORMAT_SEMILESS_DECLARE_GENERATED(Type) \
    struct Type {                               \
        FORMAT_ITEM_COMBINED                    \
        int last = 3;                           \
    };

FORMAT_SEMILESS_DECLARE_GENERATED(Generated)
struct Conditional {
#if defined(FORMAT_CLASS_ALTERNATIVE)
    FORMAT_ITEM_FIELD
#else
    FORMAT_ITEM_FIELD
#endif
    FORMAT_ITEM_EXTRA
};
#define FORMAT_BARE_INCREMENT(Value) ((Value) + 1)
#define FORMAT_TYPE_FORWARD_BARE(Value) FORMAT_BARE_INCREMENT(Value)

}

namespace TemplateHeaderMacros {

#define FORMAT_TYPE_TEMPLATE_HEADER(Name) \
    template <class T>                    \
    T Name(T value)
FORMAT_TYPE_TEMPLATE_HEADER(Identity) { return value; }

struct Methods {
    FORMAT_TYPE_TEMPLATE_HEADER(Convert) { return value; }
};

#define FORMAT_TYPE_SPECIALIZED_HEADER(Name) \
    template <>                              \
    int Name<int>(int value)
FORMAT_TYPE_SPECIALIZED_HEADER(Identity) { return value + 1; }

template <class T>
struct Values {
    template <class U>
    U Convert(U value);
};

#define FORMAT_TYPE_NESTED_HEADER() \
    template <class T>              \
    template <class U>              \
    U Values<T>::Convert(U value)
FORMAT_TYPE_NESTED_HEADER() { return value; }
#define FORMAT_TYPE_CONSTRAINED_HEADER(Name)   \
    template <class T> requires(sizeof(T) > 0) \
    T Name(T value)
FORMAT_TYPE_CONSTRAINED_HEADER(Constrained) { return value; }
#define FORMAT_TYPE_CONSTRAINED_SUFFIX(Name) \
    template <class T>                       \
    T Name(T value) requires(sizeof(T) > 0)
FORMAT_TYPE_CONSTRAINED_SUFFIX(Other) { return value; }
#define FORMAT_TYPE_REFERENCE_HEADER(Name) \
    template <class T>                     \
    T& Name(T& value)
FORMAT_TYPE_REFERENCE_HEADER(Reference) { return value; }
#define FORMAT_TYPE_FACTORY_HEADER(Name) \
    template <class T>                   \
    T (*Name())(T)
FORMAT_TYPE_FACTORY_HEADER(Factory) { return &Identity<T>; }
#define FORMAT_TYPE_TRAILING_HEADER(Name) \
    template <class T>                    \
    auto Name(T* value) -> T*
FORMAT_TYPE_TRAILING_HEADER(Pointer) { return value; }
#define FORMAT_TYPE_ARRAY_HEADER(Name) \
    template <class T, unsigned N>     \
    T (&Name(T (&value)[N]))[N]
FORMAT_TYPE_ARRAY_HEADER(Array) { return value; }

#define FORMAT_TYPE_VOID_HEADER(Name) \
    template <class T>                \
    void Name(const T&)
template <class Owner>
struct EmptyMethods {
    FORMAT_TYPE_VOID_HEADER(Visit) {}
};

#define FORMAT_TYPE_SEQUENCE_HEADER(Name) \
    struct Tag {};                        \
    using Alias = Tag;                    \
    void Declared();                      \
    template <class T>                    \
    T Name(T value)
FORMAT_TYPE_SEQUENCE_HEADER(WithPrefix) { return value; }
#define FORMAT_TYPE_VARIABLE(Name) \
    template <class T>             \
    constexpr T Name = 42
FORMAT_TYPE_VARIABLE(Answer);
namespace Details {

struct Trace {
    Trace(const char*, int, int) {}
};

}
#define FORMAT_JOIN_INNER(Left, Right) Left##Right
#define FORMAT_JOIN(Left, Right) FORMAT_JOIN_INNER(Left, Right)
#define FORMAT_TYPE_TRACE(Message) \
    const ::TemplateHeaderMacros::Details::Trace FORMAT_JOIN(trace_, __LINE__)(__FILE__, __LINE__, (Message))
void UseTrace() { FORMAT_TYPE_TRACE(42); }

}

namespace GuardedNamespaceOpeners {

#if 1
namespace {

int Anonymous() { return 1; }
#endif

}
#define FORMAT_GUARDED_NAMESPACE_ENABLED 1
#ifdef FORMAT_GUARDED_NAMESPACE_ENABLED
using Number = int;
namespace Named {

namespace Inner {

Number Twice(Number value) { return value * 2; }

}
#endif

}
#ifndef FORMAT_GUARDED_NAMESPACE_SEEN
#define FORMAT_GUARDED_NAMESPACE_SEEN
struct Prefix {
    int value;
};
namespace HeaderGuard {

namespace Nested {

int Read(Prefix value) { return value.value; }

}
#endif  // FORMAT_GUARDED_NAMESPACE_SEEN

}  // HeaderGuard
#if FORMAT_GUARDED_NAMESPACE_ENABLED
inline namespace Version {

template <class T>
T Identity(T value) { return value; }
#endif

}
#ifdef FORMAT_GUARDED_NAMESPACE_ENABLED
namespace [[deprecated]] Attributed {

int value = 1;
#endif

}
#ifndef FORMAT_GUARDED_NAMESPACE_OTHER
namespace Outer::Inner {

int Sum(int left, int right) { return left + right; }
#endif

}
#if 1
namespace NestedGuard {

#ifdef FORMAT_GUARDED_NAMESPACE_ENABLED
namespace Deep {

struct Value {
    int data;
};
#endif

}
int Twice(int value) { return value * 2; }
#endif

}

}

namespace MacroExpressionTails {

#define FORMAT_FIXTURE_LOGICAL_TAIL(Left, Right) &&((Left) == (Right))
#define FORMAT_FIXTURE_ARITHMETIC_TAIL(Value) +(Value)
#define FORMAT_CONTINUATION_COMPARE(Left, Right) FORMAT_FIXTURE_LOGICAL_TAIL(Left, Right)
#define FORMAT_CONTINUATION_ADD(Value) FORMAT_FIXTURE_ARITHMETIC_TAIL(Value)
#define FORMAT_CONTINUATION_TRUE_TAIL FORMAT_CONTINUATION_COMPARE(1, 1)
#define FORMAT_TOKEN_COMPARE(Callback, Field) Callback(a.Field, b.Field)
struct Value {
    int first;
    int second;
};

#define FORMAT_SEMILESS_EQUAL(Type)                                                                \
    inline bool operator==(const Type& a, const Type& b) noexcept {                                \
        return true FORMAT_TOKEN_COMPARE(FORMAT_CONTINUATION_COMPARE, first) FORMAT_TOKEN_COMPARE( \
            FORMAT_CONTINUATION_COMPARE, second                                                    \
        );                                                                                         \
    }
FORMAT_SEMILESS_EQUAL(Value)
constexpr bool Same(int left, int right) {
    return true FORMAT_CONTINUATION_COMPARE(left, right) FORMAT_CONTINUATION_TRUE_TAIL;
}
constexpr int Add(int value) { return value FORMAT_CONTINUATION_ADD(2) FORMAT_CONTINUATION_ADD(3); }
constexpr int Parenthesized(int value) { return (value FORMAT_CONTINUATION_ADD(2)) * 3; }
constexpr bool Conditional(bool condition, int left, int right) {
    return condition ? true FORMAT_CONTINUATION_COMPARE(left, right) : false;
}
constexpr int Arguments(int value) { return Add(value FORMAT_CONTINUATION_ADD(1)); }

constexpr bool Initializer = true FORMAT_CONTINUATION_TRUE_TAIL;
constexpr int Values[] = {1 FORMAT_CONTINUATION_ADD(2), 3 FORMAT_CONTINUATION_ADD(4)};

void Statements(int& value) {
    if (true FORMAT_CONTINUATION_TRUE_TAIL) {
        value = value FORMAT_CONTINUATION_ADD(1);
    }
    while (value FORMAT_CONTINUATION_ADD(1) < 3) {
        ++value;
    }
}

template <int Value>
struct Constant {
    static constexpr int value = Value;
};

using TemplateValue = Constant<1 FORMAT_CONTINUATION_ADD(2)>;
using ParenthesizedTemplateValue = Constant<(3 > 2) FORMAT_CONTINUATION_ADD(2)>;
using NestedTemplateValue = Constant<Constant<1 FORMAT_CONTINUATION_ADD(2)>::value FORMAT_CONTINUATION_ADD(4)>;

#define FORMAT_ITEM_LIST_VALUES 3, 4,
#define FORMAT_ITEM_LIST_EMPTY
#define FORMAT_SEMILESS_LIST_VALUES() 5, 6,
#define FORMAT_SEMILESS_LIST_EMPTY()
constexpr int BareList[] = {
    FORMAT_ITEM_LIST_VALUES
    FORMAT_ITEM_LIST_EMPTY
};

constexpr int CallList[] = {
    1,
    FORMAT_SEMILESS_LIST_VALUES()
    FORMAT_SEMILESS_LIST_EMPTY()
};

}

namespace AutomaticMacroCalls {

namespace ItemBoundaries {

API_EXPORT
int bare;
API_EXPORT()
int empty;
API_EXPORT("test", Nested(value))
int arguments;
API_EXPORT("test")  // The comment belongs to the call item.
int commented;
REGISTER_ITEM(value) FORMAT_CONTINUATION_OPTIONS
int after_suffix;
REGISTER_ITEM(value)->Configure(1)->Finish()
int after_chain;
REGISTER_ITEM(value)->Configure(1);
int after_terminated_chain;

struct Nested {
    API_EXPORT
    int bare;
    API_EXPORT("test")
    int arguments;
};
#if ENABLE_ITEMS
API_EXPORT("test")
int conditional;
#endif

}

TEST(PlainFixture, Body) { Run(); }
TEST_WITH_THREADS(PlainFixture, ParallelBody, 2) { Run(); }
BENCHMARK_DEFINE(CustomFixture, WithParameters)(Context& context) { Use(context); }
REGISTER_BENCHMARK(CustomFixture)->Args({1, 2});
GENERATED_TEST(EmptyArgument, ) { Run(); }

struct Calls {
    TEST(MemberFixture, Body) { Run(); }
    Calls(Value* value);
    Calls(const Calls& other);

    DECLARE_PARAMETERS(Helper, (int* array, int size), void);
    DECLARE_CALLBACKS((void (*callback)(int, const char*), int (&values)[3]));
    CHECK_VALUES((a * b), (c && d));
    INSPECT_ARGUMENTS(Result, Method, (Context * context));
    FORMAT_METHOD_SIGNATURE(Result, Method, (Context* context, Value&& value));
    FORMAT_METHOD_SIGNATURE(Result, Nested, ((Context* context), ((Value&& value))), ());
    FORMAT_METHOD_SIGNATURE(Result, Qualified, (Context* context), (ref(&), override));
    FORMAT_METHOD_SIGNATURE(Result, Trailing, (Context* context), (ref(&), override), );
    FORMAT_METHOD_SIGNATURE(void, EmptyQualifier, (), );
};

void ControlBodies(Image& image) {
    FOR_PIXELS(image, x) {
        FOR_PIXELS(image, y) {
            Consume(x, y);
        }
    }
    if (ready) {
        FOR_PIXELS(image, x) {
            Consume(x);
        }
    } else {
        Finish();
    }
    while (ready) {
        FOR_PIXELS(image, x) {
            Consume(x);
        }
    }
    FOR_PIXELS(image, x) {}
    auto visit = [&] {
        FOR_PIXELS(image, x) {
            Consume(x);
        }
    };
    switch (mode) {
        case 1:
            FOR_PIXELS(image, x) {
                Consume(x);
            }
            break;
    }
#if ENABLE_PIXELS
    FOR_PIXELS(image, x) {
        Consume(x);
    }
#endif
}
#define VISIT_PIXELS(image)    \
    do {                       \
        FOR_PIXELS(image, x) { \
            Consume(x);        \
        }                      \
    } while (false)
void EmptyArguments() { CALL_EMPTY(, CALL_EMPTY(value, ), CALL_EMPTY(), ); }
void TrailingCallCommas() {
    Invoke(value * factor, );
    object.Invoke(value * factor, );
    ::ns::Invoke<T>(value * factor, );
    (GetCallable())(value * factor, );
    Invoke(PATH_PART PATH_PART "leaf", );
    Invoke(final->price(), override.member, );
    Source request(dependencies, ns::Make<Request>(value), dependencies.extra.http_client, source_context, );
}

bool assignable = CHECK_ASSIGNABLE(T, T&&, value = std::move(other));
const char* name = "prefix-" STRINGIZE(index) "-suffix";

KEYWORD_ARGUMENTS(Flags, PARAMETERS(typename, T), FLAGS(const, noexcept)) { Run(); }

}

namespace OrthogonalMacroRoles {

FORMAT_DECLARATOR_MODIFIER int Before();
FORMAT_DECLARATOR_MODIFIER(tag) int BeforeWithArguments();
int FORMAT_DECLARATOR_MODIFIER Between(int value) { return value; }
int FORMAT_DECLARATOR_MODIFIER(tag) BetweenWithArguments(int value) { return value; }

using Callback = int (FORMAT_DECLARATOR_MODIFIER *)(int);
using CalledCallback = int (FORMAT_DECLARATOR_MODIFIER(tag) *)(int);
using Qualified = Value FORMAT_DECLARATOR_MODIFIER *;
using CalledQualified = Value FORMAT_DECLARATOR_MODIFIER(tag) *;

struct FORMAT_DECLARATOR_MODIFIER Record {
    int field FORMAT_DECLARATOR_MODIFIER;
    int called_field FORMAT_DECLARATOR_MODIFIER(tag);

    void Borrow(Value& value FORMAT_DECLARATOR_MODIFIER);
    void BorrowCalled(Value& value FORMAT_DECLARATOR_MODIFIER(tag));
    void Method() FORMAT_DECLARATOR_MODIFIER;
    void CalledMethod() FORMAT_DECLARATOR_MODIFIER(tag);
    FORMAT_ITEM_MEMBERS
    FORMAT_ITEM_MEMBERS(tag)
};

FORMAT_ITEM_REGISTER
FORMAT_ITEM_REGISTER(tag)
void Emit() {
    FORMAT_ITEM_EMIT
    +value;
    FORMAT_ITEM_EMIT(tag)
    (++value);
}

enum Items {
    FORMAT_ITEM_VALUES
    FORMAT_ITEM_VALUES(tag)
    Last
};

auto values = {
    FORMAT_ITEM_VALUES
    FORMAT_ITEM_VALUES(tag)
    1
};

Pack<FORMAT_ITEM_TYPES int, FORMAT_ITEM_TYPES(tag) Value> types;
constexpr auto built = ns::Build FORMAT_CONTINUATION_ARGUMENTS;
constexpr auto called = (ns::Build) FORMAT_CONTINUATION_ARGUMENTS(tag);
auto chained = factory()[0] FORMAT_CONTINUATION_OPTIONS(tag) FORMAT_CONTINUATION_MORE;
int arithmetic = (left + right) FORMAT_CONTINUATION_ADD(value * factor);
bool compared = true FORMAT_TOKEN_COMPARE(FORMAT_CONTINUATION_COMPARE, field);

}

namespace ContinuedConstructorHeaders {

Packed::Packed() :
    first_value_with_a_long_name_(FirstValue()), second_value_with_a_long_name_(SecondValue()), computed_([] {
        Prepare();
        return Get();
    }()), last_(Get())
{
    Check();
    Done();
}
Expanded::Expanded() :
    first_value_with_a_long_name_(FirstValue()),
    second_value_with_a_long_name_(SecondValue()),
    third_value_with_a_long_name_(ThirdValue()),
    computed_([] {
        Prepare();
        return Get();
    }()),
    last_(Convert(Get()))
{
    Check();
    Done();
}

struct Nested {
    Nested() :
        computed_([] {
            Prepare();
            return Get();
        }()),  // computed value
        last_(Get())
    {
        Check();
        Done();
    }
};

Empty::Empty() :
    computed_([] {
        Prepare();
        return Get();
    }()),  // computed value
    last_(Get()) {}
Compact::Compact() : computed_([] {
    Prepare();
    return Get();
}()), last_(Get()) {
    Check();
    Done();
}
SingleStatement::SingleStatement() :
    computed_([] {
        Prepare();
        return Get();
    }()),  // computed value
    last_(Get())
{
    Check();
}

}

namespace TemplateInstantiationGroups {

template <class T>
class Container;
template class Container<int>;
template class Container<double>;
extern template class Container<bool>;
extern template class Container<char>;
template struct Record<int>;
template struct Record<double>;
template union Storage<int>;
template union Storage<double>;

// Preserve an intentional group boundary.
template class Container<long>;
template class Container<short>;

struct FirstDefinition {};

struct SecondDefinition {};

template <class T>
concept Sized = sizeof(T) > 0;

template <class T>
concept Aligned = alignof(T) > 0;

template int Convert<int>(int);
template double Convert<double>(double);
extern template int Convert<int>(int);
extern template double Convert<double>(double);

template int value<int>;
template double value<double>;
extern template int value<int>;
extern template double value<double>;

}

namespace UnconfiguredListFragments {

enum Mixed {
    First,
    EXPAND_ENUM(MakeEntry)
    Last,
};

enum Adjacent {
    EXPAND_ENUM(FirstGroup)
    EXPAND_ENUM(SecondGroup)
    Last
};

enum Conditional {
#if FIRST_GROUP
    EXPAND_ENUM(FirstGroup)
#else
    EXPAND_ENUM(SecondGroup)
#endif
    Last,
};

auto fragments = Values{
    EXPAND_VALUES(FirstGroup)
    EXPAND_VALUES(SecondGroup)
};

auto mixedFragments = Values{
    first,
    EXPAND_VALUES(MiddleGroup)
    last
};

auto nestedFragments = Values{
    Values{
        EXPAND_VALUES(FirstGroup)
        EXPAND_VALUES(SecondGroup)
    },
    last
};

}

namespace ListCommas {

void Parameters(int first, int second, );

using Arguments = Types<First, Second>;
using OperatorArgument = Types<&Value::operator> >;

template <class First, class Second>
struct Parameters;

void ConditionalParameters(
#if FIRST_VALUE
    int first,
#endif
);

template <
#if FIRST_VALUE
    class First,
#endif
>
struct ConditionalTemplate;

using ConditionalTypes = Types<
#if FIRST_VALUE
    First,
#else
    Second,
#endif
>;

enum WithoutComma {
    First,
    Last
};

enum WithComma {
    First,
    Last,
};

auto compactWithout = Values{first, second};
auto compactWith = Values{first, second};
auto nested = Values{Values{first, second}, Values{third, fourth}};
auto records = Rows{{1, 2}, {3, 4}};
auto compactComment = Values{first, second /* value */};
auto multilineLiteral = Values{R"(first
second)",};
auto nestedMultilineLiteral = Values{Values{R"(first
second)",},};

auto multilineComment = Values{
    first,
    /* first
second */
};

auto expandedChild = Values{
    [] {
        First();
        Second();
    },
};

auto expandedTemplateChild = Types<
    decltype([] {
        First();
        Second();
    }),
>{};

auto packedWithout =
    Values{firstValue, secondValue, thirdValue, fourthValue, fifthValue, sixthValue, seventhValue, eighthValue};
auto packedWith =
    Values{firstValue, secondValue, thirdValue, fourthValue, fifthValue, sixthValue, seventhValue, eighthValue};

auto commentedWithout = Values{
    first,
    second  // final value
};

auto commentedWith = Values{
    first,
    second,  // final value
};

auto bodiesWithout = Values{
    [] {
        First();
        Second();
    },
    [] {
        Third();
        Fourth();
    }
};

auto bodiesWith = Values{
    [] {
        First();
        Second();
    },
    [] {
        Third();
        Fourth();
    },
};

auto conditional = Values{
#if FIRST_VALUE
    first,
#else
    second
#endif
};

void ConditionalArguments() {
    Consume(
#if FIRST_VALUE
        first,
#else
        second,
#endif
    );
}

#define FORMAT_X_ITEMS(X) \
    X(1)                  \
    X(2)
auto macroWithArguments = Values{
#define FORMAT_X_VALUE(value) value,
    FORMAT_X_ITEMS(FORMAT_X_VALUE)
#undef FORMAT_X_VALUE
};

#define FORMAT_X_BARE_ITEMS \
    FORMAT_X_VALUE(3)       \
    FORMAT_X_VALUE(4)
auto macroWithoutArguments = Values{
#define FORMAT_X_VALUE(value) value,
    FORMAT_X_BARE_ITEMS
#undef FORMAT_X_VALUE
};

auto definitionsAfterComma = Values{
    first,
    second,
#define FORMAT_AFTER_COMMA 1
#undef FORMAT_AFTER_COMMA
};

auto definitionsWithoutComma = Values{
    first,
    second
#define FORMAT_NO_COMMA 2
#undef FORMAT_NO_COMMA
};

}

namespace ItemCommentBoundaries {

void Configured() {
    FORMAT_ITEM_FIRST(value)  // completed item
    FORMAT_ITEM_SECOND(value)
    Consume();
    FORMAT_ITEM_BARE  // completed bare item
    Consume();
    FORMAT_ITEM_FIRST(
        first,  // argument continues
        second
    )
    Consume();
}
void Unconfigured() {
    UnconfiguredFirst(value)  // completed item
    UnconfiguredSecond(value)
    Consume();
    UnconfiguredFirst(
        first,  // argument continues
        second
    )
    Consume();
}

}

namespace UnbracedLinkage {

extern "C" ns::Integer CatchException() {
    try {
        ThrowException();
    } catch (const Error& error) {
        return error.Value();
    }
    return 0;
}
extern "C++" ns::Value MakeValue() { return CreateValue(); }
extern "C" const ns::Value* FindValue() noexcept { return nullptr; }
extern "C" ns::Box<int> MakeBox() { return {}; }
extern "C" ns::Value TryValue() try {
    return CreateValue();
} catch (...) {
    return {};
}
extern "C" ns::Value ReadValue();

extern "C" ns::Value externalValue;

extern "C++" extern "C" ns::Value NestedLinkage() { return CreateValue(); }
extern "C" {

ns::Value BracedLinkage() { return CreateValue(); }

}

}

// Deep nesting revisits the same nodes at many columns and indentation levels.
auto deepCalls = Wrap(Wrap(
    Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(
        Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(
            Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(Wrap(value)))))))))))))))))
        ))))))))))))))))))))))
    )))))))))))))))))))))))
));

using deepTypes = Name<Name<
    Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<
        Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<
            Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<Name<value>>>>>>>>>>>>>>>>>
        >>>>>>>>>>>>>>>>>>>>>>
    >>>>>>>>>>>>>>>>>>>>>>>
>>;

auto deepConditional = (
    test
        ? (
            test
                ? (
                    test
                        ? (
                            test
                                ? (
                                    test
                                        ? (
                                            test
                                                ? (
                                                    test
                                                        ? (
                                                            test
                                                                ? (
                                                                    test
                                                                        ? (
                                                                            test
                                                                                ? (
                                                                                    test
                                                                                        ? (
                                                                                            test
                                                                                                ? (
                                                                                                    test
                                                                                                        ? (
                                                                                                            test
                                                                                                                ? (
                                                                                                                    test
                                                                                                                        ? (
                                                                                                                            test
                                                                                                                                ? (
                                                                                                                                    test
                                                                                                                                        ? (
                                                                                                                                            test
                                                                                                                                                ? (
                                                                                                                                                    test
                                                                                                                                                        ? (
                                                                                                                                                            test
                                                                                                                                                                ? (
                                                                                                                                                                    test
                                                                                                                                                                        ? (
                                                                                                                                                                            test
                                                                                                                                                                                ? (
                                                                                                                                                                                    test
                                                                                                                                                                                        ? (
                                                                                                                                                                                            test
                                                                                                                                                                                                ? (
                                                                                                                                                                                                    test
                                                                                                                                                                                                        ? (
                                                                                                                                                                                                            test
                                                                                                                                                                                                                ? (
                                                                                                                                                                                                                    test
                                                                                                                                                                                                                        ? (
                                                                                                                                                                                                                            test
                                                                                                                                                                                                                                ? (
                                                                                                                                                                                                                                    test
                                                                                                                                                                                                                                        ? (
                                                                                                                                                                                                                                            test
                                                                                                                                                                                                                                                ? (
                                                                                                                                                                                                                                                    test
                                                                                                                                                                                                                                                        ? (
                                                                                                                                                                                                                                                            test
                                                                                                                                                                                                                                                                ? value
                                                                                                                                                                                                                                                                : other
                                                                                                                                                                                                                                                        )
                                                                                                                                                                                                                                                        : other
                                                                                                                                                                                                                                                )
                                                                                                                                                                                                                                                : other
                                                                                                                                                                                                                                        )
                                                                                                                                                                                                                                        : other
                                                                                                                                                                                                                                )
                                                                                                                                                                                                                                : other
                                                                                                                                                                                                                        )
                                                                                                                                                                                                                        : other
                                                                                                                                                                                                                )
                                                                                                                                                                                                                : other
                                                                                                                                                                                                        )
                                                                                                                                                                                                        : other
                                                                                                                                                                                                )
                                                                                                                                                                                                : other
                                                                                                                                                                                        )
                                                                                                                                                                                        : other
                                                                                                                                                                                )
                                                                                                                                                                                : other
                                                                                                                                                                        )
                                                                                                                                                                        : other
                                                                                                                                                                )
                                                                                                                                                                : other
                                                                                                                                                        )
                                                                                                                                                        : other
                                                                                                                                                )
                                                                                                                                                : other
                                                                                                                                        )
                                                                                                                                        : other
                                                                                                                                )
                                                                                                                                : other
                                                                                                                        )
                                                                                                                        : other
                                                                                                                )
                                                                                                                : other
                                                                                                        )
                                                                                                        : other
                                                                                                )
                                                                                                : other
                                                                                        )
                                                                                        : other
                                                                                )
                                                                                : other
                                                                        )
                                                                        : other
                                                                )
                                                                : other
                                                        )
                                                        : other
                                                )
                                                : other
                                        )
                                        : other
                                )
                                : other
                        )
                        : other
                )
                : other
        )
        : other
);

// An unknown item must not become the type of the following declaration.
#include "prefix.hpp"

UNKNOWN_NAMESPACE_BEGIN

constexpr size_t itemCount = 1;
UNKNOWN_NAMESPACE_BEGIN
const size_t inlineCount = 2;
UNKNOWN_NAMESPACE_BEGIN
const CustomType customValue = MakeValue();

struct UnknownSuffixAnnotations {
    ns::CustomType value UNKNOWN_ANNOTATION;

    void Update() UNKNOWN_ANNOTATION;
};

namespace SingleStatementArguments {

void Unconfigured() {
    CHECK(;, Error);
    CHECK(return;, Error);
    CHECK(return MakeValue();, Error);
    CHECK(Consume(value);, Error);
    CHECK(CHECK(;, Error), Error);
    CHECK(first, Consume(value);, last);
    CHECK(
        First();
        Second();,
        Error
    );
    CHECK(
        ;
        ;,
        Error
    );
    CHECK(return; /* completed statement */, Error);
    CHECK(
        Consume(value);,  // completed statement
        Error
    );
}
void Configured() {
    FORMAT_STATEMENT_DECLARATIONS(;, Error);
    FORMAT_STATEMENT_DECLARATIONS(return;, Error);
    FORMAT_STATEMENT_DECLARATIONS(return MakeValue();, Error);
    FORMAT_STATEMENT_DECLARATIONS(Consume(value);, Error);
    FORMAT_STATEMENT_DECLARATIONS(
        First();
        Second();,
        Error
    );
}
void ExplicitBlocks() {
    CHECK({ Work(); }, Error);
    CHECK(first, { Work(); }, last);
    CHECK(tag, { Work(); });
    CHECK({ return MakeValue(); }, Error);
    CHECK({ FORMAT_ITEM_RESET }, Error);
    CHECK(
        {
            First();
            Second();
        },
        Error
    );
    CHECK(tag, {
        First();
        Second();
    });
    CHECK(
        { /* body comment */
            Work();
        },
        Error
    );
    CHECK(
        {
            Work();  // trailing comment
        },
        Error
    );
    CHECK(
        {
            if (ready) {
                Work();
            }
        },
        Error
    );
    CHECK(
        {
            {
                Work();
            }
        },
        Error
    );
    FORMAT_STATEMENT_DECLARATIONS({ Work(); }, Error);
    FORMAT_STATEMENT_DECLARATIONS({ FORMAT_ITEM_RESET }, Error);
    FORMAT_STATEMENT_DECLARATIONS(
        {
            First();
            Second();
        },
        Error
    );
    FORMAT_STATEMENT_DECLARATIONS(
        {
            if (ready) {
                Work();
            }
        },
        Error
    );
    CHECK(
        {
#if FEATURE
            Work();
#endif
        },
        Error
    );
}

}

namespace CastArguments {

void Unconfigured() {
    CHECK(static_cast<void>(Convert<Record>(Make())));
    CHECK(reinterpret_cast<const Record*>(GetPointer<Value>()));
    CHECK(const_cast<Record&>(GetReference<Value>()));
    CHECK(dynamic_cast<Record*>(GetBase<Value>()));
    CHECK(static_cast<void>(Convert<Record>(static_cast<Value>(Make<Argument>()))));
    CHECK(static_cast<Wrapper<Nested<Value>>>(Make<Argument>()));
}

}

void NestedConfiguredStatementCalls() {
    CHECK(FORMAT_STATEMENT_DECLARATIONS(;, Error), "failure");
    CHECK(FORMAT_STATEMENT_DECLARATIONS(return;, Error), "failure");
    CHECK(FORMAT_STATEMENT_DECLARATIONS(auto value = Build(), Error), "failure");
    CHECK(FORMAT_STATEMENT_DECLARATIONS(Throw();, Error) << message, "failure");
    CHECK(WRAP(FORMAT_STATEMENT_DECLARATIONS(Consume();, Error)), "failure");
    FORMAT_STATEMENT_DECLARATIONS(CHECK(FORMAT_STATEMENT_DECLARATIONS(;, Error)), Error);
    const bool result = FORMAT_STATEMENT_DECLARATIONS(Consume();, Error) && enabled;
}

// A constructor specifier anchors unknown modifiers to its header.
struct UnconfiguredConstructorModifiers {
    template <class... Args>
    UNKNOWN_MODIFIER explicit UnconfiguredConstructorModifiers(Args&&... args) noexcept(noexcept(Build(args...))) {}
    template <class Value>
    UNKNOWN_MODIFIER(reason(Nested(value))) explicit(false) UnconfiguredConstructorModifiers(Value value);
    template <class Target>
    UNKNOWN_MODIFIER ANOTHER_MODIFIER constexpr explicit operator Target() const { return Target{}; }
};

template <class T>
class InlineConstructor final {
public:
    UNKNOWN_MODIFIER constexpr explicit InlineConstructor(T value) noexcept : value_(value) {}
};

template <class T>
class SplitConstructor final {
public:
    UNKNOWN_MODIFIER constexpr explicit SplitConstructor(T value) noexcept : value_(value) {}
};

// A configured declaration modifier anchors other unknown modifiers.
namespace MixedDeclarationModifiers {

FORMAT_DECLARATOR_MODIFIER UNKNOWN_MODIFIER ns::String Build(int value) { return Convert(value); }
FORMAT_DECLARATOR_MODIFIER UNKNOWN_MODIFIER(tag) ns::String Declare(int value);
FORMAT_DECLARATOR_MODIFIER(
    tag
) UNKNOWN_MODIFIER ANOTHER_MODIFIER inline ns::String Inline(int value) { return Convert(value); }

struct Container {
    FORMAT_DECLARATOR_MODIFIER UNKNOWN_MODIFIER ns::String Build(int value) { return Convert(value); }
    FORMAT_DECLARATOR_MODIFIER UNKNOWN_MODIFIER(tag) ns::String Declare(int value);
    FORMAT_DECLARATOR_MODIFIER UNKNOWN_MODIFIER [[nodiscard]] ns::String Annotated(int value);
};

}

// Recognized function qualifiers anchor unknown suffix annotations.
struct QualifiedAnnotatedMethods {
    Value Get() const UNKNOWN_ANNOTATION;
    Value Get() volatile UNKNOWN_ANNOTATION;
    Value Get() const noexcept UNKNOWN_ANNOTATION;
    Value Get() const & UNKNOWN_ANNOTATION;
    Value Get() const & noexcept UNKNOWN_ANNOTATION;
    Value Get() const && noexcept(flag) UNKNOWN_ANNOTATION(reason(Nested(value)));
    Value Get() const throw (Error) UNKNOWN_ANNOTATION;
    Value Get() const [[nodiscard]] UNKNOWN_ANNOTATION;
};

struct SplitQualifiedAnnotatedMethods {
    Value Get() const UNKNOWN_ANNOTATION;
    Value Get() volatile UNKNOWN_ANNOTATION;
    Value Get() const noexcept UNKNOWN_ANNOTATION;
    Value Get() const & UNKNOWN_ANNOTATION;
    Value Get() const & noexcept UNKNOWN_ANNOTATION;
    Value Get() const && noexcept(flag) UNKNOWN_ANNOTATION(reason(Nested(value)));
    Value Get() const throw (Error) UNKNOWN_ANNOTATION;
    Value Get() const [[nodiscard]] UNKNOWN_ANNOTATION;
};

// Exception specifications also keep ordinary constructor declarators intact.
template <class T>
class Guard {
    Guard() noexcept(kNothrowValueCtor);
    Guard(Guard&& rhs) noexcept(Traits<T>::value) : value_{rhs.value_}, saved_{Move(rhs.saved_)} { rhs.Dismiss(); }
};

namespace NestedMacroIndent {

void Function() {
    if (ready) {
#define FORMAT_LOCAL_CONTROL(value) \
    if (value) {                    \
        First();                    \
        Second();                   \
    }
        FORMAT_LOCAL_CONTROL(ready)
#define FORMAT_LOCAL_RAW(value) \
    if (value) {                \
        Begin(value);           \
    public:
        Continue();
#define FORMAT_LOCAL_SHORT(value) (value)
        Finish();
    }
}

class Holder {
#define FORMAT_LOCAL_METHOD(Name) \
    void Name() {                 \
        First();                  \
        Second();                 \
    }
    FORMAT_LOCAL_METHOD(Run)
    int field;
};

void Arguments() {
    Invoke(
        first,
#define FORMAT_LOCAL_LIST(value) \
    First(value);                \
    Second(value);
        second,
        third
    );
    Finish();
}
void Cases(int value) {
    switch (value) {
        case 0:
#define FORMAT_LOCAL_CASE(value) \
    switch (value) {             \
        case 1:                  \
            First();             \
            break;               \
        default:                 \
            Second();            \
            break;               \
    }
            FORMAT_LOCAL_CASE(value)
            break;
        default:
            Finish();
    }
}

}

namespace LiteralOperatorNames {

namespace literals {

constexpr unsigned long long operator""_value(unsigned long long value) { return value; }
constexpr auto operator""_size(const char*, decltype(sizeof(0)) size) { return size; }
constexpr char operator""_letter(char value) { return value; }
template <char... Digits>
constexpr auto operator""_digits() { return sizeof...(Digits); }

}
using literals::operator""_value;
using literals::operator""_size;
using literals::operator""_letter;
using literals::operator""_digits;
constexpr auto value = 12_value;
constexpr auto length = "text"_size;
constexpr auto letter = 'a'_letter;
constexpr auto digits = 123_digits;
constexpr auto explicitCall = literals::operator""_value(12);
constexpr auto address = &literals::operator""_value;

void Local() {
    using ::LiteralOperatorNames::literals::operator""_value;
    auto value = 1_value;
}

}

namespace MacroBlockTerminators {

#define FORMAT_STATEMENT_PREFIX_DEFER auto cleanup = [&]()
#define FORMAT_STATEMENT_PREFIX_NAMED(name) auto name = [&]()
#define FORMAT_INFERRED_DEFER(name) auto name = [&]()
#define FORMAT_STATEMENT_PREFIX_WRAPPER
void Configured() {
    FORMAT_STATEMENT_PREFIX_DEFER {
        (void)0;
    };
    FORMAT_STATEMENT_PREFIX_NAMED(other) {
        (void)0;
    };  // declaration terminator
    FORMAT_STATEMENT_PREFIX_NAMED(empty) {};
    FORMAT_STATEMENT_PREFIX_WRAPPER FORMAT_STATEMENT_PREFIX_NAMED(nested) {
        (void)0;
    };
}
void Inferred() {
    FORMAT_INFERRED_DEFER(first) {
        (void)0;
    };
    FORMAT_INFERRED_DEFER(empty) {};
    FORMAT_INFERRED_DEFER(commented) {
        (void)0;
    } /* before terminator */;  // after terminator
}
void ControlBodies(bool ready) {
    if (ready) {
        FORMAT_STATEMENT_PREFIX_DEFER {
            (void)0;
        };
    } else {
        (void)0;
    }
    if (ready) {
        FORMAT_INFERRED_DEFER(cleanup) {};
    } else {
        (void)0;
    }
    while (ready) {
        FORMAT_STATEMENT_PREFIX_WRAPPER FORMAT_STATEMENT_PREFIX_DEFER {};
    }
    for (int i = 0; i < 2; ++i) {
        FORMAT_STATEMENT_PREFIX_DEFER {};
    }
    do {
        FORMAT_INFERRED_DEFER(cleanup) {};
    } while (ready);
    if (ready) {
        while (ready) {
            FORMAT_STATEMENT_PREFIX_DEFER {};
        }
    } else {
        (void)0;
    }
}
void Nested() {
    FORMAT_STATEMENT_PREFIX_DEFER {
        FORMAT_INFERRED_DEFER(inner) {};
    };
}
#define FORMAT_DEFERRED_ACTION()    \
    FORMAT_STATEMENT_PREFIX_DEFER { \
        (void)0;                    \
    };
void Replacement() { FORMAT_DEFERRED_ACTION() }
void Boundaries() {
    [[maybe_unused]] FORMAT_STATEMENT_PREFIX_NAMED(attributed) {};
#if defined(FIRST_DEFER)
    FORMAT_STATEMENT_PREFIX_DEFER {};
#else
    FORMAT_INFERRED_DEFER(cleanup) {};
#endif
}

}

// Declaration modifiers can prefix a macro-generated declaration.
static DEFINE_GLOBAL(const ns::Logger, Logger, "service");
inline constexpr DEFINE_VALUE(Pair<Key, Value>, Value, (Key{}, Value{}));

struct MacroDefinedMembers {
    static DECLARE_LOCK(ns::SpinLock, Lock);
};

void MacroDefinedLocals() { static DEFINE_GLOBAL(Pair<Key, Value>, Cached); }

// Empty lines do not obstruct collapsing an else block containing only an if.
void ElseWithBlankLines() {
    if (first) {
        A();
    } else if (second) {
        B();
    } else {
        C();
    }
}

// Generated tables interleave many macro directives with initializer entries.
const int generatedValues[] = {
#undef GENERATED_FIRST
#define GENERATED_FIRST (generatedValues + 0)
    0x41,
    0x300,
    0,
#undef GENERATED_SECOND
#define GENERATED_SECOND (generatedValues + 3)
    0x41,
    0x301,
    0,
#undef GENERATED_THIRD
#define GENERATED_THIRD (generatedValues + 6)
    0x41,
    0x302,
    0,
};

// sizeof accepts a unary operand; a following sign cannot turn its type into a cast.
void SizeofOperators() {
    auto weight = first * sizeof(ui32) + second * sizeof(ui64);
    auto previous = sizeof(Type) - 1;
    auto nestedCast = sizeof((Type) + value);
    auto dereference = sizeof*(Type*)pointer;
    auto postfix = sizeof Read(values)[0];
    auto nestedSize = sizeof sizeof(Type);
}

// A trait in noexcept does not begin a separate declaration after the constructor.
template <typename T>
class alignas(T) NoexceptConstructor {
public:
    NoexceptConstructor() noexcept(std::is_nothrow_default_constructible_v<T>) { new(storage) T; }
    NoexceptConstructor(const NoexceptConstructor& other) noexcept(Traits<Nested<T>>::copy) {
        new(storage) T(other.Value());
    }
};

// Explicit destruction may qualify the destructor with its dependent type.
template <class T>
void DestroyDependent(T* pointer) {
    pointer->T::~T();
    values[index].T::~T();
    pointer->Outer<T>::Inner::~Inner();
}

// Type names inside macro arguments do not introduce namespace-scope declarations.
namespace TaggedMacroArguments {

REGISTER_TYPE(struct Record*, Category::Pointer)
REGISTER_TYPE(const struct Record*, Category::Pointer)
void FollowUp();

}

// Conversion-function names can be inherited and referenced without their parameter lists.
struct ConversionReferences : Base {
    using Base::operator bool;
    using Base::operator Value;
};

auto conversion = &ConversionReferences::operator bool;
void UseConversion() { Invoke<&ConversionReferences::operator bool>(); }

// Declaration annotations also apply to out-of-class conversion functions.
FORMAT_ATTRIBUTE_INLINE ConversionReferences::operator bool() const { return true; }
FORMAT_ATTRIBUTE_INLINE ConversionReferences::operator Value() const;

// GNU attributes may follow variable and member declarators.
extern const std::ptrdiff_t rseqOffset __attribute__((weak));
int alignedBuffer[16] __attribute__((aligned(64))) = {0};

struct AnnotatedFields {
    int value __attribute__((aligned(16)));
};

// Annotations can surround a type in aliases and other type descriptors.
using AnnotatedVector = FORMAT_ATTRIBUTE_VECTOR double;
using AlignedPair = volatile unsigned __int128 __attribute__((aligned(16)));

auto annotatedSize = sizeof(FORMAT_ATTRIBUTE_VECTOR double);

// GNU assembly labels are valid on initialized variables.
void RegisterVariables() {
    register ui64 x0 __asm("x0") = value;
    register ui64 x1 asm("x1") = other;
}

// GNU assembly accepts the alternate volatile spelling.
void PauseProcessor() {
    __asm __volatile("pause");
    __asm __volatile("yield" : : : "memory");
}

// Configured list fragments compose with ordinary call entries.
auto configuredCallEntries = {
    FORMAT_ITEM_HEADER(Type, 0)
    FIELD(name, "value"),
    FIELD(end, nullptr)
};

void DeclarationsInMacroArguments() {
    CALL(
        first,
        mutable ns::Counter count;
        mutable ns::Probe probe;,
        last
    );
    CALL(
        int value = Read();
        Consume(value);
    );
    CALL(
        ns::Value value(input);
        Consume(value);
    );
    CALL(int first = 1, second = 2;);
    CALL(Result(function)(Argument););
}

void ReadBatches() {
    for (bool first = true; auto batch = Read(); first = false) {
        Consume(batch, first);
    }
    for (; int value = Next();) {
        Use(value);
    }
    for (auto value : items) {
        Use(value);
    }
}

void CaseTypes(int kind) {
    switch (kind) {
        case 1:
            struct Tag {};
            Run<Tag>();
            break;
        case 2:
            enum class Mode {
                First,
                Second
            };
            Run<Mode>();
            break;
        default:
            break;
    }
}

struct AnnotatedPointerReferences {
    Value* FORMAT_DECLARATOR_MODIFIER Ptr();
    Value& FORMAT_DECLARATOR_MODIFIER Ref();
    Value&& FORMAT_DECLARATOR_MODIFIER(tag) Move();
    Value& FORMAT_DECLARATOR_MODIFIER operator+=(const Value& rhs) { return *this; }
    void Take(Value* FORMAT_DECLARATOR_MODIFIER arg);

    using Pointer = Value* FORMAT_DECLARATOR_MODIFIER;
    using Reference = Value& FORMAT_DECLARATOR_MODIFIER;
};

enum MacroNamedFlags {
    FLAG_NAME(First) = 1,
    FLAG_NAME(Second) = FLAG_NAME(First),
    FLAG_NAME(Third) = BuildValue(3),
    Ordinary = 4
};

static GENERATE_GLOBAL(Value, Global, Args())

bool AfterGeneratedGlobal() { return true; }
static TYPE_FACTORY(int) ReadGeneratedType() { return 1; }
static int OrdinaryAfterGenerated(int value) { return value; }

FORMAT_DECLARATOR_MODIFIER("memory") extern "C" void* ExternalAddress(Control* control) { return control; }
FORMAT_DECLARATOR_MODIFIER extern "C" void ExternalCall();

struct ModifiedFriends {
    inline friend bool operator==(const ModifiedFriends& left, const ModifiedFriends& right) {
        return left.value == right.value;
    }
    constexpr inline friend int ReadFriend(const ModifiedFriends& item) { return item.value; }
    FORMAT_DECLARATOR_MODIFIER friend void VisitFriend(ModifiedFriends& item);

    int value;
};

void CallsThroughMacroTypes() {
    CHECK(FORMAT_TYPE_SCOPE(Traits)::Accept('/'), true);
    auto value = FORMAT_TYPE_SCOPE(Traits)::Nested::Build(1, 2);
    FORMAT_TOKEN_TYPE(namespace)::Visit(value);
}

using MacroScopeValue = FORMAT_TYPE_SCOPE(Traits)::value_type;

extern "C" __stdcall unsigned short CaptureFrames(unsigned long count, void** trace);
__cdecl int ConventionalDeclaration(int value);
__fastcall int ConventionalDefinition(int value) { return value; }

struct ConventionalMethods {
    __stdcall int Read(int value);
};

FORMAT_TOKEN_DECLARE()
FORMAT_TOKEN_DECLARE(const)
struct TokenDeclarationItems {
    FORMAT_TOKEN_DECLARE(Value, First, (), ())
    FORMAT_TOKEN_DECLARE(Value, Second, (), ())
};

void TokenStatementItems() {
    if (ready) {
        FORMAT_TOKEN_CHECK(value);
    }
    if (ready) {
        FORMAT_TOKEN_CHECK(value);
    }
    while (ready) {
        FORMAT_TOKEN_CHECK(value);
        Consume(value);
    }
}

// Statement arguments may leave the final control body semicolon to the invocation.
void IncompleteMacroControls() {
    FORMAT_STATEMENT_DECLARATIONS(if (ready) count++);
    FORMAT_STATEMENT_DECLARATIONS(if (ready) Consume(value));
    FORMAT_STATEMENT_DECLARATIONS(
        Prepare();
        if (ready) Consume(value)
    );
    FORMAT_STATEMENT_DECLARATIONS(if (ready) Consume(value); else Recover(value));
    FORMAT_STATEMENT_DECLARATIONS(if (outer) if (inner) Consume(value));
    FORMAT_STATEMENT_DECLARATIONS(for (int i = 0; i < count; ++i) Consume(i));
    FORMAT_STATEMENT_DECLARATIONS(for (auto value : values) Consume(value));
    FORMAT_STATEMENT_DECLARATIONS(while (ready) Consume(value));
    FORMAT_STATEMENT_DECLARATIONS(if (ready) return);
    FORMAT_STATEMENT_DECLARATIONS(if (ready) {
        return;
    });
    FORMAT_STATEMENT_DECLARATIONS(if (ready) {
        Consume(value);
    });
}

void UninitializedMacroDeclarations() {
    FORMAT_STATEMENT_DECLARATIONS(Value local);
    FORMAT_STATEMENT_DECLARATIONS(const ns::Value* local);
    FORMAT_STATEMENT_DECLARATIONS(int local);
    FORMAT_STATEMENT_DECLARATIONS(
        Prepare();
        Value local
    );
    FORMAT_STATEMENT_DECLARATIONS(Value local, Error);
    FORMAT_STATEMENT_DECLARATIONS(Value& local, Error);
}

void EmptyMacroReturnArguments() {
    FORMAT_STATEMENT_DECLARATIONS(return);
    CALL(throw);
    FORMAT_STATEMENT_DECLARATIONS(return, Error);
}

void CompleteMacroConditions() {
    TRY_SET(first)
    else TRY_SET(second)
    else {
        Fail();
    }
    if (ready) {
        Start();
    } else TRY_SET(first)
    else if (fallback) {
        Recover();
    } else {
        Fail();
    }
    while (ready) {
        TRY_SET(first)
        else {
            Advance();
        }
    }
    if (ready) {
        TRY_SET(first)
        else {
            Recover();
        }
    } else {
        Fail();
    }
    TRY_CONSUME(first);
    else {
        Fallback();
    }
}

void MacroExpressionPrefixes() {
    auto value = ready ? Read() : FORMAT_EXPRESSION_PREFIX_THROW Error() << "failed";
    FORMAT_EXPRESSION_PREFIX_THROW (*error).With("key", value);
    auto sum = FORMAT_EXPRESSION_PREFIX_VALUE(first) +second;
    auto combined = FORMAT_EXPRESSION_PREFIX_ITEMS(XX) true;
    auto bare = FORMAT_EXPRESSION_PREFIX_BARE_ITEMS false;
    auto nested = !(FORMAT_EXPRESSION_PREFIX_ITEMS(XX) false);
    auto count = FORMAT_EXPRESSION_PREFIX_CALL(XX, first, second) 0;
    auto single = FORMAT_EXPRESSION_PREFIX_CALL(XX) true;
    Build().Start() FORMAT_EXPRESSION_PREFIX_ITEMS(XX).End();
    FORMAT_EXPRESSION_PREFIX_ITEMS(XX)
    FORMAT_EXPRESSION_PREFIX_BARE_ITEMS
    Consume(value);
}

bool DirectiveExpressionPrefixes() {
    return
#define PREFIX_FIELD(name) Check(name)&&
        FORMAT_EXPRESSION_PREFIX_ITEMS(PREFIX_FIELD)
#undef PREFIX_FIELD
        true;
}

// Directives retain operand continuations without changing surrounding statement or list indentation.
void DirectiveAssignmentPrefixes() {
    if (ready) {
        auto value =
#define PREFIX_ASSIGNMENT(name) Check(name)&&
            FORMAT_EXPRESSION_PREFIX_ITEMS(PREFIX_ASSIGNMENT)
#undef PREFIX_ASSIGNMENT
            true;
        Consume(value);
    }
}
bool DirectiveReturnOperand() {
    return
#pragma fixture
        value;
}
bool DirectiveListPrefixes() {
    return Check(
#define PREFIX_ARGUMENT(name) Check(name)&&
        FORMAT_EXPRESSION_PREFIX_ITEMS(PREFIX_ARGUMENT)
#undef PREFIX_ARGUMENT
        true
    );
}
void FollowingDirectiveStatement() {
#define LOCAL_VALUE 1
    auto value = LOCAL_VALUE;
#undef LOCAL_VALUE
    Consume(value);
}

void IfHeaderMacroConditions(bool outer, bool ready, bool nested) {
    if (outer) {
        FORMAT_IF_HEADER_IF (ready) {
            Run();
        } else {
            Fail();
        }
    }
    FORMAT_IF_HEADER_IF (ready) {
        Run();
    } else {
        Fail();
    }
    FORMAT_IF_HEADER_IF (ready) {
        Run();
    } else {
        Fail();
    }
    if (outer) {
        FORMAT_IF_HEADER_IF (ready) {
            Run();
        } else {
            Fail();
        }
    } else {
        Other();
    }
    if (outer) {
        Other();
    } else FORMAT_IF_HEADER_IF (ready) {
        Run();
    } else {
        Fail();
    }
    FORMAT_IF_HEADER_IF (ready) {
        if (nested) {
            Run();
        } else {
            Other();
        }
    } else {
        Fail();
    }
    FORMAT_IF_HEADER_IF (outer) {
        FORMAT_IF_HEADER_IF (ready) {
            Run();
        } else {
            Fail();
        }
    }
    FORMAT_IF_HEADER_IF (outer) {
        FORMAT_IF_HEADER_IF (ready) {
            Run();
        } else {
            Fail();
        }
    } else {
        Other();
    }
    FORMAT_IF_HEADER_ALWAYS {
        Run();
    } else {
        Fail();
    }
}

void TCache::Put(TString key, TString value) {
    with_lock (Lock_) {
        Items_[key] = value;
    }
}

void IfHeaderMacroArguments(bool ready) {
    FORMAT_IF_HEADER_IF () {
        Run();
    }
    FORMAT_IF_HEADER_IF (Check(ready), Mode(ready)) {
        Run();
    }
    FORMAT_IF_HEADER_IF (/*guard*/ Check(ready)) {
        Run();
    }
#if FIRST
    FORMAT_IF_HEADER_IF (Check(ready))
#else
    FORMAT_IF_HEADER_IF (CheckFallback(ready))
#endif
    {
        Run();
    }
}

// Adjacent strings retain boundaries authored on the same physical line.
const char* binaryGrouping = "03000000" "666f6f";
const char* joinedLines = "firstsecondthird";
const char* mixedLines = "prefix" "middle1middle2" "suffix";
auto sameLinePrefix = u8"first" "second";
auto joinedPrefix = u8"firstsecond";
auto sameLineSuffix = "first"_tag "second"_tag;
auto joinedSuffix = "firstsecond"_tag;
const char* escapeBoundary = "\x1" "a";
const char* commentedStrings = "first" /* keep fragments */ "second";

void UseStringGrouping() { Use("length" "payload", "firstsecond"); }

#define STRING_GROUPS "prefix" "middle1middle2" "suffix"

const char* blankSeparated =
    "left"

    "right";

const char* multipleBlankLines =
    "first"

    "last";

auto prefixedBlank =
    u8"left"

    "right";

auto suffixedBlank =
    "left"_tag

    "right"_tag;

auto rawBlank =
    R"(left)"

    R"(right)";

const char* commentedBlank =
    "left" /* keep */

    "right";

const char* ReturnBlankStrings() {
    return
        "left"

        "right";
}

void CallBlankStrings() {
    Use(
        "left"

            "right",
        tail
    );
}
#define BLANK_STRINGS \
    "left"            \
                      \
    "right"

void NestedBlankStrings() {
    Use(
        Wrap(
            "left"

                "right"
        )
    );
}

auto mixedBlankStrings =
    "first" /* no-join */
    "second"

    "third"
    "fourth";

void CommentedLeadingNullStatement(bool ignoreCurrentInput) {
    if (ignoreCurrentInput)
    {  // This input is deliberately ignored without processing any of its associated constraints.
    } else {
        Process();
    }
}

extern char* encode(__const char* input, __const__ char* salt);

struct Qualifiers {
    __volatile int first;
    __volatile__ int second;
    int* __restrict pointer;

    __const__ int& read() __const;
};

constexpr Value $(int index) { return Value(index); }

Value $name;
Value name$;

void DollarIdentifiers() {
    Value $;
    Value $other = $;
    Use($other, name$);
}
#define DOLLAR_SPLICE $\
name +

void ScopedSubscripts() {
    State::values[42] = 100;
    State::values[index] = value;
    ::State::values[index][other] += value;
    State<T>::values[index].Update();
    auto copy = State::values[index];
    auto [first, second] = Read();
}

template <class T>
    requires Concept<T> &&  // first condition
        Other<T>  // explains the last constraint
void ConstrainedComment() { Work(); }

template <class T>
    requires Concept<T> /* constraint */
struct ConstrainedClass {
    T value;
};

void OperatorComments() {
    result = start
        >> (    //
        left |  //
            //
            (       //
            right   //
            > last  //
            )  //
            )  //
                >> end;
}

const Limit& [[clang::lifetimebound]] GetLimit();
void Attributes(int& [[maybe_unused]] ref, int* [[maybe_unused]] pointer);

using RefAttribute = int& [[maybe_unused]];
using PointerAttribute = int* [[maybe_unused]];

struct ReferenceAttributes {
    int& [[maybe_unused]] ref;
    int* [[maybe_unused]] pointer;

    int& [[maybe_unused]] Access() { return ref; }
};

int CaseRanges(int value) {
    switch (value) {
        case 0 ... 9:
            return 1;
        case 'a' ... 'z':
            return 2;
        case (LOW) ... (HIGH):
            return 3;
#if RANGE
        case 100 ... 199:
#else
        case 200 ... 299:
#endif
            return 4;
        default:
            return 0;
    }
}

#if MODE
int before_namespace;
namespace demo {

using lib::value;
#endif
void Work() {}

}
#ifdef MODE
namespace {

int before_endif;

#endif
void Shared() {}

}
namespace outer {

#if MODE
inline namespace inner {

#endif
struct SharedType {};

}

}

DEFINE_TABLE (Table) = {ENTRY(Table, first), ENTRY(Table, second)} FORMAT_CONTINUATION_END(Table);
auto slots = {1, 2} FORMAT_CONTINUATION_END;

void InitializerContinuations() {
    auto values = {1, 2} FORMAT_CONTINUATION_END;
    Use({1, 2} FORMAT_CONTINUATION_END);
}

struct InitializerContinuationFields {
    Value direct{1, 2} FORMAT_CONTINUATION_END;
    Value assigned = {1, 2} FORMAT_CONTINUATION_END;
};

Value ReturnInitializerContinuation() { return {1, 2} FORMAT_CONTINUATION_END; }
void AssignInitializerContinuation(Value& value) { value = {1, 2} FORMAT_CONTINUATION_END; }

template <auto Place, Concept Body = void>
struct ConstrainedRequest {};

template <Concept T = int*>
struct ConstrainedPointer {};

template <ns::Concept<double> T = std::vector<int>>
struct ConstrainedQualified {};

template <Concept = void>
struct UnnamedConstrained {};

template <typename T = void, int N = 1, auto Value = 2>
struct OrdinaryDefaults {};

struct Converter {
    using Number = int;

    operator int() const;
    operator std::string() const;
    operator std::vector<int>() const;
    int Integer() const { return operator int(); }
    std::string Text() const { return operator std::string(); }
    std::vector<int> Values() const { return operator std::vector<int>(); }
    int Alias() const { return operator Number(); }
    int Deduced() const { return operator decltype(0)(); }
    void Explicit(Converter& object) const {
        (void)this->operator int();
        (void)object.operator std::string();
        (void)Converter::operator int();
        (void)(operator int)();
        (void)(this->operator int)();
        (void)(object.operator std::string)();
        (void)&Converter::operator int;
    }
};

Converter::operator int() const { return 1; }

template <class T>
struct DependentConverter {
    operator typename T::Value() const;
    typename T::Value Convert() const { return operator typename T::Value(); }
};

namespace types {

template <class T>
using optional = std::optional<T>;

}

template <class T>
constexpr bool kOptional = false;

template <class T>
using ValueType = T;

class Constrained {
public:
    template <
        typename A,
        typename B,
        typename C,
        typename D,
        typename E,
        typename = std::enable_if_t<
            std::is_assignable<types::optional<bool>&, std::decay_t<A>>::value && (
                    !kOptional<types::optional<bool>> ||
                    std::is_assignable<ValueType<types::optional<bool>>&, ValueType<std::decay_t<B>>>::value
                ) &&
                std::is_assignable<types::optional<std::string>&, std::decay_t<C>>::value && (
                    !kOptional<types::optional<std::string>> ||
                    std::is_assignable<ValueType<types::optional<std::string>>&, ValueType<std::decay_t<D>>>::value
                ) &&
                (
                    !kOptional<types::optional<bool>> ||
                    std::is_assignable<ValueType<types::optional<bool>>&, ValueType<std::decay_t<E>>>::value
                ),
            void
        >
    >
    explicit Constrained();
};

void RawStatementPrefixes() {
    if (ready) {
        FORMAT_STATEMENT_PREFIX_RAW(omp parallel reduction(+:sum)) for (int i = 0; i < count; ++i) {
            Sum(i);
        }
    } else {
        Skip();
    }
    FORMAT_STATEMENT_PREFIX_RAW(omp atomic) ++counter;
    FORMAT_STATEMENT_PREFIX_RAW {
        Process();
    }
    FORMAT_STATEMENT_PREFIX_RAW(omp parallel) FORMAT_STATEMENT_PREFIX_RAW(omp single) {
        Process();
    }
    FORMAT_STATEMENT_PREFIX_RAW(omp parallel private(value) reduction(max:result)) {
        Process();
    }
}
#define RAW_PREFIX_BODY()                                                   \
    if (ready) FORMAT_STATEMENT_PREFIX_RAW(omp parallel reduction(+:sum)) { \
        Process();                                                          \
    } else Skip()

void PrefixedSuffixBodies() {
    if (ready) {
        FORMAT_UNKNOWN_SCOPE(value) {
            Run();
        } FORMAT_SUFFIX_END
    } else {
        Skip();
    }
    if (ready) {
        FORMAT_STATEMENT_PREFIX_LOOP(items) FORMAT_STATEMENT_PREFIX_TRY {
            Run();
        } FORMAT_SUFFIX_CATCH()
    } else {
        Skip();
    }
    if (ready) {
        FORMAT_STATEMENT_PREFIX_TRY {
            Run();
        } FORMAT_SUFFIX_CATCH()
    } else {
        FORMAT_STATEMENT_PREFIX_TRY {
            Skip();
        } FORMAT_SUFFIX_CATCH();
    }
    for (auto item : items) {
        FORMAT_STATEMENT_PREFIX_TRY {
            Run(item);
        } FORMAT_SUFFIX_CATCH();
    }
    FORMAT_STATEMENT_PREFIX_TRY {
        Run();
    } FORMAT_SUFFIX_CATCH() FORMAT_SUFFIX_END;
}

bool ResetFlags(bool* flags) {
    flags[0] =
        flags[1] =
        flags[2] =
        flags[3] =
        flags[4] =
        flags[5] =
        flags[6] =
        flags[7] =
        flags[8] =
        flags[9] =
        flags[10] =
        flags[11] =
        flags[12] =
        flags[13] =
        flags[14] =
        flags[15] =
        flags[16] =
        flags[17] =
        flags[18] =
        flags[19] =
        flags[20] =
        flags[21] =
        flags[22] =
        flags[23] =
        flags[24] =
        flags[25] =
        flags[26] =
        flags[27] =
        flags[28] =
        flags[29] = false;
    return flags[0];
}

// Managed C++ reference declarators.
void f(Object^ handle, Object% tracking, int&& moved, int* pointer) {}

// Directive keyword whitespace.
#if FOO
int value;
#else
int other;
#endif

// Trailing commas in enums and compact initializers.
enum E {
    A,
    B
};

enum F {
    C,
    D,
};

int values[] = {1, 2};

void f() { Use({1, 2}); }

auto long_values = Values{
    firstValueWithAnExtremelyLongNameForTrailingCommaNormalization,
    secondValueWithAnExtremelyLongNameForTrailingCommaNormalization
};

// Atomic directives do not introduce groups.
#define VALUE 1
int value;
#undef VALUE
#line 200
int remapped;

// Atomic directives preserve source groups.
int before;  // attached to previous item
#pragma first
// attached to the next pragma
#pragma second

// attached to the definition
#define VALUE 1
#undef VALUE
#undef OTHER
#define OTHER 2

int after;

// Atomic directives stay attached to their context.
void f() {
#pragma omp parallel for
    for (int index = 0; index < 4; ++index) {
        use(index);
    }
#define VALUE 1
    int value;
#undef VALUE
}

#line 200
int remapped;
#if FLAG
#pragma second
int other;
#undef OTHER
#endif
#undef AFTER_CONDITIONAL

// Win32 boolean spellings.
int false_value = FALSE;
int true_value = TRUE;
bool standard_false = false;
bool standard_true = true;

// Arrow chains after macro calls.
BENCHMARK(Foo)->Args({1, 2});

// Empty braced values before a ternary colon.
auto snapshot = preferred ? TreeViewportSnapshot{} : CaptureTreeViewportSnapshot();
auto text = empty ? std::string{} : value;

// Compact initializers within split expressions.
const auto matchesDrag = [&](const LayoutEditOverlayOwner& owner) {
    return owner.childIndex == drag.currentIndex && MatchesLayoutContainerEditKey(
        LayoutContainerEditKey{owner.key.editCardId, owner.key.nodePath},
        LayoutContainerEditKey{drag.key.editCardId, drag.key.nodePath}
    );
};

bool hits() {
    return MatchesRegionHit(regions, region, RenderPoint{x, y}) &&
        MatchesRegionHit(regions, region, RenderPoint{x + 3, y});
}

// Braces around control bodies.
void f(int* values, int count) {
    if (count) {
        values[0] += 1;
    } else {
        values[0] = 0;
    }
    if (count == 0) {
        values[0] = 0;
    } else if (count == 1) {
        values[0] = 1;
    } else {
        values[0] = 2;
    }
    while (count) {
        --count;
    }
    for (int i = 0; i < count; ++i) {
        values[i] += i;
    }
    do {
        ++count;
    } while (count < 10);
    if (count) {
        return;
    } else if (count) {
        return;
    }
}

// Lambda arguments and split function parameters.
struct IncludeGroup {
    int priority;
};

void SortIncludeGroups(std::vector<IncludeGroup>& groups) {
    std::sort(groups.begin(), groups.end(), [](const IncludeGroup& left, const IncludeGroup& right) {
        return left.priority < right.priority;
    });
}

std::set<std::string> RequireSuffixGroup(
    const std::map<std::string, std::set<std::string>>& suffixGroups,
    std::string_view configPath,
    std::string_view groupName
) {
    return {};
}

void TernaryMultilineEdges() {
    if (enabled) {
        for (auto candidate : candidates) {
            const int rank = !preferredName.empty() && EqualsInsensitive(candidateName, preferredName) ? 3 : (
                !preferredName.empty() && (
                    ContainsInsensitive(candidateName, preferredName) ||
                    ContainsInsensitive(preferredName, candidateName)
                ) ? 2 : 1
            );
        }
    }
    const std::string sectionName = key.editCardId.empty() && !config.display.layout.empty()
        ? FormatText("layout.%s", config.display.layout.c_str())
        : key.editCardId.empty()
            ? "layout"
            : FormatText("card.%s", key.editCardId.c_str());
}

// GNU conditional expressions with an omitted middle operand.
const char* UserAgent(const char* supplied) { return supplied ?: "unknown"; }

auto omittedSpaced = preferred ?: fallback;
auto omittedChain = first ?: second ?: third;
auto omittedMixed = first ? second : third ?: fourth;
auto omittedAlternative = first ?: second ? third : fourth;
auto omittedConsequence = ready ? first ?: second : fallback;
auto omittedGrouped = (first ?: second) ?: third;
auto omittedComment = first ? /* omitted */ : fallback;

void OmittedMiddleContexts() {
    Consume(first ?: second, (third ?: fourth));
    if (first ?: second) {
        Use();
    }
    value = first ?: second;
}

constexpr int omittedConstant = 0 ?: 42;

using OmittedArgument = Value<(0 ?: 42)>;

auto omittedCoroutine() { co_return (co_await GetValue()) ?: DefaultValue(); }
#define GNU_DEFAULT(value, fallback) ((value) ?: (fallback))

// Blank lines preceding commas in colon-prefixed lists.
DefaultGroups::DefaultGroups() :
    First(1),
    Second(2),

    Third(3),

    Fourth(4) {}

struct DefaultGroupedBases :
    First,
    Second,

    Third,

    Fourth {};
