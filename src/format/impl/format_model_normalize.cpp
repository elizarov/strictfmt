#include "format/impl/format_model_normalize.h"
#include "format/impl/format_syntax_helpers.h"

#include <algorithm>
#include <optional>
#include <vector>
#include <utility>

namespace {

std::optional<SyntaxNodeKind> ConditionalGroupingKind(const SyntaxNode& node) {
    SyntaxNodeKind result = SyntaxNodeKind::Unknown;
    for (size_t index = 0; index < node.children.size(); ++index) {
        const SyntaxNode* child = node.children[index];
        if (
            child == nullptr ||
            IsConditionalPreprocessorHeaderChild(node, index) ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia) ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::EndifDirective)
        ) {
            continue;
        }
        std::optional<SyntaxNodeKind> kind = child->kind;
        if (SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalBranchSeparatorDirective)) {
            kind = ConditionalGroupingKind(*child);
        } else if (*kind != SyntaxNodeKind::PreprocGroupingOpen && *kind != SyntaxNodeKind::PreprocGroupingClose) {
            return std::nullopt;
        }
        if (!kind || (*kind != SyntaxNodeKind::Unknown && result != SyntaxNodeKind::Unknown && result != *kind)) {
            return std::nullopt;
        }
        if (*kind != SyntaxNodeKind::Unknown) {
            result = *kind;
        }
    }
    return result;
}

void NormalizeConditionalGrouping(SyntaxNode& node) {
    if (
        !SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalOpeningDirective) ||
        !SyntaxNodeHasClass(node, SyntaxNodeClass::SourceItemScope)
    ) {
        return;
    }
    // Whole-item guards around grouping-only guards are equivalent to the grammar's
    // dedicated grouping form. Preserve that role through arbitrary nested guards.
    const auto kind = ConditionalGroupingKind(node);
    if (kind && *kind != SyntaxNodeKind::Unknown) {
        node.kind = *kind;
    }
}

std::optional<size_t> PreviousNonTriviaChildIndex(const SyntaxChildList& children, size_t before) {
    while (before > 0) {
        --before;
        const SyntaxNode* child = children[before];
        if (child == nullptr || !SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::Trivia)) {
            return before;
        }
    }
    return std::nullopt;
}

std::optional<size_t> NextNonTriviaChildIndex(const SyntaxChildList& children, size_t after) {
    for (size_t index = after; index < children.size(); ++index) {
        const SyntaxNode* child = children[index];
        if (child == nullptr || !SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::Trivia)) {
            return index;
        }
    }
    return std::nullopt;
}

// Structural lookup uses effective classes because inline block comments print as lexical tokens while retaining
// their trivia class. Token-rewriting lookups above intentionally use only static kind classes to preserve position.
std::optional<size_t> PreviousStructuralChildIndex(const SyntaxChildList& children, size_t before) {
    while (before > 0) {
        --before;
        const SyntaxNode* child = children[before];
        if (child == nullptr || !SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia)) {
            return before;
        }
    }
    return std::nullopt;
}

std::optional<size_t> NextStructuralChildIndex(const SyntaxChildList& children, size_t after) {
    for (size_t index = after; index < children.size(); ++index) {
        const SyntaxNode* child = children[index];
        if (child == nullptr || !SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia)) {
            return index;
        }
    }
    return std::nullopt;
}

void MarkSingleLineTrailingComma(SyntaxNode& node) {
    if (
        node.kind != SyntaxNodeKind::InitializerList &&
        node.kind != SyntaxNodeKind::TemplateArgumentList &&
        node.kind != SyntaxNodeKind::TemplateParameterList
    ) {
        return;
    }
    const auto close = PreviousStructuralChildIndex(node.children, node.children.size());
    if (!close || node.children[*close] == nullptr || (
        node.children[*close]->kind != SyntaxNodeKind::RightBrace &&
        node.children[*close]->kind != SyntaxNodeKind::Greater
    )) {
        return;
    }
    const auto comma = PreviousStructuralChildIndex(node.children, *close);
    if (comma && node.children[*comma] != nullptr && node.children[*comma]->kind == SyntaxNodeKind::Comma) {
        node.children[*comma]->classes |= static_cast<std::uint64_t>(SyntaxNodeClass::SingleLineTrailingComma);
    }
}

bool IsEmptyStatementNode(const SyntaxNode& node) {
    if (node.kind == SyntaxNodeKind::Semicolon) {
        return true;
    }
    if (node.kind != SyntaxNodeKind::Tree) {
        return false;
    }
    const SyntaxNode* content = nullptr;
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr || SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::Trivia)) {
            continue;
        }
        if (content != nullptr) {
            return false;
        }
        content = child;
    }
    return content != nullptr && content->kind == SyntaxNodeKind::Semicolon;
}

const SyntaxNode* LastStructuralToken(const SyntaxNode& node) {
    const SyntaxNode* last = &node;
    while (!last->children.empty()) {
        const auto index = PreviousStructuralChildIndex(last->children, last->children.size());
        if (!index || last->children[*index] == nullptr) {
            return nullptr;
        }
        last = last->children[*index];
    }
    return last;
}

void NormalizeCommentedNullStatements(SyntaxNode& node) {
    if (!SyntaxNodeHasClass(node, SyntaxNodeClass::SourceItemScope)) {
        return;
    }
    for (size_t index = 2; index < node.children.size(); ++index) {
        SyntaxNode* comment = node.children[index];
        if (comment == nullptr || comment->kind != SyntaxNodeKind::TrailingComment) {
            continue;
        }
        size_t begin = index;
        while (begin > 0 && node.children[begin - 1] != nullptr && IsEmptyStatementNode(*node.children[begin - 1])) {
            --begin;
        }
        if (begin == index || begin == 0) {
            continue;
        }
        const SyntaxNode* previous = node.children[begin - 1];
        if (previous == nullptr || SyntaxNodeHasClass(*previous, SyntaxNodeClass::PreprocessorDirective)) {
            continue;
        }
        const SyntaxNode* last = LastStructuralToken(*previous);
        if (last == nullptr || (
            last->kind != SyntaxNodeKind::Semicolon &&
            last->kind != SyntaxNodeKind::LeftBrace &&
            last->kind != SyntaxNodeKind::RightBrace
        )) {
            continue;
        }
        if (
            last->kind == SyntaxNodeKind::RightBrace &&
            last->parent != nullptr &&
            last->parent->parent != nullptr &&
            IsDeclaredTypeBody(last->parent->kind, last->parent->parent->kind)
        ) {
            continue;
        }
        // The intervening null terminators disappear. Include the attached comment
        // in the preceding statement or opening brace's layout before choosing its line breaks.
        node.children.erase(
            node.children.begin() + static_cast<std::ptrdiff_t>(begin),
            node.children.begin() + static_cast<std::ptrdiff_t>(index)
        );
        index = begin;
    }
}

const SyntaxNode* StatementThroughAttributes(const SyntaxNode& node) {
    if (node.kind != SyntaxNodeKind::AttributedStatement) {
        return &node;
    }
    const std::optional<size_t> statementIndex = PreviousNonTriviaChildIndex(node.children, node.children.size());
    return statementIndex && node.children[*statementIndex] != nullptr
        ? StatementThroughAttributes(*node.children[*statementIndex])
        : nullptr;
}

bool IsBracedControlBody(const SyntaxNode& node) {
    const SyntaxNode* statement = StatementThroughAttributes(node);
    return statement != nullptr && statement->kind == SyntaxNodeKind::CompoundStatement;
}

bool IsIfControlBody(const SyntaxNode& node) {
    const SyntaxNode* statement = StatementThroughAttributes(node);
    return statement != nullptr && SyntaxNodeHasClass(*statement, SyntaxNodeClass::IfStatement);
}

bool IsBranchLikelihoodAttribute(const SyntaxNode& node) {
    if (node.kind != SyntaxNodeKind::Attribute) {
        return false;
    }
    const auto name = NextStructuralChildIndex(node.children, 0);
    return name &&
        !NextStructuralChildIndex(node.children, *name + 1) &&
        node.children[*name]->kind == SyntaxNodeKind::Identifier &&
        (node.children[*name]->text == "likely" || node.children[*name]->text == "unlikely");
}

SyntaxNode* ExtractBranchLikelihoodAttributes(FormatModel& model, SyntaxNode*& body) {
    if (body == nullptr || body->kind != SyntaxNodeKind::AttributedStatement) {
        return nullptr;
    }
    SyntaxNode* wrapper = nullptr;
    for (size_t index = 0; index < body->children.size();) {
        SyntaxNode* declaration = body->children[index];
        if (
            declaration == nullptr ||
            declaration->kind != SyntaxNodeKind::AttributeDeclaration ||
            std::none_of(declaration->children.begin(), declaration->children.end(), [](const SyntaxNode* child) {
                return child != nullptr && IsBranchLikelihoodAttribute(*child);
            })
        ) {
            ++index;
            continue;
        }
        if (wrapper == nullptr) {
            wrapper = MakeSyntaxNode(model, SyntaxNodeKind::AttributedStatement);
        }
        const bool hasOtherAttributes =
            std::any_of(declaration->children.begin(), declaration->children.end(), [](const SyntaxNode* child) {
                return child != nullptr &&
                    child->kind == SyntaxNodeKind::Attribute &&
                    !IsBranchLikelihoodAttribute(*child);
            });
        if (!hasOtherAttributes) {
            AppendSyntaxChild(*wrapper, declaration);
            body->children.erase(body->children.begin() + static_cast<std::ptrdiff_t>(index));
            continue;
        }
        for (size_t attributeIndex = 0; attributeIndex < declaration->children.size();) {
            SyntaxNode* attribute = declaration->children[attributeIndex];
            if (attribute == nullptr || !IsBranchLikelihoodAttribute(*attribute)) {
                ++attributeIndex;
                continue;
            }
            SyntaxNode* hint = MakeSyntaxNode(model, SyntaxNodeKind::AttributeDeclaration);
            for (std::string_view text : {"[[", "]]"}) {
                SyntaxNode* delimiter = MakeSyntaxNode(model, SyntaxNodeKind::LexicalToken);
                delimiter->text = text;
                AppendSyntaxChild(*hint, delimiter);
                if (text == "[[") {
                    AppendSyntaxChild(*hint, attribute);
                }
            }
            AppendSyntaxChild(*wrapper, hint);
            declaration->children.erase(declaration->children.begin() + static_cast<std::ptrdiff_t>(attributeIndex));
            auto comma = NextStructuralChildIndex(declaration->children, attributeIndex);
            if (!comma || declaration->children[*comma]->kind != SyntaxNodeKind::Comma) {
                comma = PreviousStructuralChildIndex(declaration->children, attributeIndex);
            }
            if (comma && declaration->children[*comma]->kind == SyntaxNodeKind::Comma) {
                declaration->children.erase(declaration->children.begin() + static_cast<std::ptrdiff_t>(*comma));
                attributeIndex -= *comma < attributeIndex;
            }
        }
        ++index;
    }
    if (wrapper != nullptr && body->children.size() == 1) {
        body = body->children.front();
    }
    return wrapper;
}

bool HasEscapingConditionalItems(const SyntaxNode& node);

bool ConditionalEndingHasFollowingItems(const SyntaxNode& node) {
    bool afterClose = false;
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr || SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia)) {
            continue;
        }
        if (
            child->kind == SyntaxNodeKind::BlockScopeClose ||
            child->kind == SyntaxNodeKind::StatementScopeClose ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalRhsPreprocessor)
        ) {
            afterClose = true;
            if (HasEscapingConditionalItems(*child)) {
                return true;
            }
        } else if (SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalBranchSeparatorDirective)) {
            if (ConditionalEndingHasFollowingItems(*child)) {
                return true;
            }
        } else if (afterClose && child->kind != SyntaxNodeKind::ControlContinuation) {
            return true;
        }
    }
    return false;
}

bool ConditionalHeaderIsExhaustive(const SyntaxNode& node) {
    if (
        SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalBlockHeader) &&
        !SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalPreprocessorTree)
    ) {
        return true;
    }
    bool hasHeader = false;
    const SyntaxNode* alternative = nullptr;
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr) {
            continue;
        }
        if (child->kind == SyntaxNodeKind::LeftBrace) {
            hasHeader = true;
        } else if (SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalBlockHeader)) {
            hasHeader |= ConditionalHeaderIsExhaustive(*child);
        } else if (child->kind == SyntaxNodeKind::PreprocElse || child->kind == SyntaxNodeKind::PreprocElif) {
            alternative = child;
        }
    }
    return hasHeader && (
        node.kind == SyntaxNodeKind::PreprocElse ||
        (alternative != nullptr && ConditionalHeaderIsExhaustive(*alternative))
    );
}

bool ConditionalEndingHasOptionalOpener(const SyntaxNode& node) {
    const SyntaxNode* body = node.parent;
    while (body != nullptr && body->kind != SyntaxNodeKind::CompoundStatement) {
        body = body->parent;
    }
    if (body == nullptr) {
        return false;
    }
    const auto first = NextStructuralChildIndex(body->children, 0);
    return first &&
        body->children[*first] != nullptr &&
        SyntaxNodeHasClass(*body->children[*first], SyntaxNodeClass::ConditionalBlockHeader) &&
        !ConditionalHeaderIsExhaustive(*body->children[*first]);
}

bool ConditionalHeaderHasLeadingItems(const SyntaxNode& node) {
    if (node.children.empty() || node.children.front() == nullptr) {
        return false;
    }
    for (size_t index = 0; index < node.children.size(); ++index) {
        const SyntaxNode* child = node.children[index];
        if (
            child == nullptr ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia) ||
            child->kind == SyntaxNodeKind::BlankLine ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::EndifDirective) ||
            SyntaxNodeHasClass(*child, SyntaxNodeClass::MacroDefinition) ||
            IsConditionalPreprocessorHeaderChild(node, index)
        ) {
            continue;
        }
        if (child->kind == SyntaxNodeKind::PreprocElse || child->kind == SyntaxNodeKind::PreprocElif || (
            SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalBlockHeader) &&
            (child->kind == SyntaxNodeKind::PreprocIf || child->kind == SyntaxNodeKind::PreprocIfdef)
        )) {
            if (ConditionalHeaderHasLeadingItems(*child)) {
                return true;
            }
        } else if (
            child->kind != SyntaxNodeKind::LeftBrace &&
            !SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalBlockHeader)
        ) {
            return true;
        }
    }
    return false;
}

bool StartsWithConditionalHeaderItems(const SyntaxNode& node) {
    const SyntaxNode* header = &node;
    if (node.kind == SyntaxNodeKind::CompoundStatement) {
        const auto first = NextStructuralChildIndex(node.children, 0);
        if (!first || node.children[*first] == nullptr) {
            return false;
        }
        header = node.children[*first];
    }
    return SyntaxNodeHasClass(*header, SyntaxNodeClass::ConditionalBlockHeader) &&
        (header->kind == SyntaxNodeKind::PreprocIf || header->kind == SyntaxNodeKind::PreprocIfdef) &&
        ConditionalHeaderHasLeadingItems(*header);
}

bool HasEscapingConditionalItems(const SyntaxNode& node) {
    if (SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalRhsPreprocessor)) {
        return ConditionalEndingHasFollowingItems(node);
    }
    if (node.kind == SyntaxNodeKind::PreprocBlockClose) {
        return ConditionalEndingHasFollowingItems(node) || ConditionalEndingHasOptionalOpener(node);
    }
    for (const SyntaxNode* child : node.children) {
        if (child != nullptr && StartsWithConditionalHeaderItems(*child)) {
            return true;
        }
    }
    const auto last = PreviousStructuralChildIndex(node.children, node.children.size());
    return last && node.children[*last] != nullptr && HasEscapingConditionalItems(*node.children[*last]);
}

bool ContainsConditionalElseTransition(const SyntaxNode& node) {
    if (node.kind == SyntaxNodeKind::ElseTransitionHeader) {
        return true;
    }
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr) {
            continue;
        }
        if (
            SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalPreprocessorTree) ||
            child->kind == SyntaxNodeKind::BlockScopeClose ||
            child->kind == SyntaxNodeKind::ElseTransitionHeader
        ) {
            if (ContainsConditionalElseTransition(*child)) {
                return true;
            }
        }
    }
    return false;
}

bool HasConditionalElseBinding(const SyntaxNode& node) {
    if (!SyntaxNodeHasClass(node, SyntaxNodeClass::IfStatement)) {
        return false;
    }
    bool conditionalConsequence = false;
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr) {
            continue;
        }
        if (child->kind == SyntaxNodeKind::CompoundStatement) {
            conditionalConsequence |= ContainsConditionalElseTransition(*child);
        } else if (child->kind == SyntaxNodeKind::ElseClause && conditionalConsequence) {
            return true;
        }
    }
    return false;
}

void WrapControlBody(FormatModel& model, SyntaxNode& node, size_t childIndex) {
    if (
        childIndex >= node.children.size() ||
        (node.children[childIndex] != nullptr && IsBracedControlBody(*node.children[childIndex]))
    ) {
        return;
    }
    if (node.children[childIndex] != nullptr && (
        HasEscapingConditionalItems(*node.children[childIndex]) || HasConditionalElseBinding(*node.children[childIndex])
    )) {
        model.parse.ok = false;
        if (model.parse.error.empty()) {
            model.parse.error = "cannot add braces across conditional scope boundaries";
        }
        return;
    }
    SyntaxNode* attributes = ExtractBranchLikelihoodAttributes(model, node.children[childIndex]);
    const bool emptyStatementBody =
        node.children[childIndex] != nullptr && IsEmptyStatementNode(*node.children[childIndex]);
    size_t firstBodyIndex = childIndex;
    while (
        firstBodyIndex > 0 &&
        node.children[firstBodyIndex - 1] != nullptr &&
        SyntaxNodeKindHasClass(node.children[firstBodyIndex - 1]->kind, SyntaxNodeClass::Comment)
    ) {
        --firstBodyIndex;
    }
    size_t lastBodyIndex = childIndex;
    while (
        lastBodyIndex + 1 < node.children.size() &&
        node.children[lastBodyIndex + 1] != nullptr &&
        node.children[lastBodyIndex + 1]->kind == SyntaxNodeKind::TrailingComment
    ) {
        ++lastBodyIndex;
    }

    SyntaxNode* compound = MakeSyntaxNode(model);
    compound->kind = SyntaxNodeKind::CompoundStatement;
    compound->parent = &node;
    compound->depth = node.depth + 1;
    compound->children.reserve(lastBodyIndex - firstBodyIndex + 3);
    AppendSyntaxChild(*compound, MakeSyntaxNode(model, SyntaxNodeKind::LeftBrace));
    for (size_t index = firstBodyIndex; index <= lastBodyIndex; ++index) {
        if (emptyStatementBody && index == childIndex) {
            continue;
        }
        AppendSyntaxChild(*compound, node.children[index]);
    }
    AppendSyntaxChild(*compound, MakeSyntaxNode(model, SyntaxNodeKind::RightBrace));

    node.children.erase(
        node.children.begin() + static_cast<std::ptrdiff_t>(firstBodyIndex),
        node.children.begin() + static_cast<std::ptrdiff_t>(lastBodyIndex + 1)
    );
    SyntaxNode* replacement = compound;
    if (attributes != nullptr) {
        AppendSyntaxChild(*attributes, compound);
        ReparentSyntaxNode(*attributes, &node);
        replacement = attributes;
    }
    node.children.insert(node.children.begin() + static_cast<std::ptrdiff_t>(firstBodyIndex), replacement);
}

std::optional<size_t> FindOnlyIfInBraceBlock(const SyntaxNode& node) {
    if (node.kind != SyntaxNodeKind::CompoundStatement) {
        return std::nullopt;
    }
    std::optional<size_t> ifIndex;
    for (size_t index = 0; index < node.children.size(); ++index) {
        const SyntaxNode* child = node.children[index];
        if (child == nullptr) {
            return std::nullopt;
        }
        if (
            child->kind == SyntaxNodeKind::LeftBrace ||
            child->kind == SyntaxNodeKind::RightBrace ||
            child->kind == SyntaxNodeKind::BlankLine
        ) {
            continue;
        }
        if (IsIfControlBody(*child) && !ifIndex && !HasEscapingConditionalItems(*child)) {
            ifIndex = index;
            continue;
        }
        return std::nullopt;
    }
    return ifIndex;
}

void NormalizeEmptyCompoundBlock(SyntaxNode& node) {
    if (!SyntaxNodeHasClass(node, SyntaxNodeClass::CompoundBlock)) {
        return;
    }
    for (const SyntaxNode* child : node.children) {
        if (
            child != nullptr &&
            child->kind != SyntaxNodeKind::LeftBrace &&
            child->kind != SyntaxNodeKind::RightBrace &&
            child->kind != SyntaxNodeKind::BlankLine &&
            !IsEmptyStatementNode(*child)
        ) {
            return;
        }
    }
    node.children.erase(
        std::remove_if(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
            return child != nullptr && (child->kind == SyntaxNodeKind::BlankLine || IsEmptyStatementNode(*child));
        }),
        node.children.end()
    );
}

void NormalizeElseClauseBody(FormatModel& model, SyntaxNode& node) {
    for (size_t index = 0; index < node.children.size(); ++index) {
        if (node.children[index] == nullptr || node.children[index]->kind != SyntaxNodeKind::KeywordElse) {
            continue;
        }
        const std::optional<size_t> bodyIndex = NextStructuralChildIndex(node.children, index + 1);
        if (!bodyIndex) {
            return;
        }
        if (node.children[*bodyIndex] != nullptr && IsIfControlBody(*node.children[*bodyIndex])) {
            return;
        }
        if (
            node.children[*bodyIndex] != nullptr && node.children[*bodyIndex]->kind == SyntaxNodeKind::CompoundStatement
        ) {
            std::optional<size_t> ifIndex = FindOnlyIfInBraceBlock(*node.children[*bodyIndex]);
            if (ifIndex) {
                node.children[*bodyIndex] = node.children[*bodyIndex]->children[*ifIndex];
                ReparentSyntaxNode(*node.children[*bodyIndex], &node);
                return;
            }
            return;
        }
        WrapControlBody(model, node, *bodyIndex);
        return;
    }
}

void NormalizeIfStatementBody(FormatModel& model, SyntaxNode& node) {
    size_t before = node.children.size();
    for (size_t index = 0; index < node.children.size(); ++index) {
        if (node.children[index] != nullptr && node.children[index]->kind == SyntaxNodeKind::ElseClause) {
            before = index;
            break;
        }
    }
    const std::optional<size_t> consequenceIndex = PreviousStructuralChildIndex(node.children, before);
    if (consequenceIndex) {
        WrapControlBody(model, node, *consequenceIndex);
    }
}

void NormalizeDoStatementBody(FormatModel& model, SyntaxNode& node) {
    for (size_t index = 0; index < node.children.size(); ++index) {
        if (node.children[index] == nullptr || node.children[index]->kind != SyntaxNodeKind::KeywordWhile) {
            continue;
        }
        const std::optional<size_t> bodyIndex = PreviousStructuralChildIndex(node.children, index);
        if (bodyIndex) {
            WrapControlBody(model, node, *bodyIndex);
        }
        return;
    }
}

void NormalizeLastControlBody(FormatModel& model, SyntaxNode& node) {
    const std::optional<size_t> bodyIndex = PreviousStructuralChildIndex(node.children, node.children.size());
    if (bodyIndex) {
        WrapControlBody(model, node, *bodyIndex);
    }
}

void NormalizeControlBodies(FormatModel& model, SyntaxNode& node) {
    // A selected header's body is shared after the enclosing conditional.
    if (SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalBlockHeader)) {
        return;
    }
    if (
        !SyntaxNodeHasClass(node, SyntaxNodeClass::ControlHeader) &&
        node.kind != SyntaxNodeKind::ElseClause &&
        node.kind != SyntaxNodeKind::DoStatement
    ) {
        return;
    }
    // A replacement or statement argument may leave its body open for tokens supplied at the use site.
    for (const SyntaxNode* parent = node.parent; parent != nullptr; parent = parent->parent) {
        if (
            SyntaxNodeHasClass(*parent, SyntaxNodeClass::MacroDefinition) ||
            parent->kind == SyntaxNodeKind::MacroUnterminatedControlStatement
        ) {
            return;
        }
    }
    switch (node.kind) {
        case SyntaxNodeKind::IfStatement:
            NormalizeIfStatementBody(model, node);
            return;
        case SyntaxNodeKind::ElseClause:
            NormalizeElseClauseBody(model, node);
            return;
        case SyntaxNodeKind::ForStatement:
        case SyntaxNodeKind::WhileStatement:
        case SyntaxNodeKind::SwitchStatement:
            NormalizeLastControlBody(model, node);
            return;
        case SyntaxNodeKind::DoStatement:
            NormalizeDoStatementBody(model, node);
            return;
        default:
            return;
    }
}

void NormalizeColonPrefixedListComments(SyntaxNode& node) {
    for (size_t initializerIndex = 0; initializerIndex < node.children.size(); ++initializerIndex) {
        SyntaxNode* initializerList = node.children[initializerIndex];
        if (initializerList == nullptr || (
            initializerList->kind != SyntaxNodeKind::FieldInitializerList &&
            initializerList->kind != SyntaxNodeKind::BaseClassClause
        )) {
            continue;
        }
        size_t commentBegin = initializerIndex;
        while (commentBegin > 0) {
            const SyntaxNode* previous = node.children[commentBegin - 1];
            if (
                previous == nullptr ||
                (previous->kind != SyntaxNodeKind::Comment && previous->kind != SyntaxNodeKind::TrailingComment)
            ) {
                break;
            }
            --commentBegin;
        }
        if (commentBegin == initializerIndex) {
            return;
        }
        const size_t colonIndex = static_cast<size_t>(
            std::find_if(
                initializerList->children.begin(), initializerList->children.end(), [](const SyntaxNode* child) {
                    return child != nullptr && child->kind == SyntaxNodeKind::Colon;
                }
            ) - initializerList->children.begin()
        );
        if (colonIndex >= initializerList->children.size()) {
            return;
        }
        std::vector<SyntaxNode*> comments;
        comments.insert(
            comments.end(),
            node.children.begin() + static_cast<std::ptrdiff_t>(commentBegin),
            node.children.begin() + static_cast<std::ptrdiff_t>(initializerIndex)
        );
        node.children.erase(
            node.children.begin() + static_cast<std::ptrdiff_t>(commentBegin),
            node.children.begin() + static_cast<std::ptrdiff_t>(initializerIndex)
        );
        initializerList->children.insert(
            initializerList->children.begin() + static_cast<std::ptrdiff_t>(colonIndex + 1),
            comments.begin(),
            comments.end()
        );
        for (SyntaxNode* comment : comments) {
            if (comment != nullptr) {
                ReparentSyntaxNode(*comment, initializerList);
            }
        }
        return;
    }
}

bool EndsWithStatementSeparator(const SyntaxNode& node) {
    const SyntaxNode* last = LastStructuralToken(node);
    return last != nullptr && last->kind == SyntaxNodeKind::Semicolon;
}

void NormalizeBlockHeaderComments(SyntaxNode& node) {
    // A comment between sibling statements belongs to the preceding statement, not to the following block.
    if (SyntaxNodeHasClass(node, SyntaxNodeClass::SourceItemScope)) {
        return;
    }
    for (size_t index = 1; index < node.children.size(); ++index) {
        SyntaxNode* body = node.children[index];
        if (
            body == nullptr ||
            !SyntaxNodeHasClass(*body, SyntaxNodeClass::CompoundBlock) ||
            body->children.empty() ||
            body->children.front()->kind != SyntaxNodeKind::LeftBrace
        ) {
            continue;
        }
        size_t begin = index;
        while (begin > 0 && SyntaxNodeHasClass(*node.children[begin - 1], SyntaxNodeClass::Trivia)) {
            --begin;
        }
        if (
            begin == 0 ||
            begin == index ||
            !SyntaxNodeHasClass(*node.children[begin], SyntaxNodeClass::Comment) ||
            node.children[begin]->kind == SyntaxNodeKind::Comment ||
            EndsWithStatementSeparator(*node.children[begin - 1]) ||
            SyntaxNodeHasClass(*node.children[begin - 1], SyntaxNodeClass::CompoundBlock)
        ) {
            continue;
        }
        const auto first = node.children.begin() + static_cast<std::ptrdiff_t>(begin);
        const auto last = node.children.begin() + static_cast<std::ptrdiff_t>(index);
        body->children.insert(body->children.begin() + 1, first, last);
        for (auto comment = first; comment != last; ++comment) {
            ReparentSyntaxNode(**comment, body);
        }
        node.children.erase(first, last);
        index = begin;
    }
}

void NormalizeLeadingStreamComments(SyntaxNode& node) {
    for (size_t index = 0; index < node.children.size(); ++index) {
        SyntaxNode* chain = node.children[index];
        if (chain == nullptr || !SyntaxNodeHasClass(*chain, SyntaxNodeClass::LeadingStreamOperatorChain)) {
            continue;
        }
        size_t commentBegin = index;
        while (commentBegin > 0) {
            const SyntaxNode* previous = node.children[commentBegin - 1];
            if (
                previous == nullptr ||
                (previous->kind != SyntaxNodeKind::Comment && previous->kind != SyntaxNodeKind::BlankLine)
            ) {
                break;
            }
            --commentBegin;
        }
        if (commentBegin == index) {
            continue;
        }
        const auto begin = node.children.begin() + static_cast<std::ptrdiff_t>(commentBegin);
        const auto end = node.children.begin() + static_cast<std::ptrdiff_t>(index);
        chain->children.insert(chain->children.begin(), begin, end);
        for (auto comment = begin; comment != end; ++comment) {
            ReparentSyntaxNode(**comment, chain);
        }
        node.children.erase(begin, end);
        index = commentBegin;
    }
}

void NormalizeTemplateConstraintComments(SyntaxNode& node) {
    if (node.kind != SyntaxNodeKind::TemplateDeclaration) {
        return;
    }
    for (size_t index = 0; index + 1 < node.children.size(); ++index) {
        SyntaxNode* clause = node.children[index];
        if (clause == nullptr || clause->kind != SyntaxNodeKind::RequiresClause) {
            continue;
        }
        while (index + 1 < node.children.size()) {
            SyntaxNode* comment = node.children[index + 1];
            if (comment == nullptr || comment->kind != SyntaxNodeKind::TrailingComment) {
                break;
            }
            clause->children.push_back(comment);
            ReparentSyntaxNode(*comment, clause);
            node.children.erase(node.children.begin() + static_cast<std::ptrdiff_t>(index + 1));
        }
    }
}

// Tree-sitter extras between the complete definition header and its value belong to the replacement list.
void NormalizeMacroReplacementComments(SyntaxNode& node) {
    if (node.kind != SyntaxNodeKind::MacroDefinition) {
        return;
    }
    for (size_t index = 0; index < node.children.size(); ++index) {
        SyntaxNode* replacement = node.children[index];
        if (replacement->kind != SyntaxNodeKind::MacroReplacementList) {
            continue;
        }
        size_t begin = index;
        while (begin > 0 && SyntaxNodeHasClass(*node.children[begin - 1], SyntaxNodeClass::Trivia)) {
            --begin;
        }
        auto first = node.children.begin() + static_cast<std::ptrdiff_t>(begin);
        auto last = node.children.begin() + static_cast<std::ptrdiff_t>(index);
        replacement->children.insert(replacement->children.begin(), first, last);
        for (auto child = first; child != last; ++child) {
            ReparentSyntaxNode(**child, replacement);
        }
        node.children.erase(first, last);
        return;
    }
}

void NormalizeAttachedTrailingBlockComment(SyntaxNode& node) {
    for (size_t index = 0; index < node.children.size(); ++index) {
        SyntaxNode* comment = node.children[index];
        if (comment == nullptr || comment->kind != SyntaxNodeKind::TrailingComment || !comment->text.starts_with("/*"))
        {
            continue;
        }
        const std::optional<size_t> nextIndex = NextNonTriviaChildIndex(node.children, index + 1);
        const std::optional<size_t> previousIndex = PreviousNonTriviaChildIndex(node.children, index);
        const bool betweenStrings = node.kind == SyntaxNodeKind::ConcatenatedString &&
            previousIndex &&
            nextIndex &&
            node.children[*previousIndex] != nullptr &&
            node.children[*nextIndex] != nullptr &&
            SyntaxNodeHasClass(*node.children[*previousIndex], SyntaxNodeClass::StringLike) &&
            SyntaxNodeHasClass(*node.children[*nextIndex], SyntaxNodeClass::StringLike);
        if (nextIndex && node.children[*nextIndex] != nullptr && (
            betweenStrings ||
            node.children[*nextIndex]->kind == SyntaxNodeKind::RightParen ||
            node.children[*nextIndex]->kind == SyntaxNodeKind::RightBracket || (
                SyntaxNodeHasClass(node, SyntaxNodeClass::PreprocessorSplitList) && (
                    node.children[*nextIndex]->kind == SyntaxNodeKind::RightBrace ||
                    node.children[*nextIndex]->kind == SyntaxNodeKind::Greater
                )
            ) ||
            node.children[*nextIndex]->kind == SyntaxNodeKind::RequiresClause
        )) {
            comment->kind = SyntaxNodeKind::LexicalToken;
        }
    }
}

constexpr std::uint64_t kDeclarationGroupClasses = static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupType) |
    static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupBodylessType) |
    static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupCallable) |
    static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupObject) |
    static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupAlias);

bool ContainsDeclarationSyntaxKind(const SyntaxNode& node, SyntaxNodeKind kind, bool root = true) {
    if (node.kind == kind) {
        return true;
    }
    if (!root && SyntaxNodeHasClass(node, SyntaxNodeClass::DeclarationScope)) {
        return false;
    }
    return std::any_of(node.children.begin(), node.children.end(), [kind](const SyntaxNode* child) {
        return child != nullptr && ContainsDeclarationSyntaxKind(*child, kind, false);
    });
}

const SyntaxNode* FirstNonTriviaChild(const SyntaxNode& node) {
    for (const SyntaxNode* child : node.children) {
        if (child != nullptr && !SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia)) {
            return child;
        }
    }
    return nullptr;
}

void ClassifyKeywordOwnedValue(SyntaxNode& node) {
    const SyntaxNode* first = FirstNonTriviaChild(node);
    if (first != nullptr && SyntaxNodeKindHasClass(first->kind, SyntaxNodeClass::KeywordOwnedValue)) {
        node.classes |= static_cast<std::uint64_t>(SyntaxNodeClass::KeywordOwnedValue);
    }
}

bool ContainsCallableDeclarator(const SyntaxNode& node, bool root = true) {
    if (node.kind == SyntaxNodeKind::OperatorCast) {
        return true;
    }
    if (node.kind == SyntaxNodeKind::FunctionDeclarator) {
        const SyntaxNode* target = FirstNonTriviaChild(node);
        if (
            target != nullptr &&
            target->kind != SyntaxNodeKind::ParenthesizedDeclarator &&
            target->kind != SyntaxNodeKind::AbstractParenthesizedDeclarator
        ) {
            return true;
        }
    }
    if (!root && SyntaxNodeHasClass(node, SyntaxNodeClass::DeclarationScope)) {
        return false;
    }
    return std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
        return child != nullptr && ContainsCallableDeclarator(*child, false);
    });
}

bool IsTypeSpecifier(const SyntaxNode& node) {
    return SyntaxNodeHasClass(node, SyntaxNodeClass::DeclaredTypeSpecifier);
}

bool TypeSpecifierHasDefinitionBody(const SyntaxNode& node) {
    return std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
        return child != nullptr && (
            SyntaxNodeHasClass(*child, SyntaxNodeClass::DeclarationScope) ||
            child->kind == SyntaxNodeKind::EnumeratorList
        );
    });
}

enum class DirectTypeDeclarationKind {
    None,
    Forward,
    Definition,
};

DirectTypeDeclarationKind DirectTypeDeclaration(const SyntaxNode& declaration) {
    for (size_t index = 0; index < declaration.children.size(); ++index) {
        const SyntaxNode* child = declaration.children[index];
        if (child == nullptr || !IsTypeSpecifier(*child)) {
            continue;
        }
        if (TypeSpecifierHasDefinitionBody(*child)) {
            return DirectTypeDeclarationKind::Definition;
        }
        const bool hasDeclarator = std::any_of(
            declaration.children.begin() + static_cast<std::ptrdiff_t>(index + 1),
            declaration.children.end(),
            [](const SyntaxNode* suffix) {
                return suffix != nullptr &&
                    !SyntaxNodeHasClass(*suffix, SyntaxNodeClass::Trivia) &&
                    suffix->kind != SyntaxNodeKind::Semicolon;
            }
        );
        return hasDeclarator ? DirectTypeDeclarationKind::None : DirectTypeDeclarationKind::Forward;
    }
    return DirectTypeDeclarationKind::None;
}

std::uint64_t SingleIntroducedDeclarationGroup(const SyntaxNode& node, bool root = true) {
    const std::uint64_t nodeGroup = node.classes & kDeclarationGroupClasses;
    if (nodeGroup != 0) {
        return nodeGroup;
    }
    if (node.kind == SyntaxNodeKind::MacroDefinition) {
        return 0;
    }
    if (!root && (
        SyntaxNodeHasClass(node, SyntaxNodeClass::DeclarationScope) ||
        SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalPreprocessorTree) ||
        SyntaxNodeHasClass(node, SyntaxNodeClass::PreprocessorSplitList)
    )) {
        return 0;
    }
    std::uint64_t result = 0;
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr) {
            continue;
        }
        const std::uint64_t childGroup = SingleIntroducedDeclarationGroup(*child, false);
        if (childGroup == 0) {
            continue;
        }
        if (result != 0) {
            return 0;
        }
        result = childGroup;
    }
    return result;
}

void ClassifyDeclarationGroup(SyntaxNode& node) {
    if ((node.classes & kDeclarationGroupClasses) != 0) {
        return;
    }
    if (IsTypeSpecifier(node)) {
        const SyntaxNodeClass group = TypeSpecifierHasDefinitionBody(node)
            ? SyntaxNodeClass::DeclarationGroupType
            : SyntaxNodeClass::DeclarationGroupBodylessType;
        node.classes |= static_cast<std::uint64_t>(group);
        return;
    }
    if (node.kind == SyntaxNodeKind::AliasDeclaration || node.kind == SyntaxNodeKind::FunctionPointerAliasDeclaration) {
        node.classes |= static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupAlias);
        return;
    }
    if (node.kind == SyntaxNodeKind::FunctionDefinition) {
        node.classes |= static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationGroupCallable);
        return;
    }
    if (
        node.kind == SyntaxNodeKind::Declaration ||
        node.kind == SyntaxNodeKind::FieldDeclaration ||
        node.kind == SyntaxNodeKind::TemplateInstantiation
    ) {
        SyntaxNodeClass group = SyntaxNodeClass::DeclarationGroupObject;
        const DirectTypeDeclarationKind typeDeclaration = DirectTypeDeclaration(node);
        if (typeDeclaration == DirectTypeDeclarationKind::Definition) {
            group = SyntaxNodeClass::DeclarationGroupType;
        } else if (typeDeclaration == DirectTypeDeclarationKind::Forward) {
            group = SyntaxNodeClass::DeclarationGroupBodylessType;
        } else if (ContainsDeclarationSyntaxKind(node, SyntaxNodeKind::KeywordTypedef)) {
            group = SyntaxNodeClass::DeclarationGroupAlias;
        } else if (ContainsCallableDeclarator(node)) {
            group = SyntaxNodeClass::DeclarationGroupCallable;
        }
        node.classes |= static_cast<std::uint64_t>(group);
        return;
    }
    if (
        node.parent == nullptr ||
        !SyntaxNodeHasClass(*node.parent, SyntaxNodeClass::DeclarationScope) ||
        SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalPreprocessorTree)
    ) {
        return;
    }
    node.classes |= SingleIntroducedDeclarationGroup(node);
}

bool ContainsListPreprocessor(const SyntaxNode& node) {
    if (
        IsNonTokenPreprocessorDirective(node) ||
        SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalPreprocessorTree) ||
        SyntaxNodeHasClass(node, SyntaxNodeClass::IncludeDirective)
    ) {
        return true;
    }
    return std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
        return child != nullptr && ContainsListPreprocessor(*child);
    });
}

}  // namespace

void NormalizeSyntaxNode(FormatModel& model, SyntaxNode& node) {
    NormalizeConditionalGrouping(node);
    if (
        SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalPreprocessorTree) &&
        node.children.size() == 1 &&
        node.children.front()->kind == node.kind &&
        node.children.front()->text == node.text
    ) {
        SyntaxNode* content = node.children.front();
        node.classes |= content->classes;
        node.children = std::move(content->children);
        for (SyntaxNode* child : node.children) {
            ReparentSyntaxNode(*child, &node);
        }
    }
    if (SyntaxNodeHasClass(node, SyntaxNodeClass::PreprocessorSplitList) && ContainsListPreprocessor(node)) {
        // Only preprocessor-split lists query this immutable descendant predicate. Materializing it on the owning
        // node is equivalent to the printer's former recursive memoization and avoids its hash table.
        node.classes |= static_cast<std::uint64_t>(SyntaxNodeClass::ContainsListPreprocessor);
    }
    if (
        SyntaxNodeHasClass(node, SyntaxNodeClass::ConditionalPreprocessorTree) &&
        std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
            return child != nullptr && SyntaxNodeHasClass(*child, SyntaxNodeClass::DeclarationModifierPreprocessor);
        })
    ) {
        node.classes |= static_cast<std::uint64_t>(SyntaxNodeClass::AtomicPreprocessor) |
            static_cast<std::uint64_t>(SyntaxNodeClass::SupportedPreprocessorPlacement) |
            static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationModifierPreprocessor);
    }
    if (node.kind == SyntaxNodeKind::BinaryExpression) {
        const bool startsConditionalStream =
            std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
                return child != nullptr && SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalPreprocessorTree);
            });
        const bool continuesConditionalStream =
            std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
                return child != nullptr && SyntaxNodeHasClass(*child, SyntaxNodeClass::ConditionalStreamOperatorChain);
            }) &&
                std::any_of(node.children.begin(), node.children.end(), [](const SyntaxNode* child) {
                    return child != nullptr &&
                        (child->kind == SyntaxNodeKind::LessLess || child->kind == SyntaxNodeKind::GreaterGreater);
                });
        if (startsConditionalStream || continuesConditionalStream) {
            node.classes |= static_cast<std::uint64_t>(SyntaxNodeClass::ConditionalStreamOperatorChain);
        }
    }
    ClassifyKeywordOwnedValue(node);
    ClassifyDeclarationGroup(node);
    NormalizeControlBodies(model, node);
    NormalizeEmptyCompoundBlock(node);
    NormalizeCommentedNullStatements(node);
    NormalizeTemplateConstraintComments(node);
    NormalizeBlockHeaderComments(node);
    NormalizeLeadingStreamComments(node);
    NormalizeAttachedTrailingBlockComment(node);
    MarkSingleLineTrailingComma(node);
    NormalizeMacroReplacementComments(node);
}

void NormalizeColonPrefixedListComments(FormatModel& model) {
    for (SyntaxNode& node : model.nodes) {
        NormalizeColonPrefixedListComments(node);
    }
}
