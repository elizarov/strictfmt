#include "format/impl/format_print_token_builder.h"

#include <algorithm>
#include <optional>

#include "format/impl/format_spacing.h"
#include "format/impl/format_raw_macro.h"
#include "format/impl/format_syntax_helpers.h"
#include "util/strings.h"

namespace {

bool IsPreprocessorNode(const SyntaxNode& node) {
    return SyntaxNodeHasClass(node, SyntaxNodeClass::AtomicPreprocessor);
}

bool ContainsSourceLineBreak(std::string_view text);

void InitializePrintTokenTraits(PrintToken& token) {
    if (token.kind == PrintTokenKind::Known && token.text.empty()) {
        token.text = SyntaxNodeKindTokenText(token.syntaxKind);
    }
    token.syntaxClasses = SyntaxNodeKindClasses(token.syntaxKind);
    token.stringLike = PrintTokenSyntaxHasClass(token, SyntaxNodeClass::StringLike) ||
        (token.kind == PrintTokenKind::Text && token.text.find('"') != std::string_view::npos);
    token.containsSourceLineBreak = ContainsSourceLineBreak(FormatTokenText(token));
    token.inFieldInitializerList = token.parentKind == SyntaxNodeKind::FieldInitializerList ||
        token.grandParentKind == SyntaxNodeKind::FieldInitializerList;
}

enum PrintTokenAncestryFlag : std::uint16_t {
    InMacroStatementSequence = 1u << 0,
    InLeadingStreamOperatorChain = 1u << 1,
    InConditionalStreamOperatorChain = 1u << 2,
    InConditionalBlockHeader = 1u << 3,
    InBareMacroItem = 1u << 4,
    InTemplateList = 1u << 5,
    InMacroListExpansion = 1u << 6,
    InMacroCallItem = 1u << 7,
    InMacroModifier = 1u << 8,
    InConcatenatedString = 1u << 9,
};

bool IsStandalonePreprocessorBranchToken(const SyntaxNode& node, SyntaxNodeKind parentKind) {
    return SyntaxNodeKindHasClass(parentKind, SyntaxNodeClass::ConditionalPreprocessorTree) &&
        node.kind == SyntaxNodeKind::PreprocessorDirectiveElse;
}

bool IsStructuredConditionalPreprocessorNode(const SyntaxNode& node) {
    return SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::ConditionalPreprocessorTree) && !IsPreprocessorNode(node);
}

bool IsSourceLineBreak(char ch) { return ch == '\r' || ch == '\n'; }

size_t FindSourceLineBreak(std::string_view text, size_t start = 0) {
    for (size_t index = start; index < text.size(); ++index) {
        if (IsSourceLineBreak(text[index])) {
            return index;
        }
    }
    return std::string_view::npos;
}

bool ContainsSourceLineBreak(std::string_view text) { return FindSourceLineBreak(text) != std::string_view::npos; }

std::string_view FirstSourceLine(std::string_view text) {
    const size_t end = FindSourceLineBreak(text);
    return end == std::string_view::npos ? text : text.substr(0, end);
}

bool LineEndsWithContinuation(std::string_view line) {
    while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) {
        line.remove_suffix(1);
    }
    return !line.empty() && line.back() == '\\';
}

std::string_view ContinuedPreprocessorHeader(std::string_view text) {
    size_t lineStart = 0;
    while (lineStart < text.size()) {
        const size_t lineEnd = FindSourceLineBreak(text, lineStart);
        if (lineEnd == std::string_view::npos) {
            return text;
        }
        const std::string_view line = text.substr(lineStart, lineEnd - lineStart);
        if (!LineEndsWithContinuation(line)) {
            return text.substr(0, lineEnd);
        }
        lineStart = lineEnd + 1;
        if (text[lineEnd] == '\r' && lineStart < text.size() && text[lineStart] == '\n') {
            ++lineStart;
        }
    }
    return text;
}

bool IsPreprocEndifToken(const SyntaxNode& node) {
    return SyntaxNodeKindHasClass(node.kind, SyntaxNodeClass::EndifDirective);
}

std::optional<size_t> SourceTextOffset(std::string_view source, std::string_view tokenText) {
    if (source.empty() || tokenText.empty()) {
        return std::nullopt;
    }
    const std::uintptr_t sourceBegin = reinterpret_cast<std::uintptr_t>(source.data());
    const std::uintptr_t sourceEnd = sourceBegin + source.size();
    const std::uintptr_t tokenBegin = reinterpret_cast<std::uintptr_t>(tokenText.data());
    const std::uintptr_t tokenEnd = tokenBegin + tokenText.size();
    if (tokenBegin < sourceBegin || tokenEnd > sourceEnd) {
        return std::nullopt;
    }
    return static_cast<size_t>(tokenBegin - sourceBegin);
}

bool IsCommentAlreadyInPreprocessorHeader(const SyntaxNode& parent, const SyntaxNode& child) {
    return SyntaxNodeHasClass(child, SyntaxNodeClass::Trivia) &&
        SourceTextOffset(ContinuedPreprocessorHeader(parent.text), child.text).has_value();
}

bool IsFirstConditionalBranchChild(const SyntaxNode& node) {
    const SyntaxNode* parent = node.parent;
    if (parent == nullptr || !SyntaxNodeKindHasClass(parent->kind, SyntaxNodeClass::ConditionalPreprocessorTree)) {
        return false;
    }

    for (size_t index = 0; index < parent->children.size(); ++index) {
        const SyntaxNode* child = parent->children[index];
        if (child == nullptr) {
            continue;
        }
        if (IsCommentAlreadyInPreprocessorHeader(*parent, *child)) {
            continue;
        }
        if (IsConditionalPreprocessorHeaderChild(*parent, index)) {
            continue;
        }
        if (SyntaxNodeHasClass(*child, SyntaxNodeClass::Trivia)) {
            continue;
        }
        return child == &node;
    }
    return false;
}

std::string_view PreprocEndifLine(const SyntaxNode& node) {
    return node.text.empty() ? SyntaxNodeKindTokenText(node.kind) : TrimWhitespaceView(FirstSourceLine(node.text));
}

// Inherited syntax context is copied per recursion branch. Parent kinds describe
// the emitted node; semantic flags include that node before token construction.
struct TokenContext {
    SyntaxNodeKind parentKind = SyntaxNodeKind::Unknown;
    SyntaxNodeKind grandParentKind = SyntaxNodeKind::Unknown;
    bool inTemplateDeclaration = false;
    bool inRequiresClause = false;
    bool inCompactSingleStatementBody = false;
    bool compactFunctionBodies = true;
    const SyntaxNode* macroDefinition = nullptr;
    const SyntaxNode* conditionalOperand = nullptr;
    const SyntaxNode* preprocessingArgument = nullptr;
    bool inMacroValue = false;
    bool inItemSuffixMacro = false;
    std::uint16_t ancestryFlags = 0;
    const SyntaxNode* declarationScopeItem = nullptr;
    bool inTemplateDeclarationBlock = false;
    bool inTemplateDeclarationHeader = false;

    void Enter(const SyntaxNode& node) {
        const SyntaxNodeKind kind = node.kind;
        if (kind == SyntaxNodeKind::PreprocessingArgument) {
            preprocessingArgument = &node;
        }
        if (
            SyntaxNodeKindHasClass(kind, SyntaxNodeClass::SemanticDelimitedParent) ||
            SyntaxNodeKindHasClass(kind, SyntaxNodeClass::CompoundBlock)
        ) {
            conditionalOperand = nullptr;
        }
        if (kind == SyntaxNodeKind::PreprocExpression || kind == SyntaxNodeKind::PreprocRequiresClause) {
            conditionalOperand = &node;
        }
        inTemplateDeclaration |= kind == SyntaxNodeKind::TemplateDeclaration;
        inRequiresClause |= IsRequiresClause(node);
        inCompactSingleStatementBody =
            inCompactSingleStatementBody || BodyAllowsCompactSingleStatementForm(node, compactFunctionBodies);
        if (macroDefinition == nullptr && SyntaxNodeKindHasClass(kind, SyntaxNodeClass::MacroDefinition)) {
            macroDefinition = &node;
        }
        inMacroValue |= kind == SyntaxNodeKind::MacroReplacementList;
        inItemSuffixMacro |= kind == SyntaxNodeKind::ItemSuffixMacro;
        ancestryFlags |= kind == SyntaxNodeKind::MacroStatementSequence ? InMacroStatementSequence : 0;
        ancestryFlags |= (node.classes & static_cast<std::uint64_t>(SyntaxNodeClass::LeadingStreamOperatorChain)) != 0
            ? InLeadingStreamOperatorChain
            : 0;
        ancestryFlags |=
            (node.classes & static_cast<std::uint64_t>(SyntaxNodeClass::ConditionalStreamOperatorChain)) != 0
                ? InConditionalStreamOperatorChain
                : 0;
        ancestryFlags |= (node.classes & static_cast<std::uint64_t>(SyntaxNodeClass::ConditionalBlockHeader)) != 0
            ? InConditionalBlockHeader
            : 0;
        ancestryFlags |= kind == SyntaxNodeKind::BareMacroItem ? InBareMacroItem : 0;
        ancestryFlags |= kind == SyntaxNodeKind::MacroCallItem ? InMacroCallItem : 0;
        ancestryFlags |= kind == SyntaxNodeKind::MacroModifier ? InMacroModifier : 0;
        ancestryFlags |= kind == SyntaxNodeKind::ConcatenatedString ? InConcatenatedString : 0;
        ancestryFlags |= MacroExpansionList(node) != nullptr ? InMacroListExpansion : 0;
        ancestryFlags |= (kind == SyntaxNodeKind::TemplateArgumentList || kind == SyntaxNodeKind::TemplateParameterList)
            ? InTemplateList
            : 0;
        if (
            node.parent != nullptr &&
            (node.parent->classes & static_cast<std::uint64_t>(SyntaxNodeClass::DeclarationScope)) != 0
        ) {
            declarationScopeItem = &node;
        }
        if (kind == SyntaxNodeKind::TemplateDeclaration) {
            inTemplateDeclarationBlock = false;
            inTemplateDeclarationHeader = false;
        } else {
            inTemplateDeclarationBlock |= SyntaxNodeKindHasClass(kind, SyntaxNodeClass::CompoundBlock);
            inTemplateDeclarationHeader |= kind == SyntaxNodeKind::KeywordTemplate ||
                kind == SyntaxNodeKind::TemplateParameterList ||
                IsRequiresClause(node);
        }
    }

    TokenContext ForChildren(SyntaxNodeKind kind) const {
        TokenContext child = *this;
        child.grandParentKind = parentKind;
        child.parentKind = kind;
        return child;
    }
};

PrintToken MakePrintToken(
    const SyntaxNode& node, PrintTokenKind kind, const TokenContext& context, std::string_view text = {}
) {
    PrintToken token{
        .kind = kind, .inMacroValue = context.inMacroValue, .node = &node, .macroDefinition = context.macroDefinition
    };
    token.inMacroStatementSequence = (context.ancestryFlags & InMacroStatementSequence) != 0;
    token.inLeadingStreamOperatorChain = (context.ancestryFlags & InLeadingStreamOperatorChain) != 0;
    token.inConditionalStreamOperatorChain = (context.ancestryFlags & InConditionalStreamOperatorChain) != 0;
    token.inConditionalBlockHeader = (context.ancestryFlags & InConditionalBlockHeader) != 0;
    token.inItemSuffixMacro = context.inItemSuffixMacro;
    token.inBareMacroItem = (context.ancestryFlags & InBareMacroItem) != 0;
    token.inMacroCallItem = (context.ancestryFlags & InMacroCallItem) != 0;
    token.inMacroListExpansion = (context.ancestryFlags & InMacroListExpansion) != 0;
    token.inTemplateList = (context.ancestryFlags & InTemplateList) != 0;
    token.spacingAncestryKnown = true;
    token.inMacroModifier = (context.ancestryFlags & InMacroModifier) != 0;
    token.inConcatenatedString = (context.ancestryFlags & InConcatenatedString) != 0;
    token.inTemplateDeclarationBlock = context.inTemplateDeclarationBlock;
    token.inTemplateDeclarationHeader = context.inTemplateDeclarationHeader;
    token.declarationScopeItem = context.declarationScopeItem;
    token.conditionalOperand = context.conditionalOperand;
    token.preprocessingArgument = context.preprocessingArgument;
    // Blank lines inherit scope/macro facts, but carry no lexical syntax context.
    if (kind != PrintTokenKind::BlankLine) {
        token.syntaxKind = node.kind;
        token.text = text;
        token.parentKind = context.parentKind;
        token.grandParentKind = context.grandParentKind;
        token.inTemplateDeclaration = context.inTemplateDeclaration;
        token.inRequiresClause = context.inRequiresClause;
        token.inCompactSingleStatementBody = context.inCompactSingleStatementBody;
    }
    return token;
}

void AppendTokens(const SyntaxNode& node, TokenContext context, std::vector<PrintToken>& tokens) {
    context.Enter(node);
    const SyntaxNodeKind nodeKind = node.kind;
    if (nodeKind == SyntaxNodeKind::BlankLine) {
        if (context.preprocessingArgument != nullptr) {
            return;
        }
        tokens.push_back(MakePrintToken(node, PrintTokenKind::BlankLine, context));
        return;
    }
    if (nodeKind == SyntaxNodeKind::Comment || nodeKind == SyntaxNodeKind::TrailingComment) {
        const PrintTokenKind kind =
            nodeKind == SyntaxNodeKind::TrailingComment ? PrintTokenKind::TrailingComment : PrintTokenKind::Comment;
        tokens.push_back(MakePrintToken(node, kind, context, node.text));
        return;
    }
    if (IsPreprocEndifToken(node)) {
        PrintToken token = MakePrintToken(node, PrintTokenKind::Preprocessor, context, PreprocEndifLine(node));
        token.structuredPreprocessor = true;
        tokens.push_back(token);
        return;
    }
    if (IsStandalonePreprocessorBranchToken(node, context.parentKind)) {
        tokens.push_back(MakePrintToken(
            node,
            PrintTokenKind::Preprocessor,
            context,
            node.text.empty() ? SyntaxNodeKindTokenText(nodeKind) : node.text
        ));
        return;
    }
    if (IsStructuredConditionalPreprocessorNode(node)) {
        const auto appendDirective = [&](const SyntaxNode& directive, std::string_view text) {
            PrintToken token = MakePrintToken(directive, PrintTokenKind::Preprocessor, context, text);
            token.structuredPreprocessor = true;
            tokens.push_back(token);
        };
        appendDirective(node, ContinuedPreprocessorHeader(node.text));
        for (size_t index = 0; index < node.children.size(); ++index) {
            const SyntaxNode* child = node.children[index];
            if (child == nullptr) {
                continue;
            }
            if (IsPreprocEndifToken(*child)) {
                appendDirective(*child, PreprocEndifLine(*child));
                continue;
            }
            if (IsCommentAlreadyInPreprocessorHeader(node, *child)) {
                continue;
            }
            if (IsConditionalPreprocessorHeaderChild(node, index)) {
                continue;
            }
            AppendTokens(*child, context.ForChildren(nodeKind), tokens);
        }
        return;
    }
    if (SyntaxNodeKindHasClass(nodeKind, SyntaxNodeClass::Known)) {
        tokens.push_back(MakePrintToken(
            node, PrintTokenKind::Known, context, node.text.empty() ? SyntaxNodeKindTokenText(nodeKind) : node.text
        ));
        return;
    }
    if (nodeKind == SyntaxNodeKind::IncludeRun) {
        tokens.push_back(MakePrintToken(node, PrintTokenKind::IncludeRun, context));
        return;
    }
    if (IsPreprocessorNode(node)) {
        tokens.push_back(MakePrintToken(node, PrintTokenKind::Preprocessor, context, node.text));
        return;
    }
    if (nodeKind == SyntaxNodeKind::LexicalToken || node.children.empty()) {
        tokens.push_back(MakePrintToken(node, PrintTokenKind::Text, context, node.text));
        return;
    }
    if (nodeKind == SyntaxNodeKind::MacroReplacementList || SyntaxNodeKindHasClass(nodeKind, SyntaxNodeClass::Tree)) {
        const size_t first = tokens.size();
        for (const SyntaxNode* child : node.children) {
            AppendTokens(*child, context.ForChildren(nodeKind), tokens);
        }
        if (tokens.size() > first && nodeKind == SyntaxNodeKind::MacroClassBegin) {
            tokens.back().opensClassScopeAfter = true;
        }
        if (tokens.size() > first && nodeKind == SyntaxNodeKind::MacroClassEnd) {
            tokens[first].closesClassScopeBefore = true;
            tokens.back().endsClassScopeAfter = true;
        }
    }
}

size_t SourceLineStart(std::string_view source, size_t offset) {
    if (offset == 0) {
        return 0;
    }
    const size_t newline = source.rfind('\n', offset - 1);
    return newline == std::string_view::npos ? 0 : newline + 1;
}

int SourceDisplayColumn(std::string_view source, size_t offset, int tabWidth) {
    const size_t lineStart = SourceLineStart(source, offset);
    const std::string_view prefix = source.substr(lineStart, offset - lineStart);
    int column = 0;
    size_t begin = 0;
    while (begin < prefix.size()) {
        const size_t tab = prefix.find('\t', begin);
        if (tab == std::string_view::npos) {
            column += Utf8CharacterCount(prefix.substr(begin));
            break;
        }
        column += Utf8CharacterCount(prefix.substr(begin, tab - begin));
        column += tabWidth - column % tabWidth;
        begin = tab + 1;
    }
    return column;
}

bool IsNextSourceLine(std::string_view source, size_t previousEnd, size_t currentStart) {
    if (currentStart < previousEnd) {
        return false;
    }
    std::string_view between = source.substr(previousEnd, currentStart - previousEnd);
    if (between.empty() || !IsSourceLineBreak(between.front())) {
        return false;
    }
    const char lineBreak = between.front();
    between.remove_prefix(1);
    if (lineBreak == '\r' && !between.empty() && between.front() == '\n') {
        between.remove_prefix(1);
    }
    return std::all_of(between.begin(), between.end(), [](char value) { return value == ' ' || value == '\t'; });
}

void MarkCommentContinuations(std::vector<PrintToken>& tokens, std::string_view source, int tabWidth) {
    for (size_t index = 1; index < tokens.size(); ++index) {
        PrintToken& comment = tokens[index];
        const PrintToken& previous = tokens[index - 1];
        if (
            comment.kind != PrintTokenKind::Comment ||
            !IsLineCommentToken(comment) ||
            !IsLineCommentToken(previous) ||
            (previous.kind != PrintTokenKind::TrailingComment && !previous.commentContinuation)
        ) {
            continue;
        }
        const std::optional<size_t> previousOffset = SourceTextOffset(source, previous.text);
        const std::optional<size_t> commentOffset = SourceTextOffset(source, comment.text);
        if (!previousOffset || !commentOffset) {
            continue;
        }
        const size_t previousEnd = *previousOffset + previous.text.size();
        comment.commentContinuation = IsNextSourceLine(source, previousEnd, *commentOffset) &&
            SourceDisplayColumn(source, *previousOffset, tabWidth) ==
                SourceDisplayColumn(source, *commentOffset, tabWidth);
    }
}

}  // namespace

std::vector<PrintToken> BuildPrintTokens(const FormatModel& model, const FormatterConfig& config) {
    std::vector<PrintToken> tokens;
    const size_t sourceSize = model.sourceText != nullptr ? model.sourceText->size() : 0;
    tokens.reserve(std::max<size_t>(256, sourceSize / 4));
    const int tabWidth = config.tabWidth;
    AppendTokens(*model.root, {.compactFunctionBodies = config.compactFunctionBodies}, tokens);
    if (model.sourceText != nullptr) {
        MarkCommentContinuations(tokens, *model.sourceText, std::max(1, tabWidth));
    }
    const PrintToken* previous = nullptr;
    for (size_t index = 0; index < tokens.size(); ++index) {
        PrintToken& token = tokens[index];
        if (
            token.node != nullptr &&
            SyntaxNodeHasClass(*token.node, SyntaxNodeClass::Trivia) &&
            (token.text.find_first_of("\t\r\n\f\v") != std::string_view::npos || token.text.ends_with(' '))
        ) {
            const std::string normalized = NormalizeSourceLineWhitespace(token.text, tabWidth);
            if (normalized != token.text) {
                // Keep normalized text in the model arena without changing the original
                // source spans used for adjacency and comment-continuation detection.
                auto* stored = static_cast<char*>(model.childStorage->allocate(normalized.size(), alignof(char)));
                std::copy(normalized.begin(), normalized.end(), stored);
                token.text = std::string_view(stored, normalized.size());
            }
        }
        // The syntax tree is immutable during printing. Cache traits reused by compact checks and break-model
        // construction; they are exact projections of the original token and its ancestry.
        InitializePrintTokenTraits(token);
        token.forcedLeadingPreprocessorListComma = token.kind == PrintTokenKind::Known &&
            token.syntaxKind == SyntaxNodeKind::Comma &&
            token.node != nullptr &&
            IsFirstConditionalBranchChild(*token.node);
        token.tightListPrefixColon = !config.spaceBeforeListColon &&
            token.syntaxKind == SyntaxNodeKind::Colon &&
            SyntaxNodeKindHasClass(token.parentKind, SyntaxNodeClass::PrefixList);
        token.sourceIndex = static_cast<std::uint32_t>(index);
        token.blankLineBefore = previous != nullptr && previous->kind == PrintTokenKind::BlankLine;
        token.macroContinuesAfter =
            PrintTokenContinuesMacroLine(token, index + 1 < tokens.size() ? &tokens[index + 1] : nullptr);
        if (
            token.preprocessingArgument != nullptr &&
            previous != nullptr &&
            previous->preprocessingArgument == token.preprocessingArgument &&
            model.sourceText != nullptr &&
            previous->node != nullptr &&
            token.node != nullptr
        ) {
            const auto previousOffset = SourceTextOffset(*model.sourceText, previous->node->text);
            const auto currentOffset = SourceTextOffset(*model.sourceText, token.node->text);
            if (previousOffset && currentOffset) {
                size_t offset = *previousOffset + previous->node->text.size();
                // Line splices disappear before preprocessing tokens are formed.
                while (offset < *currentOffset) {
                    if ((*model.sourceText)[offset] == '\\' && offset + 1 < *currentOffset) {
                        if ((*model.sourceText)[offset + 1] == '\n') {
                            offset += 2;
                            continue;
                        }
                        if (
                            (*model.sourceText)[offset + 1] == '\r' &&
                            offset + 2 < *currentOffset &&
                            (*model.sourceText)[offset + 2] == '\n'
                        ) {
                            offset += 3;
                            continue;
                        }
                    }
                    token.preprocessingSpaceBefore = true;
                    break;
                }
            }
        }
        token.spaceBefore = FormatTokenNeedsSpace(previous, token);
        token.spaceBeforeKnown = true;
        previous = &token;
    }
    return tokens;
}
