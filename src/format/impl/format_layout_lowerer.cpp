#include "format/impl/format_layout_lowerer.h"

#include <algorithm>
#include <utility>

#include "format/impl/format_break_model_inline_helpers.h"
#include "format/impl/format_break_solution.h"
#include "format/impl/format_config.h"
#include "format/impl/format_delimiter_stack.h"
#include "format/impl/format_layout_tree.h"
#include "format/impl/format_layout_writer.h"
#include "format/impl/format_list_continuation.h"
#include "format/impl/format_chain_continuation.h"

namespace {

class LayoutLowerer {
public:
    LayoutLowerer(const FormatterConfig& config, FormatLayoutWriter& output, FormatLayoutTree& tree) :
        config_(config), output_(output), tree_(tree) {}

    void Lower(const FormatBreakNode& root, const FormatBreakSolution& solution, int baseIndent) {
        RecordSplitLists(root, solution);
        LowerBreakNode(root, solution, baseIndent);
    }

private:
    const FormatterConfig& config_;
    FormatLayoutWriter& output_;
    FormatLayoutTree& tree_;
    bool suppressNextBreakTokenSpace_ = false;

    void NewLineWithIndent(int indent) { output_.BreakLine(indent, false); }
    void BreakListLine(int indent, bool blankLine) { output_.BreakLine(indent, blankLine); }
    void Write(std::string_view text) { output_.Write(text); }
    void Space() { output_.Space(); }

    void WriteBreakTokenText(
        const FormatBreakToken& token, std::string_view text, std::optional<int> continuationBaseIndent = std::nullopt
    ) {
        const bool suppressSpace = suppressNextBreakTokenSpace_;
        suppressNextBreakTokenSpace_ = false;
        if (token.contextOnly) {
            return;
        }
        const PrintToken& printToken = FormatBreakTokenValue(token);
        if (
            continuationBaseIndent &&
            printToken.kind == PrintTokenKind::Known &&
            printToken.syntaxKind == SyntaxNodeKind::LeftBrace
        ) {
            tree_.RecordBlockIndent(
                printToken.node, std::max(0, *continuationBaseIndent - (printToken.inMacroValue ? 1 : 0))
            );
        }
        output_.WriteToken(token, text, continuationBaseIndent, suppressSpace);
    }

    FormatBreakChoice ChoiceFor(const FormatBreakSolution& solution, int nodeId) const {
        if (nodeId < 0 || static_cast<size_t>(nodeId) >= solution.choices.size()) {
            return FormatBreakChoice::Compact;
        }
        return solution.choices[static_cast<size_t>(nodeId)];
    }

    static bool CommaWasRemoved(const FormatBreakSolution& solution, const FormatBreakNode& node, size_t index) {
        return FormatBreakHasSingleLineTrailingComma(node, index) && std::binary_search(
            solution.omittedTrailingCommaNodes.begin(), solution.omittedTrailingCommaNodes.end(), node.id
        );
    }

    static bool IsAttachedChainOperator(const FormatBreakSolution& solution, const FormatBreakToken& op) {
        const std::uint32_t sourceIndex = FormatBreakTokenValue(op).sourceIndex;
        return std::binary_search(
            solution.attachedChainOperators.begin(), solution.attachedChainOperators.end(), sourceIndex
        );
    }

    static bool IsSplitChoice(FormatBreakChoice choice) {
        return choice == FormatBreakChoice::Split ||
            choice == FormatBreakChoice::SplitPacked ||
            choice == FormatBreakChoice::BodyHeaderSplitAtParentIndent ||
            choice == FormatBreakChoice::BodyHeaderDetachedBody ||
            choice == FormatBreakChoice::SplitAttachedOpen ||
            choice == FormatBreakChoice::SplitDelimiterStack ||
            choice == FormatBreakChoice::SplitDelimiterStackDetachedLeaf;
    }

    static bool IsBodyHeaderSplitChoice(FormatBreakChoice choice) {
        return choice == FormatBreakChoice::Split ||
            choice == FormatBreakChoice::BodyHeaderSplitAtParentIndent ||
            choice == FormatBreakChoice::BodyHeaderDetachedBody;
    }

    void WriteBreakToken(const FormatBreakToken& token, std::optional<int> continuationBaseIndent = std::nullopt) {
        WriteBreakTokenText(token, FormatTokenText(FormatBreakTokenValue(token)), continuationBaseIndent);
    }

    void LowerBreakNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        output_.EnterNode(node);
        struct LeaveScope {
            FormatLayoutWriter& sink;

            ~LeaveScope() { sink.LeaveNode(); }
        } scope{output_};
        if (
            node.id >= 0 &&
            static_cast<size_t>(node.id) < solution.indentLevels.size() &&
            solution.indentLevels[static_cast<size_t>(node.id)] >= 0
        ) {
            baseIndent = solution.indentLevels[static_cast<size_t>(node.id)];
        }
        const FormatOutputState state = output_.State();
        if (state.atLineStart && state.pendingIndentLevel) {
            baseIndent = std::max(baseIndent, *state.pendingIndentLevel);
        }
        switch (node.kind) {
            case FormatBreakNodeKind::Token:
                WriteBreakToken(node.token, baseIndent);
                return;
            case FormatBreakNodeKind::Sequence:
                for (const FormatBreakNode* child : node.children) {
                    LowerBreakNode(*child, solution, baseIndent);
                }
                return;
            case FormatBreakNodeKind::Delimited:
                LowerDelimitedNode(node, solution, baseIndent);
                return;
            case FormatBreakNodeKind::PrefixList:
                LowerPrefixListNode(node, solution, baseIndent);
                return;
            case FormatBreakNodeKind::StatementSequence:
                LowerStatementSequenceNode(node, solution, baseIndent);
                return;
            case FormatBreakNodeKind::FunctionSignature:
                LowerFunctionSignatureNode(node, solution, baseIndent);
                return;
            case FormatBreakNodeKind::BodyHeader:
                LowerBodyHeaderNode(node, solution, baseIndent);
                return;
            case FormatBreakNodeKind::Chain:
                LowerChainNode(node, solution, baseIndent);
                return;
            case FormatBreakNodeKind::AdjacentStrings:
                LowerAdjacentStringsNode(node, solution, baseIndent);
                return;
        }
    }

    bool IsDirectSplitDelimitedItem(const FormatBreakNode& node, const FormatBreakSolution& solution) const {
        return node.kind == FormatBreakNodeKind::Delimited && IsSplitChoice(ChoiceFor(solution, node.id));
    }

    bool ShouldCombineSplitDelimitedItemBoundary(
        const FormatBreakNode& node, const FormatBreakSolution& solution, size_t index
    ) const {
        if (index + 1 >= node.items.size()) {
            return false;
        }
        const FormatBreakListItem& item = node.items[index];
        const FormatBreakListItem& nextItem = node.items[index + 1];
        return item.node != nullptr &&
            nextItem.node != nullptr &&
            FormatBreakTokenKind(item.separator) == PrintTokenKind::Known &&
            FormatBreakTokenSyntaxKind(item.separator) == SyntaxNodeKind::Comma &&
            IsDirectSplitDelimitedItem(*item.node, solution) &&
            IsDirectSplitDelimitedItem(*nextItem.node, solution) &&
            !FormatBreakHasTrailingComment(node, index) &&
            !HasBlankLineBeforeItem(node, index + 1);
    }

    struct DelimiterStackRun {
        size_t begin = 0;
        size_t end = 0;
        int indentLevel = 0;
    };

    void LowerDelimiterStackNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const std::optional<FormatDelimiterStack> stack =
            CollectFormatDelimiterStack(node, FormatDelimiterStackPolicy::Emission);
        if (!stack) {
            return;
        }
        int currentLineIndent = baseIndent;
        int nextOpenIndent = baseIndent + 1;
        std::vector<DelimiterStackRun> delimiterRuns;
        delimiterRuns.reserve(stack->delimiters.size());
        for (size_t index = 0; index < stack->delimiters.size(); ++index) {
            const FormatBreakNode* delimiter = stack->delimiters[index];
            const FormatBreakToken& open = delimiter->children.front()->token;
            if (ChoiceFor(solution, delimiter->children.front()->id) == FormatBreakChoice::SplitDelimiterStackRun) {
                currentLineIndent = nextOpenIndent;
                NewLineWithIndent(currentLineIndent);
                ++nextOpenIndent;
            }
            if (delimiterRuns.empty() || delimiterRuns.back().indentLevel != currentLineIndent) {
                delimiterRuns
                    .push_back(DelimiterStackRun{.begin = index, .end = index, .indentLevel = currentLineIndent});
            }
            delimiterRuns.back().end = index + 1;
            WriteBreakToken(open);
        }
        const bool detachLeaf = ChoiceFor(solution, node.id) == FormatBreakChoice::SplitDelimiterStackDetachedLeaf;
        if (detachLeaf && output_.State().lineHasText) {
            NewLineWithIndent(nextOpenIndent);
        }
        LowerBreakNode(*stack->leaf, solution, nextOpenIndent);
        for (size_t runIndex = delimiterRuns.size(); runIndex-- > 0;) {
            const DelimiterStackRun& run = delimiterRuns[runIndex];
            const bool firstClosingRun = runIndex + 1 == delimiterRuns.size();
            if (output_.State().lineHasText && (detachLeaf || !firstClosingRun)) {
                NewLineWithIndent(run.indentLevel);
            }
            for (size_t index = run.end; index-- > run.begin;) {
                WriteBreakToken(stack->delimiters[index]->children.back()->token);
            }
        }
    }

    static bool HasBlankLineBeforeItem(const FormatBreakNode& node, size_t index) {
        return index < node.items.size() && node.items[index].blankLineBefore;
    }

    void LowerDelimitedNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        if (
            choice == FormatBreakChoice::SplitDelimiterStack ||
            choice == FormatBreakChoice::SplitDelimiterStackDetachedLeaf
        ) {
            LowerDelimiterStackNode(node, solution, baseIndent);
            return;
        }
        if (!IsSplitChoice(choice) || node.items.empty()) {
            LowerBreakNode(*node.children[0], solution, baseIndent);
            if (FormatBreakHasLeadingTrailingComment(node)) {
                WriteBreakToken(node.leadingTrailingComment);
            }
            for (size_t index = 0; index < node.items.size(); ++index) {
                const FormatBreakListItem& item = node.items[index];
                if (node.suppressCompactDelimiterPadding && index == 0) {
                    suppressNextBreakTokenSpace_ = true;
                }
                LowerBreakNode(*item.node, solution, baseIndent);
                if (
                    FormatBreakTokenKind(item.separator) == PrintTokenKind::Known && (
                        choice == FormatBreakChoice::CompactWithTrailingComma ||
                        !FormatBreakHasSingleLineTrailingComma(node, index)
                    ) &&
                    !CommaWasRemoved(solution, node, index)
                ) {
                    WriteBreakToken(item.separator);
                }
                if (FormatBreakHasTrailingComment(node, index)) {
                    WriteBreakToken(item.trailingComment);
                }
            }
            if (node.suppressCompactDelimiterPadding) {
                suppressNextBreakTokenSpace_ = true;
            }
            if (
                !node.items.empty() &&
                (choice == FormatBreakChoice::Compact || CommaWasRemoved(solution, node, node.items.size() - 1)) &&
                FormatBreakHasSingleLineTrailingComma(node, node.items.size() - 1)
            ) {
                WriteBreakToken(FormatBreakSingleLineCloseToken(node));
            } else {
                LowerBreakNode(*node.children[1], solution, baseIndent);
            }
            return;
        }

        LowerBreakNode(*node.children[0], solution, baseIndent);
        if (FormatBreakHasLeadingTrailingComment(node)) {
            WriteBreakToken(node.leadingTrailingComment);
        }
        const bool closesInContext = node.children.size() > 1 &&
            node.children[1]->kind == FormatBreakNodeKind::Token &&
            node.children[1]->token.contextOnly;
        BreakListLine(baseIndent + 1, HasBlankLineBeforeItem(node, 0));
        for (size_t index = 0; index < node.items.size(); ++index) {
            const FormatBreakListItem& item = node.items[index];
            LowerBreakNode(*item.node, solution, baseIndent + 1);
            if (
                FormatBreakTokenKind(item.separator) == PrintTokenKind::Known && !CommaWasRemoved(solution, node, index)
            ) {
                WriteBreakToken(item.separator);
            }
            if (FormatBreakHasTrailingComment(node, index)) {
                WriteBreakToken(item.trailingComment);
            }
            if (ShouldCombineSplitDelimitedItemBoundary(node, solution, index)) {
                Space();
            } else if (choice == FormatBreakChoice::SplitPacked && index + 1 < node.items.size()) {
                continue;
            } else if (closesInContext && index + 1 == node.items.size()) {
                continue;
            } else {
                const bool hasNextItem = index + 1 < node.items.size();
                if (hasNextItem) {
                    BreakListLine(baseIndent + 1, HasBlankLineBeforeItem(node, index + 1));
                } else {
                    BreakListLine(baseIndent, node.blankLineBeforeClose);
                }
            }
        }
        LowerBreakNode(*node.children[1], solution, baseIndent);
    }

    void LowerPrefixListNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        if (!IsSplitChoice(choice)) {
            LowerBreakNode(*node.children[0], solution, baseIndent);
            if (FormatBreakHasLeadingTrailingComment(node)) {
                WriteBreakToken(node.leadingTrailingComment);
            }
            for (size_t index = 0; index < node.items.size(); ++index) {
                const FormatBreakListItem& item = node.items[index];
                LowerBreakNode(*item.node, solution, baseIndent);
                if (FormatBreakTokenKind(item.separator) == PrintTokenKind::Known) {
                    WriteBreakToken(item.separator);
                }
                if (FormatBreakHasTrailingComment(node, index)) {
                    WriteBreakToken(item.trailingComment);
                }
            }
            return;
        }

        const bool continued = node.children[0]->token.contextOnly;
        const int itemIndent = baseIndent + (continued ? 0 : 1);
        if (node.prefixListLeadingSeparators && !continued) {
            BreakListLine(itemIndent, false);
        }
        LowerBreakNode(*node.children[0], solution, baseIndent);
        if (FormatBreakHasLeadingTrailingComment(node)) {
            WriteBreakToken(node.leadingTrailingComment);
        }
        if (!node.prefixListLeadingSeparators || FormatBreakHasLeadingTrailingComment(node)) {
            BreakListLine(itemIndent, HasBlankLineBeforeItem(node, 0));
        }
        for (size_t index = 0; index < node.items.size(); ++index) {
            const FormatBreakListItem& item = node.items[index];
            LowerBreakNode(*item.node, solution, itemIndent);
            if (
                FormatBreakTokenKind(item.separator) == PrintTokenKind::Known && !CommaWasRemoved(solution, node, index)
            ) {
                WriteBreakToken(item.separator);
            }
            if (FormatBreakHasTrailingComment(node, index)) {
                WriteBreakToken(item.trailingComment);
            }
            if (choice != FormatBreakChoice::SplitPacked && index + 1 < node.items.size()) {
                BreakListLine(itemIndent, HasBlankLineBeforeItem(node, index + 1));
            }
        }
    }

    void LowerStatementSequenceNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        for (size_t index = 0; index < node.items.size(); ++index) {
            const FormatBreakListItem& item = node.items[index];
            if (choice == FormatBreakChoice::Split && index > 0) {
                BreakListLine(baseIndent, HasBlankLineBeforeItem(node, index));
            }
            LowerBreakNode(*item.node, solution, baseIndent);
            if (FormatBreakTokenKind(item.separator) == PrintTokenKind::Known) {
                WriteBreakToken(item.separator);
            }
            if (FormatBreakHasTrailingComment(node, index)) {
                WriteBreakToken(item.trailingComment);
            }
        }
    }

    void LowerDelimitedNodeAfterAttachedOpen(
        const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent
    ) {
        LowerBreakNode(*node.children[0], solution, baseIndent);
        if (FormatBreakHasLeadingTrailingComment(node)) {
            WriteBreakToken(node.leadingTrailingComment);
        }
        const bool closesInContext = node.children.size() > 1 &&
            node.children[1]->kind == FormatBreakNodeKind::Token &&
            node.children[1]->token.contextOnly;
        BreakListLine(baseIndent + 1, HasBlankLineBeforeItem(node, 0));
        for (size_t index = 0; index < node.items.size(); ++index) {
            const FormatBreakListItem& item = node.items[index];
            LowerBreakNode(*item.node, solution, baseIndent + 1);
            if (
                FormatBreakTokenKind(item.separator) == PrintTokenKind::Known && !CommaWasRemoved(solution, node, index)
            ) {
                WriteBreakToken(item.separator);
            }
            if (FormatBreakHasTrailingComment(node, index)) {
                WriteBreakToken(item.trailingComment);
            }
            if (ShouldCombineSplitDelimitedItemBoundary(node, solution, index)) {
                Space();
            } else if (closesInContext && index + 1 == node.items.size()) {
                continue;
            } else {
                const bool hasNextItem = index + 1 < node.items.size();
                BreakListLine(
                    hasNextItem ? baseIndent + 1 : baseIndent,
                    hasNextItem ? HasBlankLineBeforeItem(node, index + 1) : node.blankLineBeforeClose
                );
            }
        }
        LowerBreakNode(*node.children[1], solution, baseIndent);
    }

    void LowerFunctionSignatureNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        if (choice != FormatBreakChoice::Split || node.children.size() < 2) {
            for (const FormatBreakNode* child : node.children) {
                LowerBreakNode(*child, solution, baseIndent);
            }
            return;
        }
        LowerBreakNode(*node.children[0], solution, baseIndent);
        NewLineWithIndent(baseIndent + 1);
        LowerBreakNode(*node.children[1], solution, baseIndent + 1);
        if (node.children.size() > 2) {
            if (node.functionSignatureHasBody) {
                NewLineWithIndent(baseIndent);
                LowerBreakNode(*node.children[2], solution, baseIndent);
            } else {
                LowerBreakNode(*node.children[2], solution, baseIndent + 1);
            }
        }
    }

    void LowerBodyHeaderNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        if (node.bodyHeaderRequiresDetachedBody && node.children.size() >= 2) {
            LowerBreakNode(*node.children[0], solution, baseIndent);
            NewLineWithIndent(baseIndent);
            LowerBreakNode(*node.children[1], solution, baseIndent);
            return;
        }
        if (!IsBodyHeaderSplitChoice(choice) || node.children.size() < 2) {
            for (const FormatBreakNode* child : node.children) {
                LowerBreakNode(*child, solution, baseIndent);
            }
            return;
        }
        LowerBreakNode(*node.children[0], solution, baseIndent);
        const int bodyIndent = node.continuedBodyHeaderOwnerIndent.value_or(
            choice == FormatBreakChoice::BodyHeaderSplitAtParentIndent ? std::max(0, baseIndent - 1) : baseIndent
        );
        if (
            choice == FormatBreakChoice::BodyHeaderSplitAtParentIndent ||
            choice == FormatBreakChoice::BodyHeaderDetachedBody
        ) {
            NewLineWithIndent(bodyIndent);
        }
        LowerBreakNode(*node.children[1], solution, bodyIndent);
    }

    void LowerCommentsBeforeChainOperator(const FormatBreakNode& node, size_t index) {
        if (index >= node.commentsBeforeOperators.size()) {
            return;
        }
        for (const FormatBreakToken& comment : node.commentsBeforeOperators[index]) {
            WriteBreakToken(comment);
        }
    }

    void LowerChainNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        if (choice == FormatBreakChoice::Compact) {
            for (size_t index = 0; index < node.operands.size(); ++index) {
                LowerBreakNode(*node.operands[index], solution, baseIndent);
                if (index < node.operators.size()) {
                    LowerCommentsBeforeChainOperator(node, index);
                    WriteBreakToken(node.operators[index]);
                }
            }
            return;
        }
        const int splitBaseIndent = node.requiredChainBreakBaseIndent.value_or(baseIndent);
        tree_.Chains().RecordSelection(node, splitBaseIndent);

        if (node.chainKind == FormatBreakChainKind::StreamBeforeOperator) {
            if (!node.chainStartsWithOperator) {
                LowerBreakNode(*node.operands.front(), solution, baseIndent);
            }
            if (node.chainStartsWithOperator && output_.State().atLineStart) {
                output_.SetPendingIndent(splitBaseIndent + 1);
            } else {
                NewLineWithIndent(splitBaseIndent + 1);
            }
            for (size_t index = 0; index < node.operators.size(); ++index) {
                LowerCommentsBeforeChainOperator(node, index);
                WriteBreakToken(node.operators[index]);
                LowerBreakNode(*node.operands[index + 1], solution, splitBaseIndent + 1);
                if (
                    choice == FormatBreakChoice::Split &&
                    index + 1 < node.operators.size() &&
                    !IsFormatBreakStreamConfigurationOperand(
                        *node.operands[index + 1], config_.streamShiftConfigurationMethods
                    ) &&
                    !IsAttachedChainOperator(solution, node.operators[index + 1])
                ) {
                    NewLineWithIndent(splitBaseIndent + 1);
                }
            }
            return;
        }

        if (node.chainKind == FormatBreakChainKind::CallApplication) {
            LowerBreakNode(*node.operands.front(), solution, baseIndent);
            if (choice == FormatBreakChoice::CallCompactTail) {
                NewLineWithIndent(splitBaseIndent + 1);
                for (size_t index = 1; index < node.operands.size(); ++index) {
                    LowerBreakNode(*node.operands[index], solution, splitBaseIndent + 1);
                }
                return;
            }
            for (size_t index = 1; index < node.operands.size(); ++index) {
                NewLineWithIndent(splitBaseIndent + 1);
                LowerBreakNode(*node.operands[index], solution, splitBaseIndent + 1);
            }
            return;
        }

        if (
            node.chainKind == FormatBreakChainKind::MemberBeforeOperator ||
            node.chainKind == FormatBreakChainKind::TernaryBeforeOperator
        ) {
            LowerBreakNode(*node.operands.front(), solution, baseIndent);
            if (choice == FormatBreakChoice::MemberCompactTail) {
                NewLineWithIndent(splitBaseIndent + 1);
                for (size_t index = 0; index < node.operators.size(); ++index) {
                    LowerCommentsBeforeChainOperator(node, index);
                    WriteBreakToken(node.operators[index]);
                    LowerBreakNode(*node.operands[index + 1], solution, splitBaseIndent + 1);
                }
                return;
            }
            for (size_t index = 0; index < node.operators.size(); ++index) {
                const auto step = FormatBreakMemberStep(node, index);
                if (step.breakBefore) {
                    NewLineWithIndent(splitBaseIndent + step.indent);
                }
                LowerCommentsBeforeChainOperator(node, index);
                WriteBreakToken(node.operators[index]);
                LowerBreakNode(*node.operands[index + 1], solution, splitBaseIndent + step.indent);
            }
            return;
        }

        if (node.chainKind == FormatBreakChainKind::Ternary && node.operators.size() > 2) {
            for (size_t index = 0; index < node.operands.size(); ++index) {
                LowerBreakNode(*node.operands[index], solution, index == 0 ? baseIndent : splitBaseIndent + 1);
                if (index < node.operators.size()) {
                    WriteBreakToken(node.operators[index]);
                    if (
                        FormatBreakTokenKind(node.operators[index]) == PrintTokenKind::Known &&
                        FormatBreakTokenSyntaxKind(node.operators[index]) == SyntaxNodeKind::Colon
                    ) {
                        NewLineWithIndent(splitBaseIndent + 1);
                    }
                }
            }
            return;
        }

        if (node.chainKind == FormatBreakChainKind::Ternary && node.operators.size() == 2) {
            const int continuationIndent = node.flatSplitIndent ? splitBaseIndent : splitBaseIndent + 1;
            const bool breakAfterQuestion =
                choice == FormatBreakChoice::TernaryBreakAfterQuestion || choice == FormatBreakChoice::Split;
            const bool breakAfterColon =
                choice == FormatBreakChoice::TernaryBreakAfterColon || choice == FormatBreakChoice::Split;
            for (size_t index = 0; index < node.operands.size(); ++index) {
                LowerBreakNode(*node.operands[index], solution, index == 0 ? baseIndent : continuationIndent);
                if (index < node.operators.size()) {
                    WriteBreakToken(node.operators[index]);
                    if ((index == 0 && breakAfterQuestion) || (index == 1 && breakAfterColon)) {
                        NewLineWithIndent(continuationIndent);
                    }
                }
            }
            return;
        }

        const int continuationIndent = node.flatSplitIndent ? splitBaseIndent : splitBaseIndent + 1;
        for (size_t index = 0; index < node.operands.size(); ++index) {
            LowerBreakNode(*node.operands[index], solution, index == 0 ? baseIndent : continuationIndent);
            if (index < node.operators.size()) {
                WriteBreakToken(node.operators[index]);
                if (IsAttachedChainOperator(solution, node.operators[index])) {
                    continue;
                }
                if (
                    index + 1 < node.operands.size() &&
                    node.operands[index + 1]->kind == FormatBreakNodeKind::Delimited &&
                    ChoiceFor(solution, node.operands[index + 1]->id) == FormatBreakChoice::SplitAttachedOpen
                ) {
                    const size_t attachedOperandIndex = index + 1;
                    LowerDelimitedNodeAfterAttachedOpen(
                        *node.operands[attachedOperandIndex], solution, continuationIndent
                    );
                    if (attachedOperandIndex < node.operators.size()) {
                        WriteBreakToken(node.operators[attachedOperandIndex]);
                        NewLineWithIndent(continuationIndent);
                    }
                    ++index;
                    continue;
                }
                NewLineWithIndent(continuationIndent);
            }
        }
    }

    void LowerAdjacentStringsNode(const FormatBreakNode& node, const FormatBreakSolution& solution, int baseIndent) {
        const FormatBreakChoice choice = ChoiceFor(solution, node.id);
        const int continuationIndent = node.flatSplitIndent ? baseIndent : baseIndent + 1;
        const bool hasCompactTexts = node.compactStringTexts.size() == node.operands.size() &&
            std::all_of(node.operands.begin(), node.operands.end(), [](const FormatBreakNode* operand) {
                return operand != nullptr && operand->kind == FormatBreakNodeKind::Token;
            });
        if (choice == FormatBreakChoice::Compact && hasCompactTexts) {
            for (size_t index = 0; index < node.operands.size(); ++index) {
                if (node.compactStringTexts[index].empty()) {
                    continue;
                }
                WriteBreakTokenText(node.operands[index]->token, node.compactStringTexts[index]);
            }
            return;
        }
        for (size_t index = 0; index < node.operands.size(); ++index) {
            if (choice == FormatBreakChoice::Split && index > 0 && !FormatBreakStringIsComment(node, index)) {
                if (FormatBreakStringNeedsNoJoinComment(node, index)) {
                    WriteBreakToken(FormatBreakStringNoJoinComment());
                }
                BreakListLine(continuationIndent, FormatBreakStringHasBlankLineBefore(node, index));
            }
            LowerBreakNode(*node.operands[index], solution, index == 0 ? baseIndent : continuationIndent);
        }
    }

    void RecordSplitLists(const FormatBreakNode& node, const FormatBreakSolution& solution) const {
        if (
            node.kind == FormatBreakNodeKind::Delimited &&
            node.children.size() > 1 &&
            node.children[1]->kind == FormatBreakNodeKind::Token &&
            node.children[1]->token.contextOnly &&
            IsSplitChoice(ChoiceFor(solution, node.id))
        ) {
            const FormatBreakToken& open = node.children.front()->token;
            if (open.token != nullptr && open.token->node != nullptr) {
                const int baseIndent = solution.indentLevels[static_cast<size_t>(node.id)];
                tree_.Lists().RecordSelection(open.token->node, baseIndent + 1, baseIndent);
            }
        }
        if (
            node.kind == FormatBreakNodeKind::PrefixList &&
            !node.children.empty() &&
            node.children.front()->kind == FormatBreakNodeKind::Token &&
            ChoiceFor(solution, node.id) == FormatBreakChoice::Split
        ) {
            const FormatBreakToken& prefix = node.children.front()->token;
            if (prefix.token != nullptr && prefix.token->node != nullptr && !prefix.contextOnly) {
                const int baseIndent = solution.indentLevels[static_cast<size_t>(node.id)];
                tree_.Lists().RecordSelection(prefix.token->node, baseIndent + 1, 0);
            }
        }
        for (const FormatBreakNode* child : node.children) {
            if (child) {
                RecordSplitLists(*child, solution);
            }
        }
        for (const FormatBreakListItem& item : node.items) {
            if (item.node) {
                RecordSplitLists(*item.node, solution);
            }
        }
        for (const FormatBreakNode* operand : node.operands) {
            if (operand) {
                RecordSplitLists(*operand, solution);
            }
        }
    }

};

}  // namespace

void LowerFormatLayout(
    const FormatterConfig& config,
    const FormatBreakModel& model,
    const FormatBreakSolution& solution,
    int baseIndent,
    FormatLayoutTree& tree,
    FormatLayoutWriter& output
) {
    if (model.root == nullptr) {
        return;
    }
    LayoutLowerer(config, output, tree).Lower(*model.root, solution, baseIndent);
}
