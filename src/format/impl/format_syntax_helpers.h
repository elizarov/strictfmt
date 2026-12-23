#pragma once

#include "format/impl/format_model.h"

inline bool IsNonTokenPreprocessorDirective(const SyntaxNode& node) {
    return node.kind == SyntaxNodeKind::MacroDefinition || node.kind == SyntaxNodeKind::PreprocCall;
}

inline bool IsDeclaredTypeBody(SyntaxNodeKind bodyKind, SyntaxNodeKind ownerKind) {
    return (bodyKind == SyntaxNodeKind::FieldDeclarationList || bodyKind == SyntaxNodeKind::EnumeratorList) &&
        SyntaxNodeKindHasClass(ownerKind, SyntaxNodeClass::DeclaredTypeSpecifier);
}

inline bool IsRequiresClause(const SyntaxNode& node) {
    return node.kind == SyntaxNodeKind::RequiresClause || node.kind == SyntaxNodeKind::PreprocRequiresClause;
}

inline const SyntaxNode* ParentOutsideConditionalPreprocessor(const SyntaxNode& node) {
    const SyntaxNode* parent = node.parent;
    while (parent != nullptr && SyntaxNodeHasClass(*parent, SyntaxNodeClass::ConditionalPreprocessorTree)) {
        parent = parent->parent;
    }
    return parent;
}

inline const SyntaxNode* MacroExpansionList(const SyntaxNode& node) {
    if (node.kind != SyntaxNodeKind::MacroExpansion) {
        return nullptr;
    }
    const SyntaxNode* parent = ParentOutsideConditionalPreprocessor(node);
    return parent != nullptr &&
        (parent->kind == SyntaxNodeKind::InitializerList || parent->kind == SyntaxNodeKind::EnumeratorList)
            ? parent
            : nullptr;
}

// Direct-child lexical queries shared by structural printing and continuation
// planning. These preserve the parser's nesting and do not search descendants.
inline const SyntaxNode* DirectTokenChild(const SyntaxNode& node, SyntaxNodeKind known) {
    for (const SyntaxNode* child : node.children) {
        if (child && child->kind == known) {
            return child;
        }
    }
    return nullptr;
}

inline bool HasDirectKnownChild(const SyntaxNode& node, SyntaxNodeKind known) {
    return DirectTokenChild(node, known) != nullptr;
}

inline SyntaxNodeKind MatchingListCloseToken(SyntaxNodeKind kind) {
    switch (kind) {
        case SyntaxNodeKind::LeftParen:
            return SyntaxNodeKind::RightParen;
        case SyntaxNodeKind::LeftBracket:
            return SyntaxNodeKind::RightBracket;
        case SyntaxNodeKind::LeftBrace:
            return SyntaxNodeKind::RightBrace;
        case SyntaxNodeKind::Less:
            return SyntaxNodeKind::Greater;
        default:
            return SyntaxNodeKind::Unknown;
    }
}

inline const SyntaxNode* DirectOpeningDelimiterChild(const SyntaxNode& node) {
    for (const SyntaxNode* child : node.children) {
        if (child && SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::OpeningDelimiter)) {
            return child;
        }
    }
    return nullptr;
}

inline const SyntaxNode* DirectMatchingClosingDelimiterChild(const SyntaxNode& node, const SyntaxNode* open) {
    const SyntaxNodeKind closingKind = open == nullptr ? SyntaxNodeKind::Unknown : MatchingListCloseToken(open->kind);
    return closingKind == SyntaxNodeKind::Unknown ? nullptr : DirectTokenChild(node, closingKind);
}

inline bool HasDirectListDelimiterPair(const SyntaxNode& node) {
    for (const SyntaxNode* child : node.children) {
        if (child == nullptr || !SyntaxNodeKindHasClass(child->kind, SyntaxNodeClass::OpeningDelimiter)) {
            continue;
        }
        const SyntaxNodeKind close = MatchingListCloseToken(child->kind);
        if (close != SyntaxNodeKind::Unknown && HasDirectKnownChild(node, close)) {
            return true;
        }
    }
    return false;
}
