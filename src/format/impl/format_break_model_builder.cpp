#include "format/impl/format_break_model_builder.h"
#include "format/impl/format_syntax_map.h"
#include "format/impl/format_syntax_helpers.h"
#include "format/impl/format_string_literals.h"
#include "format/impl/format_dsl.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <span>
#include <utility>

#include "format/impl/format_break_cost.h"
#include "format/impl/format_break_model_inline_helpers.h"

namespace {

using ConstSyntaxChildList = std::vector<const SyntaxNode*>;

bool SyntaxNodeHasLocalClass(const SyntaxNode& node, SyntaxNodeClass syntaxNodeClass) {
    return (node.classes & static_cast<std::uint64_t>(syntaxNodeClass)) != 0;
}

bool IsSyntaxTriviaNode(const SyntaxNode* node) {
    return node == nullptr ||
        SyntaxNodeHasLocalClass(*node, SyntaxNodeClass::Trivia) ||
        SyntaxNodeKindHasClass(node->kind, SyntaxNodeClass::Trivia);
}

bool IsTemplateAngleToken(const FormatBreakToken& token) {
    return IsTemplateAnglePrintToken(FormatBreakTokenValue(token));
}

FormatBreakDelimiterKind OpeningDelimiter(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    if (printToken.kind != PrintTokenKind::Known) {
        return FormatBreakDelimiterKind::None;
    }
    FormatBreakDelimiterKind delimiter = FormatBreakDelimiterKind::None;
    switch (printToken.syntaxKind) {
        case SyntaxNodeKind::LeftParen:
            delimiter = FormatBreakDelimiterKind::Paren;
            break;
        case SyntaxNodeKind::LeftBracket:
            delimiter = FormatBreakDelimiterKind::Bracket;
            break;
        case SyntaxNodeKind::LeftBrace:
            delimiter = FormatBreakDelimiterKind::Brace;
            break;
        case SyntaxNodeKind::Less:
            delimiter = IsTemplateAngleToken(token) ? FormatBreakDelimiterKind::Angle : FormatBreakDelimiterKind::None;
            break;
        default:
            break;
    }
    return delimiter;
}

FormatBreakDelimiterKind ClosingDelimiter(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    if (printToken.kind != PrintTokenKind::Known) {
        return FormatBreakDelimiterKind::None;
    }
    switch (printToken.syntaxKind) {
        case SyntaxNodeKind::RightParen:
            return FormatBreakDelimiterKind::Paren;
        case SyntaxNodeKind::RightBracket:
            return FormatBreakDelimiterKind::Bracket;
        case SyntaxNodeKind::RightBrace:
            return FormatBreakDelimiterKind::Brace;
        case SyntaxNodeKind::Greater:
            return IsTemplateAngleToken(token) ? FormatBreakDelimiterKind::Angle : FormatBreakDelimiterKind::None;
        default:
            return FormatBreakDelimiterKind::None;
    }
}

bool IsSelectedSeparator(const FormatBreakToken& token) {
    return FormatBreakTokenKind(token) == PrintTokenKind::Known && (
        FormatBreakTokenSyntaxKind(token) == SyntaxNodeKind::Comma ||
        FormatBreakTokenSyntaxKind(token) == SyntaxNodeKind::Semicolon
    );
}

bool IsBinaryOperatorForNode(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    return printToken.kind == PrintTokenKind::Known &&
        PrintTokenSyntaxHasClass(printToken, SyntaxNodeClass::BinaryOperator) &&
        printToken.parentKind == SyntaxNodeKind::BinaryExpression;
}

bool ContinuesConditionalChain(const SyntaxNode& node, SyntaxNodeKind op) {
    const SyntaxNode* child = &node;
    const SyntaxNode* parent = child->parent;
    if (
        !SyntaxNodeKindHasClass(op, SyntaxNodeClass::ChainOperator) ||
        parent == nullptr ||
        !SyntaxNodeHasClass(*parent, SyntaxNodeClass::ConditionalPreprocessorTree)
    ) {
        return false;
    }
    while (parent != nullptr) {
        const bool conditional = SyntaxNodeHasClass(*parent, SyntaxNodeClass::ConditionalPreprocessorTree);
        if (!conditional && parent->kind != SyntaxNodeKind::BinaryExpression) {
            return false;
        }
        for (size_t index = 0; index < parent->children.size(); ++index) {
            const SyntaxNode* part = parent->children[index];
            if (part == child) {
                break;
            }
            if (part == nullptr || (conditional && IsConditionalPreprocessorHeaderChild(*parent, index))) {
                continue;
            }
            if (SyntaxNodeHasClass(*part, SyntaxNodeClass::BinaryOperator)) {
                return part->kind == op;
            }
        }
        if (!conditional) {
            return false;
        }
        child = parent;
        parent = parent->parent;
    }
    return false;
}

bool IsAssignmentOperatorForNode(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    return printToken.kind == PrintTokenKind::Known &&
        PrintTokenSyntaxHasClass(printToken, SyntaxNodeClass::AssignmentOperator);
}

bool IsConditionalOperatorForNode(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    return printToken.kind == PrintTokenKind::Known &&
        printToken.parentKind == SyntaxNodeKind::ConditionalExpression &&
        (printToken.syntaxKind == SyntaxNodeKind::Question || printToken.syntaxKind == SyntaxNodeKind::Colon);
}

bool IsMemberChainOperatorForNode(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    return printToken.kind == PrintTokenKind::Known &&
        printToken.parentKind == SyntaxNodeKind::FieldExpression &&
        (printToken.syntaxKind == SyntaxNodeKind::Dot || printToken.syntaxKind == SyntaxNodeKind::Arrow);
}

bool IsCommaOperatorForNode(const FormatBreakToken& token) {
    const PrintToken& printToken = FormatBreakTokenValue(token);
    return printToken.kind == PrintTokenKind::Known &&
        printToken.parentKind == SyntaxNodeKind::CommaExpression &&
        PrintTokenSyntaxHasClass(printToken, SyntaxNodeClass::ChainOperator);
}

bool IsForHeaderDelimiter(const FormatBreakToken& open) {
    const PrintToken& printToken = FormatBreakTokenValue(open);
    return printToken.syntaxKind == SyntaxNodeKind::LeftParen && (
        printToken.parentKind == SyntaxNodeKind::ForStatement ||
        printToken.grandParentKind == SyntaxNodeKind::ForStatement
    );
}

bool IsChainOperatorToken(const FormatBreakToken& token) {
    return FormatBreakTokenKind(token) == PrintTokenKind::Known &&
        SyntaxNodeKindHasClass(FormatBreakTokenSyntaxKind(token), SyntaxNodeClass::ChainOperator);
}

bool IsLogicalOperatorToken(const FormatBreakToken& token) {
    return IsChainOperatorToken(token) && (
        FormatBreakTokenSyntaxKind(token) == SyntaxNodeKind::AmpersandAmpersand ||
        FormatBreakTokenSyntaxKind(token) == SyntaxNodeKind::PipePipe
    );
}

bool IsLogicalChain(const FormatBreakNode& node) {
    return node.kind == FormatBreakNodeKind::Chain &&
        node.chainKind == FormatBreakChainKind::AfterOperator &&
        !node.operators.empty() &&
        std::all_of(node.operators.begin(), node.operators.end(), IsLogicalOperatorToken);
}

bool IsFlatChainOperator(const FormatBreakToken& token) { return IsChainOperatorToken(token); }

bool IsFlatParenthesizedChain(const FormatBreakNode& node) {
    return node.kind == FormatBreakNodeKind::Chain &&
        node.chainKind == FormatBreakChainKind::AfterOperator &&
        !node.operators.empty() &&
        std::all_of(node.operators.begin(), node.operators.end(), IsFlatChainOperator);
}

bool IsAssignmentChain(const FormatBreakNode& node) {
    return node.kind == FormatBreakNodeKind::Chain &&
        std::any_of(node.operators.begin(), node.operators.end(), IsAssignmentOperatorForNode);
}

bool HasAssignmentContinuation(const FormatBreakNode& node) {
    return IsAssignmentChain(node) ||
        std::any_of(node.operands.begin(), node.operands.end(), [](const FormatBreakNode* operand) {
            return operand != nullptr && IsAssignmentChain(*operand);
        });
}

FormatBreakNode* UnwrapTriviaSequence(FormatBreakNode* node) {
    if (node == nullptr) {
        return nullptr;
    }
    if (node->kind == FormatBreakNodeKind::Token && IsStructuralTriviaToken(FormatBreakTokenValue(node->token))) {
        return nullptr;
    }
    if (node->kind != FormatBreakNodeKind::Sequence) {
        return node;
    }
    FormatBreakNode* expression = nullptr;
    for (FormatBreakNode* child : node->children) {
        FormatBreakNode* content = UnwrapTriviaSequence(child);
        if (content == nullptr) {
            continue;
        }
        if (expression != nullptr) {
            return node;
        }
        expression = content;
    }
    return expression;
}

bool IsCallLikeParenthesis(const FormatBreakToken& open) {
    const PrintToken& printToken = FormatBreakTokenValue(open);
    return
        printToken.parentKind == SyntaxNodeKind::ArgumentList || printToken.parentKind == SyntaxNodeKind::ParameterList;
}

bool UsesFlatLogicalContinuation(const FormatBreakToken& open, const FormatBreakNode& item) {
    if (!IsLogicalChain(item) || IsCallLikeParenthesis(open)) {
        return false;
    }
    const PrintToken& printToken = FormatBreakTokenValue(open);
    if (printToken.parentKind == SyntaxNodeKind::RequiresClause) {
        return true;
    }
    if (
        printToken.parentKind == SyntaxNodeKind::ForStatement ||
        printToken.grandParentKind == SyntaxNodeKind::ForStatement
    ) {
        return false;
    }
    return SyntaxNodeKindHasClass(printToken.parentKind, SyntaxNodeClass::FlatLogicalHeader) ||
        SyntaxNodeKindHasClass(printToken.grandParentKind, SyntaxNodeClass::FlatLogicalHeader);
}

bool UsesFlatNonCallParenthesisContinuation(const FormatBreakToken& open) {
    const PrintToken& printToken = FormatBreakTokenValue(open);
    if (printToken.kind != PrintTokenKind::Known || printToken.syntaxKind != SyntaxNodeKind::LeftParen) {
        return false;
    }
    return !IsCallLikeParenthesis(open) &&
        printToken.parentKind != SyntaxNodeKind::ForStatement &&
        printToken.grandParentKind != SyntaxNodeKind::ForStatement;
}

class BreakModelBuilder {
public:
    BreakModelBuilder(
        std::span<const PrintToken> tokens,
        FormatBreakWorkspace* workspace,
        std::pmr::memory_resource* resource,
        const FormatterConfig* config
    ) : model_(resource), selectedTokens_(workspace), sourceTokens_(tokens), config_(config) {
        selectedTokens_.Reserve(tokens.size());
        const PrintToken* previous = nullptr;
        bool firstToken = true;
        for (size_t index = 0; index < tokens.size(); ++index) {
            const PrintToken& token = tokens[index];
            if (token.kind == PrintTokenKind::BlankLine) {
                continue;
            }
            const bool spaceBefore =
                token.spaceBeforeKnown ? token.spaceBefore : FormatTokenNeedsSpace(previous, token);
            const SyntaxNode* sharedAncestor = token.node;
            if (token.node != nullptr) {
                auto [selected, inserted] = selectedTokens_.Insert(token.node, {});
                *selected = FormatBreakToken{&token, spaceBefore};
                // An entry without a token marks an ancestor. Once marked, its
                // own ancestors are already present, so selection needs one table.
                if (inserted) {
                    sharedAncestor = token.node->parent;
                    while (sharedAncestor != nullptr && selectedTokens_.Insert(sharedAncestor, {}).second) {
                        sharedAncestor = sharedAncestor->parent;
                    }
                }
            }
            if (firstToken) {
                root_ = token.node;
            } else if (sharedAncestor == nullptr || root_ == nullptr) {
                root_ = nullptr;
            } else if (sharedAncestor->depth < root_->depth) {
                root_ = sharedAncestor;
            }
            firstToken = false;
            previous = &token;
        }
        // Selection contains every ancestor of earlier tokens. The first shared
        // ancestor can extend their common root only when it is above that root;
        // finding it during insertion avoids a second ancestry walk per token.
    }

    FormatBreakModel Build() {
        if (root_ != nullptr) {
            model_.root = BuildSyntaxNode(*root_, 0);
        }
        if (!model_.root) {
            model_.root = MakeNode(FormatBreakNodeKind::Sequence, 0);
        }
        for (FormatBreakNode& node : *model_.nodes) {
            if (node.kind == FormatBreakNodeKind::Chain && (
                node.chainKind == FormatBreakChainKind::AfterOperator ||
                node.chainKind == FormatBreakChainKind::AssignmentTargets
            )) {
                for (size_t index = 1; index < node.operands.size(); ++index) {
                    node.forceSplit = node.forceSplit || StartsWithStandaloneComment(node.operands[index]);
                }
            }
        }
        if (config_ != nullptr) {
            ConfigureBuilderChains(model_, *config_);
        }
        costNormalizer_.Finalize(*model_.root);
        return std::move(model_);
    }

private:
    FormatBreakModel model_;
    const SyntaxNode* root_ = nullptr;
    FormatSyntaxMap<FormatBreakToken> selectedTokens_;
    std::span<const PrintToken> sourceTokens_;
    const FormatterConfig* config_;
    int nextId_ = 1;
    std::vector<size_t> itemCapacities_;
    FormatBreakCostNormalizer costNormalizer_;

    static bool StartsWithStandaloneComment(const FormatBreakNode* node) {
        if (node == nullptr) {
            return false;
        }
        if (node->kind == FormatBreakNodeKind::Token) {
            return !node->token.contextOnly && FormatBreakTokenKind(node->token) == PrintTokenKind::Comment;
        }
        return node->kind == FormatBreakNodeKind::Sequence &&
            !node->children.empty() &&
            StartsWithStandaloneComment(node->children.front());
    }

    bool ContainsSelected(const SyntaxNode& node) const { return selectedTokens_.Contains(&node); }

    SyntaxNodeKind ParentKind(const SyntaxNode& node) const {
        return node.parent == nullptr ? SyntaxNodeKind::Unknown : node.parent->kind;
    }

    std::optional<FormatBreakToken> TokenForNode(const SyntaxNode& node) const {
        const auto* token = selectedTokens_.Find(&node);
        return token == nullptr || token->token == nullptr ? std::nullopt : std::optional(*token);
    }

    std::span<FormatBreakNode*> StoreNodePointers(std::span<FormatBreakNode* const> nodes) {
        return model_.nodePointers.Append(nodes);
    }

    std::span<FormatBreakNode*> StoreNodePointers(const std::vector<FormatBreakNode*>& nodes) {
        return StoreNodePointers(std::span<FormatBreakNode* const>{nodes.data(), nodes.size()});
    }

    std::span<FormatBreakNode*> StoreNodePointers(std::initializer_list<FormatBreakNode*> nodes) {
        return StoreNodePointers(std::span<FormatBreakNode* const>{nodes.begin(), nodes.size()});
    }

    std::span<FormatBreakToken> StoreTokens(std::span<const FormatBreakToken> tokens) {
        return model_.tokens.Append(tokens);
    }

    std::span<FormatBreakToken> StoreTokens(std::initializer_list<FormatBreakToken> tokens) {
        return StoreTokens(std::span<const FormatBreakToken>{tokens.begin(), tokens.size()});
    }

    const SyntaxNode* currentSyntaxOwner_ = nullptr;

    FormatBreakNode* MakeNode(FormatBreakNodeKind kind, int depth) {
        auto& node = model_.nodes->emplace_back(kind, depth, currentSyntaxOwner_, nextId_++);
        model_.hasLayoutChoice =
            model_.hasLayoutChoice || (kind != FormatBreakNodeKind::Token && kind != FormatBreakNodeKind::Sequence);
        return &node;
    }

    FormatBreakNode* BuildToken(const FormatBreakToken& token, int depth) {
        return &model_.nodes->emplace_back(FormatBreakNodeKind::Token, depth, currentSyntaxOwner_, nextId_++, token);
    }

    static bool IsStringTokenChild(const FormatBreakNode* node) {
        const FormatBreakToken* token = FormatBreakNodeToken(node);
        return token != nullptr && IsStringLike(FormatBreakTokenValue(*token));
    }

    static bool IsInlineStringComment(const FormatBreakNode* node) {
        const FormatBreakToken* token = FormatBreakNodeToken(node);
        return token != nullptr &&
            FormatBreakTokenKind(*token) == PrintTokenKind::Text &&
            FormatBreakTokenValue(*token).node != nullptr &&
            SyntaxNodeHasClass(*FormatBreakTokenValue(*token).node, SyntaxNodeClass::Comment);
    }

    static bool IsArgumentList(const FormatBreakNode* node) {
        if (node == nullptr) {
            return false;
        }
        if (const FormatBreakToken* atom = FormatBreakNodeToken(node)) {
            return FormatBreakTokenSyntaxKind(*atom) == SyntaxNodeKind::ArgumentList;
        }
        if (node->kind != FormatBreakNodeKind::Delimited || node->children.empty()) {
            return false;
        }
        const FormatBreakToken* open = FormatBreakNodeToken(node->children.front());
        return open != nullptr && FormatBreakTokenValue(*open).parentKind == SyntaxNodeKind::ArgumentList;
    }

    static bool ShouldPreservePendingBlankLine(const FormatBreakNode& list, bool pendingBlankLine, bool beforeComment) {
        return pendingBlankLine && (beforeComment || !list.items.empty());
    }

    void AppendListItem(FormatBreakNode& list, FormatBreakNode* item, bool blankLineBefore) {
        list.forceSplit = list.forceSplit || blankLineBefore;
        const auto id = static_cast<size_t>(list.id);
        if (itemCapacities_.size() <= id) {
            itemCapacities_.resize(id + 1);
        }
        auto& capacity = itemCapacities_[id];
        const size_t count = list.items.size();
        if (count == capacity) {
            capacity = std::max(size_t{2}, capacity * 2);
            auto storage = model_.listItems.Allocate(capacity);
            std::copy(list.items.begin(), list.items.end(), storage.begin());
            list.items = storage.first(count);
        }
        list.items = {list.items.data(), count + 1};
        list.items.back() = FormatBreakListItem{.node = item, .blankLineBefore = blankLineBefore};
    }

    FormatBreakNode* BuildListItem(const ConstSyntaxChildList& children, int depth, bool parameter) {
        if (auto item = BuildDelimitedAssignmentItem(children, depth, parameter)) {
            return item;
        }
        if (parameter) {
            if (auto item = BuildTypedDeclarator(children, depth, true)) {
                return item;
            }
        }
        return BuildSequenceFromPointers(children, depth);
    }

    void AppendDelimitedItem(
        FormatBreakNode& delimited,
        ConstSyntaxChildList& itemChildren,
        const FormatBreakToken& open,
        int depth,
        bool blankLineBefore = false
    ) {
        if (itemChildren.empty()) {
            return;
        }
        const bool parameter = FormatBreakTokenValue(open).parentKind == SyntaxNodeKind::ParameterList;
        FormatBreakNode* item = BuildListItem(itemChildren, depth + 1, parameter);
        FormatBreakNode* chain = UnwrapTriviaSequence(item);
        if (chain && chain->kind == FormatBreakNodeKind::StatementSequence && chain->forceSplit) {
            delimited.forceSplit = true;
        }
        const bool untypedDelimiter = FormatBreakTokenValue(open).parentKind == SyntaxNodeKind::Unknown;
        if (
            delimited.delimiterKind == FormatBreakDelimiterKind::Paren &&
            chain &&
            chain->kind == FormatBreakNodeKind::Chain &&
            chain->chainKind != FormatBreakChainKind::Ternary &&
            !HasAssignmentContinuation(*chain) && (
                untypedDelimiter || (
                    IsFlatParenthesizedChain(*chain) &&
                    (UsesFlatLogicalContinuation(open, *chain) || UsesFlatNonCallParenthesisContinuation(open))
                )
            )
        ) {
            chain->flatSplitIndent = true;
        }
        AppendListItem(delimited, item, blankLineBefore);
        itemChildren.clear();
    }

    void AppendEmptyDelimitedItem(FormatBreakNode& delimited, int depth, bool blankLineBefore = false) {
        AppendListItem(delimited, MakeNode(FormatBreakNodeKind::Sequence, depth + 1), blankLineBefore);
    }

    void AppendStandaloneCommentItem(
        FormatBreakNode& list, const FormatBreakToken& comment, int depth, bool blankLineBefore = false
    ) {
        AppendListItem(list, BuildToken(comment, depth + 1), blankLineBefore);
    }

    void AttachTrailingCommentToPreviousItem(FormatBreakNode& list, const FormatBreakToken& comment) {
        if (list.items.empty()) {
            list.leadingTrailingComment = comment;
            return;
        }
        list.items.back().trailingComment = comment;
    }

    static bool AttachSeparatorToPreviousItem(FormatBreakNode& list, const FormatBreakToken& separator) {
        if (list.items.empty()) {
            return false;
        }
        list.items.back().separator = separator;
        return true;
    }

    static bool EndsWithBodyHeader(const FormatBreakNode& node) {
        if (node.kind == FormatBreakNodeKind::BodyHeader) {
            return true;
        }
        if (node.kind != FormatBreakNodeKind::Sequence || node.children.empty()) {
            return false;
        }
        const FormatBreakNode* tail = node.children.back();
        return tail != nullptr && EndsWithBodyHeader(*tail);
    }

    static bool ContainsSyntaxKind(const SyntaxNode& node, SyntaxNodeKind kind) {
        if (node.kind == kind) {
            return true;
        }
        return std::any_of(node.children.begin(), node.children.end(), [kind](const SyntaxNode* child) {
            return child != nullptr && ContainsSyntaxKind(*child, kind);
        });
    }

    static bool ContainsNonemptyRequirementSequence(const SyntaxNode& node) {
        if (node.kind == SyntaxNodeKind::RequirementSeq) {
            return std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
                return child != nullptr &&
                    child->kind != SyntaxNodeKind::LeftBrace &&
                    child->kind != SyntaxNodeKind::RightBrace;
            });
        }
        return std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
            return child != nullptr && ContainsNonemptyRequirementSequence(*child);
        });
    }

    static bool ContainsFunctionPointerDeclarator(const SyntaxNode& node) {
        return ContainsSyntaxKind(node, SyntaxNodeKind::PointerDeclarator) ||
            ContainsSyntaxKind(node, SyntaxNodeKind::AbstractPointerDeclarator) ||
            ContainsSyntaxKind(node, SyntaxNodeKind::ParenthesizedDeclarator) ||
            ContainsSyntaxKind(node, SyntaxNodeKind::AbstractParenthesizedDeclarator);
    }

    static bool FunctionDeclaratorTargetContainsFunctionPointerDeclarator(const SyntaxNode& node) {
        if (node.kind != SyntaxNodeKind::FunctionDeclarator) {
            return false;
        }
        for (const SyntaxNode* child : node.children) {
            if (child == nullptr) {
                continue;
            }
            if (child->kind == SyntaxNodeKind::ParameterList) {
                return false;
            }
            if (ContainsFunctionPointerDeclarator(*child)) {
                return true;
            }
        }
        return false;
    }

    FormatBreakNode* FinishDelimited(FormatBreakNode* node) {
        if (node != nullptr) {
            costNormalizer_.ObserveDelimited(*node);
        }
        return node;
    }

    static void MarkBodyHeaderSplitAtParentIndentWhenLineStarts(FormatBreakNode& node) {
        if (node.kind == FormatBreakNodeKind::BodyHeader) {
            node.bodyHeaderSplitAtParentIndentWhenLineStarts = true;
        }
        for (FormatBreakNode* child : node.children) {
            if (child) {
                MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*child);
            }
        }
        for (FormatBreakListItem& item : node.items) {
            if (item.node) {
                MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*item.node);
            }
        }
        for (FormatBreakNode* operand : node.operands) {
            if (operand) {
                MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*operand);
            }
        }
    }

    static bool ContainsForceSplitAdjacentStrings(const FormatBreakNode& node) {
        if (node.kind == FormatBreakNodeKind::AdjacentStrings && node.forceSplit) {
            return true;
        }
        for (const FormatBreakNode* child : node.children) {
            if (child && ContainsForceSplitAdjacentStrings(*child)) {
                return true;
            }
        }
        for (const FormatBreakListItem& item : node.items) {
            if (item.node && ContainsForceSplitAdjacentStrings(*item.node)) {
                return true;
            }
        }
        for (const FormatBreakNode* operand : node.operands) {
            if (operand && ContainsForceSplitAdjacentStrings(*operand)) {
                return true;
            }
        }
        return false;
    }

    static void MarkForceSplitAdjacentStringsFlat(FormatBreakNode& node) {
        if (node.kind == FormatBreakNodeKind::AdjacentStrings && node.forceSplit) {
            node.flatSplitIndent = true;
        }
        if (node.kind == FormatBreakNodeKind::Delimited && !node.children.empty()) {
            const FormatBreakNode* open = node.children.front();
            if (open != nullptr && open->kind == FormatBreakNodeKind::Token) {
                const PrintToken& token = FormatBreakTokenValue(open->token);
                if (
                    SyntaxNodeKindHasClass(token.parentKind, SyntaxNodeClass::SemanticDelimitedParent) ||
                    SyntaxNodeKindHasClass(token.grandParentKind, SyntaxNodeClass::SemanticDelimitedParent)
                ) {
                    return;
                }
            }
        }
        for (FormatBreakNode* child : node.children) {
            if (child) {
                MarkForceSplitAdjacentStringsFlat(*child);
            }
        }
        for (FormatBreakListItem& item : node.items) {
            if (item.node) {
                MarkForceSplitAdjacentStringsFlat(*item.node);
            }
        }
        for (FormatBreakNode* operand : node.operands) {
            if (operand) {
                MarkForceSplitAdjacentStringsFlat(*operand);
            }
        }
    }

    static bool IsEmptyCompoundBlock(const SyntaxNode& node) {
        if (!SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::CompoundBlock)) {
            return false;
        }
        for (const SyntaxNode* child : node.children) {
            if (
                child != nullptr &&
                child->kind != SyntaxNodeKind::LeftBrace &&
                child->kind != SyntaxNodeKind::RightBrace
            ) {
                return false;
            }
        }
        return true;
    }

    void GroupAdjacentStrings(FormatBreakNode& sequence, int depth) {
        // This sequence exclusively owns its child span. Compact it in place;
        // each grouped run copies its operands before its first slot is replaced.
        size_t groupedCount = 0;
        for (size_t index = 0; index < sequence.children.size();) {
            if (!IsStringTokenChild(sequence.children[index])) {
                sequence.children[groupedCount++] = sequence.children[index];
                ++index;
                continue;
            }

            const size_t begin = index;
            ++index;
            while (index < sequence.children.size()) {
                size_t next = index;
                while (next < sequence.children.size() && IsInlineStringComment(sequence.children[next])) {
                    ++next;
                }
                if (next == sequence.children.size() || !IsStringTokenChild(sequence.children[next])) {
                    break;
                }
                index = next + 1;
            }
            if (index - begin == 1) {
                sequence.children[groupedCount++] = sequence.children[begin];
                continue;
            }

            auto strings = MakeNode(FormatBreakNodeKind::AdjacentStrings, depth + 1);
            std::vector<FormatStringPart> parts;
            parts.reserve(index - begin);
            for (size_t cursor = begin; cursor < index; ++cursor) {
                const PrintToken& token = FormatBreakTokenValue(*FormatBreakNodeToken(sequence.children[cursor]));
                parts.push_back({
                    .text = FormatTokenText(token),
                    .startsSourceLine = token.node != nullptr && token.node->startsSourceLine,
                    .blankLineBefore = token.blankLineBefore,
                    .isComment = IsInlineStringComment(sequence.children[cursor]),
                });
            }
            FormatAdjacentStrings analysis = AnalyzeAdjacentStrings(parts);
            strings->forceSplit = analysis.requiresSplit;
            model_.stringRuns.push_back(std::move(analysis.compactSpellings));
            strings->compactStringTexts = model_.stringRuns.back();
            strings->operands = StoreNodePointers(sequence.children.subspan(begin, index - begin));
            sequence.children[groupedCount++] = strings;
        }
        sequence.children = sequence.children.first(groupedCount);
    }

    static void EraseChildren(std::span<FormatBreakNode*>& children, size_t begin, size_t end) {
        std::move(children.begin() + end, children.end(), children.begin() + begin);
        children = children.first(children.size() - (end - begin));
    }

    void GroupMemberCallArguments(std::span<FormatBreakNode*>& children, int depth) {
        for (size_t index = 0; index + 1 < children.size();) {
            FormatBreakNode* chain = children[index];
            if (
                chain == nullptr ||
                chain->kind != FormatBreakNodeKind::Chain ||
                chain->chainKind != FormatBreakChainKind::MemberBeforeOperator ||
                chain->operands.empty() ||
                !IsArgumentList(children[index + 1])
            ) {
                ++index;
                continue;
            }

            auto call = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
            call->children = StoreNodePointers({chain->operands.back(), children[index + 1]});
            chain->operands.back() = call;
            EraseChildren(children, index + 1, index + 2);
        }
    }

    void GroupRepeatedCallApplications(std::span<FormatBreakNode*>& children, int depth) {
        for (size_t begin = 1; begin < children.size();) {
            if (!IsArgumentList(children[begin])) {
                ++begin;
                continue;
            }
            size_t end = begin + 1;
            while (end < children.size() && IsArgumentList(children[end])) {
                ++end;
            }
            FormatBreakNode* receiver = children[begin - 1];
            const bool parenthesizedReceiver = receiver != nullptr &&
                receiver->kind == FormatBreakNodeKind::Delimited &&
                receiver->delimiterKind == FormatBreakDelimiterKind::Paren;
            if (!parenthesizedReceiver && end - begin < 2) {
                begin = end;
                continue;
            }

            size_t firstArgument = begin;
            if (!parenthesizedReceiver) {
                receiver = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
                receiver->children = StoreNodePointers({children[begin - 1], children[begin]});
                ++firstArgument;
            }

            auto operands = model_.nodePointers.Allocate(end - firstArgument + 1);
            operands.front() = receiver;
            std::copy(children.begin() + firstArgument, children.begin() + end, operands.begin() + 1);

            auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
            chain->chainKind = FormatBreakChainKind::CallApplication;
            chain->operands = operands;

            children[begin - 1] = chain;
            EraseChildren(children, begin, end);
            begin = begin > 1 ? begin - 1 : 1;
        }
    }

    static bool ChainOperatorsMatch(const FormatBreakNode& chain, std::optional<SyntaxNodeKind> operatorKind) {
        return !operatorKind ||
            std::all_of(chain.operators.begin(), chain.operators.end(), [operatorKind](const FormatBreakToken& token) {
                return FormatBreakTokenSyntaxKind(token) == *operatorKind;
            });
    }

    static FormatBreakNode* MatchingChain(
        FormatBreakNode* node, FormatBreakChainKind chainKind, std::optional<SyntaxNodeKind> operatorKind = std::nullopt
    ) {
        if (node == nullptr || node->kind != FormatBreakNodeKind::Chain) {
            return nullptr;
        }
        return node->chainKind == chainKind && ChainOperatorsMatch(*node, operatorKind) ? node : nullptr;
    }

    static std::vector<FormatBreakToken> DetachTrailingStandaloneComments(FormatBreakNode*& node) {
        std::vector<FormatBreakToken> comments;
        if (node == nullptr || node->kind != FormatBreakNodeKind::Sequence) {
            return comments;
        }
        size_t commentBegin = node->children.size();
        while (commentBegin > 0) {
            const FormatBreakNode* child = node->children[commentBegin - 1];
            if (
                child == nullptr ||
                child->kind != FormatBreakNodeKind::Token ||
                FormatBreakTokenKind(child->token) != PrintTokenKind::Comment
            ) {
                break;
            }
            --commentBegin;
        }
        if (commentBegin == node->children.size()) {
            return comments;
        }
        comments.reserve(node->children.size() - commentBegin);
        for (size_t index = commentBegin; index < node->children.size(); ++index) {
            comments.push_back(node->children[index]->token);
        }
        node->children = node->children.first(commentBegin);
        if (node->children.size() == 1) {
            node = node->children.front();
        }
        return comments;
    }

    FormatBreakNode* BuildFunctionPointerAliasDeclaration(const SyntaxNode& node, int depth) {
        std::optional<size_t> operatorIndex;
        std::optional<size_t> declaratorIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (child->kind == SyntaxNodeKind::Equal) {
                operatorIndex = index;
                continue;
            }
            if (operatorIndex && (child->kind == SyntaxNodeKind::LeftParen || child->isDeclarator)) {
                declaratorIndex = index;
                break;
            }
        }
        if (!operatorIndex || !declaratorIndex || *declaratorIndex <= *operatorIndex + 1) {
            return nullptr;
        }
        const std::optional<FormatBreakToken> op = TokenForNode(*node.children[*operatorIndex]);
        if (!op || !IsAssignmentOperatorForNode(*op)) {
            return nullptr;
        }

        FormatBreakNode* left = BuildSequenceFromChildren(node.children, 0, *operatorIndex, depth + 1);
        FormatBreakNode* returnType =
            BuildSequenceFromChildren(node.children, *operatorIndex + 1, *declaratorIndex, depth + 2);
        FormatBreakNode* declarator =
            BuildSequenceFromChildren(node.children, *declaratorIndex, node.children.size(), depth + 2);
        if (left == nullptr || returnType == nullptr || declarator == nullptr) {
            return nullptr;
        }

        auto signature = MakeNode(FormatBreakNodeKind::FunctionSignature, depth + 1);
        FormatBreakCostNormalizer::NormalizeFunctionSignature(*signature, *returnType, *declarator);
        signature->children = StoreNodePointers({returnType, declarator});

        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        chain->operands = StoreNodePointers({left, signature});
        chain->operators = StoreTokens({*op});
        return chain;
    }

    FormatBreakNode* BuildFunctionPointerDeclaratorDeclaration(const SyntaxNode& node, int depth) {
        std::optional<size_t> declaratorIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (
                child != nullptr &&
                child->kind == SyntaxNodeKind::FunctionDeclarator &&
                FunctionDeclaratorTargetContainsFunctionPointerDeclarator(*child)
            ) {
                declaratorIndex = index;
                break;
            }
        }
        if (!declaratorIndex || *declaratorIndex == 0 || !ContainsSelected(*node.children[*declaratorIndex])) {
            return nullptr;
        }

        FormatBreakNode* returnType = BuildSequenceFromChildren(node.children, 0, *declaratorIndex, depth + 1);
        FormatBreakNode* declarator =
            BuildSequenceFromChildren(node.children, *declaratorIndex, *declaratorIndex + 1, depth + 1);
        if (!returnType || !declarator) {
            return nullptr;
        }

        auto signature = MakeNode(FormatBreakNodeKind::FunctionSignature, depth);
        FormatBreakCostNormalizer::NormalizeFunctionSignature(*signature, *returnType, *declarator);
        std::array<FormatBreakNode*, 3> signatureChildren{returnType, declarator, nullptr};
        size_t signatureChildCount = 2;
        if (*declaratorIndex + 1 < node.children.size()) {
            FormatBreakNode* tail =
                BuildSequenceFromChildren(node.children, *declaratorIndex + 1, node.children.size(), depth + 1);
            if (tail) {
                signatureChildren[signatureChildCount++] = tail;
            }
        }
        signature->children =
            StoreNodePointers(std::span<FormatBreakNode* const>{signatureChildren.data(), signatureChildCount});
        return signature;
    }

    FormatBreakNode* BuildOwnedValue(
        FormatBreakNode* owner, FormatBreakNode* value, int depth, bool splitTrailingBodyHeaderAtParentIndent = true
    ) {
        if (owner == nullptr || value == nullptr) {
            return nullptr;
        }
        auto result = MakeNode(FormatBreakNodeKind::Chain, depth);
        result->operands = StoreNodePointers({owner, value});
        result->operators = StoreTokens({{}});
        MarkForceSplitAdjacentStringsFlat(*value);
        if (splitTrailingBodyHeaderAtParentIndent && EndsWithBodyHeader(*value)) {
            result->splitTrailingBodyHeaderAtParentIndent = true;
            MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*value);
        }
        return result;
    }

    FormatBreakNode* BuildMacroReplacementCallSequence(const SyntaxNode& replacement, int depth) {
        std::vector<ConstSyntaxChildList> itemChildren;
        size_t callCount = 0;
        for (const SyntaxNode* child : replacement.children) {
            if (child == nullptr || (!ContainsSelected(*child) && child->kind != SyntaxNodeKind::BlankLine)) {
                continue;
            }
            if (child->kind == SyntaxNodeKind::MacroCallItem) {
                itemChildren.emplace_back();
                itemChildren.back().push_back(child);
                ++callCount;
                continue;
            }
            if (
                child->kind == SyntaxNodeKind::Comment ||
                child->kind == SyntaxNodeKind::TrailingComment ||
                child->kind == SyntaxNodeKind::BlankLine
            ) {
                itemChildren.emplace_back();
                itemChildren.back().push_back(child);
                continue;
            }
            if (itemChildren.empty()) {
                return nullptr;
            }
            itemChildren.back().push_back(child);
        }
        if (callCount < 2) {
            return nullptr;
        }

        auto sequence = MakeNode(FormatBreakNodeKind::StatementSequence, depth);
        sequence->forceSplit = true;
        bool pendingBlankLine = false;
        for (const ConstSyntaxChildList& item : itemChildren) {
            if (item.front()->kind == SyntaxNodeKind::BlankLine) {
                pendingBlankLine = true;
                continue;
            }
            const bool blankLineBefore = ShouldPreservePendingBlankLine(*sequence, pendingBlankLine, false);
            AppendListItem(*sequence, BuildSequenceFromPointers(item, depth + 1), blankLineBefore);
            pendingBlankLine = false;
        }
        return sequence;
    }

    FormatBreakNode* BuildMacroDefinition(const SyntaxNode& node, int depth) {
        std::optional<size_t> valueIndex;
        bool ownerSelected = false;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (child->kind == SyntaxNodeKind::MacroReplacementList) {
                if (ContainsSelected(*child)) {
                    valueIndex = index;
                }
                break;
            }
            ownerSelected = ownerSelected || ContainsSelected(*child);
        }
        if (!ownerSelected || !valueIndex) {
            return nullptr;
        }

        FormatBreakNode* owner = BuildSequenceFromChildren(node.children, 0, *valueIndex, depth + 1);
        const SyntaxNode& replacement = *node.children[*valueIndex];
        FormatBreakNode* value = BuildMacroReplacementCallSequence(replacement, depth + 1);
        if (value == nullptr) {
            value = BuildSyntaxNode(replacement, depth + 1);
        }
        FormatBreakNode* definition = BuildOwnedValue(owner, value, depth, false);
        if (definition != nullptr) {
            // Region projection excludes the one-line form when the replacement crosses a mandatory boundary.
            definition->chainCompactRequiresFitOnOneLine = true;
        }
        return definition;
    }

    FormatBreakNode* BuildSyntaxNode(const SyntaxNode& node, int depth) {
        const SyntaxNode* previous = std::exchange(currentSyntaxOwner_, &node);
        FormatBreakNode* result = BuildSyntaxNodeImpl(node, depth);
        currentSyntaxOwner_ = previous;
        return result;
    }

    FormatBreakNode* BuildSyntaxNodeImpl(const SyntaxNode& node, int depth) {
        if (!ContainsSelected(node)) {
            return nullptr;
        }
        if (std::optional<FormatBreakToken> token = TokenForNode(node)) {
            if (FormatBreakTokenValue(*token).structuredPreprocessor) {
                auto* result = MakeNode(FormatBreakNodeKind::Sequence, depth);
                std::vector<FormatBreakNode*> children{BuildToken(*token, depth + 1)};
                const SyntaxNode* list = ParentOutsideConditionalPreprocessor(node);
                const bool listBranch =
                    list != nullptr && SyntaxNodeHasClass(*list, SyntaxNodeClass::PreprocessorSplitList);
                ConstSyntaxChildList item;
                const auto finishItem = [&] {
                    if (item.empty()) {
                        return;
                    }
                    auto* value = listBranch
                        ? BuildListItem(item, depth + 1, list->kind == SyntaxNodeKind::ParameterList)
                        : BuildSequenceFromPointers(item, depth + 1);
                    if (value != nullptr) {
                        children.push_back(value);
                    }
                    item.clear();
                };
                for (const auto* child : node.children) {
                    if (child == nullptr || !ContainsSelected(*child)) {
                        continue;
                    }
                    const auto selected = TokenForNode(*child);
                    if (selected && (
                        IsSelectedSeparator(*selected) ||
                        FormatBreakTokenKind(*selected) == PrintTokenKind::Preprocessor
                    )) {
                        finishItem();
                        auto* value = FormatBreakTokenValue(*selected).structuredPreprocessor
                            ? BuildSyntaxNode(*child, depth + 1)
                            : BuildToken(*selected, depth + 1);
                        if (value != nullptr) {
                            children.push_back(value);
                        }
                    } else {
                        item.push_back(child);
                    }
                }
                finishItem();
                result->children = StoreNodePointers(children);
                return result;
            }
            return BuildToken(*token, depth);
        }
        if (!SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::Tree)) {
            return nullptr;
        }
        if (node.kind == SyntaxNodeKind::PreprocessingArgument) {
            // Keep lexical tokens visible, but never interpret their delimiters,
            // operators or adjacent strings as ordinary C++ layout constructs.
            auto* sequence = MakeNode(FormatBreakNodeKind::Sequence, depth);
            std::vector<FormatBreakNode*> tokens;
            AppendPreprocessingTokens(node, depth + 1, tokens);
            sequence->children = StoreNodePointers(tokens);
            return sequence;
        }
        if (
            &node != root_ &&
            SyntaxNodeHasClass(node, SyntaxNodeClass::CompoundBlock) &&
            SyntaxNodeHasClass(node, SyntaxNodeClass::SourceItemScope) &&
            !BodyAllowsCompactSingleStatementForm(node, config_ == nullptr || config_->compactFunctionBodies)
        ) {
            // An expanded body owns independent cost regions. Its enclosing
            // model needs the braces and boundary trivia, not the body items.
            ConstSyntaxChildList boundary;
            bool hasOpen = false;
            bool hasClose = false;
            bool prefix = true;
            bool suffix = false;
            for (const auto* child : node.children) {
                if (child == nullptr) {
                    continue;
                }
                const bool open = child->kind == SyntaxNodeKind::LeftBrace;
                const bool close = child->kind == SyntaxNodeKind::RightBrace;
                hasOpen |= open && TokenForNode(*child).has_value();
                hasClose |= close && TokenForNode(*child).has_value();
                if (open || close || (IsSyntaxTriviaNode(child) && (prefix || suffix))) {
                    boundary.push_back(child);
                } else {
                    prefix = false;
                }
                suffix |= close;
            }
            if (hasOpen && hasClose) {
                auto* body = BuildSequenceFromChildren(boundary, 0, boundary.size(), depth);
                body->hasIndependentBodyItems = boundary.size() != node.children.size();
                return body;
            }
        }
        if (SyntaxNodeHasLocalClass(node, SyntaxNodeClass::QualifiedName)) {
            if (auto qualifiedName = BuildQualifiedName(node, depth)) {
                return qualifiedName;
            }
        }
        if (SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::MacroDefinition)) {
            if (auto definition = BuildMacroDefinition(node, depth)) {
                return definition;
            }
        }
        if (node.kind == SyntaxNodeKind::FunctionPointerAliasDeclaration) {
            if (auto alias = BuildFunctionPointerAliasDeclaration(node, depth)) {
                return alias;
            }
        }
        if (SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::DeclarationNode)) {
            if (auto declaration = BuildCommaSeparatedDeclaration(node, depth)) {
                return declaration;
            }
        }
        if (SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::DeclarationNode)) {
            if (auto declaration = BuildFunctionPointerDeclaratorDeclaration(node, depth)) {
                return declaration;
            }
        }
        if (SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::DeclarationNode)) {
            if (auto declaration = BuildDirectInitializedDeclaration(node, depth)) {
                return declaration;
            }
        }
        if (
            SyntaxNodeHasLocalClass(node, SyntaxNodeClass::KeywordOwnedValue) ||
            node.kind == SyntaxNodeKind::TrailingReturnType
        ) {
            if (auto ownedValue = BuildPrefixedValue(node, depth)) {
                return ownedValue;
            }
        }
        if (node.kind == SyntaxNodeKind::TemplateDeclaration) {
            if (auto declaration = BuildTemplateDeclaration(node, depth)) {
                return declaration;
            }
        }
        if (node.kind == SyntaxNodeKind::Declaration) {
            if (auto declaration = BuildAssignedDeclaration(node, depth)) {
                return declaration;
            }
        }
        if (node.kind == SyntaxNodeKind::FunctionDefinition) {
            if (auto header = BuildInitializerListBodyHeader(node, depth)) {
                return header;
            }
        }
        if (node.kind == SyntaxNodeKind::FunctionDefinition) {
            if (auto header = BuildFunctionBodyHeader(node, depth)) {
                return header;
            }
        }
        if (
            SyntaxNodeHasLocalClass(node, SyntaxNodeClass::DeclarationNode) ||
            node.kind == SyntaxNodeKind::FunctionDefinition
        ) {
            if (auto signature = BuildFunctionSignature(node, depth)) {
                return signature;
            }
        }
        if (SyntaxNodeHasLocalClass(node, SyntaxNodeClass::DeclarationNode)) {
            ConstSyntaxChildList children(node.children.begin(), node.children.end());
            if (auto declaration = BuildTypedDeclarator(children, depth, true)) {
                return declaration;
            }
        }
        if (node.kind == SyntaxNodeKind::LambdaExpression) {
            if (auto header = BuildLambdaBodyHeader(node, depth)) {
                return header;
            }
        }
        if (!SyntaxNodeHasLocalClass(node, SyntaxNodeClass::SourceItemScope)) {
            if (auto header = BuildCompoundBodyHeader(node, depth)) {
                return header;
            }
        }
        if (
            node.kind == SyntaxNodeKind::BinaryExpression ||
            node.kind == SyntaxNodeKind::AssignmentExpression ||
            node.kind == SyntaxNodeKind::Declaration ||
            node.kind == SyntaxNodeKind::InitDeclarator ||
            node.kind == SyntaxNodeKind::FieldDeclaration ||
            node.kind == SyntaxNodeKind::AliasDeclaration ||
            node.kind == SyntaxNodeKind::CommaExpression ||
            node.kind == SyntaxNodeKind::ConditionalExpression
        ) {
            if (auto expression = BuildOperatorExpression(node, depth)) {
                return expression;
            }
        }
        if (node.kind == SyntaxNodeKind::FieldExpression) {
            if (auto expression = BuildMemberExpression(node, depth)) {
                return expression;
            }
        }
        if (SyntaxNodeHasLocalClass(node, SyntaxNodeClass::PrefixList)) {
            if (auto list = BuildPrefixList(node, depth)) {
                return list;
            }
        }
        if (
            node.kind == SyntaxNodeKind::MacroExpressionList &&
            std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
                return child != nullptr && child->kind == SyntaxNodeKind::Comma;
            })
        ) {
            if (auto list = BuildCommaList(node, depth, 0, nullptr)) {
                return list;
            }
        }
        if (node.kind == SyntaxNodeKind::MacroStatementSequence) {
            if (auto sequence = BuildStatementSequence(node, depth)) {
                return sequence;
            }
        }
        return BuildSequenceFromChildren(node.children, 0, node.children.size(), depth);
    }

    struct QualifiedNameParts {
        std::vector<ConstSyntaxChildList> operands;
        std::vector<FormatBreakToken> operators;
    };

    bool CollectQualifiedNameParts(const SyntaxNode& node, QualifiedNameParts& result) const {
        const size_t operandBegin = result.operands.size();
        const size_t operatorBegin = result.operators.size();
        const auto empty =
            [&] { return result.operands.size() == operandBegin && result.operators.size() == operatorBegin; };
        const auto balanced =
            [&] { return result.operands.size() - operandBegin == result.operators.size() - operatorBegin; };
        ConstSyntaxChildList pendingOperand;
        for (const SyntaxNode* child : node.children) {
            if (child == nullptr || !ContainsSelected(*child)) {
                continue;
            }
            if (SyntaxNodeHasLocalClass(*child, SyntaxNodeClass::QualifiedName)) {
                if ((!pendingOperand.empty() && !empty()) || !balanced()) {
                    return false;
                }
                const size_t nestedBegin = result.operands.size();
                // Append into one accumulator; copying a collected suffix at each
                // enclosing qualifier makes deeply nested names quadratic.
                if (!CollectQualifiedNameParts(*child, result) || result.operands.size() == nestedBegin) {
                    return false;
                }
                if (!pendingOperand.empty()) {
                    auto& first = result.operands[nestedBegin];
                    first.insert(first.begin(), pendingOperand.begin(), pendingOperand.end());
                    pendingOperand.clear();
                }
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*child);
            if (token && FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::ColonColon) {
                if (pendingOperand.empty() && empty()) {
                    // A leading global-scope operator is part of the first operand and is not breakable.
                    pendingOperand.push_back(child);
                    continue;
                }
                if (pendingOperand.empty() || !balanced()) {
                    return false;
                }
                result.operands.push_back(std::move(pendingOperand));
                pendingOperand.clear();
                result.operators.push_back(*token);
                continue;
            }
            if (result.operands.size() - operandBegin > result.operators.size() - operatorBegin) {
                return false;
            }
            pendingOperand.push_back(child);
        }
        if (!pendingOperand.empty()) {
            if (!balanced()) {
                return false;
            }
            result.operands.push_back(std::move(pendingOperand));
        }
        return result.operands.size() - operandBegin == result.operators.size() - operatorBegin + 1;
    }

    FormatBreakNode* BuildQualifiedNamePrefix(const QualifiedNameParts& parts, size_t operandCount, int depth) {
        if (operandCount == 1) {
            return BuildSequenceFromPointers(parts.operands.front(), depth);
        }
        FormatBreakNode* left = BuildQualifiedNamePrefix(parts, operandCount - 1, depth + 1);
        FormatBreakNode* right = BuildSequenceFromPointers(parts.operands[operandCount - 1], depth + 1);
        if (left == nullptr || right == nullptr) {
            return nullptr;
        }
        auto binary = MakeNode(FormatBreakNodeKind::Chain, depth);
        binary->operands = StoreNodePointers({left, right});
        binary->operators = StoreTokens({parts.operators[operandCount - 2]});
        if (right->kind == FormatBreakNodeKind::Sequence) {
            FormatBreakCostNormalizer::NormalizeNamedListPrefixes(right->children, binary);
        }
        return binary;
    }

    FormatBreakNode* BuildQualifiedName(const SyntaxNode& node, int depth) {
        QualifiedNameParts parts;
        if (!CollectQualifiedNameParts(node, parts)) {
            return nullptr;
        }
        if (parts.operators.empty()) {
            return nullptr;
        }
        return BuildQualifiedNamePrefix(parts, parts.operands.size(), depth);
    }

    FormatBreakNode* BuildPrefixedValue(const SyntaxNode& node, int depth) {
        std::optional<size_t> valueIndex;
        std::optional<size_t> semicolonIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (child->kind == SyntaxNodeKind::Semicolon) {
                semicolonIndex = index;
                break;
            }
            if (
                valueIndex == std::nullopt &&
                index > 0 &&
                ContainsSelected(*child) &&
                child->kind != SyntaxNodeKind::TrailingComment
            ) {
                valueIndex = index;
            }
        }
        const size_t valueEnd = semicolonIndex.value_or(node.children.size());
        if (!valueIndex || *valueIndex >= valueEnd) {
            return nullptr;
        }

        FormatBreakNode* prefix = BuildSequenceFromChildren(node.children, 0, *valueIndex, depth + 1);
        FormatBreakNode* value = BuildSequenceFromChildren(node.children, *valueIndex, valueEnd, depth + 1);
        if (prefix == nullptr || value == nullptr) {
            return nullptr;
        }

        FormatBreakNode* ownedValue = BuildOwnedValue(prefix, value, depth + 1);
        if (ownedValue == nullptr || !semicolonIndex) {
            return ownedValue;
        }

        FormatBreakNode* suffix =
            BuildSequenceFromChildren(node.children, *semicolonIndex, node.children.size(), depth + 1);
        if (suffix == nullptr) {
            return nullptr;
        }

        auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth);
        sequence->children = StoreNodePointers({ownedValue, suffix});
        return sequence;
    }

    bool HasSelectedBefore(const SyntaxNode& node, size_t end) const {
        for (size_t index = 0; index < end && index < node.children.size(); ++index) {
            if (node.children[index] != nullptr && ContainsSelected(*node.children[index])) {
                return true;
            }
        }
        return false;
    }

    FormatBreakNode* BuildTemplatePrefix(
        const ConstSyntaxChildList& templateHeadChildren, const SyntaxNode* requiresNode, int depth
    ) {
        FormatBreakNode* templateHead = BuildSequenceFromPointers(templateHeadChildren, depth + 1);
        if (templateHead == nullptr || requiresNode == nullptr) {
            return templateHead;
        }

        FormatBreakNode* requiresClause = BuildSyntaxNode(*requiresNode, depth + 1);
        if (requiresClause == nullptr) {
            return nullptr;
        }

        auto prefix = MakeNode(FormatBreakNodeKind::Chain, depth);
        prefix->operands = StoreNodePointers({templateHead, requiresClause});
        prefix->operators = StoreTokens({{}});
        prefix->chainPrefersSplitWhenCompactBreaks = true;
        prefix->forceSplit = ContainsNonemptyRequirementSequence(*requiresNode);
        return prefix;
    }

    FormatBreakNode* BuildDetachedTemplateDeclaration(
        FormatBreakNode* prefix, FormatBreakNode* declaration, int depth
    ) {
        if (prefix == nullptr || declaration == nullptr) {
            return nullptr;
        }
        auto result = MakeNode(FormatBreakNodeKind::BodyHeader, depth);
        result->bodyHeaderRequiresDetachedBody = true;
        result->bodyHeaderDetachBodyAfterExpandedHeader = true;
        result->children = StoreNodePointers({prefix, declaration});
        return result;
    }

    FormatBreakNode* BuildTemplateDeclaration(const SyntaxNode& node, int depth) {
        std::optional<size_t> parametersIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (node.children[index] && node.children[index]->kind == SyntaxNodeKind::TemplateParameterList) {
                parametersIndex = index;
                break;
            }
        }
        if (!parametersIndex || *parametersIndex + 1 >= node.children.size()) {
            return nullptr;
        }

        ConstSyntaxChildList templateHeadChildren;
        templateHeadChildren.reserve(*parametersIndex + 1);
        for (size_t index = 0; index <= *parametersIndex; ++index) {
            templateHeadChildren.push_back(node.children[index]);
        }

        size_t declarationIndex = *parametersIndex + 1;
        while (declarationIndex < node.children.size() && IsSyntaxTriviaNode(node.children[declarationIndex])) {
            templateHeadChildren.push_back(node.children[declarationIndex]);
            ++declarationIndex;
        }
        const SyntaxNode* requiresNode = nullptr;
        if (
            declarationIndex < node.children.size() &&
            node.children[declarationIndex] != nullptr &&
            IsRequiresClause(*node.children[declarationIndex])
        ) {
            requiresNode = node.children[declarationIndex];
            ++declarationIndex;
        }
        if (declarationIndex >= node.children.size()) {
            return nullptr;
        }

        FormatBreakNode* declaration = nullptr;
        const SyntaxNode* introduced = node.children[declarationIndex];
        if (introduced != nullptr) {
            std::optional<size_t> introducedRequiresIndex;
            for (size_t index = 0; index < introduced->children.size(); ++index) {
                if (introduced->children[index] != nullptr && IsRequiresClause(*introduced->children[index])) {
                    introducedRequiresIndex = index;
                    break;
                }
            }
            if (introducedRequiresIndex && !HasSelectedBefore(*introduced, *introducedRequiresIndex)) {
                requiresNode = introduced->children[*introducedRequiresIndex];
                ConstSyntaxChildList declarationChildren;
                declarationChildren.reserve(
                    introduced->children.size() - *introducedRequiresIndex - 1 + node.children.size() - declarationIndex
                );
                for (size_t index = *introducedRequiresIndex + 1; index < introduced->children.size(); ++index) {
                    declarationChildren.push_back(introduced->children[index]);
                }
                for (size_t index = declarationIndex + 1; index < node.children.size(); ++index) {
                    declarationChildren.push_back(node.children[index]);
                }
                declaration = BuildSequenceFromPointers(declarationChildren, depth + 1);
            }
        }
        if (declaration == nullptr) {
            declaration = BuildSequenceFromChildren(node.children, declarationIndex, node.children.size(), depth + 1);
        }

        FormatBreakNode* prefix = BuildTemplatePrefix(templateHeadChildren, requiresNode, depth + 1);
        if (declaration == nullptr && introduced != nullptr && !ContainsSelected(*introduced)) {
            return prefix;
        }
        return BuildDetachedTemplateDeclaration(prefix, declaration, depth);
    }

    FormatBreakNode* BuildAdjacentTemplateDeclaration(
        std::span<const SyntaxNode* const> children, size_t index, size_t end, int depth, size_t& after
    ) {
        const SyntaxNode* templateNode = children[index];
        if (templateNode == nullptr || templateNode->kind != SyntaxNodeKind::TemplateDeclaration) {
            return nullptr;
        }

        std::optional<size_t> parametersIndex;
        for (size_t childIndex = 0; childIndex < templateNode->children.size(); ++childIndex) {
            if (
                templateNode->children[childIndex] != nullptr &&
                templateNode->children[childIndex]->kind == SyntaxNodeKind::TemplateParameterList
            ) {
                parametersIndex = childIndex;
                break;
            }
        }
        if (!parametersIndex) {
            return nullptr;
        }

        ConstSyntaxChildList templateHeadChildren;
        templateHeadChildren.reserve(*parametersIndex + 1);
        for (size_t childIndex = 0; childIndex <= *parametersIndex; ++childIndex) {
            templateHeadChildren.push_back(templateNode->children[childIndex]);
        }

        size_t templateTail = *parametersIndex + 1;
        const SyntaxNode* requiresNode = nullptr;
        if (
            templateTail < templateNode->children.size() &&
            templateNode->children[templateTail] != nullptr &&
            IsRequiresClause(*templateNode->children[templateTail])
        ) {
            requiresNode = templateNode->children[templateTail];
            ++templateTail;
        }
        if (templateTail < templateNode->children.size()) {
            return nullptr;
        }

        size_t declarationIndex = index + 1;
        while (
            declarationIndex < end &&
            (children[declarationIndex] == nullptr || !ContainsSelected(*children[declarationIndex]))
        ) {
            ++declarationIndex;
        }
        if (declarationIndex >= end) {
            return nullptr;
        }

        FormatBreakNode* declaration = nullptr;
        const SyntaxNode* introduced = children[declarationIndex];
        if (introduced != nullptr) {
            std::optional<size_t> introducedRequiresIndex;
            for (size_t childIndex = 0; childIndex < introduced->children.size(); ++childIndex) {
                if (introduced->children[childIndex] != nullptr && IsRequiresClause(*introduced->children[childIndex]))
                {
                    introducedRequiresIndex = childIndex;
                    break;
                }
            }
            if (introducedRequiresIndex && !HasSelectedBefore(*introduced, *introducedRequiresIndex)) {
                requiresNode = introduced->children[*introducedRequiresIndex];
                ConstSyntaxChildList declarationChildren;
                declarationChildren.reserve(introduced->children.size() - *introducedRequiresIndex - 1);
                for (
                    size_t childIndex = *introducedRequiresIndex + 1;
                    childIndex < introduced->children.size();
                    ++childIndex
                ) {
                    declarationChildren.push_back(introduced->children[childIndex]);
                }
                declaration = BuildSequenceFromPointers(declarationChildren, depth + 1);
            }
        }
        if (declaration == nullptr && introduced != nullptr) {
            declaration = BuildSyntaxNode(*introduced, depth + 1);
        }

        FormatBreakNode* prefix = BuildTemplatePrefix(templateHeadChildren, requiresNode, depth + 1);
        after = declarationIndex + 1;
        if (declaration == nullptr && introduced != nullptr && !ContainsSelected(*introduced)) {
            return prefix;
        }
        return BuildDetachedTemplateDeclaration(prefix, declaration, depth);
    }

    FormatBreakNode* BuildCodeBlockBodyHeader(
        const SyntaxNode& bodyNode, FormatBreakNode* header, FormatBreakNode* body, int depth
    ) {
        auto result = MakeNode(FormatBreakNodeKind::BodyHeader, depth);
        result->bodySyntax = &bodyNode;
        result->bodyHeaderDetachBodyAfterExpandedHeader =
            (config_ != nullptr && !config_->compactFunctionBodies) || !IsEmptyCompoundBlock(bodyNode);
        result->children = StoreNodePointers({header, body});
        FormatBreakCostNormalizer::NormalizeCallableBodyBoundary(*result);
        return result;
    }

    FormatBreakNode* BuildLambdaCallableHeader(const SyntaxNode& node, size_t end, int depth) {
        std::optional<size_t> declaratorIndex;
        for (size_t index = 0; index < end; ++index) {
            const SyntaxNode* child = node.children[index];
            if (
                child != nullptr &&
                child->kind == SyntaxNodeKind::AbstractFunctionDeclarator &&
                ContainsSyntaxKind(*child, SyntaxNodeKind::ParameterList)
            ) {
                declaratorIndex = index;
                break;
            }
        }
        if (!declaratorIndex || *declaratorIndex == 0) {
            return BuildSequenceFromChildren(node.children, 0, end, depth);
        }

        FormatBreakNode* prefix = BuildSequenceFromChildren(node.children, 0, *declaratorIndex, depth);
        FormatBreakNode* declarator = BuildSequenceFromChildren(node.children, *declaratorIndex, end, depth);
        if (prefix == nullptr || declarator == nullptr) {
            return nullptr;
        }
        FormatBreakCostNormalizer::NormalizeCallablePrefix(*prefix, *declarator);

        auto header = MakeNode(FormatBreakNodeKind::Sequence, depth);
        header->children = StoreNodePointers({prefix, declarator});
        return header;
    }

    FormatBreakNode* BuildLambdaBodyHeader(const SyntaxNode& node, int depth) {
        std::optional<size_t> bodyIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (node.children[index] && node.children[index]->kind == SyntaxNodeKind::CompoundStatement) {
                bodyIndex = index;
                break;
            }
        }
        if (!bodyIndex || *bodyIndex == 0 || !ContainsSelected(*node.children[*bodyIndex])) {
            return nullptr;
        }
        FormatBreakNode* header = BuildLambdaCallableHeader(node, *bodyIndex, depth + 1);
        FormatBreakNode* body = BuildSequenceFromChildren(node.children, *bodyIndex, node.children.size(), depth + 1);
        if (!header || !body) {
            return nullptr;
        }

        FormatBreakNode* result = BuildCodeBlockBodyHeader(*node.children[*bodyIndex], header, body, depth);
        result->bodyHeaderIsLambda = true;
        result->bodyHeaderSingleStatementBody = BodyAllowsCompactSingleStatementForm(
            *node.children[*bodyIndex], config_ == nullptr || config_->compactFunctionBodies
        );
        return result;
    }

    FormatBreakNode* BuildFunctionBodyHeader(const SyntaxNode& node, int depth) {
        std::optional<size_t> bodyIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (node.children[index] && node.children[index]->kind == SyntaxNodeKind::CompoundStatement) {
                bodyIndex = index;
                break;
            }
        }
        if (!bodyIndex || *bodyIndex == 0 || !ContainsSelected(*node.children[*bodyIndex])) {
            return nullptr;
        }

        FormatBreakNode* header = BuildFunctionSignature(node, depth + 1, *bodyIndex);
        if (header == nullptr) {
            header = BuildSequenceFromChildren(node.children, 0, *bodyIndex, depth + 1);
        }
        FormatBreakNode* body = BuildSequenceFromChildren(node.children, *bodyIndex, node.children.size(), depth + 1);
        if (header == nullptr || body == nullptr) {
            return nullptr;
        }

        FormatBreakNode* result = BuildCodeBlockBodyHeader(*node.children[*bodyIndex], header, body, depth);
        result->bodyHeaderSingleStatementBody = BodyAllowsCompactSingleStatementForm(
            *node.children[*bodyIndex], config_ == nullptr || config_->compactFunctionBodies
        );
        return result;
    }

    FormatBreakNode* BuildCompoundBodyHeader(const SyntaxNode& node, int depth) {
        std::optional<size_t> bodyIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child != nullptr && SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::CompoundBlock)) {
                bodyIndex = index;
                break;
            }
        }
        if (!bodyIndex || *bodyIndex == 0 || !ContainsSelected(*node.children[*bodyIndex])) {
            return nullptr;
        }

        FormatBreakNode* header = BuildSequenceFromChildren(node.children, 0, *bodyIndex, depth + 1);
        FormatBreakNode* body = BuildSequenceFromChildren(node.children, *bodyIndex, node.children.size(), depth + 1);
        if (header == nullptr || body == nullptr) {
            return nullptr;
        }

        return BuildCodeBlockBodyHeader(*node.children[*bodyIndex], header, body, depth);
    }

    FormatBreakNode* BuildInitializerListBodyHeader(const SyntaxNode& node, int depth) {
        std::optional<size_t> bodyIndex;
        bool hasInitializerList = false;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (child->kind == SyntaxNodeKind::CompoundStatement) {
                bodyIndex = index;
                break;
            }
            hasInitializerList = hasInitializerList || child->kind == SyntaxNodeKind::FieldInitializerList;
        }
        if (!bodyIndex || *bodyIndex == 0 || !hasInitializerList || !ContainsSelected(*node.children[*bodyIndex])) {
            return nullptr;
        }

        FormatBreakNode* header = BuildSequenceFromChildren(node.children, 0, *bodyIndex, depth + 1);
        FormatBreakNode* body = BuildSequenceFromChildren(node.children, *bodyIndex, node.children.size(), depth + 1);
        if (!header || !body) {
            return nullptr;
        }

        FormatBreakNode* result = BuildCodeBlockBodyHeader(*node.children[*bodyIndex], header, body, depth);
        result->bodyHeaderSingleStatementBody = BodyAllowsCompactSingleStatementForm(
            *node.children[*bodyIndex], config_ == nullptr || config_->compactFunctionBodies
        );
        return result;
    }

    static bool CanWrapFunctionDeclarator(SyntaxNodeKind kind) {
        return SyntaxNodeKindHasClass(kind, SyntaxNodeClass::DeclaratorReferenceParent) ||
            SyntaxNodeKindHasClass(kind, SyntaxNodeClass::ParenthesizedDeclarator);
    }

    static const SyntaxNode* PartitionFunctionDeclarator(
        const SyntaxNode& node, ConstSyntaxChildList& prefix, ConstSyntaxChildList& suffix
    ) {
        if (node.kind == SyntaxNodeKind::FunctionDeclarator) {
            return &node;
        }
        if (!CanWrapFunctionDeclarator(node.kind)) {
            return nullptr;
        }
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (const SyntaxNode* declarator = PartitionFunctionDeclarator(*child, prefix, suffix)) {
                prefix.insert(prefix.begin(), node.children.begin(), node.children.begin() + index);
                suffix.insert(suffix.end(), node.children.begin() + index + 1, node.children.end());
                return declarator;
            }
        }
        return nullptr;
    }

    FormatBreakNode* BuildFunctionSignature(const SyntaxNode& node, int depth, size_t end) {
        std::optional<size_t> declaratorIndex;
        const SyntaxNode* functionDeclarator = nullptr;
        ConstSyntaxChildList returnTypeChildren;
        ConstSyntaxChildList tailChildren;
        for (size_t index = 0; index < end; ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            functionDeclarator = PartitionFunctionDeclarator(*child, returnTypeChildren, tailChildren);
            if (functionDeclarator != nullptr) {
                declaratorIndex = index;
                break;
            }
        }
        if (!declaratorIndex || *declaratorIndex == 0 || !ContainsSelected(*functionDeclarator)) {
            return nullptr;
        }
        if (std::none_of(node.children.begin(), node.children.begin() + *declaratorIndex, [](const SyntaxNode* child) {
            return child != nullptr && child->isType;
        })) {
            return nullptr;
        }
        returnTypeChildren
            .insert(returnTypeChildren.begin(), node.children.begin(), node.children.begin() + *declaratorIndex);
        tailChildren
            .insert(tailChildren.end(), node.children.begin() + *declaratorIndex + 1, node.children.begin() + end);

        FormatBreakNode* returnType = BuildSequenceFromPointers(returnTypeChildren, depth + 1);
        FormatBreakNode* declarator = BuildSequenceFromPointers({functionDeclarator}, depth + 1);
        if (!returnType || !declarator) {
            return nullptr;
        }

        auto signature = MakeNode(FormatBreakNodeKind::FunctionSignature, depth);
        signature->functionSignatureHasBody =
            node.kind == SyntaxNodeKind::FunctionDefinition && end == node.children.size();
        FormatBreakCostNormalizer::NormalizeFunctionSignature(*signature, *returnType, *declarator);
        std::array<FormatBreakNode*, 3> signatureChildren{returnType, declarator, nullptr};
        size_t signatureChildCount = 2;
        if (!tailChildren.empty()) {
            FormatBreakNode* tail = BuildSequenceFromPointers(tailChildren, depth + 1);
            if (tail) {
                signatureChildren[signatureChildCount++] = tail;
            }
        }
        signature->children =
            StoreNodePointers(std::span<FormatBreakNode* const>{signatureChildren.data(), signatureChildCount});
        return signature;
    }

    FormatBreakNode* BuildFunctionSignature(const SyntaxNode& node, int depth) {
        return BuildFunctionSignature(node, depth, node.children.size());
    }

    static bool IsDirectInitializedDeclarator(const SyntaxNode& node) {
        if (node.kind != SyntaxNodeKind::InitDeclarator) {
            return false;
        }
        bool hasAssignment = false;
        bool hasInitializer = false;
        for (const SyntaxNode* child : node.children) {
            if (!child) {
                continue;
            }
            if (
                SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::Known) &&
                SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::AssignmentOperator)
            ) {
                hasAssignment = true;
            }
            if (child->kind == SyntaxNodeKind::InitializerList) {
                hasInitializer = true;
            }
            if (child->kind == SyntaxNodeKind::ArgumentList) {
                hasInitializer = true;
            }
        }
        return hasInitializer && !hasAssignment;
    }

    static bool IsAssignmentOperatorNode(const SyntaxNode& node) {
        return SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::Known) &&
            SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::AssignmentOperator);
    }

    static bool IsSplittableDeclaratorReference(const SyntaxNode& node) {
        return SyntaxNodeHasLocalClass(node, SyntaxNodeClass::DeclaratorReferenceParent) &&
            node.kind != SyntaxNodeKind::MemberPointerDeclarator;
    }

    bool SplitDeclaratorType(
        const SyntaxNode& node, ConstSyntaxChildList& typeChildren, ConstSyntaxChildList& declaratorChildren
    ) const {
        if (!IsSplittableDeclaratorReference(node) && node.kind != SyntaxNodeKind::InitDeclarator) {
            declaratorChildren.push_back(&node);
            return true;
        }
        std::optional<size_t> targetIndex;
        for (size_t index = node.children.size(); index > 0; --index) {
            const SyntaxNode* child = node.children[index - 1];
            if (
                child != nullptr &&
                ContainsSelected(*child) &&
                !SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::Trivia) &&
                (node.kind != SyntaxNodeKind::InitDeclarator || child->isDeclarator)
            ) {
                targetIndex = index - 1;
                break;
            }
        }
        if (!targetIndex) {
            return false;
        }
        const SyntaxNode* target = node.children[*targetIndex];
        if (target == nullptr || SyntaxNodeKindHasClass(target->kind, SyntaxNodeClass::Known)) {
            return false;
        }
        for (size_t index = 0; index < *targetIndex; ++index) {
            if (node.children[index] != nullptr && ContainsSelected(*node.children[index])) {
                typeChildren.push_back(node.children[index]);
            }
        }
        if (!SplitDeclaratorType(*target, typeChildren, declaratorChildren)) {
            return false;
        }
        for (size_t index = *targetIndex + 1; index < node.children.size(); ++index) {
            if (node.children[index] != nullptr && ContainsSelected(*node.children[index])) {
                declaratorChildren.push_back(node.children[index]);
            }
        }
        return !typeChildren.empty() && !declaratorChildren.empty();
    }

    FormatBreakNode* BuildTypedDeclarator(const ConstSyntaxChildList& children, int depth, bool allowDirectDeclarator) {
        if (std::any_of(children.begin(), children.end(), [](const SyntaxNode* child) {
            return child != nullptr && IsAssignmentOperatorNode(*child);
        })) {
            return nullptr;
        }
        std::optional<size_t> declaratorIndex;
        for (size_t index = 0; index < children.size(); ++index) {
            const SyntaxNode* child = children[index];
            if (child == nullptr || !ContainsSelected(*child)) {
                continue;
            }
            if (IsSplittableDeclaratorReference(*child)) {
                declaratorIndex = index;
                break;
            }
            if (allowDirectDeclarator && child->isDeclarator) {
                declaratorIndex = index;
                break;
            }
        }
        if (!declaratorIndex || *declaratorIndex == 0) {
            return nullptr;
        }

        ConstSyntaxChildList typeChildren;
        ConstSyntaxChildList declaratorChildren;
        for (size_t index = 0; index < *declaratorIndex; ++index) {
            if (children[index] != nullptr && ContainsSelected(*children[index])) {
                typeChildren.push_back(children[index]);
            }
        }
        if (std::none_of(typeChildren.begin(), typeChildren.end(), [](const SyntaxNode* child) {
            return child->isType;
        })) {
            return nullptr;
        }
        if (!SplitDeclaratorType(*children[*declaratorIndex], typeChildren, declaratorChildren)) {
            return nullptr;
        }
        for (size_t index = *declaratorIndex + 1; index < children.size(); ++index) {
            if (children[index] != nullptr && ContainsSelected(*children[index])) {
                declaratorChildren.push_back(children[index]);
            }
        }

        FormatBreakNode* type = BuildSequenceFromPointers(typeChildren, depth + 1);
        FormatBreakNode* declarator = BuildCommaSeparatedSequence(declaratorChildren, depth + 1);
        if (declarator == nullptr) {
            declarator = BuildSequenceFromPointers(declaratorChildren, depth + 1);
        }
        if (type == nullptr || declarator == nullptr) {
            return nullptr;
        }
        auto typedDeclarator = MakeNode(FormatBreakNodeKind::Chain, depth);
        typedDeclarator->operands = StoreNodePointers({type, declarator});
        typedDeclarator->operators = StoreTokens({{}});
        return typedDeclarator;
    }

    FormatBreakNode* BuildCommaSeparatedSequence(const ConstSyntaxChildList& children, int depth) {
        size_t valueEnd = children.size();
        while (valueEnd > 0) {
            const SyntaxNode* child = children[valueEnd - 1];
            if (
                child != nullptr &&
                ContainsSelected(*child) &&
                !SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia) &&
                child->kind != SyntaxNodeKind::Semicolon
            ) {
                break;
            }
            --valueEnd;
        }
        std::vector<FormatBreakNode*> operands;
        std::vector<FormatBreakToken> operators;
        size_t operandBegin = 0;
        for (size_t index = 0; index + 1 < valueEnd; ++index) {
            const SyntaxNode* child = children[index];
            if (child == nullptr || child->kind != SyntaxNodeKind::Comma) {
                continue;
            }
            const std::optional<FormatBreakToken> comma = TokenForNode(*child);
            if (!comma) {
                continue;
            }
            FormatBreakNode* operand = BuildSequenceFromChildren(children, operandBegin, index, depth + 1);
            if (operand == nullptr) {
                return nullptr;
            }
            operands.push_back(operand);
            operators.push_back(*comma);
            operandBegin = index + 1;
        }
        if (operators.empty()) {
            return nullptr;
        }
        FormatBreakNode* tail = BuildSequenceFromChildren(children, operandBegin, children.size(), depth + 1);
        if (tail == nullptr) {
            return nullptr;
        }
        operands.push_back(tail);

        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        chain->operands = StoreNodePointers(operands);
        chain->operators = StoreTokens(operators);
        return chain;
    }

    FormatBreakNode* BuildCommaSeparatedDeclaration(const SyntaxNode& node, int depth) {
        if (std::none_of(node.children.begin(), node.children.end(), [this](const SyntaxNode* child) {
            return child != nullptr && child->kind == SyntaxNodeKind::Comma && ContainsSelected(*child);
        })) {
            return nullptr;
        }
        ConstSyntaxChildList children(node.children.begin(), node.children.end());
        if (auto declaration = BuildTypedDeclarator(children, depth, true)) {
            return declaration;
        }
        return BuildCommaSeparatedSequence(children, depth);
    }

    std::optional<size_t> DirectInitializedDeclaratorIndex(const SyntaxNode& node) const {
        bool hasAssignment = false;
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            hasAssignment = hasAssignment || IsAssignmentOperatorNode(*child);
            if (IsDirectInitializedDeclarator(*child)) {
                return index;
            }
            // Some direct initializer forms attach the initializer list as a declaration child after the declarator.
            if (child->kind == SyntaxNodeKind::InitializerList && index > 0 && !hasAssignment) {
                return index - 1;
            }
        }
        return std::nullopt;
    }

    FormatBreakNode* BuildDirectInitializedDeclaration(const SyntaxNode& node, int depth) {
        const std::optional<size_t> declaratorIndex = DirectInitializedDeclaratorIndex(node);
        if (!declaratorIndex || *declaratorIndex == 0) {
            return nullptr;
        }

        ConstSyntaxChildList children(node.children.begin(), node.children.end());
        FormatBreakNode* declaration = BuildTypedDeclarator(children, depth, true);
        if (declaration == nullptr) {
            return nullptr;
        }
        declaration->declarationValueOwner = &node;
        FormatBreakNode* value = declaration->operands.back();
        MarkForceSplitAdjacentStringsFlat(*value);
        if (EndsWithBodyHeader(*value)) {
            declaration->splitTrailingBodyHeaderAtParentIndent = true;
            MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*value);
        }
        return declaration;
    }

    FormatBreakNode* BuildAssignedDeclaration(const SyntaxNode& node, int depth) {
        std::optional<size_t> declaratorIndex;
        std::optional<size_t> operatorIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (!node.children[index] || node.children[index]->kind != SyntaxNodeKind::InitDeclarator) {
                continue;
            }
            if (declaratorIndex) {
                return nullptr;
            }
            const std::optional<size_t> directOperator = DirectOperatorIndex(*node.children[index]);
            if (!directOperator || !node.children[index]->children[*directOperator]) {
                return nullptr;
            }
            declaratorIndex = index;
            operatorIndex = *directOperator;
        }
        if (!declaratorIndex || !operatorIndex) {
            return nullptr;
        }

        const SyntaxNode& declarator = *node.children[*declaratorIndex];
        const std::optional<FormatBreakToken> op = TokenForNode(*declarator.children[*operatorIndex]);
        if (!op || !IsAssignmentOperatorForNode(*op)) {
            return nullptr;
        }

        ConstSyntaxChildList leftChildren;
        leftChildren.reserve(*declaratorIndex + *operatorIndex);
        for (size_t index = 0; index < *declaratorIndex; ++index) {
            leftChildren.push_back(node.children[index]);
        }
        for (size_t index = 0; index < *operatorIndex; ++index) {
            leftChildren.push_back(declarator.children[index]);
        }

        ConstSyntaxChildList assignmentChildren = leftChildren;
        assignmentChildren
            .insert(assignmentChildren.end(), declarator.children.begin() + *operatorIndex, declarator.children.end());
        auto* chain = BuildAssignmentChain(assignmentChildren, leftChildren.size(), depth, true);
        if (chain == nullptr) {
            chain = MakeNode(FormatBreakNodeKind::Chain, depth);
            FormatBreakNode* left = BuildTypedDeclarator(leftChildren, depth + 1, true);
            if (left == nullptr) {
                left = BuildSequenceFromPointers(leftChildren, depth + 1);
            }
            FormatBreakNode* right = BuildSequenceFromChildren(
                declarator.children, *operatorIndex + 1, declarator.children.size(), depth + 1
            );
            if (right != nullptr) {
                MarkForceSplitAdjacentStringsFlat(*right);
                if (EndsWithBodyHeader(*right)) {
                    chain->splitTrailingBodyHeaderAtParentIndent = true;
                    MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*right);
                }
            }
            chain->operands = StoreNodePointers({left, right});
            chain->operators = StoreTokens({*op});
        }
        chain->declarationValueOwner = &node;
        std::vector<FormatBreakNode*> tailChildren;
        tailChildren.reserve(node.children.size() - *declaratorIndex - 1);
        for (size_t index = *declaratorIndex + 1; index < node.children.size(); ++index) {
            if (node.children[index] && ContainsSelected(*node.children[index])) {
                if (FormatBreakNode* built = BuildSyntaxNode(*node.children[index], depth + 1)) {
                    tailChildren.push_back(built);
                }
            }
        }
        if (tailChildren.empty()) {
            return chain;
        }
        auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth);
        std::vector<FormatBreakNode*> sequenceChildren;
        sequenceChildren.reserve(tailChildren.size() + 1);
        sequenceChildren.push_back(chain);
        sequenceChildren.insert(sequenceChildren.end(), tailChildren.begin(), tailChildren.end());
        sequence->children = StoreNodePointers(sequenceChildren);
        return sequence;
    }

    void AppendPreprocessingTokens(const SyntaxNode& node, int depth, std::vector<FormatBreakNode*>& tokens) {
        if (const auto token = TokenForNode(node)) {
            tokens.push_back(BuildToken(*token, depth));
            return;
        }
        for (const SyntaxNode* child : node.children) {
            if (child != nullptr && ContainsSelected(*child)) {
                AppendPreprocessingTokens(*child, depth, tokens);
            }
        }
    }

    FormatBreakNode* BuildSequenceFromPointers(const ConstSyntaxChildList& children, int depth) {
        if (children.size() == 1 && children.front() != nullptr) {
            // Every sibling-group transformation is an identity for a single child.
            if (auto* child = BuildSyntaxNode(*children.front(), depth + 1)) {
                return child;
            }
            return MakeNode(FormatBreakNodeKind::Sequence, depth);
        }
        auto builtChildren = model_.nodePointers.Allocate(children.size());
        size_t childCount = 0;
        for (const SyntaxNode* child : children) {
            if (child == nullptr) {
                continue;
            }
            if (FormatBreakNode* built = BuildSyntaxNode(*child, depth + 1)) {
                builtChildren[childCount++] = built;
            }
        }
        builtChildren = builtChildren.first(childCount);
        FormatBreakCostNormalizer::NormalizeNamedListPrefixes(builtChildren);
        GroupRepeatedCallApplications(builtChildren, depth);
        GroupMemberCallArguments(builtChildren, depth);
        if (builtChildren.size() == 1) {
            return builtChildren.front();
        }
        auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth);
        sequence->children = builtChildren;
        GroupAdjacentStrings(*sequence, depth);
        return sequence;
    }

    FormatBreakNode* BuildSequenceFromChildren(
        std::span<const SyntaxNode* const> children, size_t begin, size_t end, int depth
    ) {
        if (end - begin == 1) {
            // Neither an adjacent declaration nor a delimiter pair fits one child.
            const auto* child = children[begin];
            if (child != nullptr) {
                if (auto* built = BuildSyntaxNode(*child, depth + 1)) {
                    return built;
                }
            }
            return MakeNode(FormatBreakNodeKind::Sequence, depth);
        }
        auto builtChildren = model_.nodePointers.Allocate(end - begin);
        size_t childCount = 0;
        for (size_t index = begin; index < end;) {
            if (!children[index] || !ContainsSelected(*children[index])) {
                ++index;
                continue;
            }
            size_t afterTemplate = index;
            if (
                FormatBreakNode*
                    templated = BuildAdjacentTemplateDeclaration(children, index, end, depth + 1, afterTemplate)
            ) {
                builtChildren[childCount++] = templated;
                index = afterTemplate;
                continue;
            }
            size_t afterDelimited = index;
            if (FormatBreakNode* delimited = BuildDirectDelimited(children, index, end, depth + 1, afterDelimited)) {
                builtChildren[childCount++] = delimited;
                index = afterDelimited;
                continue;
            }
            if (FormatBreakNode* built = BuildSyntaxNode(*children[index], depth + 1)) {
                builtChildren[childCount++] = built;
            }
            ++index;
        }
        builtChildren = builtChildren.first(childCount);
        FormatBreakCostNormalizer::NormalizeNamedListPrefixes(builtChildren);
        GroupRepeatedCallApplications(builtChildren, depth);
        GroupMemberCallArguments(builtChildren, depth);
        if (builtChildren.size() == 1) {
            return builtChildren.front();
        }
        auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth);
        sequence->children = builtChildren;
        GroupAdjacentStrings(*sequence, depth);
        return sequence;
    }

    std::optional<size_t> DirectOperatorIndex(const SyntaxNode& node) const {
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (!node.children[index]) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*node.children[index]);
            if (!token) {
                continue;
            }
            if (
                (node.kind == SyntaxNodeKind::BinaryExpression && IsBinaryOperatorForNode(*token)) ||
                (node.kind == SyntaxNodeKind::CommaExpression && IsCommaOperatorForNode(*token)) ||
                IsAssignmentOperatorForNode(*token)
            ) {
                return index;
            }
        }
        return std::nullopt;
    }

    std::optional<size_t> DirectMemberOperatorIndex(const SyntaxNode& node) const {
        if (node.kind != SyntaxNodeKind::FieldExpression) {
            return std::nullopt;
        }
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (!node.children[index]) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*node.children[index]);
            if (token && IsMemberChainOperatorForNode(*token)) {
                return index;
            }
        }
        return std::nullopt;
    }

    FormatBreakNode* BuildMemberExpression(const SyntaxNode& node, int depth) {
        const std::optional<size_t> opIndex = DirectMemberOperatorIndex(node);
        if (!opIndex || !node.children[*opIndex]) {
            return nullptr;
        }
        const std::optional<FormatBreakToken> op = TokenForNode(*node.children[*opIndex]);
        if (!op) {
            return nullptr;
        }

        FormatBreakNode* left = BuildSequenceFromChildren(node.children, 0, *opIndex, depth + 1);
        FormatBreakNode* right =
            BuildSequenceFromChildren(node.children, *opIndex + 1, node.children.size(), depth + 1);
        if (left == nullptr || right == nullptr) {
            return nullptr;
        }

        std::vector<FormatBreakToken> commentsBeforeOperator = DetachTrailingStandaloneComments(left);
        if (left->kind == FormatBreakNodeKind::Sequence && left->children.size() > 1) {
            auto* prefix = MatchingChain(left->children.front(), FormatBreakChainKind::MemberBeforeOperator);
            if (
                prefix != nullptr &&
                std::all_of(left->children.begin() + 1, left->children.end(), [](const auto* child) {
                    const auto* token = FormatBreakNodeToken(child);
                    return (
                        token != nullptr &&
                        FormatBreakTokenValue(*token).node != nullptr &&
                        SyntaxNodeHasClass(*FormatBreakTokenValue(*token).node, SyntaxNodeClass::Comment)
                    ) || (
                            child->syntaxOwner != nullptr && (
                                SyntaxNodeHasClass(*child->syntaxOwner, SyntaxNodeClass::AtomicPreprocessor) ||
                                SyntaxNodeHasClass(*child->syntaxOwner, SyntaxNodeClass::MacroDefinition)
                            )
                        );
                })
            ) {
                auto* suffix = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
                std::vector<FormatBreakNode*> children{prefix->operands.back()};
                children.insert(children.end(), left->children.begin() + 1, left->children.end());
                suffix->children = StoreNodePointers(children);
                prefix->operands.back() = suffix;
                prefix->forceSplit |=
                    std::any_of(left->children.begin() + 1, left->children.end(), [](const auto* child) {
                        const auto* token = FormatBreakNodeToken(child);
                        return token == nullptr || FormatBreakTokenKind(*token) != PrintTokenKind::Text;
                    });
                left = prefix;
            }
        }
        FormatBreakNode* leftChain = MatchingChain(left, FormatBreakChainKind::MemberBeforeOperator);
        std::vector<FormatBreakNode*> operands;
        std::vector<FormatBreakToken> operators;
        std::vector<std::span<const FormatBreakToken>> commentsBeforeOperators;
        if (leftChain != nullptr) {
            operands.insert(operands.end(), leftChain->operands.begin(), leftChain->operands.end());
            operators.insert(operators.end(), leftChain->operators.begin(), leftChain->operators.end());
            commentsBeforeOperators
                .assign(leftChain->commentsBeforeOperators.begin(), leftChain->commentsBeforeOperators.end());
        } else {
            operands.push_back(left);
        }
        operators.push_back(*op);
        commentsBeforeOperators.push_back(StoreTokens(commentsBeforeOperator));
        operands.push_back(right);

        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        chain->chainKind = FormatBreakChainKind::MemberBeforeOperator;
        chain->forceSplit = leftChain != nullptr && leftChain->forceSplit;
        chain->chainPrefersSplitWhenCompactBreaks = std::any_of(
            commentsBeforeOperators.begin(),
            commentsBeforeOperators.end(),
            [](std::span<const FormatBreakToken> comments) { return !comments.empty(); }
        );
        chain->operands = StoreNodePointers(operands);
        chain->operators = StoreTokens(operators);
        chain->commentsBeforeOperators = model_.commentLists.Append(commentsBeforeOperators);
        return chain;
    }

    bool HasDirectCommaOperator(const SyntaxNode& node) const {
        if (node.kind != SyntaxNodeKind::CommaExpression) {
            return false;
        }
        const std::optional<size_t> opIndex = DirectOperatorIndex(node);
        if (!opIndex || !node.children[*opIndex]) {
            return false;
        }
        const std::optional<FormatBreakToken> token = TokenForNode(*node.children[*opIndex]);
        return token && FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Comma;
    }

    bool AppendCommaExpressionListOperand(
        FormatBreakNode& list,
        std::span<const SyntaxNode* const> children,
        size_t begin,
        size_t end,
        const FormatBreakToken& open,
        int depth,
        bool blankLineBefore
    ) {
        const SyntaxNode* selectedChild = nullptr;
        for (size_t index = begin; index < end; ++index) {
            const SyntaxNode* child = children[index];
            if (child == nullptr || !ContainsSelected(*child)) {
                continue;
            }
            if (selectedChild != nullptr) {
                selectedChild = nullptr;
                break;
            }
            selectedChild = child;
        }
        if (selectedChild != nullptr && HasDirectCommaOperator(*selectedChild)) {
            return AppendCommaExpressionListItems(list, *selectedChild, open, depth, blankLineBefore);
        }

        FormatBreakNode* item = BuildSequenceFromChildren(children, begin, end, depth + 1);
        if (item == nullptr) {
            return false;
        }
        AppendListItem(list, item, blankLineBefore);
        return true;
    }

    bool AppendCommaExpressionListItems(
        FormatBreakNode& list, const SyntaxNode& node, const FormatBreakToken& open, int depth, bool blankLineBefore
    ) {
        const std::optional<size_t> opIndex = DirectOperatorIndex(node);
        if (!opIndex || !node.children[*opIndex]) {
            return false;
        }
        const std::optional<FormatBreakToken> separator = TokenForNode(*node.children[*opIndex]);
        if (!separator || FormatBreakTokenSyntaxKind(*separator) != SyntaxNodeKind::Comma) {
            return false;
        }
        if (!AppendCommaExpressionListOperand(list, node.children, 0, *opIndex, open, depth, blankLineBefore)) {
            return false;
        }
        AttachSeparatorToPreviousItem(list, *separator);
        return AppendCommaExpressionListOperand(
            list, node.children, *opIndex + 1, node.children.size(), open, depth, false
        );
    }

    const SyntaxNode* DirectDelimitedCommaExpressionBody(
        std::span<const SyntaxNode* const> children, size_t openIndex, size_t closeIndex
    ) const {
        const SyntaxNode* body = nullptr;
        for (size_t index = openIndex + 1; index < closeIndex; ++index) {
            const SyntaxNode* child = children[index];
            if (child == nullptr || !ContainsSelected(*child)) {
                continue;
            }
            if (body != nullptr) {
                return nullptr;
            }
            body = child;
        }
        return body != nullptr && HasDirectCommaOperator(*body) ? body : nullptr;
    }

    std::optional<std::pair<size_t, size_t>> DirectConditionalOperatorIndices(const SyntaxNode& node) const {
        std::optional<size_t> question;
        std::optional<size_t> colon;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (!node.children[index]) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*node.children[index]);
            if (!token || !IsConditionalOperatorForNode(*token)) {
                continue;
            }
            if (FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Question) {
                question = index;
            } else if (FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Colon) {
                colon = index;
            }
        }
        if (!question || !colon || *question >= *colon) {
            return std::nullopt;
        }
        return std::pair<size_t, size_t>{*question, *colon};
    }

    bool HasSameDirectBinaryOperator(const SyntaxNode& node, SyntaxNodeKind op) const {
        if (node.kind != SyntaxNodeKind::BinaryExpression) {
            return false;
        }
        const std::optional<size_t> opIndex = DirectOperatorIndex(node);
        if (!opIndex || !node.children[*opIndex]) {
            return false;
        }
        const std::optional<FormatBreakToken> token = TokenForNode(*node.children[*opIndex]);
        return token && FormatBreakTokenSyntaxKind(*token) == op;
    }

    std::vector<FormatBreakToken> AppendBinaryChainOperand(
        std::vector<FormatBreakNode*>& operands,
        std::vector<FormatBreakToken>& operators,
        std::vector<std::span<const FormatBreakToken>>& commentsBeforeOperators,
        std::span<const SyntaxNode* const> children,
        size_t begin,
        size_t end,
        SyntaxNodeKind op,
        int depth,
        bool detachTrailingComments,
        bool& forceSplit
    ) {
        if (
            end == begin + 1 &&
            children[begin] &&
            SyntaxNodeKindHasClass(op, SyntaxNodeClass::ChainOperator) &&
            HasSameDirectBinaryOperator(*children[begin], op)
        ) {
            AppendBinaryChain(*children[begin], op, operands, operators, commentsBeforeOperators, depth, forceSplit);
            return {};
        }
        FormatBreakNode* operand = BuildSequenceFromChildren(children, begin, end, depth + 1);
        std::vector<FormatBreakToken> trailingComments;
        if (detachTrailingComments) {
            trailingComments = DetachTrailingStandaloneComments(operand);
        }
        const FormatBreakChainKind chainKind = op == SyntaxNodeKind::LessLess || op == SyntaxNodeKind::GreaterGreater
            ? FormatBreakChainKind::StreamBeforeOperator
            : FormatBreakChainKind::AfterOperator;
        FormatBreakNode* prefix = MatchingChain(operand, chainKind, op);
        if (prefix != nullptr) {
            forceSplit = forceSplit || prefix->forceSplit;
            operands.insert(operands.end(), prefix->operands.begin(), prefix->operands.end());
            operators.insert(operators.end(), prefix->operators.begin(), prefix->operators.end());
            commentsBeforeOperators.insert(
                commentsBeforeOperators.end(),
                prefix->commentsBeforeOperators.begin(),
                prefix->commentsBeforeOperators.end()
            );
            return trailingComments;
        }
        operands.push_back(operand);
        return trailingComments;
    }

    bool IsSelectedChainTrivia(const SyntaxNode* node) const {
        if (node == nullptr) {
            return false;
        }
        if (node->kind == SyntaxNodeKind::BlankLine) {
            return true;
        }
        const std::optional<FormatBreakToken> token = TokenForNode(*node);
        return token &&
            (IsCommentToken(FormatBreakTokenKind(*token)) || FormatBreakTokenKind(*token) == PrintTokenKind::BlankLine);
    }

    bool SetFirstSelectedTokenSpace(const SyntaxNode& node, const PrintToken& previous) {
        if (const std::optional<FormatBreakToken> token = TokenForNode(node)) {
            selectedTokens_.Find(&node)->spaceBefore = FormatTokenNeedsSpace(&previous, FormatBreakTokenValue(*token));
            return true;
        }
        for (const SyntaxNode* child : node.children) {
            if (child != nullptr && SetFirstSelectedTokenSpace(*child, previous)) {
                return true;
            }
        }
        return false;
    }

    FormatBreakNode* ExtendChainOperand(
        FormatBreakNode* operand, std::span<const FormatBreakToken> tokens, bool prefix, int depth
    ) {
        if (tokens.empty()) {
            return operand;
        }
        std::vector<FormatBreakNode*> children;
        if (!prefix) {
            children.push_back(operand);
        }
        for (const FormatBreakToken& token : tokens) {
            children.push_back(BuildToken(token, depth));
        }
        if (prefix) {
            children.push_back(operand);
        }
        auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth);
        sequence->children = StoreNodePointers(children);
        return sequence;
    }

    struct ChainOperatorBoundary {
        size_t leftEnd;
        size_t rightBegin;
        FormatBreakToken token;
        std::vector<FormatBreakToken> comments;
    };

    ChainOperatorBoundary ReadChainOperatorBoundary(
        std::span<const SyntaxNode* const> children, size_t opIndex, size_t begin, size_t end
    ) const {
        ChainOperatorBoundary boundary{opIndex, opIndex + 1, *TokenForNode(*children[opIndex]), {}};
        while (boundary.leftEnd > begin && IsSelectedChainTrivia(children[boundary.leftEnd - 1])) {
            --boundary.leftEnd;
        }
        while (boundary.rightBegin < end && IsSelectedChainTrivia(children[boundary.rightBegin])) {
            ++boundary.rightBegin;
        }
        for (size_t index = boundary.leftEnd; index < boundary.rightBegin; ++index) {
            if (index == opIndex) {
                continue;
            }
            const std::optional<FormatBreakToken> comment = TokenForNode(*children[index]);
            if (comment && IsCommentToken(FormatBreakTokenKind(*comment))) {
                boundary.comments.push_back(*comment);
            }
        }
        return boundary;
    }

    void PlaceChainOperatorComments(
        std::span<const SyntaxNode* const> children,
        ChainOperatorBoundary& boundary,
        FormatBreakNode*& left,
        bool streamChain,
        bool hasReceiver,
        int depth,
        bool& forceSplit
    ) {
        if (boundary.comments.empty()) {
            return;
        }
        forceSplit = true;
        std::vector<FormatBreakToken> suffix;
        if (!streamChain) {
            suffix.push_back(boundary.token);
            boundary.token.contextOnly = true;
        }
        auto standalone = boundary.comments.begin();
        if (hasReceiver) {
            while (
                standalone != boundary.comments.end() &&
                FormatBreakTokenKind(*standalone) == PrintTokenKind::TrailingComment
            ) {
                const bool endsLine = IsLineCommentToken(FormatBreakTokenValue(*standalone));
                ++standalone;
                if (endsLine) {
                    break;
                }
            }
        }
        suffix.insert(suffix.end(), boundary.comments.begin(), standalone);
        boundary.comments.erase(boundary.comments.begin(), standalone);
        left = ExtendChainOperand(left, suffix, false, depth + 1);
        if (boundary.rightBegin < children.size()) {
            SetFirstSelectedTokenSpace(*children[boundary.rightBegin], FormatBreakTokenValue(boundary.token));
        }
    }

    void AppendBinaryChain(
        const SyntaxNode& node,
        SyntaxNodeKind op,
        std::vector<FormatBreakNode*>& operands,
        std::vector<FormatBreakToken>& operators,
        std::vector<std::span<const FormatBreakToken>>& commentsBeforeOperators,
        int depth,
        bool& forceSplit
    ) {
        const std::optional<size_t> opIndex = DirectOperatorIndex(node);
        if (!opIndex || !node.children[*opIndex]) {
            operands.push_back(BuildSyntaxNode(node, depth + 1));
            return;
        }

        const bool streamChain = op == SyntaxNodeKind::LessLess || op == SyntaxNodeKind::GreaterGreater;
        ChainOperatorBoundary boundary = ReadChainOperatorBoundary(node.children, *opIndex, 0, node.children.size());
        std::vector<FormatBreakToken> commentsBeforeOperator = AppendBinaryChainOperand(
            operands,
            operators,
            commentsBeforeOperators,
            node.children,
            0,
            boundary.leftEnd,
            op,
            depth,
            streamChain,
            forceSplit
        );
        boundary
            .comments.insert(boundary.comments.begin(), commentsBeforeOperator.begin(), commentsBeforeOperator.end());
        PlaceChainOperatorComments(node.children, boundary, operands.back(), streamChain, true, depth, forceSplit);
        operators.push_back(boundary.token);
        commentsBeforeOperators.push_back(streamChain ? StoreTokens(boundary.comments) : std::span<FormatBreakToken>{});
        const size_t rightOperandIndex = operands.size();
        AppendBinaryChainOperand(
            operands,
            operators,
            commentsBeforeOperators,
            node.children,
            boundary.rightBegin,
            node.children.size(),
            op,
            depth,
            false,
            forceSplit
        );
        if (!streamChain) {
            operands[rightOperandIndex] =
                ExtendChainOperand(operands[rightOperandIndex], boundary.comments, true, depth + 1);
        }
    }

    FormatBreakNode* BuildLeadingStreamOperatorChain(const SyntaxNode& node, int depth) {
        std::vector<size_t> operatorIndices;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (!node.children[index]) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*node.children[index]);
            if (!token) {
                continue;
            }
            const SyntaxNodeKind kind = FormatBreakTokenSyntaxKind(*token);
            if (kind != SyntaxNodeKind::LessLess && kind != SyntaxNodeKind::GreaterGreater) {
                continue;
            }
            operatorIndices.push_back(index);
        }
        if (operatorIndices.empty()) {
            return nullptr;
        }

        std::vector<FormatBreakNode*> operands;
        std::vector<FormatBreakToken> operators;
        std::vector<std::span<const FormatBreakToken>> commentsBeforeOperators;
        std::vector<ChainOperatorBoundary> boundaries;
        for (size_t index = 0; index < operatorIndices.size(); ++index) {
            boundaries.push_back(ReadChainOperatorBoundary(
                node.children,
                operatorIndices[index],
                index == 0 ? 0 : operatorIndices[index - 1] + 1,
                index + 1 < operatorIndices.size() ? operatorIndices[index + 1] : node.children.size()
            ));
        }
        bool forceSplit = false;
        auto emptyReceiver = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
        operands.push_back(emptyReceiver);
        for (size_t index = 0; index < operatorIndices.size(); ++index) {
            ChainOperatorBoundary& boundary = boundaries[index];
            PlaceChainOperatorComments(node.children, boundary, operands.back(), true, index != 0, depth, forceSplit);
            operators.push_back(boundary.token);
            commentsBeforeOperators.push_back(StoreTokens(boundary.comments));
            const size_t operandBegin = boundary.rightBegin;
            const size_t operandEnd =
                index + 1 < boundaries.size() ? boundaries[index + 1].leftEnd : node.children.size();
            if (operandBegin >= operandEnd) {
                return nullptr;
            }
            AppendBinaryChainOperand(
                operands,
                operators,
                commentsBeforeOperators,
                node.children,
                operandBegin,
                operandEnd,
                FormatBreakTokenSyntaxKind(boundary.token),
                depth,
                false,
                forceSplit
            );
        }
        if (operands.size() != operators.size() + 1) {
            return nullptr;
        }

        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        chain->chainKind = FormatBreakChainKind::StreamBeforeOperator;
        chain->chainStartsWithOperator = true;
        chain->forceSplit = forceSplit;
        chain->operands = StoreNodePointers(operands);
        chain->operators = StoreTokens(operators);
        chain->commentsBeforeOperators = model_.commentLists.Append(commentsBeforeOperators);
        return chain;
    }

    bool SelectionStartsWithDirectStreamOperator(const SyntaxNode& node) const {
        for (const SyntaxNode* child : node.children) {
            if (child == nullptr || !ContainsSelected(*child)) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*child);
            return token && (
                FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::LessLess ||
                FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::GreaterGreater
            );
        }
        return false;
    }

    FormatBreakNode* BuildConditionalBinaryExpression(const SyntaxNode& node, int depth) {
        if (node.kind != SyntaxNodeKind::BinaryExpression) {
            return nullptr;
        }
        for (size_t index = 1; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr || child->kind != SyntaxNodeKind::PreprocExpression) {
                continue;
            }
            for (const SyntaxNode* part : child->children) {
                const auto token = part == nullptr ? std::nullopt : TokenForNode(*part);
                if (!token || !PrintTokenSyntaxHasClass(FormatBreakTokenValue(*token), SyntaxNodeClass::BinaryOperator))
                {
                    continue;
                }
                // The branch owns the printed operator. Its enclosing expression still owns the
                // continuation layout, just as it does for an unconditional operator.
                auto* chain = MakeNode(FormatBreakNodeKind::Chain, depth);
                chain->chainKind = FormatBreakChainKind::AfterOperator;
                auto op = *token;
                op.contextOnly = true;
                chain->operators = StoreTokens({op});
                auto* right = BuildSequenceFromChildren(node.children, index, node.children.size(), depth + 1);
                chain->operands =
                    StoreNodePointers({BuildSequenceFromChildren(node.children, 0, index, depth + 1), right});
                return chain;
            }
        }
        return nullptr;
    }

    const SyntaxNode* AssignmentTail(std::span<const SyntaxNode* const> children, size_t begin) const {
        while (begin < children.size() && children[begin] != nullptr && (
            IsSelectedChainTrivia(children[begin]) ||
            SyntaxNodeHasClass(*children[begin], SyntaxNodeClass::AtomicPreprocessor) ||
            SyntaxNodeHasClass(*children[begin], SyntaxNodeClass::MacroDefinition)
        )) {
            ++begin;
        }
        if (
            begin + 1 != children.size() ||
            children[begin] == nullptr ||
            children[begin]->kind != SyntaxNodeKind::AssignmentExpression
        ) {
            return nullptr;
        }
        const auto op = DirectOperatorIndex(*children[begin]);
        return op && IsAssignmentOperatorNode(*children[begin]->children[*op]) ? children[begin] : nullptr;
    }

    FormatBreakNode* BuildAssignmentChain(
        std::span<const SyntaxNode* const> children, size_t opIndex, int depth, bool typedDeclarator
    ) {
        if (AssignmentTail(children, opIndex + 1) == nullptr) {
            return nullptr;
        }
        auto* chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        auto* targets = MakeNode(FormatBreakNodeKind::Chain, depth + 1);
        targets->chainKind = FormatBreakChainKind::AssignmentTargets;
        targets->chainCompactRequiresFitOnOneLine = true;
        std::vector<FormatBreakNode*> operands;
        std::vector<FormatBreakToken> operators;
        std::vector<FormatBreakToken> leadingComments;
        FormatBreakNode* leadingDirectives = nullptr;
        for (;;) {
            auto boundary = ReadChainOperatorBoundary(children, opIndex, 0, children.size());
            FormatBreakNode* target = nullptr;
            if (typedDeclarator) {
                ConstSyntaxChildList prefix(children.begin(), children.begin() + boundary.leftEnd);
                target = BuildTypedDeclarator(prefix, depth + 2, true);
            }
            if (target == nullptr) {
                target = BuildSequenceFromChildren(children, 0, boundary.leftEnd, depth + 2);
            }
            if (leadingDirectives != nullptr) {
                auto* sequence = MakeNode(FormatBreakNodeKind::Sequence, depth + 2);
                sequence->children = StoreNodePointers({leadingDirectives, target});
                target = sequence;
            }
            target = ExtendChainOperand(target, leadingComments, true, depth + 2);
            bool forceSplit = false;
            const auto* next = AssignmentTail(children, boundary.rightBegin);
            if (next == nullptr) {
                operands.push_back(target);
                targets->operands = StoreNodePointers(operands);
                targets->operators = StoreTokens(operators);
                FormatBreakNode* prefix = targets;
                PlaceChainOperatorComments(children, boundary, prefix, false, true, depth, forceSplit);
                auto* value = BuildSequenceFromChildren(children, boundary.rightBegin, children.size(), depth + 1);
                value = ExtendChainOperand(value, boundary.comments, true, depth + 1);
                MarkForceSplitAdjacentStringsFlat(*value);
                if (EndsWithBodyHeader(*value)) {
                    chain->splitTrailingBodyHeaderAtParentIndent = true;
                    MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*value);
                }
                chain->operands = StoreNodePointers({prefix, value});
                chain->operators = StoreTokens({boundary.token});
                chain->forceSplit = forceSplit;
                return chain;
            }
            PlaceChainOperatorComments(children, boundary, target, false, true, depth + 1, forceSplit);
            operands.push_back(target);
            targets->forceSplit |= forceSplit;
            operators.push_back(boundary.token);
            leadingComments = std::move(boundary.comments);
            leadingDirectives = boundary.rightBegin + 1 < children.size()
                ? BuildSequenceFromChildren(children, boundary.rightBegin, children.size() - 1, depth + 2)
                : nullptr;
            targets->forceSplit |= leadingDirectives != nullptr;
            children = next->children;
            opIndex = *DirectOperatorIndex(*next);
            typedDeclarator = false;
        }
    }

    FormatBreakNode* BuildBinaryOrAssignmentExpression(const SyntaxNode& node, int depth) {
        if (SyntaxNodeHasLocalClass(node, SyntaxNodeClass::LeadingStreamOperatorChain) || (
            SyntaxNodeHasLocalClass(node, SyntaxNodeClass::ConditionalStreamOperatorChain) &&
            SelectionStartsWithDirectStreamOperator(node)
        )) {
            return BuildLeadingStreamOperatorChain(node, depth);
        }
        const std::optional<size_t> opIndex = DirectOperatorIndex(node);
        if (!opIndex || !node.children[*opIndex]) {
            return BuildConditionalBinaryExpression(node, depth);
        }
        const std::optional<FormatBreakToken> token = TokenForNode(*node.children[*opIndex]);
        if (!token) {
            return nullptr;
        }

        if (IsAssignmentOperatorForNode(*token)) {
            if (auto* assignment = BuildAssignmentChain(
                node.children, *opIndex, depth, SyntaxNodeHasClass(node, SyntaxNodeClass::DeclarationNode)
            )) {
                if (
                    SyntaxNodeHasClass(node, SyntaxNodeClass::DeclarationNode) ||
                    node.kind == SyntaxNodeKind::InitDeclarator
                ) {
                    assignment->declarationValueOwner = &node;
                }
                return assignment;
            }
        }
        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        if (
            node.kind == SyntaxNodeKind::Declaration ||
            node.kind == SyntaxNodeKind::FieldDeclaration ||
            node.kind == SyntaxNodeKind::InitDeclarator
        ) {
            chain->declarationValueOwner = &node;
        }
        const SyntaxNodeKind operatorKind = FormatBreakTokenSyntaxKind(*token);
        chain->flatSplitIndent = ContinuesConditionalChain(node, operatorKind);
        chain->chainKind = (operatorKind == SyntaxNodeKind::LessLess || operatorKind == SyntaxNodeKind::GreaterGreater)
            ? FormatBreakChainKind::StreamBeforeOperator
            : FormatBreakChainKind::AfterOperator;
        if (
            node.kind == SyntaxNodeKind::BinaryExpression &&
            SyntaxNodeKindHasClass(operatorKind, SyntaxNodeClass::ChainOperator)
        ) {
            std::vector<FormatBreakNode*> operands;
            std::vector<FormatBreakToken> operators;
            std::vector<std::span<const FormatBreakToken>> commentsBeforeOperators;
            operands.reserve(2);
            operators.reserve(1);
            AppendBinaryChain(
                node, operatorKind, operands, operators, commentsBeforeOperators, depth, chain->forceSplit
            );
            for (size_t index = 1; index < operands.size(); ++index) {
                if (operands[index] != nullptr) {
                    MarkForceSplitAdjacentStringsFlat(*operands[index]);
                }
            }
            chain->chainPrefersSplitWhenCompactBreaks = std::any_of(
                commentsBeforeOperators.begin(),
                commentsBeforeOperators.end(),
                [](std::span<const FormatBreakToken> comments) { return !comments.empty(); }
            );
            chain->operands = StoreNodePointers(operands);
            chain->operators = StoreTokens(operators);
            chain->commentsBeforeOperators = model_.commentLists.Append(commentsBeforeOperators);
            return chain;
        }

        FormatBreakNode* left = nullptr;
        if (SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::DeclarationNode)) {
            ConstSyntaxChildList leftChildren(node.children.begin(), node.children.begin() + *opIndex);
            left = BuildTypedDeclarator(leftChildren, depth + 1, true);
        }
        if (left == nullptr) {
            left = BuildSequenceFromChildren(node.children, 0, *opIndex, depth + 1);
        }
        FormatBreakNode* right =
            BuildSequenceFromChildren(node.children, *opIndex + 1, node.children.size(), depth + 1);
        if (right != nullptr) {
            MarkForceSplitAdjacentStringsFlat(*right);
            if (EndsWithBodyHeader(*right)) {
                chain->splitTrailingBodyHeaderAtParentIndent = true;
                MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*right);
            }
        }
        chain->operands = StoreNodePointers({left, right});
        chain->operators = StoreTokens({*token});
        return chain;
    }

    void AppendConditionalChain(
        const SyntaxNode& node,
        std::vector<FormatBreakNode*>& operands,
        std::vector<FormatBreakToken>& operators,
        int depth
    ) {
        const std::optional<std::pair<size_t, size_t>> operatorIndices = DirectConditionalOperatorIndices(node);
        if (!operatorIndices) {
            operands.push_back(BuildSyntaxNode(node, depth + 1));
            return;
        }
        const size_t question = operatorIndices->first;
        const size_t colon = operatorIndices->second;
        operands.push_back(BuildSequenceFromChildren(node.children, 0, question, depth + 1));
        if (std::optional<FormatBreakToken> token = TokenForNode(*node.children[question])) {
            operators.push_back(*token);
        }
        operands.push_back(BuildSequenceFromChildren(node.children, question + 1, colon, depth + 1));
        if (std::optional<FormatBreakToken> token = TokenForNode(*node.children[colon])) {
            operators.push_back(*token);
        }
        AppendConditionalBranch(node.children, colon + 1, node.children.size(), operands, operators, depth);
    }

    void AppendConditionalBranch(
        std::span<const SyntaxNode* const> children,
        size_t begin,
        size_t end,
        std::vector<FormatBreakNode*>& operands,
        std::vector<FormatBreakToken>& operators,
        int depth
    ) {
        size_t conditional = end;
        for (size_t index = begin; index < end; ++index) {
            const SyntaxNode* child = children[index];
            if (child == nullptr || SyntaxNodeHasClass(*child, SyntaxNodeClass::Comment)) {
                continue;
            }
            if (conditional != end || child->kind != SyntaxNodeKind::ConditionalExpression) {
                operands.push_back(BuildSequenceFromChildren(children, begin, end, depth + 1));
                return;
            }
            conditional = index;
        }
        if (conditional == end) {
            operands.push_back(BuildSequenceFromChildren(children, begin, end, depth + 1));
            return;
        }
        const size_t firstOperand = operands.size();
        AppendConditionalChain(*children[conditional], operands, operators, depth);
        if (conditional > begin) {
            auto prefix = BuildSequenceFromChildren(children, begin, conditional, depth + 1);
            auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
            sequence->children = StoreNodePointers({prefix, operands[firstOperand]});
            operands[firstOperand] = sequence;
        }
        if (conditional + 1 < end) {
            auto suffix = BuildSequenceFromChildren(children, conditional + 1, end, depth + 1);
            auto sequence = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
            sequence->children = StoreNodePointers({operands.back(), suffix});
            operands.back() = sequence;
        }
    }

    FormatBreakNode* BuildConditionalExpression(const SyntaxNode& node, int depth) {
        const std::optional<std::pair<size_t, size_t>> operatorIndices = DirectConditionalOperatorIndices(node);
        if (!operatorIndices) {
            return nullptr;
        }
        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        chain->chainKind = FormatBreakChainKind::Ternary;
        chain->compactRequiresFit = true;
        std::vector<FormatBreakNode*> operands;
        std::vector<FormatBreakToken> operators;
        operands.reserve(3);
        operators.reserve(2);
        AppendConditionalChain(node, operands, operators, depth);
        for (size_t index = 1; index < operands.size(); ++index) {
            if (operands[index] != nullptr) {
                MarkForceSplitAdjacentStringsFlat(*operands[index]);
            }
        }
        chain->operands = StoreNodePointers(operands);
        chain->operators = StoreTokens(operators);
        std::vector<FormatBuilderStep> steps;
        for (size_t index = 0; index < operators.size(); ++index) {
            const bool breakBefore = FormatBreakTokenSyntaxKind(operators[index]) != SyntaxNodeKind::Colon ||
                FormatBreakHasCode(*operands[index]);
            steps.push_back({.indent = static_cast<int>(index / 2) + 1, .breakBefore = breakBefore});
        }
        chain->builderSteps = model_.builderSteps.Append(steps);
        return chain;
    }

    FormatBreakNode* BuildOperatorExpression(const SyntaxNode& node, int depth) {
        if (node.kind == SyntaxNodeKind::ConditionalExpression) {
            return BuildConditionalExpression(node, depth);
        }
        return BuildBinaryOrAssignmentExpression(node, depth);
    }

    FormatBreakNode* BuildDelimitedAssignmentItem(
        const ConstSyntaxChildList& children, int depth, bool typedDeclarator
    ) {
        std::optional<size_t> operatorIndex;
        std::optional<FormatBreakToken> op;
        for (size_t index = 0; index < children.size(); ++index) {
            if (children[index] == nullptr) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*children[index]);
            if (!token || !IsAssignmentOperatorForNode(*token)) {
                continue;
            }
            if (operatorIndex) {
                return nullptr;
            }
            operatorIndex = index;
            op = token;
        }
        if (!operatorIndex || !op) {
            return nullptr;
        }

        if (auto* chain = BuildAssignmentChain(children, *operatorIndex, depth, typedDeclarator)) {
            return chain;
        }
        ConstSyntaxChildList leftChildren(children.begin(), children.begin() + *operatorIndex);
        ConstSyntaxChildList rightChildren(children.begin() + *operatorIndex + 1, children.end());
        FormatBreakNode* left = typedDeclarator ? BuildTypedDeclarator(leftChildren, depth + 1, true) : nullptr;
        if (left == nullptr) {
            left = BuildSequenceFromPointers(leftChildren, depth + 1);
        }
        FormatBreakNode* right = BuildSequenceFromPointers(rightChildren, depth + 1);
        if (left == nullptr || right == nullptr) {
            return nullptr;
        }
        MarkForceSplitAdjacentStringsFlat(*right);

        auto chain = MakeNode(FormatBreakNodeKind::Chain, depth);
        if (EndsWithBodyHeader(*right)) {
            chain->splitTrailingBodyHeaderAtParentIndent = true;
            MarkBodyHeaderSplitAtParentIndentWhenLineStarts(*right);
        }
        chain->operands = StoreNodePointers({left, right});
        chain->operators = StoreTokens({*op});
        return chain;
    }

    FormatBreakNode* BuildPrefixList(const SyntaxNode& node, int depth) {
        std::optional<size_t> prefixIndex;
        for (size_t index = 0; index < node.children.size(); ++index) {
            if (!node.children[index]) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*node.children[index]);
            if (
                token &&
                FormatBreakTokenKind(*token) == PrintTokenKind::Known &&
                FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Colon
            ) {
                prefixIndex = index;
                break;
            }
        }
        if (!prefixIndex || !node.children[*prefixIndex]) {
            return nullptr;
        }
        const std::optional<FormatBreakToken> prefix = TokenForNode(*node.children[*prefixIndex]);
        if (!prefix) {
            return nullptr;
        }

        const bool leadingSeparators =
            config_ != nullptr && config_->colonListStyle == ColonListStyle::ForceBeforeComma;
        if (leadingSeparators) {
            FormatBreakToken previous = *prefix;
            for (const SyntaxNode* child : node.children) {
                if (child == nullptr || IsSyntaxTriviaNode(child)) {
                    continue;
                }
                const auto token = TokenForNode(*child);
                if (token && FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Comma) {
                    previous = *token;
                } else if (
                    child->kind != SyntaxNodeKind::Colon &&
                    previous.token != nullptr &&
                    SetFirstSelectedTokenSpace(*child, FormatBreakTokenValue(previous))
                ) {
                    previous = {};
                }
            }
        }
        auto* list = BuildCommaList(node, depth, *prefixIndex + 1, BuildToken(*prefix, depth + 1));
        if (list != nullptr && leadingSeparators) {
            list->prefixListLeadingSeparators = true;
            FormatBreakToken separator;
            FormatBreakListItem* separatorItem = nullptr;
            for (auto& item : list->items) {
                if (separator.token != nullptr && !StartsWithStandaloneComment(item.node)) {
                    auto* value = MakeNode(FormatBreakNodeKind::Sequence, depth + 1);
                    value->children = StoreNodePointers({BuildToken(separator, depth + 2), item.node});
                    item.node = value;
                    separator = {};
                }
                if (item.separator.token != nullptr) {
                    list->forceSplit = true;
                    separator = item.separator;
                    separatorItem = &item;
                    item.separator = {};
                }
            }
            if (separator.token != nullptr) {
                separatorItem->separator = separator;
            }
        }
        return list;
    }

    FormatBreakNode* BuildCommaList(const SyntaxNode& node, int depth, size_t begin, FormatBreakNode* prefix) {
        auto list = MakeNode(
            prefix == nullptr ? FormatBreakNodeKind::StatementSequence : FormatBreakNodeKind::PrefixList, depth
        );
        list->forceSplit = SyntaxNodeHasClass(node, SyntaxNodeClass::ContainsListPreprocessor);
        if (prefix != nullptr) {
            list->children = StoreNodePointers({prefix});
        }

        ConstSyntaxChildList itemChildren;
        bool pendingBlankLine = false;
        for (size_t index = begin; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::ListForceSplitMarker)) {
                if (child->kind == SyntaxNodeKind::BlankLine) {
                    if (!itemChildren.empty()) {
                        const bool blankLineBefore = ShouldPreservePendingBlankLine(*list, pendingBlankLine, false);
                        AppendListItem(*list, BuildSequenceFromPointers(itemChildren, depth + 1), blankLineBefore);
                        itemChildren.clear();
                    }
                    pendingBlankLine = true;
                    continue;
                }
                list->forceSplit = true;
                const std::optional<FormatBreakToken> comment = TokenForNode(*child);
                if (!comment) {
                    continue;
                }
                if (child->kind == SyntaxNodeKind::TrailingComment) {
                    if (!itemChildren.empty()) {
                        const bool blankLineBefore = ShouldPreservePendingBlankLine(*list, pendingBlankLine, false);
                        AppendListItem(*list, BuildSequenceFromPointers(itemChildren, depth + 1), blankLineBefore);
                        itemChildren.clear();
                    }
                    AttachTrailingCommentToPreviousItem(*list, *comment);
                } else {
                    if (!itemChildren.empty()) {
                        const bool blankLineBefore = ShouldPreservePendingBlankLine(*list, pendingBlankLine, false);
                        AppendListItem(*list, BuildSequenceFromPointers(itemChildren, depth + 1), blankLineBefore);
                        itemChildren.clear();
                        pendingBlankLine = false;
                    }
                    const bool blankLineBefore = ShouldPreservePendingBlankLine(*list, pendingBlankLine, true);
                    AppendStandaloneCommentItem(*list, *comment, depth + 1, blankLineBefore);
                }
                pendingBlankLine = false;
                continue;
            }
            if (!ContainsSelected(*child)) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*child);
            if (
                token &&
                FormatBreakTokenKind(*token) == PrintTokenKind::Known &&
                FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Comma
            ) {
                if (!itemChildren.empty()) {
                    const bool blankLineBefore = ShouldPreservePendingBlankLine(*list, pendingBlankLine, false);
                    AppendListItem(*list, BuildSequenceFromPointers(itemChildren, depth + 1), blankLineBefore);
                    itemChildren.clear();
                    pendingBlankLine = false;
                }
                AttachSeparatorToPreviousItem(*list, *token);
                continue;
            }
            itemChildren.push_back(child);
        }
        if (!itemChildren.empty()) {
            const bool blankLineBefore = ShouldPreservePendingBlankLine(*list, pendingBlankLine, false);
            AppendListItem(*list, BuildSequenceFromPointers(itemChildren, depth + 1), blankLineBefore);
        }
        return list->items.empty() ? nullptr : list;
    }

    FormatBreakNode* BuildStatementSequence(const SyntaxNode& node, int depth) {
        auto sequence = MakeNode(FormatBreakNodeKind::StatementSequence, depth);

        const auto childEndsStatement = [](const SyntaxNode& child) {
            const SyntaxNode* tail = &child;
            while (!tail->children.empty()) {
                if (tail->kind == SyntaxNodeKind::CompoundStatement) {
                    return true;
                }
                const auto end =
                    std::find_if(tail->children.rbegin(), tail->children.rend(), [](const SyntaxNode* item) {
                        return !IsSyntaxTriviaNode(item);
                    });
                if (end == tail->children.rend()) {
                    return false;
                }
                tail = *end;
            }
            return tail->kind == SyntaxNodeKind::Semicolon;
        };

        ConstSyntaxChildList itemChildren;
        for (const SyntaxNode* child : node.children) {
            if (child == nullptr || !ContainsSelected(*child)) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*child);
            if (
                token &&
                FormatBreakTokenKind(*token) == PrintTokenKind::Known &&
                FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Semicolon
            ) {
                if (!itemChildren.empty()) {
                    AppendListItem(*sequence, BuildSequenceFromPointers(itemChildren, depth + 1), false);
                    itemChildren.clear();
                }
                AttachSeparatorToPreviousItem(*sequence, *token);
                continue;
            }
            itemChildren.push_back(child);
            if (childEndsStatement(*child)) {
                AppendListItem(*sequence, BuildSequenceFromPointers(itemChildren, depth + 1), false);
                itemChildren.clear();
            }
        }
        if (!itemChildren.empty()) {
            AppendListItem(*sequence, BuildSequenceFromPointers(itemChildren, depth + 1), false);
        }
        sequence->forceSplit = sequence->items.size() > 1;
        return sequence->items.empty() ? nullptr : sequence;
    }

    std::optional<std::pair<size_t, FormatBreakDelimiterKind>> FindDirectClose(
        std::span<const SyntaxNode* const> children, size_t openIndex, size_t end, FormatBreakDelimiterKind delimiter
    ) const {
        for (size_t index = openIndex + 1; index < end; ++index) {
            if (!children[index]) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*children[index]);
            if (token && ClosingDelimiter(*token) == delimiter) {
                return std::pair<size_t, FormatBreakDelimiterKind>{index, delimiter};
            }
        }
        return std::nullopt;
    }

    FormatBreakNode* BuildDirectDelimited(
        std::span<const SyntaxNode* const> children, size_t openIndex, size_t end, int depth, size_t& afterDelimited
    ) {
        afterDelimited = openIndex + 1;
        if (!children[openIndex]) {
            return nullptr;
        }
        const std::optional<FormatBreakToken> open = TokenForNode(*children[openIndex]);
        if (!open) {
            return nullptr;
        }
        const FormatBreakDelimiterKind delimiter = OpeningDelimiter(*open);
        if (delimiter == FormatBreakDelimiterKind::None) {
            return nullptr;
        }
        const std::optional<std::pair<size_t, FormatBreakDelimiterKind>> closeMatch =
            FindDirectClose(children, openIndex, end, delimiter);
        if (!closeMatch) {
            return nullptr;
        }
        const size_t closeIndex = closeMatch->first;
        const auto closeToken = TokenForNode(*children[closeIndex]);
        if (!closeToken) {
            return nullptr;
        }
        const FormatBreakToken* close = &*closeToken;

        auto delimited = MakeNode(FormatBreakNodeKind::Delimited, depth);
        delimited->delimiterKind = delimiter;
        delimited->suppressCompactDelimiterPadding = delimiter == FormatBreakDelimiterKind::Brace &&
            FormatBreakTokenValue(*open).parentKind == SyntaxNodeKind::InitializerList;
        delimited->children = StoreNodePointers({BuildToken(*open, depth + 1), BuildToken(*close, depth + 1)});

        if (delimiter == FormatBreakDelimiterKind::Paren) {
            if (const SyntaxNode* commaExpression = DirectDelimitedCommaExpressionBody(children, openIndex, closeIndex))
            {
                if (AppendCommaExpressionListItems(*delimited, *commaExpression, *open, depth, false)) {
                    afterDelimited = closeIndex + 1;
                    return FinishDelimited(delimited);
                }
                delimited->items = delimited->items.first(0);
            }
        }

        ConstSyntaxChildList itemChildren;
        bool pendingBlankLine = false;
        bool blankLineBeforeCurrentItem = false;
        for (size_t index = openIndex + 1; index < closeIndex; ++index) {
            const SyntaxNode* child = children[index];
            if (child == nullptr) {
                continue;
            }
            if (SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::ListForceSplitMarker)) {
                if (child->kind == SyntaxNodeKind::BlankLine) {
                    pendingBlankLine = true;
                    continue;
                }
                delimited->forceSplit = true;
                const std::optional<FormatBreakToken> comment = TokenForNode(*child);
                if (!comment) {
                    continue;
                }
                if (child->kind == SyntaxNodeKind::TrailingComment) {
                    if (!itemChildren.empty()) {
                        AppendDelimitedItem(*delimited, itemChildren, *open, depth, blankLineBeforeCurrentItem);
                        blankLineBeforeCurrentItem = false;
                    }
                    AttachTrailingCommentToPreviousItem(*delimited, *comment);
                } else {
                    if (!itemChildren.empty()) {
                        AppendDelimitedItem(*delimited, itemChildren, *open, depth, blankLineBeforeCurrentItem);
                        blankLineBeforeCurrentItem = false;
                    }
                    const bool blankLineBefore = ShouldPreservePendingBlankLine(*delimited, pendingBlankLine, true);
                    AppendStandaloneCommentItem(*delimited, *comment, depth, blankLineBefore);
                }
                pendingBlankLine = false;
                continue;
            }
            if (!ContainsSelected(*child)) {
                continue;
            }
            const std::optional<FormatBreakToken> token = TokenForNode(*child);
            if (token && IsSelectedSeparator(*token)) {
                if (itemChildren.empty() && (
                    delimited->items.empty() ||
                    FormatBreakTokenKind(delimited->items.back().separator) == PrintTokenKind::Known ||
                    (IsForHeaderDelimiter(*open) && FormatBreakTokenSyntaxKind(*token) == SyntaxNodeKind::Semicolon)
                )) {
                    const bool blankLineBefore = ShouldPreservePendingBlankLine(*delimited, pendingBlankLine, false);
                    AppendEmptyDelimitedItem(*delimited, depth, blankLineBefore);
                    pendingBlankLine = false;
                } else {
                    AppendDelimitedItem(*delimited, itemChildren, *open, depth, blankLineBeforeCurrentItem);
                }
                blankLineBeforeCurrentItem = false;
                AttachSeparatorToPreviousItem(*delimited, *token);
                continue;
            }
            if (itemChildren.empty() && pendingBlankLine) {
                blankLineBeforeCurrentItem = ShouldPreservePendingBlankLine(*delimited, pendingBlankLine, false);
                pendingBlankLine = false;
            }
            itemChildren.push_back(child);
            if (
                child->kind == SyntaxNodeKind::MacroExpansion &&
                FormatBreakTokenValue(*open).parentKind == SyntaxNodeKind::InitializerList
            ) {
                AppendDelimitedItem(*delimited, itemChildren, *open, depth, blankLineBeforeCurrentItem);
                blankLineBeforeCurrentItem = false;
                delimited->forceSplit = true;
            }
            if (
                (
                    SyntaxNodeKindHasClass(FormatBreakTokenValue(*open).parentKind, SyntaxNodeClass::ControlHeader) ||
                    SyntaxNodeKindHasClass(FormatBreakTokenValue(*open).grandParentKind, SyntaxNodeClass::ControlHeader)
                ) &&
                itemChildren.size() == 1 &&
                (child->kind == SyntaxNodeKind::Declaration || child->kind == SyntaxNodeKind::InitStatement)
            ) {
                AppendDelimitedItem(*delimited, itemChildren, *open, depth, blankLineBeforeCurrentItem);
                blankLineBeforeCurrentItem = false;
            }
        }
        AppendDelimitedItem(*delimited, itemChildren, *open, depth, blankLineBeforeCurrentItem);
        delimited->blankLineBeforeClose = pendingBlankLine && !delimited->items.empty();
        delimited->forceSplit = delimited->forceSplit || delimited->blankLineBeforeClose;
        if (
            itemChildren.empty() &&
            IsForHeaderDelimiter(*open) &&
            !delimited->items.empty() &&
            FormatBreakTokenKind(delimited->items.back().separator) == PrintTokenKind::Known
        ) {
            AppendEmptyDelimitedItem(*delimited, depth);
        }
        delimited->compactRequiresFit = FormatBreakTokenValue(*open).parentKind == SyntaxNodeKind::CompoundStatement;
        delimited->compactRequiresUnbrokenItems = delimited->compactRequiresFit ||
            (FormatBreakTokenValue(*open).parentKind == SyntaxNodeKind::InitializerList && delimited->items.size() > 1);
        if (!delimited->items.empty() && FormatBreakHasSingleLineTrailingComma(*delimited, delimited->items.size() - 1))
        {
            const PrintToken* comma = delimited->items.back().separator.token;
            delimited->singleLineCloseSpaceBefore = FormatTokenNeedsSpace(
                comma == sourceTokens_.data() ? nullptr : comma - 1, FormatBreakTokenValue(*close)
            );
        }
        afterDelimited = closeIndex + 1;
        return FinishDelimited(delimited);
    }
};

}  // namespace

FormatBreakModel BuildFormatBreakModel(
    std::span<const PrintToken> tokens,
    FormatBreakWorkspace* workspace,
    std::pmr::memory_resource* resource,
    const FormatterConfig* config
) {
    return BreakModelBuilder(tokens, workspace, resource, config).Build();
}
