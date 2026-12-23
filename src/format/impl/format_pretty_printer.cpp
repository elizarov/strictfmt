#include "format/impl/format_pretty_printer.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <unordered_set>
#include <vector>

#include "format/impl/format_break_model_builder.h"
#include "format/impl/format_layout_lowerer.h"
#include "format/impl/format_layout_writer.h"
#include "format/impl/format_break_model_dump.h"
#include "format/impl/format_break_model_inline_helpers.h"
#include "format/impl/format_break_solver.h"
#include "format/impl/format_include_sort.h"
#include "format/impl/format_declaration_layout.h"
#include "format/impl/format_raw_macro.h"
#include "format/impl/format_preprocessor_text.h"
#include "format/impl/format_print_token_builder.h"
#include "format/impl/format_spacing.h"
#include "format/impl/format_output.h"
#include "format/impl/format_list_continuation.h"
#include "format/impl/format_syntax_helpers.h"
#include "format/impl/format_chain_continuation.h"
#include "format/impl/format_layout_tree.h"
#include "tools/tools_common.h"
#include "util/utf8.h"

namespace {

enum class BraceRole {
    Compact,
    Block,
    Enum,
    NamespaceLike,
    CaseBlock,
};

struct BraceFrame {
    BraceRole role = BraceRole::Compact;
    int parenDepth = 0;
    int indentRestore = 0;
    int closeIndent = 0;
};

struct CaseBodyFrame {
    int switchDepth = 0;
    const SyntaxNode* macroDefinition = nullptr;
};

bool BreakModelHasLayoutChoice(const FormatBreakModel& model) {
    // Token and sequence nodes have exactly one layout. Emitting them with the default compact solution is the same
    // as running the solver, while a dump still runs it so the diagnostic model remains complete. The builder sets
    // this summary monotonically for every created node, making it equivalent to scanning the completed model.
    return model.hasLayoutChoice;
}

BraceRole RoleForBraceParent(SyntaxNodeKind parentKind) {
    switch (parentKind) {
        case SyntaxNodeKind::CompoundStatement:
        case SyntaxNodeKind::BlockScopeClose:
        case SyntaxNodeKind::IfTransitionHeader:
        case SyntaxNodeKind::ElseTransitionHeader:
        case SyntaxNodeKind::FieldDeclarationList:
        case SyntaxNodeKind::DeclarationList:
        case SyntaxNodeKind::RequirementSeq:
            return BraceRole::Block;
        case SyntaxNodeKind::EnumeratorList:
            return BraceRole::Enum;
        default:
            return BraceRole::Compact;
    }
}

bool IsNamespaceDefinitionDeclarationList(const PrintToken& token) {
    return token.parentKind == SyntaxNodeKind::DeclarationList &&
        token.grandParentKind == SyntaxNodeKind::NamespaceDefinition;
}

bool IsLinkageSpecificationDeclarationList(const PrintToken& token) {
    return token.parentKind == SyntaxNodeKind::DeclarationList &&
        token.grandParentKind == SyntaxNodeKind::LinkageSpecification;
}

bool IsNamespaceLikeBrace(const PrintToken& token) {
    return token.parentKind == SyntaxNodeKind::LinkageSpecification ||
        token.parentKind == SyntaxNodeKind::GroupingScopeClose ||
        IsNamespaceDefinitionDeclarationList(token) ||
        IsLinkageSpecificationDeclarationList(token);
}

SyntaxNodeKind ConditionalDirectiveOwnerKind(const PrintToken& token) {
    if (token.kind != PrintTokenKind::Preprocessor) {
        return SyntaxNodeKind::Unknown;
    }
    const SyntaxNode* owner = token.node;
    while (owner != nullptr && SyntaxNodeHasClass(*owner, SyntaxNodeClass::ConditionalBranchSeparatorDirective)) {
        owner = owner->parent;
    }
    return owner == nullptr ? SyntaxNodeKind::Unknown : owner->kind;
}

bool EndsGroupingOpenBranch(const PrintToken& token) {
    return ConditionalDirectiveOwnerKind(token) == SyntaxNodeKind::PreprocGroupingOpen &&
        PrintTokenSyntaxHasClass(token, SyntaxNodeClass::ConditionalBranchSeparatorDirective);
}

bool StartsGroupingCloseBranch(const PrintToken& token) {
    return ConditionalDirectiveOwnerKind(token) == SyntaxNodeKind::PreprocGroupingClose &&
        !PrintTokenSyntaxHasClass(token, SyntaxNodeClass::EndifDirective);
}

BraceRole RoleForBrace(const PrintToken& token) {
    if (
        token.inCompactSingleStatementBody &&
        token.parentKind == SyntaxNodeKind::CompoundStatement &&
        token.grandParentKind != SyntaxNodeKind::FunctionDefinition
    ) {
        return BraceRole::Compact;
    }
    if (IsNamespaceLikeBrace(token)) {
        return BraceRole::NamespaceLike;
    }
    return RoleForBraceParent(token.parentKind);
}

bool IsCompactSingleStatementFunctionBodyBrace(const PrintToken& token) {
    return token.inCompactSingleStatementBody &&
        token.parentKind == SyntaxNodeKind::CompoundStatement &&
        token.grandParentKind == SyntaxNodeKind::FunctionDefinition;
}

bool IsDeclarationModifierPreprocessorToken(const PrintToken& token) {
    return token.node != nullptr &&
        (token.node->classes & static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationModifierPreprocessor)) != 0;
}

bool IsConditionalRhsPreprocessorToken(const PrintToken& token) {
    const SyntaxNode* owner = token.node;
    while (owner != nullptr && SyntaxNodeHasClass(*owner, SyntaxNodeClass::ConditionalBranchSeparatorDirective)) {
        owner = owner->parent;
    }
    return owner != nullptr && SyntaxNodeHasClass(*owner, SyntaxNodeClass::ConditionalRhsPreprocessor);
}

bool HasDirectDelimiterPair(const SyntaxNode& node, SyntaxNodeKind openKind) {
    return HasDirectKnownChild(node, openKind) && HasDirectKnownChild(node, MatchingListCloseToken(openKind));
}

bool HasDirectListPrefix(const SyntaxNode& node) { return HasDirectKnownChild(node, SyntaxNodeKind::Colon); }

bool IsSeparatedListContainer(const SyntaxNode& node) {
    if (HasDirectKnownChild(node, SyntaxNodeKind::Comma)) {
        return HasDirectListDelimiterPair(node) || HasDirectListPrefix(node);
    }
    return
        HasDirectKnownChild(node, SyntaxNodeKind::Semicolon) && HasDirectDelimiterPair(node, SyntaxNodeKind::LeftParen);
}

bool HasSeparatedListAncestor(const SyntaxNode* node) {
    for (
        const SyntaxNode* cursor = node == nullptr ? nullptr : node->parent;
        cursor != nullptr;
        cursor = cursor->parent
    ) {
        if (SyntaxNodeHasClass(*cursor, SyntaxNodeClass::SemanticDelimitedParent) || IsSeparatedListContainer(*cursor))
        {
            return true;
        }
        // A block owns its statement separators; an outer list must not capture its comments.
        if (SyntaxNodeHasClass(*cursor, SyntaxNodeClass::CompoundBlock)) {
            return false;
        }
    }
    return false;
}

bool IsFormatterOwnedValue(const SyntaxNode& node) {
    if (
        node.kind == SyntaxNodeKind::ConditionalExpression ||
        SyntaxNodeHasClass(node, SyntaxNodeClass::KeywordOwnedValue)
    ) {
        return true;
    }
    return std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
        return child != nullptr && (
            SyntaxNodeHasClass(*child, SyntaxNodeClass::BinaryOperator) ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::AssignmentOperator) ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::MemberOperator)
        );
    });
}

bool KeepsStructuralCommentInBreakModel(const PrintToken& token) {
    if (!IsCommentToken(token.kind)) {
        return false;
    }
    return HasSeparatedListAncestor(token.node) ||
        (token.node != nullptr && token.node->parent != nullptr && IsFormatterOwnedValue(*token.node->parent));
}

class LayoutPlanner final {
public:
    LayoutPlanner(
        const FormatterConfig& config,
        std::string_view sourcePath,
        FormatModelTextStats* stats,
        FormatBreakModelDumpWriter* breakModelDump = nullptr
    ) :
        config_(config),
        sourcePath_(sourcePath),
        stats_(stats),
        breakModelDump_(breakModelDump),
        indentWidth_(std::max(1, config.indentWidth)),
        tabWidth_(std::max(1, config.tabWidth)),
        output_(indentWidth_, config.columnLimit, config.spacesBeforeTrailingComments) {}

    std::unique_ptr<const FormatLayoutTree> Plan(
        const std::vector<PrintToken>& tokens, size_t sourceSize, std::span<const SyntaxNode> syntaxNodes
    ) {
        activeTokens_ = &tokens;
        layoutTree_ = std::make_unique<FormatLayoutTree>(tokens, syntaxNodes, &config_);
        declarationLayout_ = std::make_unique<FormatDeclarationLayout>(tokens);
        output_.SetTokenCount(tokens.size());
        output_.Reserve(std::max(tokens.size() * 8, sourceSize));
        pendingTokens_.reserve(64);
        const PrintToken* previous = nullptr;
        size_t nextIndex = 0;
        for (size_t index = 0; index < tokens.size(); ++index) {
            currentTokenIndex_ = index;
            nextIndex = std::max(nextIndex, index + 1);
            while (nextIndex < tokens.size() && IsStructuralTriviaToken(tokens[nextIndex])) {
                ++nextIndex;
            }
            const PrintToken* rawPrevious = index == 0 ? nullptr : &tokens[index - 1];
            const PrintToken* next = nextIndex < tokens.size() ? &tokens[nextIndex] : nullptr;
            const PrintToken* rawNext = RawNextToken(tokens, index);
            auto tokenScope = output_.TokenScope(tokens[index], layoutTree_->FindOwner(tokens[index].node));
            if (tokens[index].closesClassScopeBefore) {
                CloseMacroClassScope(tokens[index]);
            }
            PrintOne(tokens[index], previous, rawPrevious, next, rawNext);
            if (tokens[index].opensClassScopeAfter) {
                OpenMacroClassScope(tokens[index], rawNext);
            }
            if (tokens[index].endsClassScopeAfter && !StartsItemSuffix(next) && (
                rawNext == nullptr ||
                (rawNext->kind != PrintTokenKind::TrailingComment && rawNext->syntaxKind != SyntaxNodeKind::Semicolon)
            )) {
                FlushLine(PrintTokenContinuesMacroLine(tokens[index], rawNext));
            }
            if (!IsStructuralTriviaToken(tokens[index])) {
                previous = &tokens[index];
            }
        }
        activeTokens_ = nullptr;
        FlushPendingTokens();
        auto program = output_.Finish();
        declarationLayout_->Resolve(*layoutTree_, program);
        layoutTree_->Complete(std::move(program));
        return std::move(layoutTree_);
    }

private:
    const FormatterConfig& config_;
    std::string_view sourcePath_;
    FormatModelTextStats* stats_ = nullptr;
    FormatBreakModelDumpWriter* breakModelDump_ = nullptr;
    int indentWidth_ = 4;
    int tabWidth_ = 4;
    FormatLayoutProgramBuilder output_;
    std::unique_ptr<FormatLayoutTree> layoutTree_;
    std::vector<PrintToken> pendingTokens_;
    std::unique_ptr<FormatDeclarationLayout> declarationLayout_;
    bool pendingSourceBlankLine_ = false;
    bool pendingNamespaceSeparator_ = false;
    int indentLevel_ = 0;
    bool firstIncludeRun_ = true;
    const std::vector<PrintToken>* activeTokens_ = nullptr;
    size_t currentTokenIndex_ = 0;
    std::vector<BraceRole> compactRightBraceRoles_;
    int switchDepth_ = 0;
    int parenDepth_ = 0;
    int bracketDepth_ = 0;
    std::vector<BraceFrame> braceStack_;
    std::vector<CaseBodyFrame> activeCaseBodies_;

    struct ConditionalBlockIndent {
        const SyntaxNode* body = nullptr;
        int indent = 0;
    };

    std::vector<ConditionalBlockIndent> conditionalBlockIndents_;

    struct ConditionalScopeState {
        const SyntaxNode* owner = nullptr;
        int indent = 0;
        int switchDepth = 0;
        std::vector<BraceFrame> braces;
        std::vector<CaseBodyFrame> cases;
        std::vector<ConditionalBlockIndent> conditionalBlocks;
    };

    std::vector<ConditionalScopeState> conditionalScopeStates_;
    std::optional<int> pendingIndentRestoreAfterFlush_;
    std::optional<int> macroContinuationResumeIndent_;
    int macroDefinitionResumeIndent_ = 0;
    std::unordered_set<std::uint32_t> prebufferedTokenSourceIndices_;

    static const PrintToken* RawNextToken(const std::vector<PrintToken>& tokens, size_t index) {
        return index + 1 < tokens.size() ? &tokens[index + 1] : nullptr;
    }

    void BufferFollowingAttachedComments(bool trailingOnly = false) {
        if (activeTokens_ == nullptr) {
            return;
        }
        size_t end = currentTokenIndex_ + 1;
        bool trailing = false;
        while (end < activeTokens_->size()) {
            const PrintToken& candidate = (*activeTokens_)[end];
            if (candidate.kind == PrintTokenKind::TrailingComment) {
                trailing = true;
                ++end;
                break;
            }
            if (
                candidate.kind != PrintTokenKind::Text ||
                candidate.node == nullptr ||
                !SyntaxNodeHasClass(*candidate.node, SyntaxNodeClass::Comment)
            ) {
                break;
            }
            ++end;
        }
        if (trailingOnly && !trailing) {
            return;
        }
        for (size_t index = currentTokenIndex_ + 1; index < end; ++index) {
            const PrintToken& candidate = (*activeTokens_)[index];
            BufferToken(candidate);
            prebufferedTokenSourceIndices_.insert(candidate.sourceIndex);
        }
    }

    bool IsMandatoryBlockOpen(size_t index) const {
        if (activeTokens_ == nullptr || index >= activeTokens_->size()) {
            return false;
        }
        const PrintToken& token = (*activeTokens_)[index];
        if (token.kind != PrintTokenKind::Known || token.syntaxKind != SyntaxNodeKind::LeftBrace) {
            return false;
        }
        if (PrintTokenIsConditionalBlockOpeningBrace(token)) {
            return true;
        }
        if (RoleForBrace(token) == BraceRole::Compact || IsCompactSingleStatementFunctionBodyBrace(token)) {
            return false;
        }
        const PrintToken* next = index + 1 < activeTokens_->size() ? &(*activeTokens_)[index + 1] : nullptr;
        return !config_.compactFunctionBodies ||
            !(next != nullptr && next->kind == PrintTokenKind::Known && next->syntaxKind == SyntaxNodeKind::RightBrace);
    }

    static bool ContinuesBlockExpression(const PrintToken& token, const PrintToken& next) {
        if (token.node == nullptr || next.node == nullptr || token.node->parent == nullptr) {
            return false;
        }
        const SyntaxNode* blockExpression = token.node->parent->parent;
        if (blockExpression == nullptr || !SyntaxNodeHasClass(*blockExpression, SyntaxNodeClass::Expression)) {
            return false;
        }
        if (PrintTokenSyntaxPathContains(next, blockExpression)) {
            return true;
        }

        for (const SyntaxNode* ancestor = blockExpression->parent; ancestor != nullptr; ancestor = ancestor->parent) {
            if (PrintTokenSyntaxPathContains(next, ancestor)) {
                if (SyntaxNodeHasClass(*ancestor, SyntaxNodeClass::Expression)) {
                    return true;
                }
                break;
            }
        }

        const SyntaxNode* continuation =
            SyntaxNodeHasClass(*next.node, SyntaxNodeClass::SemanticDelimitedParent) ? next.node : next.node->parent;
        if (continuation == nullptr || !SyntaxNodeHasClass(*continuation, SyntaxNodeClass::SemanticDelimitedParent)) {
            return false;
        }

        // Call and subscript expression wrappers are flattened. Their semantic list
        // remains a following sibling of the expression being invoked or indexed.
        if (
            (continuation == next.node || PrintTokenSyntaxHasClass(next, SyntaxNodeClass::OpeningDelimiter)) &&
            continuation->parent == blockExpression->parent
        ) {
            return true;
        }
        return false;
    }

    static bool AttachesToFollowingBlockKeyword(const PrintToken& token, const PrintToken& next) {
        if (next.kind != PrintTokenKind::Known) {
            return false;
        }
        if (
            PrintTokenSyntaxHasClass(next, SyntaxNodeClass::AttachAfterBlockKeyword) &&
            next.syntaxKind != SyntaxNodeKind::KeywordWhile
        ) {
            return true;
        }
        return next.syntaxKind == SyntaxNodeKind::KeywordWhile &&
            (next.parentKind == SyntaxNodeKind::DoStatement || next.parentKind == SyntaxNodeKind::ControlContinuation);
    }

    static bool ClosesDeclaredTypeBody(const PrintToken& token) {
        return IsDeclaredTypeBody(token.parentKind, token.grandParentKind);
    }

    static bool StartsItemSuffix(const PrintToken* token) {
        return token != nullptr &&
            token->parentKind == SyntaxNodeKind::ItemSuffixMacro &&
            token->syntaxKind == SyntaxNodeKind::Identifier;
    }

    static bool ShouldAttachAfterBlockClose(const PrintToken& token, const PrintToken* next) {
        if (next == nullptr) {
            return false;
        }
        if (StartsItemSuffix(next) || ContinuesBlockExpression(token, *next) || ClosesContainingDelimiter(token, *next))
        {
            return true;
        }
        if (next->kind == PrintTokenKind::Known && (
            next->syntaxKind == SyntaxNodeKind::Semicolon ||
            next->syntaxKind == SyntaxNodeKind::Comma ||
            AttachesToFollowingBlockKeyword(token, *next)
        )) {
            return true;
        }
        return ClosesDeclaredTypeBody(token);
    }

    static bool ClosesContainingDelimiter(const PrintToken& token, const PrintToken& next) {
        if (token.node == nullptr || next.node == nullptr || next.node->parent == nullptr) {
            return false;
        }
        const SyntaxNode* container = next.node->parent;
        if (SyntaxNodeHasClass(*container, SyntaxNodeClass::CompoundBlock)) {
            return false;
        }
        return PrintTokenSyntaxPathContains(token, container) &&
            DirectMatchingClosingDelimiterChild(*container, DirectOpeningDelimiterChild(*container)) == next.node;
    }

    static const SyntaxNode* NearestAncestor(const PrintToken& token, SyntaxNodeKind kind) {
        for (const SyntaxNode* cursor = token.node; cursor != nullptr; cursor = cursor->parent) {
            if (cursor->kind == kind) {
                return cursor;
            }
        }
        return nullptr;
    }

    static bool IsStatementItemContainer(SyntaxNodeKind kind) {
        switch (kind) {
            case SyntaxNodeKind::TranslationUnit:
            case SyntaxNodeKind::DeclarationList:
            case SyntaxNodeKind::FieldDeclarationList:
            case SyntaxNodeKind::CompoundStatement:
            case SyntaxNodeKind::BlockScopeClose:
            case SyntaxNodeKind::PreprocBlockClose:
            case SyntaxNodeKind::PreprocBlockTransition:
            case SyntaxNodeKind::CaseStatement:
            case SyntaxNodeKind::MacroConditionalStatement:
            case SyntaxNodeKind::PreprocIf:
            case SyntaxNodeKind::PreprocIfdef:
            case SyntaxNodeKind::PreprocElse:
            case SyntaxNodeKind::PreprocElif:
                return true;
            default:
                return false;
        }
    }

    static bool IsStatementPositionMacroCallItem(const SyntaxNode& node) {
        if (node.kind != SyntaxNodeKind::MacroCallItem) {
            return false;
        }
        const SyntaxNode* parent = node.parent;
        while (parent != nullptr && parent->kind == SyntaxNodeKind::MacroCallItem) {
            parent = parent->parent;
        }
        return parent != nullptr && IsStatementItemContainer(parent->kind);
    }

    static bool ClosesStatementPositionMacroCallItem(const PrintToken& token) {
        if (
            token.kind != PrintTokenKind::Known ||
            token.syntaxKind != SyntaxNodeKind::RightParen ||
            token.node == nullptr
        ) {
            return false;
        }
        const SyntaxNode* arguments = token.node->parent;
        if (arguments == nullptr || arguments->kind != SyntaxNodeKind::ArgumentList) {
            return false;
        }
        const SyntaxNode* macroCall = arguments->parent;
        return macroCall != nullptr && IsStatementPositionMacroCallItem(*macroCall);
    }

    static const SyntaxNode* ImmediatePreprocessorListParent(const PrintToken& token) {
        const SyntaxNode* parent = token.node == nullptr ? nullptr : token.node->parent;
        if (
            parent == nullptr ||
            !SyntaxNodeKindHasClass(parent->kind, SyntaxNodeClass::PreprocessorSplitList) ||
            (!parent->children.empty() && parent->children.front()->kind == SyntaxNodeKind::PreprocListPrefix) ||
            (parent->classes & static_cast<std::uint64_t>(SyntaxNodeClass::ContainsListPreprocessor)) == 0
        ) {
            return nullptr;
        }
        return parent;
    }

    bool NeedsBuilderLayout(const PrintToken& token) const {
        return !config_.builderChains.empty() &&
            (token.syntaxKind == SyntaxNodeKind::Dot || token.syntaxKind == SyntaxNodeKind::Arrow);
    }

    bool AppendCompactWidthToken(
        const PrintToken& token,
        int& width,
        bool& hasText,
        const PrintToken*& previous,
        bool& previousStringLike,
        bool allowFieldInitializerList = false
    ) const {
        if (token.kind != PrintTokenKind::Known && token.kind != PrintTokenKind::Text) {
            return false;
        }
        if (
            token.inMacroValue ||
            token.macroDefinition != nullptr ||
            token.inConcatenatedString ||
            NeedsBuilderLayout(token) ||
            (token.stringLike && previousStringLike) ||
            (!allowFieldInitializerList && token.inFieldInitializerList)
        ) {
            return false;
        }
        if (FormatTokenSpaceBefore(previous, token) && hasText) {
            ++width;
        }
        const int tokenWidth = FormatTokenWidth(token);
        width += tokenWidth;
        hasText = hasText || tokenWidth > 0;
        previous = &token;
        previousStringLike = token.stringLike;
        return true;
    }

    static bool IsAccessLabel(const PrintToken& token, const PrintToken* next) {
        return IsAccessKeyword(token) &&
            next != nullptr &&
            next->kind == PrintTokenKind::Known &&
            next->syntaxKind == SyntaxNodeKind::Colon;
    }

    void NewLine(bool macroContinuation = false) { output_.NewLine(macroContinuation); }
    void BlankLine(bool macroContinuation = false) { output_.BlankLine(macroContinuation); }
    void ReopenLastOutputLine() { output_.ReopenLastLine(); }
    void Write(std::string_view text) { output_.Write(text, indentLevel_); }
    void Space() { output_.Space(); }
    int CurrentColumn() const { return output_.CurrentColumn(indentLevel_); }
    int CurrentLineIndentLevel() const { return output_.CurrentLineIndentLevel(); }
    void WriteWithIndentOffset(std::string_view text, int offset) {
        const int macroOffset = output_.State().macroContinuation ? 1 : 0;
        output_.WriteAtIndent(text, indentLevel_ + offset + macroOffset);
    }

    void NewLineWithIndent(int indentLevel, bool macroContinuation = false) {
        NewLine(macroContinuation);
        output_.SetPendingIndent(std::max(0, indentLevel));
    }

    void CloseCaseBodyIndentIfNeeded(const SyntaxNode* macroDefinition) {
        if (
            !activeCaseBodies_.empty() &&
            activeCaseBodies_.back().switchDepth == switchDepth_ &&
            activeCaseBodies_.back().macroDefinition == macroDefinition
        ) {
            indentLevel_ = std::max(0, indentLevel_ - 1);
            activeCaseBodies_.pop_back();
        }
    }

    bool CanFlushPendingTokensCompact(const FormatLayoutRegionContext& context) const {
        if (pendingSourceBlankLine_ || context.continuedBodyHeader != nullptr || context.leadingSeparator.has_value()) {
            return false;
        }
        if (!context.listBoundaries.empty() || (
            context.chainPlacements != nullptr &&
            std::any_of(pendingTokens_.begin(), pendingTokens_.end(), [&](const PrintToken& token) {
                const auto layout = context.chainPlacements->Lookup(token.node);
                return layout && layout->requiredBreak;
            })
        )) {
            return false;
        }
        int width = 0;
        bool hasText = output_.State().lineHasText;
        bool previousStringLike = false;
        bool hasTemplateHeader = false;
        bool hasTemplateDeclaredEntity = false;
        const int availableWidth = config_.columnLimit - CurrentColumn();
        for (const PrintToken& token : pendingTokens_) {
            if (
                config_.colonListStyle == ColonListStyle::ForceBeforeComma &&
                token.node != nullptr &&
                token.node->parent != nullptr &&
                SyntaxNodeHasClass(*token.node->parent, SyntaxNodeClass::PrefixList)
            ) {
                return false;
            }
            if (NeedsBuilderLayout(token)) {
                return false;
            }
            if (
                const SyntaxNode* list = ImmediatePreprocessorListParent(token);
                list != nullptr && SyntaxNodeHasClass(*list, SyntaxNodeClass::PrefixList)
            ) {
                return false;
            }
            if (token.kind != PrintTokenKind::Known && token.kind != PrintTokenKind::Text) {
                return false;
            }
            if (token.containsSourceLineBreak) {
                return false;
            }
            if (PrintTokenIsSingleLineTrailingComma(token)) {
                return false;
            }
            if (token.inMacroValue || token.macroDefinition != nullptr) {
                return false;
            }
            if (token.inMacroStatementSequence || token.inMacroListExpansion) {
                return false;
            }
            if (token.inLeadingStreamOperatorChain || token.inConditionalStreamOperatorChain) {
                return false;
            }
            if (token.inTemplateDeclaration && !token.inTemplateDeclarationBlock) {
                hasTemplateHeader = hasTemplateHeader || token.inTemplateDeclarationHeader;
                hasTemplateDeclaredEntity = hasTemplateDeclaredEntity || !token.inTemplateDeclarationHeader;
                if (hasTemplateHeader && hasTemplateDeclaredEntity) {
                    return false;
                }
            }
            if (token.inConcatenatedString || (token.stringLike && previousStringLike)) {
                return false;
            }
            if (token.spaceBefore && hasText) {
                ++width;
            }
            const int tokenWidth = FormatTokenWidth(token);
            width += tokenWidth;
            // Remaining tokens cannot reduce the width already accumulated.
            if (width > availableWidth) {
                return false;
            }
            hasText = hasText || tokenWidth > 0;
            previousStringLike = token.stringLike;
        }
        if (hasTemplateHeader && (
            pendingTokens_.empty() ||
            pendingTokens_.back().syntaxKind != SyntaxNodeKind::Greater ||
            pendingTokens_.back().parentKind != SyntaxNodeKind::TemplateParameterList
        )) {
            return false;
        }
        return width <= availableWidth;
    }

    void FlushPendingTokensCompact() {
        for (const PrintToken& token : pendingTokens_) {
            if (token.spaceBefore && !output_.State().atLineStart) {
                Space();
            }
            auto tokenScope = output_.TokenScope(token, layoutTree_->FindOwner(token.node));
            Write(FormatTokenText(token));
        }
        pendingTokens_.clear();
    }

    void BufferToken(const PrintToken& token, const PrintToken* previous = nullptr) {
        if (!pendingTokens_.empty()) {
            previous = &pendingTokens_.back();
        }
        const bool spaceBefore = FormatTokenSpaceBefore(previous, token);
        PrintToken buffered = token;
        buffered.spaceBefore = spaceBefore;
        buffered.spaceBeforeKnown = true;
        pendingTokens_.push_back(buffered);
    }

    FormatLayoutWriter MakeLayoutWriter(bool macroContinuation = false) {
        return FormatLayoutWriter(output_, *layoutTree_, {
            .sourceTokens = activeTokens_ == nullptr ? std::span<const PrintToken>{} : *activeTokens_,
            .structuralIndent = indentLevel_,
            .indentWidth = indentWidth_,
            .macroContinuation = macroContinuation,
        });
    }

    void ConstrainLeadingSeparator(FormatLayoutRegionContext& context) {
        if (output_.State().atLineStart) {
            const auto first = std::find_if(pendingTokens_.begin(), pendingTokens_.end(), [](const PrintToken& token) {
                return !IsCommentToken(token.kind) && token.kind != PrintTokenKind::BlankLine;
            });
            if (first != pendingTokens_.end()) {
                std::optional<int> continuationIndent = layoutTree_->Chains().ContinuationIndent(*first);
                const SyntaxNode* prefixList =
                    first->node == nullptr ? nullptr : ParentOutsideConditionalPreprocessor(*first->node);
                const bool leadingPrefix = layoutTree_->Lists().UsesLeadingSeparators(prefixList);
                if (leadingPrefix && first->syntaxKind == SyntaxNodeKind::Colon) {
                    const int itemIndent =
                        layoutTree_->Lists().SelectedItemIndent(prefixList).value_or(indentLevel_ + 1);
                    continuationIndent.reset();
                    context.leadingSeparator = FormatLayoutLeadingSeparator{first->node, itemIndent};
                    output_.SetPendingIndent(itemIndent - 1);
                }
                if (first->syntaxKind == SyntaxNodeKind::Comma) {
                    std::optional<int> listIndent = layoutTree_->Lists().PreprocessorIndent(*first);
                    if (leadingPrefix) {
                        listIndent = layoutTree_->Lists().SelectedItemIndent(prefixList).value_or(indentLevel_ + 1);
                    }
                    if (!listIndent && ImmediatePreprocessorListParent(*first) != nullptr) {
                        listIndent = output_.State().pendingIndentLevel.value_or(indentLevel_ + 1);
                    }
                    if (listIndent) {
                        continuationIndent = listIndent;
                    } else if (!continuationIndent) {
                        continuationIndent = output_.State().pendingIndentLevel.value_or(indentLevel_) + 1;
                    }
                }
                if (
                    first->syntaxKind == SyntaxNodeKind::Arrow &&
                    first->parentKind == SyntaxNodeKind::TrailingReturnType
                ) {
                    continuationIndent = indentLevel_ + 1;
                }
                if (
                    !continuationIndent &&
                    PrintTokenSyntaxHasClass(*first, SyntaxNodeClass::UnaryOperator) &&
                    first->node != nullptr &&
                    first->node->parent != nullptr &&
                    first->node->parent->children.front() != first->node &&
                    first->node->parent->children.back() == first->node
                ) {
                    continuationIndent = output_.State().pendingIndentLevel.value_or(indentLevel_) + 1;
                }
                if (continuationIndent) {
                    const auto placement = layoutTree_->Chains().Lookup(first->node);
                    if (!placement || placement->requiredBreak) {
                        context.leadingSeparator = FormatLayoutLeadingSeparator{first->node, *continuationIndent};
                    }
                    output_.SetPendingIndent(*continuationIndent);
                }
            }
        }
    }

    void FlushPendingTokens(const FormatLayoutRegionContext& context = {}, bool continuesMacroLine = false) {
        if (pendingTokens_.empty()) {
            return;
        }
        FormatLayoutRegionContext effectiveContext = context;
        layoutTree_->ConstrainBodyHeader(effectiveContext, pendingTokens_);
        if (
            effectiveContext.continuedBodyHeader != nullptr &&
            output_.State().atLineStart &&
            pendingTokens_.front().node != nullptr &&
            pendingTokens_.front().node->parent == effectiveContext.continuedBodyHeader
        ) {
            // The header ended before this segment; its continuation indentation must not indent the body opener.
            output_.SetPendingIndent(effectiveContext.continuedBodyHeaderOwnerIndent);
        }
        layoutTree_->Chains().Constrain(effectiveContext);
        ConstrainLeadingSeparator(effectiveContext);
        if (breakModelDump_ == nullptr && CanFlushPendingTokensCompact(effectiveContext)) {
            FlushPendingTokensCompact();
            if (pendingIndentRestoreAfterFlush_) {
                indentLevel_ = *pendingIndentRestoreAfterFlush_;
                pendingIndentRestoreAfterFlush_.reset();
            }
            return;
        }
        const auto modelStart =
            stats_ == nullptr ? std::chrono::steady_clock::time_point{} : std::chrono::steady_clock::now();
        effectiveContext.forceSplitStreamChain = effectiveContext.forceSplitStreamChain ||
            std::any_of(pendingTokens_.begin(), pendingTokens_.end(), [](const PrintToken& token) {
                return token.inConditionalStreamOperatorChain;
            });
        const bool emittingMacroDefinition =
            std::any_of(pendingTokens_.begin(), pendingTokens_.end(), [](const PrintToken& token) {
                return token.macroDefinition != nullptr;
            });
        if (emittingMacroDefinition && pendingTokens_.front().inMacroValue && output_.State().atLineStart) {
            output_.SetPendingIndent(std::max(output_.State().pendingIndentLevel.value_or(0), indentLevel_ + 1));
        }
        const int baseIndentLevel = output_.State().pendingIndentLevel.value_or(indentLevel_);
        const int startColumn = CurrentColumn();
        const int breakLineSuffixWidth = emittingMacroDefinition ? 2 : 0;
        const int finalLineSuffixWidth = continuesMacroLine ? 2 : 0;
        FormatLayoutRegion* region = &layoutTree_->AddRegion(pendingTokens_, effectiveContext);
        if (stats_ != nullptr) {
            stats_->breakModel += std::chrono::steady_clock::now() - modelStart;
        }
        const FormatBreakModel& effectiveModel = region->model;
        const FormatBreakSolution* effectiveSolution = &region->solution;
        if (breakModelDump_ != nullptr || BreakModelHasLayoutChoice(effectiveModel)) {
            const auto solveStart =
                stats_ == nullptr ? std::chrono::steady_clock::time_point{} : std::chrono::steady_clock::now();
            region->solution = SolveFormatBreaks(
                config_,
                effectiveModel,
                startColumn,
                baseIndentLevel,
                indentWidth_,
                breakLineSuffixWidth,
                finalLineSuffixWidth
            );
            if (stats_ != nullptr) {
                stats_->solve += std::chrono::steady_clock::now() - solveStart;
            }
        }
        if (breakModelDump_ != nullptr) {
            breakModelDump_->WriteSegment(
                pendingTokens_,
                effectiveModel,
                *effectiveSolution,
                startColumn,
                baseIndentLevel,
                breakLineSuffixWidth,
                finalLineSuffixWidth
            );
        }
        if (effectiveModel.root) {
            const auto emitStart =
                stats_ == nullptr ? std::chrono::steady_clock::time_point{} : std::chrono::steady_clock::now();
            auto writer = MakeLayoutWriter(emittingMacroDefinition);
            LowerFormatLayout(config_, effectiveModel, *effectiveSolution, baseIndentLevel, *layoutTree_, writer);
            if (stats_ != nullptr) {
                stats_->emit += std::chrono::steady_clock::now() - emitStart;
            }
        }
        if (output_.State().lineHasText && !output_.State().pendingIndentLevel) {
            output_.SetPendingIndent(layoutTree_->Chains().ContinuationIndent(pendingTokens_.back()));
        }
        pendingTokens_.clear();
        pendingSourceBlankLine_ = false;
        if (pendingIndentRestoreAfterFlush_) {
            indentLevel_ = *pendingIndentRestoreAfterFlush_;
            pendingIndentRestoreAfterFlush_.reset();
        }
    }

    bool HasBufferedLineText() const { return output_.State().lineHasText || !pendingTokens_.empty(); }

    void FlushLine(bool macroContinuation = false) {
        FlushPendingTokens({}, macroContinuation);
        NewLine(macroContinuation);
    }

    void FlushAfterToken(const PrintToken& token, const PrintToken* rawNext) {
        if (rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment) {
            FlushPendingTokens();
        } else {
            FlushLine(PrintTokenContinuesMacroLine(token, rawNext));
        }
    }

    bool HasBufferedCodeText() const {
        return output_.State().lineHasText ||
            std::any_of(pendingTokens_.begin(), pendingTokens_.end(), [](const PrintToken& token) {
                return !IsCommentToken(token.kind) && token.kind != PrintTokenKind::BlankLine;
            });
    }

    bool ShouldBreakAfterSemicolon() const {
        if (braceStack_.empty()) {
            return parenDepth_ == 0;
        }
        return parenDepth_ <= braceStack_.back().parenDepth;
    }

    const PrintToken* RawTokenAfterCurrent(size_t offset) const {
        if (activeTokens_ == nullptr || currentTokenIndex_ + offset >= activeTokens_->size()) {
            return nullptr;
        }
        return &(*activeTokens_)[currentTokenIndex_ + offset];
    }

    void FlushListItem(std::optional<int> itemIndent = std::nullopt) {
        const SyntaxNode* list = pendingTokens_.back().node->parent;
        const int fallbackIndent =
            output_.State().atLineStart ? CurrentColumn() / indentWidth_ : CurrentLineIndentLevel();
        BufferFollowingAttachedComments(true);
        const PrintToken& last = pendingTokens_.back();
        const PrintToken* next = activeTokens_ != nullptr && last.sourceIndex + 1 < activeTokens_->size()
            ? &(*activeTokens_)[last.sourceIndex + 1]
            : nullptr;
        const bool macroContinuation = PrintTokenContinuesMacroLine(last, next);
        FlushPendingTokens({}, macroContinuation);
        if (!itemIndent) {
            itemIndent = layoutTree_->Lists().SelectedItemIndent(list);
        }
        NewLineWithIndent(
            itemIndent.value_or(output_.State().atLineStart ? fallbackIndent : CurrentLineIndentLevel()),
            macroContinuation
        );
    }

    bool TryPrintListBoundary(const PrintToken& token, FormatListContinuationKind kind) {
        const auto boundary = layoutTree_->Lists().BoundaryFor(token, kind);
        if (!boundary) {
            return false;
        }
        if (boundary->beforeToken) {
            if (HasBufferedLineText()) {
                FlushPendingTokens({}, token.inMacroValue);
            }
            NewLineWithIndent(*boundary->indent, token.inMacroValue);
            BufferToken(token);
        } else {
            const bool leadingComma = token.syntaxKind == SyntaxNodeKind::Comma && !HasBufferedCodeText();
            BufferToken(token);
            if (boundary->indent && !leadingComma) {
                FlushListItem(*boundary->indent);
            }
        }
        return true;
    }

    static const SyntaxNode* SelectedPrefixList(const SyntaxNode* node) {
        for (
            const SyntaxNode* parent = node == nullptr ? nullptr : node->parent;
            parent != nullptr;
            parent = parent->parent
        ) {
            if (SyntaxNodeHasClass(*parent, SyntaxNodeClass::PreprocessorSplitList)) {
                return parent;
            }
        }
        return nullptr;
    }

    bool PrintSelectedListHeader(const PrintToken& token, const PrintToken* rawNext) {
        if (token.node == nullptr || token.parentKind != SyntaxNodeKind::SelectedListHeader) {
            return false;
        }
        const SyntaxNode* list = SelectedPrefixList(token.node->parent);
        if (list == nullptr) {
            return false;
        }
        BufferToken(token);
        FlushPendingTokens(
            {},
            (rawNext == nullptr || rawNext->kind != PrintTokenKind::TrailingComment) &&
                PrintTokenContinuesMacroLine(token, rawNext)
        );
        layoutTree_->Lists().RecordSelectedHeader(list, CurrentLineIndentLevel());
        if (rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment) {
            BufferToken(*rawNext);
            prebufferedTokenSourceIndices_.insert(rawNext->sourceIndex);
            FlushPendingTokens();
        }
        NewLine(PrintTokenContinuesMacroLine(token, rawNext));
        return true;
    }

    bool TryPrintPreprocessorListOpen(const PrintToken& token) {
        if (
            token.kind != PrintTokenKind::Known ||
            !PrintTokenSyntaxHasClass(token, SyntaxNodeClass::OpeningDelimiter) ||
            ImmediatePreprocessorListParent(token) == nullptr
        ) {
            return false;
        }
        BufferToken(token);
        FlushPendingTokens();
        const int listIndent = CurrentLineIndentLevel();
        layoutTree_->Lists().RecordSelection(token.node, listIndent + 1, listIndent);
        NewLineWithIndent(listIndent + 1);
        return true;
    }

    bool TryPrintPreprocessorListComma(const PrintToken& token) {
        if (
            token.kind != PrintTokenKind::Known ||
            token.syntaxKind != SyntaxNodeKind::Comma ||
            ImmediatePreprocessorListParent(token) == nullptr
        ) {
            return false;
        }
        const SyntaxNode* list = ImmediatePreprocessorListParent(token);
        if (layoutTree_->Lists().UsesLeadingSeparators(list)) {
            return TryPrintListBoundary(token, FormatListContinuationKind::Preprocessor);
        }
        if (!HasBufferedCodeText()) {
            BufferToken(token);
            return true;
        }
        BufferToken(token);
        FlushListItem();
        return true;
    }

    bool TryPrintPreprocessorListClose(const PrintToken& token) {
        if (
            token.kind != PrintTokenKind::Known ||
            MatchingListCloseToken(token.syntaxKind) != SyntaxNodeKind::Unknown ||
            ImmediatePreprocessorListParent(token) == nullptr
        ) {
            return false;
        }
        if (HasBufferedLineText()) {
            FlushPendingTokens();
        }
        NewLineWithIndent(indentLevel_);
        BufferToken(token);
        return true;
    }

    std::optional<int> DirectiveContinuationIndent(std::optional<int> listIndent = std::nullopt) const {
        if (activeTokens_ != nullptr) {
            const PrintToken& current = (*activeTokens_)[currentTokenIndex_];
            if (
                (current.conditionalOperand != nullptr || current.inTemplateDeclarationHeader) &&
                PrintTokenSyntaxHasClass(current, SyntaxNodeClass::EndifDirective)
            ) {
                // A completed branch cannot lend its operand indentation to syntax outside the conditional.
                for (size_t index = currentTokenIndex_ + 1; index < activeTokens_->size(); ++index) {
                    const PrintToken& next = (*activeTokens_)[index];
                    if (IsCommentToken(next.kind) || next.kind == PrintTokenKind::BlankLine) {
                        continue;
                    }
                    if (current.inTemplateDeclarationHeader) {
                        if (
                            !next.inTemplateDeclarationHeader ||
                            NearestAncestor(next, SyntaxNodeKind::TemplateDeclaration) !=
                                NearestAncestor(current, SyntaxNodeKind::TemplateDeclaration)
                        ) {
                            return indentLevel_;
                        }
                        break;
                    }
                    if (const auto continuation = layoutTree_->Chains().ContinuationIndent(next)) {
                        return continuation;
                    }
                    return listIndent.value_or(indentLevel_);
                }
            }
            for (size_t index = currentTokenIndex_; index > 0;) {
                const PrintToken& previous = (*activeTokens_)[--index];
                if (IsCommentToken(previous.kind) || previous.kind == PrintTokenKind::BlankLine) {
                    continue;
                }
                if (previous.syntaxKind == SyntaxNodeKind::Comma && listIndent) {
                    return listIndent;
                }
                if (const auto continuation = layoutTree_->Chains().ContinuationIndent(previous)) {
                    return continuation;
                }
                break;
            }
            if (!listIndent && currentTokenIndex_ < activeTokens_->size()) {
                if (
                    const auto continuation =
                        layoutTree_->Chains().ContinuationIndent((*activeTokens_)[currentTokenIndex_])
                ) {
                    return continuation;
                }
            }
        }
        return listIndent ? listIndent : output_.State().pendingIndentLevel;
    }

    void PrepareMacroBoundary(const PrintToken* previous, const PrintToken& current) {
        if (
            previous != nullptr &&
            previous->macroDefinition != nullptr &&
            previous->macroDefinition != current.macroDefinition
        ) {
            if (HasBufferedLineText()) {
                FlushLine(false);
            }
            if (!activeCaseBodies_.empty() && activeCaseBodies_.back().macroDefinition == previous->macroDefinition) {
                CloseCaseBodyIndentIfNeeded(previous->macroDefinition);
            }
            indentLevel_ = macroDefinitionResumeIndent_;
            output_.SetPendingIndent(indentLevel_);
            if (const std::optional<int> itemIndent = layoutTree_->Lists().PreprocessorIndent(current)) {
                output_.SetPendingIndent(*itemIndent);
            } else if (macroContinuationResumeIndent_) {
                output_.SetPendingIndent(*macroContinuationResumeIndent_);
            }
            macroContinuationResumeIndent_.reset();
        }
        if (
            current.macroDefinition != nullptr &&
            (previous == nullptr || previous->macroDefinition != current.macroDefinition)
        ) {
            const bool definition = current.syntaxKind == SyntaxNodeKind::PreprocessorDirectiveDefine;
            if (definition) {
                layoutTree_->Chains().AnalyzeDirective(currentTokenIndex_);
            }
            const FormatLayoutRegionContext* plan = definition && !layoutTree_->Lists().PreprocessorIndent(current)
                ? layoutTree_->Lists().PlanPreprocessor(
                    currentTokenIndex_, pendingTokens_, output_.State().pendingIndentLevel.value_or(indentLevel_ + 1)
                )
                : nullptr;
            FlushPendingTokens(plan == nullptr ? FormatLayoutRegionContext{} : *plan);
            if (plan != nullptr) {
                output_.SetPendingIndent(layoutTree_->Lists().ResolvePreprocessor());
            }
            if (definition) {
                layoutTree_
                    ->Chains().FinishBoundary(layoutTree_->Lists().PreprocessorIndent(current).value_or(indentLevel_));
            }
            macroContinuationResumeIndent_ =
                DirectiveContinuationIndent(layoutTree_->Lists().PreprocessorIndent(current));
            macroDefinitionResumeIndent_ = indentLevel_;
            indentLevel_ = 0;
            if (output_.State().lineHasText) {
                NewLine(false);
            }
        }
        if (current.macroDefinition != nullptr && !current.inMacroValue && output_.State().atLineStart) {
            output_.ForceColumnZero();
        }
    }

    static const SyntaxNode* StructuralMacroItemOwner(const PrintToken& token) {
        if (!token.inBareMacroItem && !token.inMacroCallItem && !token.inMacroListExpansion && !token.inItemSuffixMacro)
        {
            return nullptr;
        }
        for (const SyntaxNode* node = token.node; node != nullptr; node = node->parent) {
            if (
                node->kind == SyntaxNodeKind::BareMacroItem ||
                node->kind == SyntaxNodeKind::ItemSuffixMacro ||
                IsStatementPositionMacroCallItem(*node)
            ) {
                return node;
            }
            const SyntaxNode* list = MacroExpansionList(*node);
            if (list != nullptr) {
                return list->kind == SyntaxNodeKind::EnumeratorList ||
                    SyntaxNodeHasClass(*list, SyntaxNodeClass::ContainsListPreprocessor) ? node : nullptr;
            }
        }
        return nullptr;
    }

    void PrepareMacroItemBoundary(const PrintToken* previous, const PrintToken& current) {
        if (
            previous == nullptr ||
            StartsItemSuffix(&current) ||
            current.kind == PrintTokenKind::TrailingComment ||
            current.syntaxKind == SyntaxNodeKind::Comma ||
            current.syntaxKind == SyntaxNodeKind::Semicolon || (
                current.syntaxKind == SyntaxNodeKind::RightBrace &&
                current.parentKind == SyntaxNodeKind::CompoundStatement &&
                current.inCompactSingleStatementBody
            ) ||
            previous->macroDefinition != current.macroDefinition
        ) {
            return;
        }
        const SyntaxNode* previousItem = StructuralMacroItemOwner(*previous);
        if (previousItem == nullptr || previousItem == StructuralMacroItemOwner(current)) {
            return;
        }
        if (HasBufferedLineText()) {
            FlushPendingTokens({}, PrintTokenContinuesMacroLine(*previous, &current));
        }
        if (output_.State().lineHasText) {
            NewLineWithIndent(CurrentLineIndentLevel(), PrintTokenContinuesMacroLine(*previous, &current));
        }
    }

    bool CanAttachToPreviousPreprocessorLine(const PrintToken& token, const PrintToken* rawPrevious) const {
        return token.kind == PrintTokenKind::TrailingComment &&
            rawPrevious != nullptr &&
            rawPrevious->kind == PrintTokenKind::Preprocessor &&
            SyntaxNodeKindHasClass(rawPrevious->syntaxKind, SyntaxNodeClass::EndifDirective);
    }

    static const SyntaxNode* DirectChildAtLevel(const SyntaxNode* node, const SyntaxNode* parent) {
        for (const SyntaxNode* cursor = node; cursor != nullptr; cursor = cursor->parent) {
            if (cursor->parent == parent) {
                return cursor;
            }
        }
        return nullptr;
    }

    bool IsRemovableNullTerminator(const PrintToken& token, const PrintToken* previous) const {
        if (
            token.kind != PrintTokenKind::Known ||
            token.syntaxKind != SyntaxNodeKind::Semicolon ||
            token.node == nullptr ||
            token.node->parent == nullptr ||
            token.parentKind == SyntaxNodeKind::ItemSuffixMacro
        ) {
            return false;
        }
        const SyntaxNode* nullItem = token.node;
        while (
            nullItem->parent != nullptr &&
            nullItem->parent->children.size() == 1 &&
            nullItem->parent->children.front() == nullItem
        ) {
            nullItem = nullItem->parent;
        }
        const SyntaxNode* level = nullItem->parent;
        if (level == nullptr || level->kind == SyntaxNodeKind::MacroStatementSequence) {
            return false;
        }
        const bool sourceItem = SyntaxNodeHasClass(*level, SyntaxNodeClass::SourceItemScope);
        if (nullItem == token.node && !sourceItem) {
            return false;
        }
        const bool requiredDeclaredTypeTerminator = previous != nullptr &&
            previous->kind == PrintTokenKind::Known &&
            previous->syntaxKind == SyntaxNodeKind::RightBrace &&
            ClosesDeclaredTypeBody(*previous);
        if (sourceItem) {
            if (previous == nullptr) {
                return true;
            }
            if (previous->kind == PrintTokenKind::Preprocessor || previous->kind == PrintTokenKind::IncludeRun) {
                return false;
            }
            if (ClosesStatementPositionMacroCallItem(*previous) || previous->inBareMacroItem) {
                return true;
            }
            if (previous->kind != PrintTokenKind::Known) {
                return false;
            }
            if (
                previous->syntaxKind == SyntaxNodeKind::Semicolon ||
                PrintTokenSyntaxHasClass(*previous, SyntaxNodeClass::OpeningDelimiter) ||
                previous->syntaxKind == SyntaxNodeKind::Colon
            ) {
                return true;
            }
            return previous->syntaxKind == SyntaxNodeKind::RightBrace && !requiredDeclaredTypeTerminator;
        }
        if (previous == nullptr || previous->node == nullptr) {
            return false;
        }
        const bool followsCompleteItem = (
            previous->kind == PrintTokenKind::Known &&
            (previous->syntaxKind == SyntaxNodeKind::Semicolon || previous->syntaxKind == SyntaxNodeKind::RightBrace)
        ) ||
            ClosesStatementPositionMacroCallItem(*previous) ||
            previous->inBareMacroItem;
        if (!followsCompleteItem) {
            return false;
        }
        const SyntaxNode* previousItem = DirectChildAtLevel(previous->node, level);
        if (
            previousItem == nullptr ||
            previousItem == nullItem ||
            SyntaxNodeHasClass(*previousItem, SyntaxNodeClass::PreprocessorDirective)
        ) {
            return false;
        }
        return !requiredDeclaredTypeTerminator;
    }

    bool ShouldPreserveSourceBlankLine(
        const PrintToken& token, const PrintToken* previous, const PrintToken* next
    ) const {
        if (
            token.node == nullptr ||
            token.node->parent == nullptr ||
            previous == nullptr ||
            previous->node == nullptr ||
            next == nullptr ||
            next->node == nullptr
        ) {
            return false;
        }
        const SyntaxNode* level = token.node->parent;
        const bool beforeSplitListClose = layoutTree_->Lists().ContinuesList(token) &&
            next->node == DirectMatchingClosingDelimiterChild(*level, DirectOpeningDelimiterChild(*level));
        if (HasBufferedLineText() && !beforeSplitListClose) {
            return false;
        }
        const SyntaxNode* previousItem = DirectChildAtLevel(previous->node, level);
        const SyntaxNode* nextItem = DirectChildAtLevel(next->node, level);
        // A structured directive token represents its branch owner rather than
        // a child item. Its header is still a boundary at the contents' level.
        const bool followsBranchHeader = previous->structuredPreprocessor && previous->node == level;
        if ((!followsBranchHeader && previousItem == nullptr) || nextItem == nullptr || previousItem == nextItem) {
            return false;
        }
        if (previous->kind == PrintTokenKind::Known && (
            PrintTokenSyntaxHasClass(*previous, SyntaxNodeClass::OpeningDelimiter) ||
            previous->syntaxKind == SyntaxNodeKind::Colon
        )) {
            return false;
        }
        if (beforeSplitListClose || next->kind != PrintTokenKind::Known) {
            return true;
        }
        if (next->syntaxKind == SyntaxNodeKind::RightBrace) {
            return SyntaxNodeHasClass(*level, SyntaxNodeClass::CompoundBlock);
        }
        return next->syntaxKind != SyntaxNodeKind::RightParen &&
            next->syntaxKind != SyntaxNodeKind::RightBracket &&
            next->syntaxKind != SyntaxNodeKind::Greater;
    }

    void PrintOne(
        const PrintToken& token,
        const PrintToken* previous,
        const PrintToken* rawPrevious,
        const PrintToken* next,
        const PrintToken* rawNext
    ) {
        if (!token.commentContinuation && token.kind != PrintTokenKind::TrailingComment) {
            output_.ResetCommentContinuation();
        }
        if (prebufferedTokenSourceIndices_.erase(token.sourceIndex) != 0) {
            return;
        }
        const bool beforeGroupingOpenEnd = next != nullptr && EndsGroupingOpenBranch(*next);
        if (
            token.kind == PrintTokenKind::BlankLine &&
            (beforeGroupingOpenEnd || (previous != nullptr && StartsGroupingCloseBranch(*previous)))
        ) {
            return;
        }
        if (EndsGroupingOpenBranch(token)) {
            // Alternative openers share a separator after the complete guard. Nested guards
            // defer it through consecutive #endif lines, but retain it before another opener.
            pendingNamespaceSeparator_ = PrintTokenSyntaxHasClass(token, SyntaxNodeClass::EndifDirective);
        } else if (
            pendingNamespaceSeparator_ &&
            !token.commentContinuation &&
            token.kind != PrintTokenKind::TrailingComment &&
            !(IsStructuralTriviaToken(token) && beforeGroupingOpenEnd)
        ) {
            FlushPendingTokens({}, token.inMacroValue);
            BlankLine(token.inMacroValue);
            pendingNamespaceSeparator_ = false;
        }
        if (token.syntaxKind == SyntaxNodeKind::PreprocGroupingClose) {
            NamespaceSeparatorBefore(token, previous);
        }
        PrepareMacroItemBoundary(rawPrevious, token);
        if (const auto boundary = declarationLayout_->BoundaryBefore(currentTokenIndex_)) {
            FlushPendingTokens({}, token.inMacroValue);
            if (boundary->required) {
                BlankLine(token.inMacroValue);
            } else {
                output_.GroupBoundary(*boundary, token.inMacroValue);
            }
        }
        PrepareMacroBoundary(rawPrevious, token);
        layoutTree_->BeginToken(token, pendingIndentRestoreAfterFlush_.value_or(indentLevel_));
        if (token.kind == PrintTokenKind::BlankLine) {
            pendingSourceBlankLine_ = pendingSourceBlankLine_ || !pendingTokens_.empty();
            const PrintToken* sourcePrevious =
                rawPrevious != nullptr && rawPrevious->kind != PrintTokenKind::BlankLine ? rawPrevious : previous;
            const PrintToken* sourceNext =
                rawNext != nullptr && rawNext->kind != PrintTokenKind::BlankLine ? rawNext : next;
            if (ShouldPreserveSourceBlankLine(token, sourcePrevious, sourceNext)) {
                FlushPendingTokens({}, token.inMacroValue);
                const bool continuesSplitList = layoutTree_->Lists().ContinuesList(token);
                const std::optional<int> pendingIndent =
                    continuesSplitList ? output_.State().pendingIndentLevel : std::nullopt;
                BlankLine(token.inMacroValue);
                output_.SetPendingIndent(pendingIndent);
            }
            return;
        }
        if (IsCommentToken(token.kind)) {
            if (KeepsStructuralCommentInBreakModel(token) && !CanAttachToPreviousPreprocessorLine(token, rawPrevious)) {
                BufferToken(token, rawPrevious);
                return;
            }
            if (
                token.kind == PrintTokenKind::TrailingComment &&
                !CanAttachToPreviousPreprocessorLine(token, rawPrevious)
            ) {
                BufferToken(token, rawPrevious);
                FlushPendingTokens();
                return;
            }
            FlushPendingTokens({}, token.inMacroValue);
            if (
                token.kind == PrintTokenKind::Comment &&
                output_.State().atLineStart &&
                next != nullptr &&
                IsCaseLabelKeyword(*next)
            ) {
                CloseCaseBodyIndentIfNeeded(token.macroDefinition);
            }
            if (CanAttachToPreviousPreprocessorLine(token, rawPrevious)) {
                ReopenLastOutputLine();
            }
            PrintComment(token, rawPrevious, rawNext);
            return;
        }
        if (token.kind == PrintTokenKind::Preprocessor) {
            PrintPreprocessor(token, next);
            return;
        }
        if (token.kind == PrintTokenKind::IncludeRun) {
            FlushPendingTokens();
            PrintIncludeRun(token, next);
            return;
        }
        if (token.kind == PrintTokenKind::Known) {
            if (token.preprocessingArgument != nullptr) {
                BufferToken(token, rawPrevious);
                return;
            }
            PrintKnown(token, previous, next, rawNext);
            return;
        }
        if (token.syntaxKind == SyntaxNodeKind::RawMacroReplacement) {
            FlushPendingTokens();
            const RawMacroLayout replacement = FormatRawMacroReplacement(
                token.text, CurrentLineIndentLevel() + 1, indentWidth_, tabWidth_, config_.spacesBeforeTrailingComments
            );
            output_.WriteMacroText(replacement.text, replacement.continuations, indentLevel_);
            NewLine();
            return;
        }
        BufferToken(token, rawPrevious);
    }

    void PrintComment(const PrintToken& token, const PrintToken* previous, const PrintToken* next) {
        auto writer = MakeLayoutWriter();
        if (token.kind == PrintTokenKind::TrailingComment && output_.State().lineHasText) {
            writer.WriteComment(
                token, token.text, FormatOutputComment::Trailing, FormatTokenSpaceBefore(previous, token)
            );
            NewLine(PrintTokenContinuesMacroLine(token, next));
            return;
        }
        if (output_.State().lineHasText) {
            NewLine(token.inMacroValue && previous != nullptr && previous->macroDefinition == token.macroDefinition);
        }
        if (token.commentContinuation) {
            writer.WriteComment(token, token.text, FormatOutputComment::Continuation);
        } else if (token.kind == PrintTokenKind::TrailingComment) {
            writer.WriteComment(token, token.text, FormatOutputComment::Standalone);
        } else {
            Write(token.text);
        }
        NewLine(PrintTokenContinuesMacroLine(token, next));
    }

    void PrintIncludeRun(const PrintToken& token, const PrintToken* next) {
        if (token.node == nullptr) {
            return;
        }
        if (output_.State().lineHasText) {
            NewLine();
        }
        const std::string text = FormatIncludeRunText(config_, *token.node, sourcePath_, firstIncludeRun_);
        firstIncludeRun_ = false;
        output_.AppendCompleteLines(text);
        if (
            !text.empty() &&
            next != nullptr &&
            !SyntaxNodeKindHasClass(next->syntaxKind, SyntaxNodeClass::ConditionalBranchSeparatorDirective)
        ) {
            BlankLine();
        }
    }

    void UpdateConditionalScopeState(const PrintToken& token, SyntaxNodeKind directiveKind) {
        const SyntaxNode* owner = token.node;
        while (owner != nullptr && SyntaxNodeHasClass(*owner, SyntaxNodeClass::ConditionalBranchSeparatorDirective)) {
            owner = owner->parent;
        }
        if (
            owner == nullptr ||
            (owner->kind != SyntaxNodeKind::PreprocBlockClose && owner->kind != SyntaxNodeKind::PreprocBlockTransition)
        ) {
            return;
        }
        if (SyntaxNodeKindHasClass(directiveKind, SyntaxNodeClass::ConditionalOpeningDirective)) {
            conditionalScopeStates_.push_back({
                .owner = owner,
                .indent = indentLevel_,
                .switchDepth = switchDepth_,
                .braces = braceStack_,
                .cases = activeCaseBodies_,
                .conditionalBlocks = conditionalBlockIndents_,
            });
            return;
        }
        if (conditionalScopeStates_.empty() || conditionalScopeStates_.back().owner != owner) {
            return;
        }
        if (SyntaxNodeKindHasClass(directiveKind, SyntaxNodeClass::EndifDirective)) {
            conditionalScopeStates_.pop_back();
        } else if (SyntaxNodeKindHasClass(directiveKind, SyntaxNodeClass::ConditionalBranchSeparatorDirective)) {
            const auto& state = conditionalScopeStates_.back();
            indentLevel_ = state.indent;
            switchDepth_ = state.switchDepth;
            braceStack_ = state.braces;
            activeCaseBodies_ = state.cases;
            conditionalBlockIndents_ = state.conditionalBlocks;
            pendingIndentRestoreAfterFlush_.reset();
            output_.SetPendingIndent(std::nullopt);
        }
    }

    void PrintPreprocessor(const PrintToken& token, const PrintToken* next) {
        layoutTree_->Chains().AnalyzeDirective(currentTokenIndex_);
        const std::string line = FormatPreprocessorText(
            token.text, {.tabWidth = tabWidth_, .spacesBeforeTrailingComments = config_.spacesBeforeTrailingComments}
        );
        const SyntaxNodeKind lineDirectiveKind = SyntaxNodeKindFromPreprocessorDirectiveLine(line);
        const bool isInclude = PrintTokenSyntaxHasClass(token, SyntaxNodeClass::IncludeDirective) ||
            SyntaxNodeKindHasClass(lineDirectiveKind, SyntaxNodeClass::IncludeDirective);
        const bool listConditional = layoutTree_->Lists().IsConditionalList(currentTokenIndex_);
        const SyntaxNode* conditionalHeader = token.node == nullptr ? nullptr : token.node->parent;
        const SyntaxNode* conditionalBody = conditionalHeader == nullptr ? nullptr : conditionalHeader->parent;
        const bool closesConditionalBlockHeader = (
            (token.node != nullptr && SyntaxNodeKindHasClass(token.node->kind, SyntaxNodeClass::EndifDirective)) ||
            token.syntaxKind == SyntaxNodeKind::PreprocessorDirectiveEndif ||
            lineDirectiveKind == SyntaxNodeKind::PreprocessorDirectiveEndif
        ) &&
            token.inConditionalBlockHeader &&
            conditionalHeader != nullptr &&
            conditionalBody != nullptr &&
            SyntaxNodeHasClass(*conditionalHeader, SyntaxNodeClass::ConditionalBlockHeader) &&
            conditionalBody->kind == SyntaxNodeKind::CompoundStatement;
        if (IsDeclarationModifierPreprocessorToken(token)) {
            if (HasBufferedLineText()) {
                FlushPendingTokens();
            }
            if (output_.State().lineHasText) {
                NewLine();
            }
            const int declarationIndent = output_.State().pendingIndentLevel.value_or(indentLevel_);
            const std::string outputLine = FormatPreprocessorText(token.text, {
                .payloadIndent = declarationIndent,
                .indentWidth = indentWidth_,
                .tabWidth = tabWidth_,
                .spacesBeforeTrailingComments = config_.spacesBeforeTrailingComments
            });
            output_.WriteVerbatim(outputLine);
            NewLine();
            output_.SetPendingIndent(declarationIndent);
            return;
        }
        std::optional<int> listItemIndent = layoutTree_->Lists().PreprocessorIndent(token);
        const FormatLayoutRegionContext* splitListPlan =
            listItemIndent ? nullptr : layoutTree_->Lists().PlanPreprocessor(
                currentTokenIndex_, pendingTokens_, output_.State().pendingIndentLevel.value_or(indentLevel_ + 1)
            );
        if (splitListPlan != nullptr) {
            FlushPendingTokens(*splitListPlan);
            listItemIndent = layoutTree_->Lists().ResolvePreprocessor();
        } else if (HasBufferedLineText()) {
            FlushPendingTokens();
        }
        if (!listItemIndent && listConditional) {
            listItemIndent = output_.State().pendingIndentLevel.value_or(indentLevel_ + 1);
        }
        UpdateConditionalScopeState(token, lineDirectiveKind);
        const std::optional<int> includeInitializerContinuationIndent =
            isInclude && token.parentKind == SyntaxNodeKind::InitDeclarator && output_.State().lineHasText
                ? std::optional<int>(CurrentLineIndentLevel() + 1)
                : std::nullopt;
        layoutTree_->Chains().FinishBoundary(listItemIndent.value_or(indentLevel_));
        const std::optional<int> continuationIndent = DirectiveContinuationIndent(listItemIndent);
        const SyntaxNode* selectedPrefix = token.node;
        while (
            selectedPrefix != nullptr &&
            SyntaxNodeHasClass(*selectedPrefix, SyntaxNodeClass::ConditionalBranchSeparatorDirective)
        ) {
            selectedPrefix = selectedPrefix->parent;
        }
        if (selectedPrefix != nullptr && selectedPrefix->kind == SyntaxNodeKind::PreprocListPrefix) {
            const SyntaxNode* list = SelectedPrefixList(selectedPrefix);
            if (list != nullptr && !layoutTree_->Lists().SelectedItemIndent(list)) {
                const int headerIndent = listItemIndent.value_or(
                    output_.State().lineHasText
                        ? CurrentLineIndentLevel() + 1
                        : output_.State().pendingIndentLevel.value_or(indentLevel_)
                );
                layoutTree_->Lists().RecordSelectedHeader(list, headerIndent);
            }
        }
        if (output_.State().lineHasText) {
            NewLine();
        }
        const std::string outputLine = listConditional && !token.structuredPreprocessor && listItemIndent
            ? FormatPreprocessorText(token.text, {
                .payloadIndent = *listItemIndent,
                .indentWidth = indentWidth_,
                .tabWidth = tabWidth_,
                .spacesBeforeTrailingComments = config_.spacesBeforeTrailingComments
            })
            : line;
        output_.WriteVerbatim(outputLine);
        NewLine();
        if (closesConditionalBlockHeader) {
            conditionalBlockIndents_.push_back({conditionalBody, indentLevel_});
            ++indentLevel_;
        }
        if (selectedPrefix != nullptr && selectedPrefix->kind == SyntaxNodeKind::PreprocListPrefix) {
            const SyntaxNode* list = SelectedPrefixList(selectedPrefix);
            if (
                list != nullptr &&
                selectedPrefix->parent == list &&
                SyntaxNodeKindHasClass(lineDirectiveKind, SyntaxNodeClass::EndifDirective)
            ) {
                const SyntaxNodeKind closeKind = list->kind == SyntaxNodeKind::InitializerList
                    ? SyntaxNodeKind::RightBrace
                    : SyntaxNodeKind::RightParen;
                if (
                    const auto itemIndent =
                        layoutTree_->Lists().BeginSelectedList(list, DirectTokenChild(*list, closeKind))
                ) {
                    if (closeKind == SyntaxNodeKind::RightParen) {
                        ++parenDepth_;
                    }
                    output_.SetPendingIndent(*itemIndent);
                    return;
                }
            } else if (const auto itemIndent = layoutTree_->Lists().SelectedItemIndent(list)) {
                output_.SetPendingIndent(*itemIndent - 1);
                return;
            }
        }
        if (
            IsConditionalRhsPreprocessorToken(token) &&
            !SyntaxNodeKindHasClass(lineDirectiveKind, SyntaxNodeClass::EndifDirective)
        ) {
            output_.SetPendingIndent(indentLevel_ + 1);
        } else if (includeInitializerContinuationIndent) {
            output_.SetPendingIndent(*includeInitializerContinuationIndent);
        } else if (continuationIndent) {
            output_.SetPendingIndent(*continuationIndent);
        }
        return;
    }

    void PrintKnown(
        const PrintToken& token, const PrintToken* previous, const PrintToken* next, const PrintToken* rawNext
    ) {
        switch (token.syntaxKind) {
            case SyntaxNodeKind::LeftParen:
                if (PrintSelectedListHeader(token, rawNext)) {
                    return;
                }
                if (TryPrintPreprocessorListOpen(token)) {
                    ++parenDepth_;
                    return;
                }
                BufferToken(token);
                ++parenDepth_;
                return;
            case SyntaxNodeKind::RightParen:
                if (TryPrintListBoundary(token, FormatListContinuationKind::Preprocessor)) {
                    if (parenDepth_ > 0) {
                        --parenDepth_;
                    }
                    return;
                }
                if (TryPrintPreprocessorListClose(token)) {
                    if (parenDepth_ > 0) {
                        --parenDepth_;
                    }
                    return;
                }
                if (TryPrintListBoundary(token, FormatListContinuationKind::Block)) {
                    if (parenDepth_ > 0) {
                        --parenDepth_;
                    }
                    return;
                }
                BufferToken(token);
                if (parenDepth_ > 0) {
                    --parenDepth_;
                }
                if (
                    token.parentKind == SyntaxNodeKind::RequiresClause &&
                    token.grandParentKind == SyntaxNodeKind::TemplateDeclaration
                ) {
                    FlushLine(PrintTokenContinuesMacroLine(token, rawNext));
                }
                return;
            case SyntaxNodeKind::LeftBracket:
                if (TryPrintPreprocessorListOpen(token)) {
                    ++bracketDepth_;
                    return;
                }
                BufferToken(token);
                ++bracketDepth_;
                return;
            case SyntaxNodeKind::RightBracket:
                if (TryPrintListBoundary(token, FormatListContinuationKind::Preprocessor)) {
                    if (bracketDepth_ > 0) {
                        --bracketDepth_;
                    }
                    return;
                }
                if (TryPrintPreprocessorListClose(token)) {
                    if (bracketDepth_ > 0) {
                        --bracketDepth_;
                    }
                    return;
                }
                if (TryPrintListBoundary(token, FormatListContinuationKind::Block)) {
                    if (bracketDepth_ > 0) {
                        --bracketDepth_;
                    }
                    return;
                }
                BufferToken(token);
                if (bracketDepth_ > 0) {
                    --bracketDepth_;
                }
                return;
            case SyntaxNodeKind::Less:
                if (TryPrintPreprocessorListOpen(token)) {
                    return;
                }
                BufferToken(token);
                return;
            case SyntaxNodeKind::Greater:
                if (TryPrintListBoundary(token, FormatListContinuationKind::Preprocessor)) {
                    return;
                }
                if (TryPrintPreprocessorListClose(token)) {
                    return;
                }
                if (!TryPrintListBoundary(token, FormatListContinuationKind::Block)) {
                    BufferToken(token);
                }
                if (
                    token.parentKind == SyntaxNodeKind::TemplateParameterList &&
                    token.grandParentKind == SyntaxNodeKind::TemplateDeclaration &&
                    !(rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment) &&
                    !(
                        next != nullptr &&
                        next->kind == PrintTokenKind::Known &&
                        next->syntaxKind == SyntaxNodeKind::KeywordRequires
                    )
                ) {
                    FlushLine(PrintTokenContinuesMacroLine(token, rawNext));
                }
                return;
            case SyntaxNodeKind::LeftBrace:
                if (PrintSelectedListHeader(token, rawNext)) {
                    return;
                }
                if (TryPrintPreprocessorListOpen(token)) {
                    return;
                }
                PrintLeftBrace(token, previous, rawNext);
                return;
            case SyntaxNodeKind::RightBrace:
                if (TryPrintListBoundary(token, FormatListContinuationKind::Preprocessor)) {
                    return;
                }
                if (TryPrintPreprocessorListClose(token)) {
                    return;
                }
                if (TryPrintListBoundary(token, FormatListContinuationKind::Block)) {
                    return;
                }
                PrintRightBrace(token, previous, next, rawNext);
                return;
            case SyntaxNodeKind::Semicolon:
                if (IsRemovableNullTerminator(token, previous)) {
                    if (rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment) {
                        if (!HasBufferedLineText() && output_.State().atLineStart) {
                            output_.ReopenLastLine(true);
                        }
                    } else if (!token.inCompactSingleStatementBody && HasBufferedLineText()) {
                        FlushLine(PrintTokenContinuesMacroLine(token, rawNext));
                    }
                    return;
                }
                BufferToken(token);
                if (
                    !token.inCompactSingleStatementBody &&
                    ShouldBreakAfterSemicolon() &&
                    !StartsItemSuffix(next) &&
                    !(rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment)
                ) {
                    FlushLine(PrintTokenContinuesMacroLine(token, rawNext));
                }
                return;
            case SyntaxNodeKind::Comma:
                if (TryPrintPreprocessorListComma(token)) {
                    return;
                }
                if (TryPrintListBoundary(token, FormatListContinuationKind::Preprocessor)) {
                    return;
                }
                if (TryPrintListBoundary(token, FormatListContinuationKind::Block)) {
                    return;
                }
                BufferToken(token);
                if (
                    token.node != nullptr &&
                    ParentOutsideConditionalPreprocessor(*token.node) != nullptr &&
                    ParentOutsideConditionalPreprocessor(*token.node)->kind == SyntaxNodeKind::EnumeratorList &&
                    !(rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment)
                ) {
                    FlushLine(PrintTokenContinuesMacroLine(token, rawNext));
                }
                return;
            case SyntaxNodeKind::Colon:
                BufferToken(token);
                if (token.parentKind == SyntaxNodeKind::CaseStatement) {
                    const bool attachesBlock = next != nullptr &&
                        next->kind == PrintTokenKind::Known &&
                        next->syntaxKind == SyntaxNodeKind::LeftBrace;
                    FlushPendingTokens(
                        {},
                        !attachesBlock &&
                            (rawNext == nullptr || rawNext->kind != PrintTokenKind::TrailingComment) &&
                            PrintTokenContinuesMacroLine(token, rawNext)
                    );
                    ++indentLevel_;
                    activeCaseBodies_.push_back({switchDepth_, token.macroDefinition});
                    if (attachesBlock) {
                        return;
                    }
                    if (rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment) {
                        return;
                    }
                    NewLine(PrintTokenContinuesMacroLine(token, rawNext));
                    return;
                }
                if (previous != nullptr && previous->kind == PrintTokenKind::Known && (
                    previous->syntaxKind == SyntaxNodeKind::KeywordDefault ||
                    PrintTokenSyntaxHasClass(*previous, SyntaxNodeClass::AccessKeyword)
                )) {
                    FlushAfterToken(token, rawNext);
                }
                return;
            default:
                if (IsCaseLabelKeyword(token) && output_.State().atLineStart) {
                    CloseCaseBodyIndentIfNeeded(token.macroDefinition);
                }
                if (IsAccessLabel(token, next)) {
                    FlushPendingTokens();
                    WriteWithIndentOffset(FormatTokenText(token), -1);
                    return;
                }
                BufferToken(token);
                return;
        }
    }

    void CloseMacroClassScope(const PrintToken& token) {
        FlushPendingTokens({}, token.inMacroValue);
        if (output_.State().lineHasText) {
            NewLine(token.inMacroValue);
        }
        if (!braceStack_.empty()) {
            indentLevel_ = braceStack_.back().indentRestore;
            braceStack_.pop_back();
        }
        output_.SetPendingIndent(std::nullopt);
    }

    void OpenMacroClassScope(const PrintToken& token, const PrintToken* rawNext) {
        if (rawNext != nullptr && rawNext->kind == PrintTokenKind::TrailingComment) {
            BufferToken(*rawNext);
            prebufferedTokenSourceIndices_.insert(rawNext->sourceIndex);
        }
        FlushPendingTokens({}, PrintTokenContinuesMacroLine(token, rawNext));
        braceStack_.push_back({
            .role = BraceRole::Block,
            .parenDepth = parenDepth_,
            .indentRestore = indentLevel_,
            .closeIndent = indentLevel_,
        });
        ++indentLevel_;
        NewLine(PrintTokenContinuesMacroLine(token, rawNext));
    }

    bool BufferOpeningBraceComments() {
        for (size_t offset = 1;; ++offset) {
            const PrintToken* comment = RawTokenAfterCurrent(offset);
            if (comment == nullptr || (comment->kind != PrintTokenKind::TrailingComment && !(
                comment->kind == PrintTokenKind::Text &&
                comment->node != nullptr &&
                SyntaxNodeHasClass(*comment->node, SyntaxNodeClass::Comment)
            ))) {
                return false;
            }
            BufferToken(*comment);
            prebufferedTokenSourceIndices_.insert(comment->sourceIndex);
            if (comment->kind == PrintTokenKind::TrailingComment) {
                return true;
            }
        }
    }

    void PrintLeftBrace(const PrintToken& token, const PrintToken* previous, const PrintToken* rawNext) {
        if (IsMandatoryBlockOpen(currentTokenIndex_)) {
            layoutTree_->Chains().AnalyzeBlock(currentTokenIndex_);
        }
        const int crossBlockFallbackBaseIndent = std::max(0, output_.State().pendingIndentLevel.value_or(indentLevel_));
        if (PrintTokenIsConditionalBlockOpeningBrace(token)) {
            BufferToken(token);
            const bool followedByTrailingComment = BufferOpeningBraceComments();
            FlushPendingTokens({}, !followedByTrailingComment && PrintTokenContinuesMacroLine(token, rawNext));
            layoutTree_->Chains().FinishBoundary(crossBlockFallbackBaseIndent);
            if (!followedByTrailingComment) {
                NewLine(PrintTokenContinuesMacroLine(token, rawNext));
            }
            return;
        }
        const bool isEmptyBracePair = (
            rawNext != nullptr &&
            rawNext->kind == PrintTokenKind::Known &&
            rawNext->syntaxKind == SyntaxNodeKind::RightBrace
        );
        const bool isCaseBlock = previous != nullptr &&
            previous->kind == PrintTokenKind::Known &&
            previous->syntaxKind == SyntaxNodeKind::Colon &&
            previous->parentKind == SyntaxNodeKind::CaseStatement;
        const BraceRole role = isCaseBlock ? BraceRole::CaseBlock : RoleForBrace(token);
        if (role == BraceRole::CaseBlock && output_.State().lineHasText) {
            Space();
        }
        if (isEmptyBracePair && (config_.compactFunctionBodies || role == BraceRole::Compact)) {
            PrintToken compact = token;
            compact.kind = PrintTokenKind::Text;
            compact.syntaxKind = SyntaxNodeKind::Unknown;
            compact.text = "{}";
            BufferToken(compact);
            compactRightBraceRoles_.push_back(role);
            return;
        }
        const FormatLayoutRegionContext* splitListPlan =
            RoleForBrace(token) == BraceRole::Block ? layoutTree_->Lists().PlanBlock(currentTokenIndex_) : nullptr;
        BufferToken(token);
        if (role == BraceRole::Compact || IsCompactSingleStatementFunctionBodyBrace(token)) {
            return;
        }
        const bool followedByTrailingComment = BufferOpeningBraceComments();
        FlushPendingTokens(
            splitListPlan != nullptr ? *splitListPlan : FormatLayoutRegionContext{},
            !followedByTrailingComment && PrintTokenContinuesMacroLine(token, rawNext)
        );
        const std::optional<int> splitListItemIndent =
            splitListPlan == nullptr ? std::nullopt : layoutTree_->Lists().ResolveBlock();
        layoutTree_->Chains().FinishBoundary(splitListItemIndent.value_or(crossBlockFallbackBaseIndent));
        const bool functionBlock = token.parentKind == SyntaxNodeKind::CompoundStatement &&
            token.grandParentKind == SyntaxNodeKind::FunctionDefinition;
        int openLineIndent = layoutTree_->BlockIndent(token.node).value_or(splitListItemIndent.value_or(
            token.inMacroValue || functionBlock
                ? indentLevel_
                : (output_.State().lineHasText ? CurrentLineIndentLevel() : indentLevel_)
        ));
        if (token.parentKind == SyntaxNodeKind::RequirementSeq && token.inTemplateDeclaration && token.inRequiresClause)
        {
            openLineIndent = std::max(openLineIndent, indentLevel_ + 1);
        }
        braceStack_.push_back({
            .role = role,
            .parenDepth = parenDepth_,
            .indentRestore = indentLevel_,
            .closeIndent = role == BraceRole::Block || role == BraceRole::Enum ? openLineIndent : indentLevel_,
        });
        if (
            token.parentKind == SyntaxNodeKind::CompoundStatement &&
            token.grandParentKind == SyntaxNodeKind::SwitchStatement
        ) {
            ++switchDepth_;
        }
        if (role == BraceRole::Block || role == BraceRole::Enum) {
            indentLevel_ = std::max(indentLevel_, openLineIndent) + 1;
            if (!followedByTrailingComment) {
                NewLine(PrintTokenContinuesMacroLine(token, rawNext));
            }
        } else if (role == BraceRole::NamespaceLike || role == BraceRole::CaseBlock) {
            if (!followedByTrailingComment) {
                NewLine(PrintTokenContinuesMacroLine(token, rawNext));
            }
            pendingNamespaceSeparator_ = role == BraceRole::NamespaceLike;
        }
    }

    void NamespaceSeparatorBefore(const PrintToken& token, const PrintToken* previous) {
        // A closing guard carries the first brace's separator. Nested branch starts
        // and their leading comments stay together; subsequent braces still separate.
        if (previous == nullptr || !StartsGroupingCloseBranch(*previous)) {
            FlushPendingTokens({}, token.inMacroValue);
            BlankLine(token.inMacroValue);
        }
    }

    void PrintRightBrace(
        const PrintToken& token, const PrintToken* previous, const PrintToken* next, const PrintToken* rawNext
    ) {
        const SyntaxNode* block = token.parentKind == SyntaxNodeKind::BlockScopeClose
            ? NearestAncestor(token, SyntaxNodeKind::CompoundStatement)
            : (
                token.node != nullptr && token.parentKind == SyntaxNodeKind::CompoundStatement
                    ? token.node->parent
                    : nullptr
            );
        if (!compactRightBraceRoles_.empty()) {
            const BraceRole role = compactRightBraceRoles_.back();
            compactRightBraceRoles_.pop_back();
            if (role == BraceRole::Compact) {
                return;
            }
            const bool followedByAttachmentKeyword = next != nullptr && AttachesToFollowingBlockKeyword(token, *next);
            if (
                role != BraceRole::CaseBlock && !followedByAttachmentKeyword && ShouldAttachAfterBlockClose(token, next)
            ) {
                return;
            }
            if (followedByAttachmentKeyword) {
                BufferFollowingAttachedComments();
            }
            FlushAfterToken(token, rawNext);
            return;
        }
        if (block != nullptr && !conditionalBlockIndents_.empty() && conditionalBlockIndents_.back().body == block) {
            FlushPendingTokens({}, token.inMacroValue);
            if (output_.State().lineHasText) {
                NewLine(token.inMacroValue);
            }
            indentLevel_ = conditionalBlockIndents_.back().indent;
            conditionalBlockIndents_.pop_back();
            BufferToken(token);
            if (ShouldAttachAfterBlockClose(token, next)) {
                return;
            }
            FlushAfterToken(token, rawNext);
            return;
        }
        if (IsCompactSingleStatementFunctionBodyBrace(token)) {
            BufferToken(token);
            if (ShouldAttachAfterBlockClose(token, next)) {
                return;
            }
            FlushAfterToken(token, rawNext);
            return;
        }
        const BraceRole tokenRole = RoleForBrace(token);
        if (tokenRole == BraceRole::Compact) {
            BufferToken(token);
            return;
        }
        const BraceRole role = braceStack_.empty() ? tokenRole : braceStack_.back().role;
        FlushPendingTokens({}, token.inMacroValue);
        // A non-compact closing brace is positioned by its brace frame, never by a pending
        // declaration or list-item indent left by the preceding construct.
        output_.SetPendingIndent(std::nullopt);
        std::optional<int> restoreIndent;
        std::optional<int> closeIndent;
        if (!braceStack_.empty()) {
            restoreIndent = braceStack_.back().indentRestore;
            closeIndent = braceStack_.back().closeIndent;
            braceStack_.pop_back();
        }
        if (role == BraceRole::NamespaceLike) {
            if (output_.State().lineHasText) {
                NewLine(token.inMacroValue);
            }
            NamespaceSeparatorBefore(token, previous);
            BufferToken(token);
            if (StartsItemSuffix(next)) {
                return;
            }
            FlushAfterToken(token, rawNext);
            return;
        }
        if (role == BraceRole::CaseBlock) {
            if (output_.State().lineHasText) {
                NewLine(token.inMacroValue);
            }
            WriteWithIndentOffset("}", -1);
            if (rawNext == nullptr || rawNext->kind != PrintTokenKind::TrailingComment) {
                NewLine(PrintTokenContinuesMacroLine(token, rawNext));
            }
            return;
        }
        if (role != BraceRole::Compact) {
            if (output_.State().lineHasText) {
                NewLine(token.inMacroValue);
            }
            const bool isSwitchBody =
                block != nullptr && block->parent != nullptr && block->parent->kind == SyntaxNodeKind::SwitchStatement;
            if (isSwitchBody) {
                CloseCaseBodyIndentIfNeeded(token.macroDefinition);
            }
            indentLevel_ = closeIndent.value_or(restoreIndent.value_or(std::max(0, indentLevel_ - 1)));
            if (restoreIndent && *restoreIndent != indentLevel_) {
                pendingIndentRestoreAfterFlush_ = *restoreIndent;
            }
            BufferToken(token);
            const std::optional<int> splitListContinuationIndent = layoutTree_->Lists().AfterBlock(token, next);
            if (isSwitchBody) {
                switchDepth_ = std::max(0, switchDepth_ - 1);
            }
            if (ShouldAttachAfterBlockClose(token, next)) {
                return;
            }
            FlushPendingTokens(
                {},
                (rawNext == nullptr || rawNext->kind != PrintTokenKind::TrailingComment) &&
                    PrintTokenContinuesMacroLine(token, rawNext)
            );
            if (rawNext == nullptr || rawNext->kind != PrintTokenKind::TrailingComment) {
                NewLine(PrintTokenContinuesMacroLine(token, rawNext));
                output_.SetPendingIndent(splitListContinuationIndent);
            }
            return;
        }
    }
};

}  // namespace

namespace {

std::string PrintFormatModel(
    const FormatterConfig& config,
    const FormatModel& model,
    std::string_view sourcePath,
    FormatModelTextStats* stats,
    FormatBreakModelDumpWriter* breakModelDump
) {
    if (!model.root) {
        return {};
    }
    const auto tokenizeStart =
        stats == nullptr ? std::chrono::steady_clock::time_point{} : std::chrono::steady_clock::now();
    std::vector<PrintToken> tokens = BuildPrintTokens(model, config);
    if (stats != nullptr) {
        stats->tokenize += std::chrono::steady_clock::now() - tokenizeStart;
    }
    const auto printStart =
        stats == nullptr ? std::chrono::steady_clock::time_point{} : std::chrono::steady_clock::now();
    const size_t sourceSize = model.sourceText == nullptr ? 0 : model.sourceText->size();
    const auto layout = LayoutPlanner(config, sourcePath, stats, breakModelDump).Plan(tokens, sourceSize, model.nodes);
    const auto emitStart =
        stats == nullptr ? std::chrono::steady_clock::time_point{} : std::chrono::steady_clock::now();
    std::string result = EmitFormatLayoutProgram(
        layout->Program(), config.indentWidth, config.columnLimit, config.spacesBeforeTrailingComments
    );
    if (stats != nullptr) {
        stats->emit += std::chrono::steady_clock::now() - emitStart;
        stats->print += std::chrono::steady_clock::now() - printStart;
    }
    return result;
}

}  // namespace

std::string FormatModelText(const FormatterConfig& config, const FormatModel& model, std::string_view sourcePath) {
    return PrintFormatModel(config, model, sourcePath, nullptr, nullptr);
}

std::string FormatModelText(
    const FormatterConfig& config, const FormatModel& model, std::string_view sourcePath, FormatModelTextStats& stats
) {
    return PrintFormatModel(config, model, sourcePath, &stats, nullptr);
}

void DumpFormatBreakTrees(
    const FormatterConfig& config, const FormatModel& model, std::string_view sourcePath, FILE* output
) {
    FormatBreakModelDumpWriter dump(output);
    (void)PrintFormatModel(config, model, sourcePath, nullptr, &dump);
}
