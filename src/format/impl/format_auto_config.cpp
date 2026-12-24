#include "format/impl/format_auto_config.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <map>
#include <memory>
#include <set>
#include <vector>

#include "format/impl/format_parse_diagnostics.h"
#include "syntax/tree_sitter.h"
#include "format/impl/format_syntax_info.h"

namespace {

enum CategoryId : size_t {
    StatementArgument,
    MethodDeclaration,
    IfHeader,
    Namespace,
    TypeSpecifier,
    DeclarationModifier,
    ExpressionPrefix,
    StatementPrefix,
    ExpressionContinuation,
    ItemSuffix,
    ClassBegin,
    ClassEnd,
    Item,
    PreprocessorArgument
};

struct Category {
    const char* name;
    std::vector<std::string> FormatterConfig::* member;
    const char* reason;
};

constexpr Category categories[] = {
    {
        "StatementArgumentMacros",
        &FormatterConfig::statementArgumentMacros,
        "the invocation contains a statement or declaration argument"
    }, {
        "MethodDeclarationMacros",
        &FormatterConfig::methodDeclarationMacros,
        "the arguments can describe a method signature"
    },
    {"IfHeaderMacros", &FormatterConfig::ifHeaderMacros, "the invocation can supply a conditional header"},
    {"NamespaceMacros", &FormatterConfig::namespaceMacros, "the following body can contain declarations"},
    {"TypeSpecifierMacros", &FormatterConfig::typeSpecifierMacros, "the invocation can supply a type"},
    {"DeclarationModifierMacros", &FormatterConfig::declarationModifierMacros, "the token can annotate a declaration"},
    {
        "ExpressionPrefixMacros",
        &FormatterConfig::expressionPrefixMacros,
        "the token can prefix the following expression"
    },
    {"StatementPrefixMacros", &FormatterConfig::statementPrefixMacros, "the token can prefix the following statement"},
    {
        "ExpressionContinuationMacros",
        &FormatterConfig::expressionContinuationMacros,
        "the token can continue the preceding expression"
    },
    {"ItemSuffixMacros", &FormatterConfig::itemSuffixMacros, "the token can attach to the preceding complete item"},
    {"ClassBeginMacros", &FormatterConfig::classBeginMacros, "the token can supply a class opening boundary"},
    {"ClassEndMacros", &FormatterConfig::classEndMacros, "the token can supply a class closing boundary"},
    {"ItemMacros", &FormatterConfig::itemMacros, "the token can supply a separate item or list fragment"},
    {
        "PreprocessorArgumentMacros",
        &FormatterConfig::preprocessorArgumentMacros,
        "the invocation may require arguments to be treated as preprocessing tokens"
    },
};

struct Token {
    TSNode node;
    std::string_view text;
    bool identifier;
};

struct Problem {
    size_t start;
    size_t end;
    bool missingBoundary = false;
};

std::vector<Problem> OpaqueRanges(std::string_view source) {
    std::vector<Problem> ranges;
    for (size_t i = 0; i < source.size();) {
        // Skip whole words and preprocessing numbers so digit separators and
        // encoding prefixes are not confused with character-literal quotes.
        if (std::isalpha(static_cast<unsigned char>(source[i])) || source[i] == '_') {
            do {
                ++i;
            } while (i < source.size() && (std::isalnum(static_cast<unsigned char>(source[i])) || source[i] == '_'));
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(source[i]))) {
            do {
                ++i;
            } while (i < source.size() && (
                std::isalnum(static_cast<unsigned char>(source[i])) ||
                source[i] == '_' ||
                source[i] == '.' ||
                source[i] == '\''
            ));
            continue;
        }
        const size_t start = i;
        size_t end = i;
        if (source.substr(i, 2) == "//") {
            end = source.find_first_of("\r\n", i + 2);
            while (end != std::string_view::npos && end > i && source[end - 1] == '\\') {
                end = source.find_first_of("\r\n", end + (source.substr(end, 2) == "\r\n" ? 2 : 1));
            }
        } else if (source.substr(i, 2) == "/*") {
            end = source.find("*/", i + 2);
            if (end != std::string_view::npos) {
                end += 2;
            }
        } else if (source[i] == '"' && i > 0 && source[i - 1] == 'R') {
            const size_t open = source.find('(', i + 1);
            if (open != std::string_view::npos && open - i <= 17) {
                const std::string close = ")" + std::string(source.substr(i + 1, open - i - 1)) + "\"";
                end = source.find(close, open + 1);
                if (end != std::string_view::npos) {
                    end += close.size();
                }
            }
        } else if (source[i] == '"' || source[i] == '\'') {
            const char quote = source[i];
            end = i + 1;
            while (end < source.size()) {
                if (source[end] == '\\') {
                    end = std::min(end + 2, source.size());
                    continue;
                }
                if (source[end++] == quote) {
                    break;
                }
            }
        }
        if (end == start) {
            ++i;
            continue;
        }
        if (end == std::string_view::npos) {
            end = source.size();
        }
        ranges.push_back({start, end});
        i = end;
    }
    return ranges;
}

void CollectTokens(TSNode node, std::string_view source, std::vector<Token>& tokens) {
    const auto type = NodeType(node);
    if (type == "comment" || type == "raw_macro_replacement") {
        return;
    }
    if (type == "string_literal" || type == "raw_string_literal" || type == "char_literal") {
        if (!ts_node_is_missing(node)) {
            tokens.push_back({node, NodeText(node, source), false});
        }
        return;
    }
    if (ts_node_child_count(node) == 0) {
        if (!ts_node_is_missing(node)) {
            tokens.push_back({
                node,
                NodeText(node, source),
                type == "identifier" ||
                    type == "type_identifier" ||
                    type == "field_identifier" ||
                    type == "namespace_identifier"
            });
        }
        return;
    }
    VisitChildren(node, [&](TSNode child, std::string_view) { CollectTokens(child, source, tokens); });
}

void Collect(TSNode root, std::string_view source, std::vector<Token>& tokens, std::vector<Problem>& problems) {
    CollectTokens(root, source, tokens);
    const auto opaque = OpaqueRanges(source);
    size_t range = 0;
    for (auto& token : tokens) {
        const size_t start = ts_node_start_byte(token.node);
        while (range < opaque.size() && opaque[range].end <= start) {
            ++range;
        }
        if (range < opaque.size() && opaque[range].start <= start) {
            token.identifier = false;
        }
    }
    for (TSNode node : CollectParseProblems(root)) {
        problems.push_back({
            ts_node_start_byte(node),
            ts_node_end_byte(node),
            ts_node_is_missing(node) && (NodeType(node) == "}" || NodeType(node) == "{")
        });
    }
}

void CollectBindings(TSNode node, std::string_view source, std::set<std::string>& bindings) {
    const auto type = NodeType(node);
    if (!ts_node_has_error(node) && (
        type == "declaration" ||
        type == "parameter_declaration" ||
        type == "field_declaration" ||
        type == "function_definition" ||
        type == "init_declarator"
    )) {
        TSNode declaredType = NodeField(node, "type");
        TSNode declarator = NodeField(node, "declarator");
        const TSNode value = NodeField(declarator, "value");
        if (NodeType(declaredType) == "type_identifier" && !ts_node_is_null(value)) {
            const size_t beforeValue = source.substr(0, ts_node_start_byte(value)).find_last_not_of(" \t\r\n");
            // Parenthesized initialization can itself be a misparsed prefix macro.
            if (beforeValue != std::string_view::npos && source[beforeValue] == '=') {
                bindings.emplace(NodeText(declaredType, source));
            }
        }
        bool function = false;
        while (!ts_node_is_null(declarator)) {
            function |= NodeType(declarator) == "function_declarator";
            if (NodeType(declarator) == "identifier" || NodeType(declarator) == "field_identifier") {
                if (!function || NodeType(declaredType) == "primitive_type" || type == "function_definition") {
                    bindings.emplace(NodeText(declarator, source));
                }
                break;
            }
            declarator = NodeField(declarator, "declarator");
        }
    }
    VisitChildren(node, [&](TSNode child, std::string_view) { CollectBindings(child, source, bindings); });
}
void CollectDefinitionRoles(TSNode node, std::string_view source, std::map<std::string, size_t>& roles) {
    if (NodeType(node) == "preproc_def" || NodeType(node) == "preproc_function_def") {
        const auto name = NodeText(NodeField(node, "name"), source);
        const auto replacement = NodeText(NodeField(node, "value"), source);
        const size_t last = replacement.find_last_not_of(" \t\r\n");
        if (!name.empty() && last != std::string_view::npos && replacement[last] == ';') {
            roles.emplace(std::string(name), Item);
        }
    }
    VisitChildren(node, [&](TSNode child, std::string_view) { CollectDefinitionRoles(child, source, roles); });
}

size_t Score(const std::vector<Problem>& problems) {
    size_t score = 0;
    for (const auto& problem : problems) {
        // An unmatched scope can hide otherwise independent errors in later declarations.
        score += (problem.missingBoundary ? 128 : 16) + problem.end - problem.start;
    }
    return score;
}
bool Matches(std::string_view pattern, std::string_view name) {
    return pattern.ends_with('*') ? name.starts_with(pattern.substr(0, pattern.size() - 1)) : pattern == name;
}
bool Has(const FormatterConfig& config, const Category& category, std::string_view name) {
    const auto& entries = config.*category.member;
    return std::any_of(entries.begin(), entries.end(), [&](const auto& entry) { return Matches(entry, name); });
}

// Candidates are identifiers around a recovery boundary or enclosing an error.
// Their spelling, capitalization, and project are deliberately irrelevant.
std::vector<size_t> Candidates(
    const std::vector<Token>& tokens, const std::vector<Problem>& problems, std::string_view source
) {
    std::set<size_t> selected;
    for (const auto& problem : problems) {
        auto it = std::lower_bound(tokens.begin(), tokens.end(), problem.start, [](const Token& token, size_t start) {
            return ts_node_start_byte(token.node) < start;
        });
        const size_t center = it - tokens.begin();
        size_t previousLine = source.substr(0, problem.start).find_last_of("\r\n");
        // Treat CRLF as one boundary when including the preceding source line.
        if (
            previousLine != std::string_view::npos &&
            previousLine > 0 &&
            source[previousLine] == '\n' &&
            source[previousLine - 1] == '\r'
        ) {
            --previousLine;
        }
        const size_t earlierLine = previousLine == std::string_view::npos
            ? std::string_view::npos
            : source.substr(0, previousLine).find_last_of("\r\n");
        const size_t lineStart = earlierLine == std::string_view::npos ? 0 : earlierLine + 1;
        const size_t nextLine = source.find_first_of("\r\n", problem.start);
        size_t begin = center > 3 ? center - 3 : 0;
        while (begin > 0 && ts_node_start_byte(tokens[begin - 1].node) >= lineStart) {
            --begin;
        }
        size_t end = std::min(tokens.size(), center + 4);
        while (
            end < tokens.size() &&
            (nextLine == std::string_view::npos || ts_node_start_byte(tokens[end].node) < nextLine)
        ) {
            ++end;
        }
        while (end < tokens.size() && ts_node_start_byte(tokens[end].node) < problem.end) {
            ++end;
        }
        for (size_t i = begin; i < end; ++i) {
            if (tokens[i].identifier) {
                selected.insert(i);
            }
        }
        // Recovery can point at the end of a body instead of its macro header.
        std::vector<size_t> openings;
        for (size_t j = 0; j < center; ++j) {
            if (tokens[j].text == "{") {
                openings.push_back(j);
            }
            if (tokens[j].text == "}" && !openings.empty()) {
                openings.pop_back();
            }
        }
        for (size_t opening : openings) {
            if (opening == 0) {
                continue;
            }
            size_t header = opening - 1;
            if (tokens[header].text == "else" && header > 0 && tokens[header - 1].text == "}") {
                --header;
                int depth = 1;
                while (header > 0 && depth != 0) {
                    --header;
                    if (tokens[header].text == "}") {
                        ++depth;
                    }
                    if (tokens[header].text == "{") {
                        --depth;
                    }
                }
                if (header > 0) {
                    --header;
                }
            }
            if (tokens[header].text == ")") {
                int depth = 1;
                while (header > 0 && depth != 0) {
                    --header;
                    if (tokens[header].text == ")") {
                        ++depth;
                    }
                    if (tokens[header].text == "(") {
                        --depth;
                    }
                }
                if (header > 0) {
                    --header;
                }
            }
            if (tokens[header].identifier) {
                selected.insert(header);
            }
        }
        if (center < tokens.size()) {
            for (TSNode node = ts_node_parent(tokens[center].node); !ts_node_is_null(node); node = ts_node_parent(node))
            {
                const auto type = NodeType(node);
                const bool declaration =
                    type == "declaration" || type == "field_declaration" || type == "function_definition";
                if (!declaration && type != "call_expression" && type != "macro_type_specifier") {
                    continue;
                }
                const size_t start = ts_node_start_byte(node);
                size_t end = start + 1;
                const TSNode declarator = NodeField(node, "declarator");
                if (declaration && !ts_node_is_null(declarator)) {
                    // A missing annotation can turn a function body into an
                    // initializer far from its attributed, multiline header.
                    end = std::max(end, size_t{ts_node_start_byte(declarator)} + 1);
                }
                auto first = std::lower_bound(tokens.begin(), tokens.end(), start, [](const Token& token, size_t pos) {
                    return ts_node_start_byte(token.node) < pos;
                });
                for (auto it = first; it != tokens.end() && ts_node_start_byte(it->node) < end; ++it) {
                    if (it->identifier) {
                        selected.insert(it - tokens.begin());
                    }
                }
            }
        }
    }
    return {selected.begin(), selected.end()};
}

std::vector<size_t> Roles(const std::vector<Token>& tokens, size_t i, std::string_view source) {
    if (SyntaxNodeKindHasClass(SyntaxNodeKindFromTokenText(tokens[i].text), SyntaxNodeClass::Keyword)) {
        return {};
    }
    const auto previous = i == 0 ? std::string_view{} : tokens[i - 1].text;
    const auto next = i + 1 == tokens.size() ? std::string_view{} : tokens[i + 1].text;
    if (
        previous == "." ||
        previous == "->" ||
        previous == "::" ||
        previous == "#define" ||
        previous == "#ifdef" ||
        previous == "#ifndef" ||
        previous == "#include"
    ) {
        return {};
    }
    const bool call = next == "(";
    size_t end = i;
    if (call) {
        int depth = 0;
        for (size_t j = i + 1; j < tokens.size(); ++j) {
            if (tokens[j].text == "(") {
                ++depth;
            }
            if (tokens[j].text == ")" && --depth == 0) {
                end = j;
                break;
            }
        }
        if (end == i) {
            return {};
        }
    }
    const auto after = end + 1 < tokens.size() ? tokens[end + 1].text : std::string_view{};
    const bool followedIdentifier = end + 1 < tokens.size() && tokens[end + 1].identifier;
    // A pointer/reference return type followed by a function body is declaration
    // evidence, even when recovery has lost the function_definition wrapper.
    if (!call && (next == "*" || next == "&" || next == "&&")) {
        size_t declarator = i + 1;
        while (
            declarator < tokens.size() &&
            (tokens[declarator].text == "*" || tokens[declarator].text == "&" || tokens[declarator].text == "&&")
        ) {
            ++declarator;
        }
        if (declarator + 1 < tokens.size() && tokens[declarator].identifier && tokens[declarator + 1].text == "(") {
            int depth = 0;
            for (size_t j = declarator + 1; j < tokens.size(); ++j) {
                if (tokens[j].text == "(") {
                    ++depth;
                }
                if (tokens[j].text == ")" && --depth == 0) {
                    if (j + 1 < tokens.size() && tokens[j + 1].text == "{") {
                        return {};
                    }
                    break;
                }
            }
        }
    }
    const bool expression = previous == "=" ||
        previous == "?" ||
        previous == ":" ||
        previous == "return" ||
        previous == "(" ||
        previous == ",";
    std::vector<size_t> roles;
    if (call) {
        bool nestedBody = false;
        int commas = 0;
        for (size_t j = i + 2; j < end; ++j) {
            nestedBody |= tokens[j].text == "{";
            commas += tokens[j].text == ",";
        }
        bool declarationArgument = false;
        for (size_t j = i + 2; j + 1 < end; ++j) {
            if (tokens[j].text == ",") {
                break;
            }
            declarationArgument |= tokens[j].text == "auto" ||
                tokens[j].text == "const" ||
                tokens[j].text == "return" ||
                tokens[j].text == ";" ||
                (tokens[j].identifier && tokens[j + 1].identifier) || (
                    SyntaxNodeKindHasClass(SyntaxNodeKindFromTokenText(tokens[j].text), SyntaxNodeClass::Keyword) &&
                    tokens[j + 1].identifier
                );
        }
        if (!nestedBody && declarationArgument) {
            roles.push_back(StatementArgument);
        }
        if (!nestedBody && commas >= 2) {
            roles.push_back(MethodDeclaration);
        }
        if (after == "{") {
            roles.push_back(IfHeader);
            roles.push_back(Namespace);
        }
        if (after == "*" || after == "&" || after == "&&" || followedIdentifier) {
            roles.push_back(TypeSpecifier);
        }
        roles.push_back(DeclarationModifier);
    }
    if (followedIdentifier || after == "{" || after == "*" || after == "!" || after == "(") {
        if (expression || (followedIdentifier && end + 2 < tokens.size() && tokens[end + 2].text == "(")) {
            roles.push_back(ExpressionPrefix);
            roles.push_back(StatementPrefix);
        } else {
            roles.push_back(StatementPrefix);
            roles.push_back(ExpressionPrefix);
        }
        roles.push_back(DeclarationModifier);
    }
    if (after != "{" && (previous == ")" || (i > 0 && tokens[i - 1].identifier) || previous == "}")) {
        roles.push_back(ExpressionContinuation);
    }
    if (after != "{" && (previous == "}" || previous == ";")) {
        roles.push_back(ItemSuffix);
    }
    const size_t start = ts_node_start_byte(tokens[i].node);
    const size_t finish = ts_node_end_byte(tokens[end].node);
    const size_t lineStart = source.substr(0, start).find_last_of("\r\n");
    const auto prefix = source.substr(
        lineStart == std::string_view::npos ? 0 : lineStart + 1,
        start - (lineStart == std::string_view::npos ? 0 : lineStart + 1)
    );
    const size_t lineEnd = source.find_first_of("\r\n", finish);
    const auto suffix = source.substr(finish, (lineEnd == std::string_view::npos ? source.size() : lineEnd) - finish);
    if (
        prefix.find_first_not_of(" \t") == std::string_view::npos &&
        suffix.find_first_not_of(" \t;") == std::string_view::npos
    ) {
        if (after == "public" || after == "protected" || after == "private") {
            roles.push_back(ClassBegin);
        }
        roles.push_back(Item);
    }
    if (call) {
        bool preprocessing = false;
        for (size_t j = i + 2; j < end; ++j) {
            preprocessing |= tokens[j].text == "#" || tokens[j].text == "##";
        }
        if (preprocessing) {
            roles.push_back(PreprocessorArgument);
        }
    }
    return roles;
}

}  // namespace

MacroConfigurationDiagnostics SuggestMacroConfiguration(
    TSNode root,
    std::string_view source,
    const FormatterConfig& config,
    const ConfigTrialParser& parse,
    std::vector<MacroConfigurationSuggestion>* entries
) {
    std::vector<Token> originalTokens;
    std::vector<Problem> originalProblems;
    Collect(root, source, originalTokens, originalProblems);
    if (originalProblems.empty()) {
        return {};
    }
    for (size_t i = 0; i + 1 < originalTokens.size(); ++i) {
        if (originalTokens[i].text == "@" && (
            originalTokens[i + 1].text == "interface" ||
            originalTokens[i + 1].text == "implementation" ||
            originalTokens[i + 1].text == "protocol"
        )) {
            return {
                .message =
                    "\nnote: Objective-C declarations are not supported by the C++ parser; macro configuration cannot supply that grammar"
            };
        }
    }
    std::set<std::string> bindings;
    CollectBindings(root, source, bindings);
    std::map<std::string, size_t> definitionRoles;
    CollectDefinitionRoles(root, source, definitionRoles);
    FormatterConfig trialConfig = config;
    std::vector<Token> tokens = originalTokens;
    std::vector<Problem> problems = originalProblems;
    using Tree = std::unique_ptr<TSTree, decltype(&ts_tree_delete)>;
    Tree current(nullptr, ts_tree_delete);
    std::map<std::string, size_t> suggestions;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    const size_t trialLimit = std::clamp(Candidates(tokens, problems, source).size() * 32, size_t{256}, size_t{2048});
    size_t trials = 0;
    bool exhausted = false;
    bool timedOut = false;
    for (;;) {
        const size_t baseline = Score(problems);
        size_t bestScore = baseline;
        size_t bestRole = 0;
        std::string bestName;
        std::string bestEndName;
        Tree best(nullptr, ts_tree_delete);
        std::set<std::pair<std::string, size_t>> tried;
        auto candidates = Candidates(tokens, problems, source);
        auto priority = [&](size_t index) {
            if (index + 1 < tokens.size() && (tokens[index + 1].identifier || tokens[index + 1].text == "{")) {
                return 0;
            }
            return 1;
        };
        std::stable_sort(candidates.begin(), candidates.end(), [&](size_t a, size_t b) {
            return priority(a) < priority(b);
        });
        for (size_t index : candidates) {
            const std::string name(tokens[index].text);
            if (bindings.contains(name)) {
                continue;
            }
            auto roles = Roles(tokens, index, source);
            const auto definition = definitionRoles.find(name);
            if (definition != definitionRoles.end()) {
                roles = {definition->second};
            }
            for (size_t role : roles) {
                if (Has(trialConfig, categories[role], name) || !tried.emplace(name, role).second) {
                    continue;
                }
                FormatterConfig candidate = trialConfig;
                const auto previous = suggestions.find(name);
                if (previous != suggestions.end()) {
                    auto& entries = candidate.*categories[previous->second].member;
                    entries.erase(std::find(entries.begin(), entries.end(), name));
                }
                (candidate.*categories[role].member).push_back(name);
                auto evaluate = [&](const FormatterConfig& value, const std::string& endName) {
                    if (trials >= trialLimit || std::chrono::steady_clock::now() >= deadline) {
                        exhausted = true;
                        return;
                    }
                    ++trials;
                    Tree tree(parse(value), ts_tree_delete);
                    if (!tree) {
                        timedOut = true;
                        return;
                    }
                    std::vector<Token> candidateTokens;
                    std::vector<Problem> candidateProblems;
                    Collect(ts_tree_root_node(tree.get()), source, candidateTokens, candidateProblems);
                    const size_t score = Score(candidateProblems);
                    if (score < bestScore || (score == bestScore && best && name != bestName && role < bestRole)) {
                        bestScore = score;
                        bestRole = role;
                        bestName = name;
                        bestEndName = endName;
                        best = std::move(tree);
                    }
                };
                evaluate(candidate, {});
                if (role == ClassBegin && bestScore != 0 && !exhausted) {
                    // Pair aligned class boundaries before recovery absorbs later declarations.
                    for (size_t j = index + 1; j < tokens.size(); ++j) {
                        if (
                            !tokens[j].identifier ||
                            tokens[j].text == name ||
                            suggestions.contains(std::string(tokens[j].text)) ||
                            ts_node_start_point(tokens[j].node).column != ts_node_start_point(tokens[index].node).column
                        ) {
                            continue;
                        }
                        const auto roles = Roles(tokens, j, source);
                        if (std::find(roles.begin(), roles.end(), Item) == roles.end()) {
                            continue;
                        }
                        FormatterConfig pair = candidate;
                        pair.classEndMacros.push_back(std::string(tokens[j].text));
                        evaluate(pair, std::string(tokens[j].text));
                        if (bestScore == 0 || exhausted) {
                            break;
                        }
                    }
                }
                if (bestScore == 0 || exhausted) {
                    break;
                }
            }
            const bool strongContext = bestName == name && bestScore < baseline && (
                (priority(index) == 0 && (bestRole == ExpressionPrefix || bestRole == StatementPrefix)) ||
                definition != definitionRoles.end()
            );
            if (strongContext || (bestScore == 0 && bestRole <= StatementPrefix) || exhausted) {
                break;
            }
        }
        if (!best) {
            break;
        }
        const auto previous = suggestions.find(bestName);
        if (previous != suggestions.end()) {
            auto& entries = trialConfig.*categories[previous->second].member;
            entries.erase(std::find(entries.begin(), entries.end(), bestName));
        }
        (trialConfig.*categories[bestRole].member).push_back(bestName);
        suggestions.insert_or_assign(bestName, bestRole);
        if (!bestEndName.empty()) {
            trialConfig.classEndMacros.push_back(bestEndName);
            suggestions.emplace(bestEndName, ClassEnd);
        }
        current = std::move(best);
        tokens.clear();
        problems.clear();
        Collect(ts_tree_root_node(current.get()), source, tokens, problems);
        if (problems.empty() || exhausted) {
            break;
        }
    }
    // Recovery changes can temporarily make an unrelated configuration look useful.
    // Remove entries that no longer help once the interacting causes are configured.
    for (auto it = suggestions.begin(); it != suggestions.end();) {
        if (trials >= trialLimit || std::chrono::steady_clock::now() >= deadline) {
            exhausted = true;
            break;
        }
        FormatterConfig reduced = trialConfig;
        auto& entries = reduced.*categories[it->second].member;
        entries.erase(std::find(entries.begin(), entries.end(), it->first));
        ++trials;
        Tree tree(parse(reduced), ts_tree_delete);
        if (!tree) {
            timedOut = true;
            ++it;
            continue;
        }
        std::vector<Token> reducedTokens;
        std::vector<Problem> reducedProblems;
        Collect(ts_tree_root_node(tree.get()), source, reducedTokens, reducedProblems);
        if (Score(reducedProblems) <= Score(problems)) {
            trialConfig = std::move(reduced);
            current = std::move(tree);
            tokens = std::move(reducedTokens);
            problems = std::move(reducedProblems);
            it = suggestions.erase(it);
        } else {
            ++it;
        }
    }
    if ((exhausted || timedOut) && !problems.empty()) {
        const auto opaque = OpaqueRanges(source);
        for (size_t i = 0; i + 1 < originalTokens.size(); ++i) {
            const auto& token = originalTokens[i];
            const std::string name(token.text);
            if (
                !token.identifier ||
                originalTokens[i + 1].text != "{" ||
                bindings.contains(name) ||
                suggestions.contains(name) ||
                Has(config, categories[StatementPrefix], name) ||
                SyntaxNodeKindHasClass(SyntaxNodeKindFromTokenText(token.text), SyntaxNodeClass::Keyword)
            ) {
                continue;
            }
            const size_t end = ts_node_end_byte(token.node);
            const size_t brace = ts_node_start_byte(originalTokens[i + 1].node);
            if (brace < end || source.substr(end, brace - end).find_first_not_of(" \t") != std::string_view::npos) {
                continue;
            }
            if (
                i > 0 &&
                originalTokens[i - 1].text.starts_with('#') &&
                ts_node_end_point(originalTokens[i - 1].node).row == ts_node_start_point(token.node).row
            ) {
                continue;
            }
            if (i > 0 && (
                originalTokens[i - 1].text == "class" ||
                originalTokens[i - 1].text == "struct" ||
                originalTokens[i - 1].text == "union" ||
                originalTokens[i - 1].text == "enum" ||
                originalTokens[i - 1].text == "namespace"
            )) {
                continue;
            }
            int depth = 0;
            for (size_t j = i + 1; j < originalTokens.size(); ++j) {
                const size_t start = ts_node_start_byte(originalTokens[j].node);
                if (std::any_of(opaque.begin(), opaque.end(), [&](const Problem& range) {
                    return range.start <= start && start < range.end;
                })) {
                    continue;
                }
                const auto text = originalTokens[j].text;
                if (text == "{") {
                    ++depth;
                }
                if (text == "}" && --depth == 0) {
                    break;
                }
                if (depth == 1 && (
                    text == "if" ||
                    text == "for" ||
                    text == "while" ||
                    text == "switch" ||
                    text == "try" ||
                    text == "return" ||
                    text == "co_return"
                )) {
                    suggestions.emplace(name, StatementPrefix);
                    break;
                }
            }
        }
    }
    // A complete trial parse explains the recovery cascade with macro use sites.
    // Partial trials and timeout fallbacks only provide supplementary hints.
    const bool resolved = current && problems.empty();
    std::string result;
    for (const auto& token : originalTokens) {
        if (!token.identifier) {
            continue;
        }
        const TSNode parent = ts_node_parent(token.node);
        if (
            (NodeType(parent) == "preproc_def" || NodeType(parent) == "preproc_function_def") &&
            ts_node_eq(NodeField(parent, "name"), token.node)
        ) {
            continue;
        }
        const auto found = suggestions.find(std::string(token.text));
        if (found == suggestions.end()) {
            continue;
        }
        const size_t role = found->second;
        // With unresolved syntax, broad annotation/fragment roles can merely
        // reshape recovery around an ordinary declaration. Do not advertise
        // those guesses without a complete parse or a supporting definition.
        if (!problems.empty() && !definitionRoles.contains(found->first) && (
            role == DeclarationModifier ||
            role == TypeSpecifier ||
            role == ExpressionContinuation ||
            role == ItemSuffix ||
            role == Item
        )) {
            continue;
        }
        const auto& category = categories[found->second];
        if (entries != nullptr) {
            entries->push_back({category.name, std::string(token.text)});
        }
        const auto point = ts_node_start_point(token.node);
        if (!result.empty() || !resolved) {
            result += '\n';
        }
        result += std::string(resolved ? "parse failed at " : "hint at ") +
            std::to_string(point.row + 1) +
            ":" + std::to_string(point.column + 1) +
            ": if '" + std::string(token.text) +
            "' is a macro, consider adding it to MacroCategories." + category.name +
            " list; " + category.reason +
            "." + FormatSourcePointer(source, ts_node_start_byte(token.node));
    }
    if ((exhausted || timedOut) && !problems.empty()) {
        result += "\nnote: macro suggestion search reached its diagnostic budget; further configuration may be needed";
    }
    const bool replacesRecoveryErrors = resolved && !result.empty();
    return {std::move(result), replacesRecoveryErrors};
}

void PrintMacroConfigurationTip(FILE* output, const std::vector<MacroConfigurationSuggestion>& suggestions) {
    if (!suggestions.empty()) {
        std::fprintf(
            output,
            "Tip: use --auto-config <path> to add suggested macro entries to a .cpp-format configuration; review the entries and rerun.\n"
        );
    }
}
