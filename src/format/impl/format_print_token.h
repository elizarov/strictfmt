#pragma once

#include <string_view>

#include "format/impl/format_model.h"

// Tokens carry borrowed source/model references and materialized syntax facts.
// sourceIndex identifies original adjacency; buffered or reordered tokens must
// recompute spacing whenever that adjacency no longer holds.
enum class PrintTokenKind : std::uint8_t {
    Known,
    Text,
    Comment,
    TrailingComment,
    BlankLine,
    Preprocessor,
    IncludeRun,
};

struct PrintToken {
    PrintTokenKind kind = PrintTokenKind::Text;
    SyntaxNodeKind syntaxKind = SyntaxNodeKind::Unknown;
    SyntaxNodeKind parentKind = SyntaxNodeKind::Unknown;
    SyntaxNodeKind grandParentKind = SyntaxNodeKind::Unknown;
    std::string_view text;
    std::uint64_t syntaxClasses = 0;
    std::uint32_t sourceIndex = static_cast<std::uint32_t>(-1);
    bool inTemplateDeclaration : 1;
    bool inRequiresClause : 1;
    bool inCompactSingleStatementBody : 1;
    bool structuredPreprocessor : 1;
    bool inMacroValue : 1;
    bool macroContinuesAfter : 1;
    bool stringLike : 1;
    bool containsSourceLineBreak : 1;
    bool blankLineBefore : 1;
    bool inMacroStatementSequence : 1;
    bool inLeadingStreamOperatorChain : 1;
    bool inConditionalStreamOperatorChain : 1;
    bool inConditionalBlockHeader : 1;
    bool inBareMacroItem : 1;
    bool inItemSuffixMacro : 1;
    bool inMacroCallItem : 1;
    bool inMacroListExpansion : 1;
    bool inTemplateList : 1;
    bool inFieldInitializerList : 1;
    bool inTemplateDeclarationBlock : 1;
    bool inTemplateDeclarationHeader : 1;
    bool commentContinuation : 1;
    bool forcedLeadingPreprocessorListComma : 1;
    bool spaceBefore : 1;
    bool spaceBeforeKnown : 1;
    bool tightListPrefixColon : 1;
    bool preprocessingSpaceBefore : 1;
    // Negative ancestry guards; independently constructed tokens use parent traversal.
    bool spacingAncestryKnown : 1;
    bool inMacroModifier : 1;
    bool inConcatenatedString : 1;
    bool opensClassScopeAfter : 1;
    bool closesClassScopeBefore : 1;
    bool endsClassScopeAfter : 1;
    mutable unsigned templateArgumentExpressionOperator : 2;
    const SyntaxNode* node = nullptr;
    const SyntaxNode* declarationScopeItem = nullptr;
    const SyntaxNode* macroDefinition = nullptr;
    const SyntaxNode* conditionalOperand = nullptr;
    const SyntaxNode* preprocessingArgument = nullptr;

    bool operator==(const PrintToken&) const = default;
};

inline bool PrintTokenSyntaxHasClass(const PrintToken& token, SyntaxNodeClass syntaxNodeClass) {
    return (token.syntaxClasses & static_cast<std::uint64_t>(syntaxNodeClass)) != 0;
}

inline bool PrintTokenIsConditionalBlockOpeningBrace(const PrintToken& token) {
    if (token.syntaxKind != SyntaxNodeKind::LeftBrace || token.node == nullptr) {
        return false;
    }
    const SyntaxNode* header = token.node->parent;
    while (
        header != nullptr &&
        !SyntaxNodeHasClass(*header, SyntaxNodeClass::ConditionalBlockHeader) &&
        SyntaxNodeHasClass(*header, SyntaxNodeClass::ConditionalBranchSeparatorDirective)
    ) {
        header = header->parent;
    }
    return header != nullptr && SyntaxNodeHasClass(*header, SyntaxNodeClass::ConditionalBlockHeader);
}

inline bool PrintTokenIsSingleLineTrailingComma(const PrintToken& token) {
    return token.node != nullptr && SyntaxNodeHasClass(*token.node, SyntaxNodeClass::SingleLineTrailingComma);
}

inline bool PrintTokenSyntaxPathContains(const PrintToken& token, const SyntaxNode* node) {
    for (const SyntaxNode* cursor = token.node; cursor != nullptr; cursor = cursor->parent) {
        if (cursor == node) {
            return true;
        }
    }
    return false;
}

inline bool PrintTokenContinuesMacroLine(const PrintToken& token, const PrintToken* next) {
    return token.inMacroValue && next != nullptr && next->macroDefinition == token.macroDefinition;
}
