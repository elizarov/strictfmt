#include "format/impl/format_layout_projection.h"

#include <algorithm>
#include <array>
#include "format/impl/format_syntax_map.h"

#include "format/impl/format_break_model_inline_helpers.h"
#include "format/impl/format_chain_continuation.h"

namespace {

class Projection {
public:
    Projection(
        std::span<const PrintToken> tokens,
        const FormatLayoutRegionContext& context,
        FormatBreakWorkspace* workspace,
        std::pmr::memory_resource* resource
    ) : context_(context), selected_(workspace), model_(resource) {
        selected_.Reserve(tokens.size());
        for (const auto& token : tokens) {
            selected_.InsertOrAssign(token.node, FormatBreakToken{&token});
        }
    }

    FormatBreakModel Build(const FormatBreakModel& complete) {
        root_ = complete.root;
        sourceNodeCount_ = model_.nodeIdCount = complete.NodeIdCount();
        intersections_.resize(complete.NodeIdCount() + 1, 0);
        model_.root = complete.root == nullptr ? nullptr : Project(*complete.root);
        if (model_.root == nullptr) {
            model_.root = New();
        }
        if (context_.leadingSeparator || context_.chainPlacements != nullptr) {
            ApplyContinuationConstraints(*model_.root);
        }
        return std::move(model_);
    }

private:
    const FormatLayoutRegionContext& context_;
    FormatSyntaxMap<FormatBreakToken> selected_;
    FormatBreakModel model_;
    const FormatBreakNode* root_ = nullptr;
    size_t sourceNodeCount_ = 0;
    mutable std::vector<std::uint8_t> intersections_;

    bool RequiresChainBreak(const FormatBreakToken& token) const {
        const auto layout = context_.chainPlacements == nullptr
            ? std::nullopt
            : context_.chainPlacements->Lookup(FormatBreakTokenValue(token).node);
        return layout && layout->requiredBreak;
    }

    void ApplyContinuationConstraints(FormatBreakNode& node) {
        if (
            context_.leadingSeparator &&
            node.kind == FormatBreakNodeKind::PrefixList &&
            node.prefixListLeadingSeparators &&
            !node.children.empty()
        ) {
            const FormatBreakToken& prefix = node.children.front()->token;
            if (!prefix.contextOnly && FormatBreakTokenValue(prefix).node == context_.leadingSeparator->token) {
                node.prefixListRequiresBreak = true;
            }
        }
        if (
            context_.leadingSeparator &&
            node.kind == FormatBreakNodeKind::Chain &&
            node.operators.size() == 1 &&
            node.operators.front().token == nullptr &&
            !node.operands.empty()
        ) {
            const FormatBreakToken* prefix = FormatBreakNodeToken(node.operands.front());
            if (prefix != nullptr && FormatBreakTokenValue(*prefix).node == context_.leadingSeparator->token) {
                node.kind = FormatBreakNodeKind::Sequence;
                node.children = node.operands;
                node.operands = {};
                node.operators = {};
            }
        }
        if (node.kind == FormatBreakNodeKind::Chain) {
            if (std::any_of(node.operators.begin(), node.operators.end(), [this](const FormatBreakToken& token) {
                return RequiresChainBreak(token);
            })) {
                node.forceSplit = true;
            }
            if (context_.chainPlacements != nullptr) {
                for (const FormatBreakToken& token : node.operators) {
                    const SyntaxNode* operatorNode = FormatBreakTokenValue(token).node;
                    const auto layout = context_.chainPlacements->Lookup(operatorNode);
                    if (layout) {
                        node.requiredChainBreakBaseIndent = layout->baseIndent;
                        node.flatSplitIndent = layout->flatSplitIndent;
                        break;
                    }
                }
            }
            if (node.chainKind == FormatBreakChainKind::Ternary && context_.chainPlacements != nullptr) {
                std::vector<FormatBuilderStep> steps;
                for (size_t index = 0; index < node.operators.size(); ++index) {
                    auto step = FormatBreakMemberStep(node, index);
                    if (
                        const auto layout =
                            context_.chainPlacements->Lookup(FormatBreakTokenValue(node.operators[index]).node)
                    ) {
                        step.indent = layout->indentOffset;
                    }
                    steps.push_back(step);
                }
                node.builderSteps = model_.builderSteps.Append(steps);
            }
            for (size_t index = 0; index < node.operators.size(); ++index) {
                FormatBreakToken& op = node.operators[index];
                if (
                    !context_.leadingSeparator ||
                    FormatBreakTokenValue(op).node != context_.leadingSeparator->token ||
                    op.contextOnly
                ) {
                    continue;
                }
                const auto placement = context_.chainPlacements == nullptr
                    ? std::nullopt
                    : context_.chainPlacements->Lookup(FormatBreakTokenValue(op).node);
                const int offset = placement
                    ? placement->indentOffset
                    : (
                        node.chainKind == FormatBreakChainKind::MemberBeforeOperator ||
                        node.chainKind == FormatBreakChainKind::Ternary
                    )
                        ? FormatBreakMemberStep(node, index).indent
                        : (node.flatSplitIndent ? 0 : 1);
                node.requiredChainBreakBaseIndent = context_.leadingSeparator->indent - offset;
                if (
                    node.chainKind == FormatBreakChainKind::AfterOperator ||
                    node.chainKind == FormatBreakChainKind::AssignmentTargets
                ) {
                    node.operands[index + 1] = Sequence(
                        std::array{TokenNode(op, node.rawDepth + 1), node.operands[index + 1]}, node.rawDepth + 1
                    );
                    op.contextOnly = true;
                }
                node.forceSplit = true;
            }
            if (
                node.chainKind == FormatBreakChainKind::Ternary &&
                !node.operands.empty() &&
                FormatBreakHasCode(*node.operands.front()) &&
                std::any_of(node.operators.begin(), node.operators.end(), [&node](const FormatBreakToken& token) {
                    const SyntaxNode* op = FormatBreakTokenValue(token).node;
                    return !token.contextOnly &&
                        op != nullptr &&
                        op->kind == SyntaxNodeKind::Question &&
                        op->parent == node.syntaxOwner;
                })
            ) {
                // The first question mark resolves the condition's final indentation;
                // a placement from an earlier condition fragment is only provisional.
                node.requiredChainBreakBaseIndent.reset();
            }
        }
        for (FormatBreakNode* child : node.children) {
            if (child != nullptr) {
                ApplyContinuationConstraints(*child);
            }
        }
        for (FormatBreakListItem& item : node.items) {
            if (item.node != nullptr) {
                ApplyContinuationConstraints(*item.node);
            }
        }
        for (FormatBreakNode* operand : node.operands) {
            if (operand != nullptr) {
                ApplyContinuationConstraints(*operand);
            }
        }
    }

    FormatBreakNode* New() {
        auto& node = model_.nodes->emplace_back();
        node.id = static_cast<int>(++model_.nodeIdCount);
        return &node;
    }

    FormatBreakNode* Copy(const FormatBreakNode& source) {
        auto* node = &model_.nodes->emplace_back(static_cast<const FormatBreakNodeData&>(source));
        if (source.kind == FormatBreakNodeKind::Token) {
            node->id = static_cast<int>(++model_.nodeIdCount);
        }
        node->origin = &source;
        node->compactStringTexts = source.compactStringTexts;
        return node;
    }

    FormatBreakToken Token(const FormatBreakToken& token) const {
        if (token.token == nullptr) {
            return {};
        }
        const auto* found = selected_.Find(token.token->node);
        return found == nullptr ? FormatBreakToken{} : FormatBreakToken{
            found->token,
            token.spaceBefore != token.token->spaceBefore || !found->token->spaceBeforeKnown
                ? token.spaceBefore
                : found->token->spaceBefore,
            token.contextOnly,
        };
    }

    std::span<FormatBreakNode*> Store(std::span<FormatBreakNode* const> nodes) {
        return model_.nodePointers.Append(nodes);
    }

    FormatBreakNode* TokenNode(const FormatBreakToken& token, int depth) {
        if (token.token == nullptr) {
            return nullptr;
        }
        auto* node = New();
        node->kind = FormatBreakNodeKind::Token;
        node->token = token;
        node->syntaxOwner = token.token->node;
        node->rawDepth = node->structuralDepth = node->breakCost = depth;
        return node;
    }

    // Only token leaves are shared; structural nodes and all mutable spans are projection-owned.
    void OwnToken(FormatBreakNode*& node) {
        if (node->kind == FormatBreakNodeKind::Token && static_cast<size_t>(node->id) <= sourceNodeCount_) {
            node = Copy(*node);
        }
    }

    void Shift(FormatBreakNode*& pointer, int amount) {
        if (amount == 0) {
            return;
        }
        OwnToken(pointer);
        auto& node = *pointer;
        node.rawDepth -= amount;
        node.structuralDepth = std::max(0, node.structuralDepth - amount);
        node.breakCost = std::max(0, node.breakCost - amount);
        for (auto*& child : node.children) {
            Shift(child, amount);
        }
        for (auto*& operand : node.operands) {
            Shift(operand, amount);
        }
        for (auto& item : node.items) {
            if (item.node != nullptr) {
                Shift(item.node, amount);
            }
        }
    }

    FormatBreakNode* Sequence(std::span<FormatBreakNode* const> children, int depth) {
        if (children.empty()) {
            return nullptr;
        }
        if (children.size() == 1) {
            return children.front();
        }
        auto* result = New();
        result->rawDepth = result->structuralDepth = result->breakCost = depth;
        result->children = Store(children);
        result->syntaxOwner = children.front()->syntaxOwner;
        return result;
    }

    bool Intersects(const FormatBreakNode& node) const {
        auto& cached = intersections_[static_cast<size_t>(node.id)];
        if (cached == 0) {
            cached = ComputeIntersection(node) ? 2 : 1;
        }
        return cached == 2;
    }

    bool ComputeIntersection(const FormatBreakNode& node) const {
        const auto selected = [&](const FormatBreakToken& token) {
            return token.token != nullptr && selected_.Contains(token.token->node);
        };
        if (selected(node.token) || selected(node.leadingTrailingComment)) {
            return true;
        }
        for (const auto& op : node.operators) {
            if (selected(op)) {
                return true;
            }
        }
        for (const auto& comments : node.commentsBeforeOperators) {
            for (const auto& comment : comments) {
                if (selected(comment)) {
                    return true;
                }
            }
        }
        for (const auto* child : node.children) {
            if (child != nullptr && Intersects(*child)) {
                return true;
            }
        }
        for (const auto* operand : node.operands) {
            if (operand != nullptr && Intersects(*operand)) {
                return true;
            }
        }
        for (const auto& item : node.items) {
            if (
                selected(item.separator) ||
                selected(item.trailingComment) ||
                (item.node != nullptr && Intersects(*item.node))
            ) {
                return true;
            }
        }
        return false;
    }

    FormatBreakNode* Project(FormatBreakNode& source) {
        if (source.kind == FormatBreakNodeKind::Token) {
            const auto token = Token(source.token);
            if (token.token == nullptr) {
                return nullptr;
            }
            if (
                token.spaceBefore == source.token.spaceBefore &&
                token.contextOnly == source.token.contextOnly &&
                (token.token == source.token.token || *token.token == *source.token.token)
            ) {
                return &source;
            }
            auto* node = Copy(source);
            node->token = token;
            return node;
        }
        if (!Intersects(source)) {
            return nullptr;
        }
        if (
            source.kind == FormatBreakNodeKind::Delimited ||
            source.kind == FormatBreakNodeKind::PrefixList ||
            source.kind == FormatBreakNodeKind::StatementSequence
        ) {
            return List(source);
        }
        if (source.kind == FormatBreakNodeKind::Chain) {
            return Chain(source);
        }
        auto* node = Copy(source);
        auto children = model_.nodePointers.Allocate(source.children.size() + source.operands.size());
        size_t childCount = 0;
        for (auto* child : source.children) {
            if (auto* projected = Project(*child)) {
                children[childCount++] = projected;
            }
        }
        for (auto* operand : source.operands) {
            if (auto* projected = Project(*operand)) {
                children[childCount++] = projected;
            }
        }
        children = children.first(childCount);
        if (children.empty()) {
            return nullptr;
        }
        if (source.bodySyntax != nullptr && source.bodySyntax == context_.continuedBodyHeader) {
            node->continuedBodyHeaderOwnerIndent = context_.continuedBodyHeaderOwnerIndent;
        }
        if (source.kind == FormatBreakNodeKind::AdjacentStrings) {
            node->operands = children;
            if (children.size() != source.operands.size()) {
                node->compactStringTexts = {};
            }
        } else {
            node->children = children;
            if (children.size() != source.children.size() && (
                source.kind == FormatBreakNodeKind::BodyHeader || source.kind == FormatBreakNodeKind::FunctionSignature
            )) {
                for (auto*& child : children) {
                    Shift(child, 1);
                }
                return Sequence(children, source.rawDepth);
            }
        }
        model_.hasLayoutChoice |= source.kind != FormatBreakNodeKind::Sequence;
        return node;
    }

    FormatBreakNode* List(const FormatBreakNode& source) {
        auto* node = Copy(source);
        node->items = model_.listItems.Allocate(source.items.size());
        size_t itemCount = 0;
        auto delimiters = model_.nodePointers.Allocate(source.children.size());
        bool openSelected = false;
        bool closeSelected = false;
        for (size_t index = 0; index < source.children.size(); ++index) {
            auto* child = Project(*source.children[index]);
            if (index == 0) {
                openSelected = child != nullptr;
            }
            if (index == 1) {
                closeSelected = child != nullptr;
            }
            if (child == nullptr && index == 1 && openSelected) {
                const auto* open = FormatBreakNodeToken(source.children.front());
                for (const auto& boundary : context_.listBoundaries) {
                    if (open != nullptr && open->token != nullptr && boundary.owner == open->token->node->parent) {
                        child = Copy(*source.children[index]);
                        child->token.contextOnly = true;
                        // The item crosses a mandatory physical break outside this cost region.
                        // Lists requiring flat items cannot retain compact or packed layouts across it.
                        node->forceSplit |= boundary.forceSplit || node->compactRequiresUnbrokenItems;
                        closeSelected = true;
                    }
                }
            }
            if (child == nullptr && index == 0 && source.prefixListLeadingSeparators) {
                child = Copy(*source.children[index]);
                child->token.contextOnly = true;
                openSelected = true;
            }
            delimiters[index] = child;
        }
        for (size_t index = 0; index < source.items.size(); ++index) {
            const auto& item = source.items[index];
            auto* value = item.node == nullptr ? nullptr : Project(*item.node);
            auto separator = Token(item.separator);
            auto comment = Token(item.trailingComment);
            if (value == nullptr && separator.token == nullptr && comment.token == nullptr) {
                continue;
            }
            auto projected = item;
            projected.node = value == nullptr ? New() : value;
            projected.separator = separator;
            projected.trailingComment = comment;
            node->items[itemCount++] = projected;
        }
        node->items = node->items.first(itemCount);
        node->leadingTrailingComment = Token(source.leadingTrailingComment);
        const bool completeDelimiters = source.kind == FormatBreakNodeKind::StatementSequence ||
            (openSelected && (source.kind == FormatBreakNodeKind::PrefixList || closeSelected));
        if (completeDelimiters) {
            node->children = delimiters;
            if (
                node->items.size() != source.items.size() ||
                !closeSelected ||
                (delimiters.size() > 1 && delimiters[1]->token.contextOnly)
            ) {
                node->blankLineBeforeClose = false;
            }
            model_.hasLayoutChoice = true;
            return node;
        }
        std::vector<FormatBreakNode*> children;
        if (openSelected) {
            children.push_back(delimiters.front());
        }
        if (auto* comment = TokenNode(node->leadingTrailingComment, source.rawDepth + 1)) {
            children.push_back(comment);
        }
        for (const auto& item : node->items) {
            children.push_back(item.node);
            auto* separator = TokenNode(item.separator, source.rawDepth + 1);
            auto* comment = TokenNode(item.trailingComment, source.rawDepth + 1);
            if (separator != nullptr) {
                children.push_back(separator);
            }
            if (comment != nullptr) {
                children.push_back(comment);
            }
        }
        if (closeSelected) {
            children.push_back(delimiters.back());
        }
        for (auto*& child : children) {
            Shift(child, 1);
        }
        return Sequence(children, source.rawDepth);
    }

    bool Complete(const FormatBreakNode& node) const {
        if (node.hasIndependentBodyItems) {
            return false;
        }
        if (node.kind == FormatBreakNodeKind::Token) {
            return node.token.token == nullptr ||
                node.token.token->node == nullptr ||
                node.token.token->node->text.empty() ||
                selected_.Contains(node.token.token->node);
        }
        for (const auto* child : node.children) {
            if (!Complete(*child)) {
                return false;
            }
        }
        for (const auto* operand : node.operands) {
            if (!Complete(*operand)) {
                return false;
            }
        }
        for (const auto& item : node.items) {
            if (item.node != nullptr && !Complete(*item.node)) {
                return false;
            }
            if (item.separator.token != nullptr && !selected_.Contains(item.separator.token->node)) {
                return false;
            }
            if (item.trailingComment.token != nullptr && !selected_.Contains(item.trailingComment.token->node)) {
                return false;
            }
        }
        return true;
    }

    bool TernaryMiddleComplete(const FormatBreakNode& node) const {
        for (const auto& op : node.operators) {
            if (op.token != nullptr && !selected_.Contains(op.token->node)) {
                return false;
            }
        }
        for (size_t index = 1; index + 1 < node.operands.size(); ++index) {
            if (!Complete(*node.operands[index])) {
                return false;
            }
        }
        for (const auto& comments : node.commentsBeforeOperators) {
            for (const auto& comment : comments) {
                if (comment.token != nullptr && !selected_.Contains(comment.token->node)) {
                    return false;
                }
            }
        }
        return true;
    }

    void ExtractLeadingTrivia(
        FormatBreakNode*& pointer, const PrintToken& op, bool before, std::vector<FormatBreakNode*>& moved
    ) {
        OwnToken(pointer);
        auto& node = *pointer;
        if (node.kind == FormatBreakNodeKind::Token && node.token.token != nullptr && !node.token.contextOnly) {
            const auto& token = *node.token.token;
            if (token.node == op.node) {
                node.token.contextOnly = true;
            } else if (IsCommentToken(token.kind) && (token.sourceIndex < op.sourceIndex) == before) {
                moved.push_back(TokenNode(node.token, node.rawDepth));
                node.token.contextOnly = true;
            }
        }
        for (auto*& child : node.children) {
            ExtractLeadingTrivia(child, op, before, moved);
        }
    }

    FormatBreakNode* Chain(const FormatBreakNode& source) {
        auto* node = Copy(source);
        std::vector<FormatBreakNode*> operands;
        std::vector<FormatBreakToken> operators;
        std::vector<std::span<const FormatBreakToken>> commentsBeforeOperators;
        std::vector<FormatBuilderStep> builderSteps;
        for (size_t index = 0; index < source.operands.size(); ++index) {
            auto* operand = Project(*source.operands[index]);
            auto op = index < source.operators.size() ? Token(source.operators[index]) : FormatBreakToken{};
            const bool implicitOperator = index < source.operators.size() && source.operators[index].token == nullptr;
            if (operand == nullptr && op.token == nullptr && !implicitOperator && operators.empty()) {
                continue;
            }
            operands.push_back(operand == nullptr ? New() : operand);
            if (index < source.operators.size()) {
                operators.push_back(op);
                if (!source.builderSteps.empty()) {
                    builderSteps.push_back(source.builderSteps[index]);
                }
                std::vector<FormatBreakToken> comments;
                if (index < source.commentsBeforeOperators.size()) {
                    for (const auto& comment : source.commentsBeforeOperators[index]) {
                        if (auto selected = Token(comment); selected.token != nullptr) {
                            comments.push_back(selected);
                        }
                    }
                }
                if (!comments.empty()) {
                    // Missing suffix entries and empty comment vectors are equivalent.
                    commentsBeforeOperators.resize(operators.size());
                    commentsBeforeOperators.back() = model_.tokens.Append(comments);
                }
            }
        }
        if (operands.empty()) {
            return nullptr;
        }
        while (
            !operators.empty() &&
            operators.back().token == nullptr &&
            operands.back()->kind == FormatBreakNodeKind::Sequence &&
            operands.back()->children.empty()
        ) {
            operands.pop_back();
            operators.pop_back();
        }
        while (
            source.chainKind != FormatBreakChainKind::Ternary &&
            !operators.empty() &&
            operands.size() > 1 &&
            !FormatBreakHasCode(*operands.back())
        ) {
            const auto op = operators.back();
            auto* tail = operands.back();
            operands.pop_back();
            operators.pop_back();
            std::vector<FormatBreakNode*> suffix{operands.back()};
            if (auto* token = TokenNode(op, source.rawDepth + 1)) {
                suffix.push_back(token);
            }
            suffix.push_back(tail);
            operands.back() = Sequence(suffix, source.rawDepth + 1);
        }
        if (context_.leadingSeparator && (
            source.chainKind == FormatBreakChainKind::AfterOperator ||
            source.chainKind == FormatBreakChainKind::AssignmentTargets
        )) {
            for (size_t index = 0; index < operators.size(); ++index) {
                auto& op = operators[index];
                if (op.token == nullptr || op.token->node != context_.leadingSeparator->token) {
                    continue;
                }
                std::vector<FormatBreakNode*> before, after;
                ExtractLeadingTrivia(operands[index], *op.token, false, after);
                ExtractLeadingTrivia(operands[index + 1], *op.token, true, before);
                before.insert(before.begin(), operands[index]);
                operands[index] = Sequence(before, source.rawDepth + 1);
                after.push_back(operands[index + 1]);
                operands[index + 1] = Sequence(after, source.rawDepth + 1);
                op.contextOnly = false;
            }
        }
        if (operators.empty() && source.chainKind != FormatBreakChainKind::CallApplication) {
            for (auto*& operand : operands) {
                Shift(operand, 1);
            }
            return Sequence(operands, source.rawDepth);
        }
        for (size_t index = 1; index < operands.size(); ++index) {
            auto* child = operands[index];
            while (child->kind == FormatBreakNodeKind::Sequence && child->children.size() == 1) {
                child = child->children.front();
            }
            if (
                child->kind != FormatBreakNodeKind::Chain ||
                child->chainKind != source.chainKind ||
                child->chainStartsWithOperator ||
                index > operators.size() ||
                child->operators.empty() ||
                source.chainKind != FormatBreakChainKind::StreamBeforeOperator
            ) {
                continue;
            }
            const auto kind = FormatBreakTokenSyntaxKind(operators[index - 1]);
            if (!std::all_of(child->operators.begin(), child->operators.end(), [&](const auto& op) {
                return FormatBreakTokenSyntaxKind(op) == kind;
            })) {
                continue;
            }
            for (auto*& operand : child->operands) {
                Shift(operand, child->rawDepth - source.rawDepth);
            }
            operands[index] = child->operands.front();
            operands.insert(operands.begin() + index + 1, child->operands.begin() + 1, child->operands.end());
            operators.insert(operators.begin() + index, child->operators.begin(), child->operators.end());
            if (commentsBeforeOperators.size() < operators.size() - child->operators.size()) {
                commentsBeforeOperators.resize(operators.size() - child->operators.size());
            }
            std::vector<std::span<const FormatBreakToken>> comments(child->operators.size());
            for (size_t j = 0; j < std::min(comments.size(), child->commentsBeforeOperators.size()); ++j) {
                comments[j] = child->commentsBeforeOperators[j];
            }
            commentsBeforeOperators.insert(commentsBeforeOperators.begin() + index, comments.begin(), comments.end());
            node->forceSplit |= child->forceSplit;
        }
        if (source.chainKind == FormatBreakChainKind::StreamBeforeOperator) {
            node->chainStartsWithOperator = !FormatBreakHasCode(*operands.front());
            if (node->chainStartsWithOperator) {
                // A mandatory boundary may consume the receiver. Its remaining trivia precedes the first operator.
                std::vector<FormatBreakNode*> comments;
                const auto* first = operators.empty() ? nullptr : operators.front().token;
                if (first != nullptr) {
                    ExtractLeadingTrivia(operands.front(), *first, true, comments);
                    ExtractLeadingTrivia(operands.front(), *first, false, comments);
                    if (commentsBeforeOperators.empty()) {
                        commentsBeforeOperators.resize(operators.size());
                    }
                    std::vector<FormatBreakToken>
                        leadingComments(commentsBeforeOperators.front().begin(), commentsBeforeOperators.front().end());
                    for (const auto* comment : comments) {
                        leadingComments.push_back(comment->token);
                    }
                    std::stable_sort(
                        leadingComments.begin(), leadingComments.end(), [](const auto& left, const auto& right) {
                            return left.token->sourceIndex < right.token->sourceIndex;
                        }
                    );
                    commentsBeforeOperators.front() = model_.tokens.Append(leadingComments);
                }
            }
            node->forceSplit |= context_.forceSplitStreamChain && !node->chainStartsWithOperator && &source == root_;
        }
        if (
            (source.chainCompactRequiresFitOnOneLine && !Complete(source)) ||
            (source.chainKind == FormatBreakChainKind::Ternary && !TernaryMiddleComplete(source))
        ) {
            node->forceSplit = true;
        }
        node->operands = Store(operands);
        node->operators = model_.tokens.Append(operators);
        node->commentsBeforeOperators = model_.commentLists.Append(commentsBeforeOperators);
        node->builderSteps =
            model_.builderSteps.Append(std::span(builderSteps).first(std::min(builderSteps.size(), operators.size())));
        model_.hasLayoutChoice = true;
        return node;
    }
};

}  // namespace

FormatBreakModel ProjectFormatLayout(
    const FormatBreakModel& complete,
    std::span<const PrintToken> tokens,
    const FormatLayoutRegionContext& context,
    FormatBreakWorkspace* workspace,
    std::pmr::memory_resource* resource
) {
    return Projection(tokens, context, workspace, resource).Build(complete);
}
