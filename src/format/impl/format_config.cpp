#include "format/impl/format_config.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "tools/tools_common.h"
#include "util/file_path.h"
#include "util/strings.h"

namespace {

struct ConfigLine {
    int indent = 0;
    std::string text;
};

using MacroCategoryEntries = std::vector<std::string>;
using MacroCategoryMember = MacroCategoryEntries FormatterConfig::*;

struct MacroCategoryConfig {
    std::string_view key;
    MacroCategoryMember member;
};

constexpr std::array MACRO_CATEGORY_CONFIGS = {
    MacroCategoryConfig{"ExpressionContinuationMacros", &FormatterConfig::expressionContinuationMacros},
    MacroCategoryConfig{"ExpressionPrefixMacros", &FormatterConfig::expressionPrefixMacros},
    MacroCategoryConfig{"DeclarationModifierMacros", &FormatterConfig::declarationModifierMacros},
    MacroCategoryConfig{"StatementPrefixMacros", &FormatterConfig::statementPrefixMacros},
    MacroCategoryConfig{"IfHeaderMacros", &FormatterConfig::ifHeaderMacros},
    MacroCategoryConfig{"MethodDeclarationMacros", &FormatterConfig::methodDeclarationMacros},
    MacroCategoryConfig{"ItemMacros", &FormatterConfig::itemMacros},
    MacroCategoryConfig{"ItemSuffixMacros", &FormatterConfig::itemSuffixMacros},
    MacroCategoryConfig{"NamespaceMacros", &FormatterConfig::namespaceMacros},
    MacroCategoryConfig{"ClassBeginMacros", &FormatterConfig::classBeginMacros},
    MacroCategoryConfig{"ClassEndMacros", &FormatterConfig::classEndMacros},
    MacroCategoryConfig{"StatementArgumentMacros", &FormatterConfig::statementArgumentMacros},
    MacroCategoryConfig{"TypeSpecifierMacros", &FormatterConfig::typeSpecifierMacros},
    MacroCategoryConfig{"PreprocessorArgumentMacros", &FormatterConfig::preprocessorArgumentMacros},
};

struct NamingRulePatch {
    std::string name;
    std::vector<std::pair<std::string, std::string>> options;
};

struct FormatterConfigPatch {
    bool lintPresent = false;
    std::optional<bool> lintEnabled;
    std::vector<NamingRulePatch> naming;
    std::optional<std::string> inherit;
    std::optional<int> columnLimit;
    std::optional<int> indentWidth;
    std::optional<int> tabWidth;
    std::optional<int> spacesBeforeTrailingComments;
    std::optional<bool> spaceBeforeListColon;
    std::optional<bool> compactFunctionBodies;
    std::optional<bool> packedSplitParameters;
    std::optional<ColonListStyle> colonListStyle;
    std::optional<TernaryStyle> ternaryStyle;
    std::optional<std::string> mainIncludeRegex;
    std::optional<bool> mainIncludeQuote;
    std::array<std::optional<MacroCategoryEntries>, MACRO_CATEGORY_CONFIGS.size()> macroCategories;
    std::optional<std::vector<std::string>> streamShiftConfigurationMethods;
    std::vector<BuilderChainProfile> builderChains;
    std::optional<std::vector<IncludeGroup>> includeGroups;
};

int CountIndent(std::string_view line) {
    int indent = 0;
    while (indent < static_cast<int>(line.size()) && line[static_cast<size_t>(indent)] == ' ') {
        ++indent;
    }
    return indent;
}

std::string StripYamlComment(std::string_view text) {
    bool inSingleQuote = false;
    bool inDoubleQuote = false;
    std::string result;
    for (size_t index = 0; index < text.size(); ++index) {
        const char ch = text[index];
        if (ch == '\'' && !inDoubleQuote) {
            inSingleQuote = !inSingleQuote;
        } else if (ch == '"' && !inSingleQuote) {
            inDoubleQuote = !inDoubleQuote;
        } else if (ch == '#' && !inSingleQuote && !inDoubleQuote) {
            break;
        }
        result.push_back(ch);
    }
    return Trim(result);
}

std::vector<ConfigLine> ReadConfigLines(std::string_view text) {
    std::vector<ConfigLine> lines;
    for (const std::string& line : SplitLines(text)) {
        std::string stripped = StripYamlComment(line);
        if (stripped.empty() || stripped == "---" || stripped == "...") {
            continue;
        }
        lines.push_back({CountIndent(line), std::move(stripped)});
    }
    return lines;
}

std::pair<std::string, std::string> SplitKeyValue(std::string_view text) {
    const size_t colon = text.find(':');
    if (colon == std::string_view::npos) {
        return {};
    }
    return {Trim(text.substr(0, colon)), Trim(text.substr(colon + 1))};
}

std::string UnquoteScalar(std::string value) {
    value = Trim(value);
    if (value.size() >= 2 && value.front() == '\'' && value.back() == '\'') {
        std::string result;
        for (size_t index = 1; index + 1 < value.size(); ++index) {
            if (value[index] == '\'' && index + 2 < value.size() && value[index + 1] == '\'') {
                result.push_back('\'');
                ++index;
            } else {
                result.push_back(value[index]);
            }
        }
        return result;
    }
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

int ParseInt(std::string_view text, std::string_view key) {
    try {
        size_t used = 0;
        const int value = std::stoi(std::string(text), &used);
        if (used != text.size()) {
            throw std::invalid_argument("trailing input");
        }
        return value;
    } catch (const std::exception&) {
        throw std::runtime_error(std::string(key) + " must be an integer");
    }
}

std::vector<std::string> ParseIndentedStringList(
    const std::vector<ConfigLine>& lines, size_t& index, int parentIndent
) {
    std::vector<std::string> values;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        if (line.text.size() >= 2 && line.text[0] == '-' && line.text[1] == ' ') {
            values.push_back(UnquoteScalar(line.text.substr(2)));
        }
    }
    return values;
}

bool IsMacroNameStart(char ch) { return ch == '_' || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'); }

bool IsMacroNameContinue(char ch) { return IsMacroNameStart(ch) || (ch >= '0' && ch <= '9'); }

void ValidateMacroCategoryEntries(std::string_view configKey, const std::vector<std::string>& entries) {
    std::vector<std::string> sortedEntries = entries;
    std::sort(sortedEntries.begin(), sortedEntries.end());
    const auto duplicate = std::adjacent_find(sortedEntries.begin(), sortedEntries.end());
    if (duplicate != sortedEntries.end()) {
        throw std::runtime_error("MacroCategories." + std::string(configKey) + " entry is duplicated: " + *duplicate);
    }

    for (const std::string& entry : entries) {
        std::string_view name = entry;
        if (!name.empty() && name.back() == '*') {
            name.remove_suffix(1);
        }
        if (name.empty() || !IsMacroNameStart(name.front())) {
            throw std::runtime_error(
                "MacroCategories." + std::string(configKey) +
                    " entries must be C/C++ macro names or prefix globs ending in *"
            );
        }
        for (const char ch : name) {
            if (!IsMacroNameContinue(ch)) {
                throw std::runtime_error(
                    "MacroCategories." + std::string(configKey) +
                        " entries must be C/C++ macro names or prefix globs ending in *"
                );
            }
        }
    }
}

template <typename Entry>
void MergeConfigList(std::vector<Entry>& inherited, std::optional<std::vector<Entry>>& local) {
    if (!local.has_value()) {
        return;
    }
    for (Entry& entry : *local) {
        if (std::find(inherited.begin(), inherited.end(), entry) == inherited.end()) {
            inherited.push_back(std::move(entry));
        }
    }
}

void ParseIncludeCategories(const std::vector<ConfigLine>& lines, size_t& index, FormatterConfigPatch& patch) {
    std::vector<IncludeGroup> groups;
    const int parentIndent = lines[index].indent;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        if (!StartsWith(line.text, "- ")) {
            continue;
        }
        IncludeGroup group;
        group.priority = static_cast<int>(groups.size()) + 1;
        std::string first = Trim(std::string_view(line.text).substr(2));
        if (!first.empty()) {
            const auto [key, value] = SplitKeyValue(first);
            if (key == "Regex") {
                group.name = UnquoteScalar(value);
                group.regex = std::regex(group.name);
            } else if (key == "Priority") {
                group.priority = ParseInt(value, "IncludeCategories.Priority");
            }
        }
        for (++index; index < lines.size(); ++index) {
            const ConfigLine& child = lines[index];
            if (child.indent <= line.indent) {
                --index;
                break;
            }
            const auto [key, value] = SplitKeyValue(child.text);
            if (key == "Regex") {
                group.name = UnquoteScalar(value);
                group.regex = std::regex(group.name);
            } else if (key == "Priority") {
                group.priority = ParseInt(value, "IncludeCategories.Priority");
            }
        }
        if (group.name.empty()) {
            throw std::runtime_error("IncludeCategories entries require Regex");
        }
        groups.push_back(std::move(group));
    }
    std::sort(groups.begin(), groups.end(), [](const IncludeGroup& left, const IncludeGroup& right) {
        return left.priority < right.priority;
    });
    patch.includeGroups = std::move(groups);
}

void ParseMacroCategories(const std::vector<ConfigLine>& lines, size_t& index, FormatterConfigPatch& patch) {
    const int parentIndent = lines[index].indent;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        const auto [key, value] = SplitKeyValue(line.text);
        const auto category = std::find_if(
            MACRO_CATEGORY_CONFIGS.begin(), MACRO_CATEGORY_CONFIGS.end(), [&key](const MacroCategoryConfig& config) {
                return config.key == key;
            }
        );
        if (category != MACRO_CATEGORY_CONFIGS.end() && value.empty()) {
            MacroCategoryEntries entries = ParseIndentedStringList(lines, index, line.indent);
            ValidateMacroCategoryEntries(key, entries);
            patch.macroCategories[static_cast<size_t>(category - MACRO_CATEGORY_CONFIGS.begin())] = std::move(entries);
        }
    }
}

void ParsePackedSplit(const std::vector<ConfigLine>& lines, size_t& index, FormatterConfigPatch& patch) {
    const int parentIndent = lines[index].indent;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        const auto [key, value] = SplitKeyValue(line.text);
        if (key == "Parameters") {
            const std::string boolean = UnquoteScalar(value);
            if (boolean != "true" && boolean != "false") {
                throw std::runtime_error("PackedSplit.Parameters must be true or false");
            }
            patch.packedSplitParameters = boolean == "true";
        }
    }
}

void ParseStreamShift(const std::vector<ConfigLine>& lines, size_t& index, FormatterConfigPatch& patch) {
    const int parentIndent = lines[index].indent;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        const auto [key, value] = SplitKeyValue(line.text);
        if (key == "ConfigurationMethods" && value.empty()) {
            patch.streamShiftConfigurationMethods = ParseIndentedStringList(lines, index, line.indent);
        }
    }
}

std::vector<BuilderScope> ParseBuilderScopes(const std::vector<ConfigLine>& lines, size_t& index) {
    std::vector<BuilderScope> scopes;
    const int parentIndent = lines[index].indent;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        if (!StartsWith(line.text, "- ")) {
            continue;
        }
        BuilderScope scope;
        const auto readField = [&scope](std::string_view text) {
            const auto [key, value] = SplitKeyValue(text);
            if (key == "Open") {
                scope.open = UnquoteScalar(value);
            } else if (key == "Close") {
                scope.close = UnquoteScalar(value);
            }
        };
        readField(std::string_view(line.text).substr(2));
        for (++index; index < lines.size(); ++index) {
            if (lines[index].indent <= line.indent) {
                --index;
                break;
            }
            readField(lines[index].text);
        }
        if (scope.open.empty() || scope.close.empty()) {
            throw std::runtime_error("BuilderChains.Scopes entries require Open and Close");
        }
        scopes.push_back(std::move(scope));
    }
    return scopes;
}

void ParseBuilderChains(const std::vector<ConfigLine>& lines, size_t& index, FormatterConfigPatch& patch) {
    const int parentIndent = lines[index].indent;
    for (++index; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent <= parentIndent) {
            --index;
            break;
        }
        const auto [name, value] = SplitKeyValue(line.text);
        if (!value.empty()) {
            continue;
        }
        BuilderChainProfile profile;
        profile.name = UnquoteScalar(name);
        for (++index; index < lines.size(); ++index) {
            const ConfigLine& child = lines[index];
            if (child.indent <= line.indent) {
                --index;
                break;
            }
            const auto [key, value] = SplitKeyValue(child.text);
            if (!value.empty()) {
                continue;
            }
            if (key == "EntryCalls") {
                profile.entryCalls = ParseIndentedStringList(lines, index, child.indent);
            } else if (key == "BindToNext") {
                profile.bindToNext = ParseIndentedStringList(lines, index, child.indent);
            } else if (key == "Scopes") {
                profile.scopes = ParseBuilderScopes(lines, index);
            }
        }
        patch.builderChains.push_back(std::move(profile));
    }
}

template <typename Entry>
void MergeBuilderEntries(std::vector<Entry>& inherited, std::vector<Entry> local) {
    std::optional<std::vector<Entry>> entries(std::move(local));
    MergeConfigList(inherited, entries);
}

void MergeBuilderProfiles(std::vector<BuilderChainProfile>& inherited, std::vector<BuilderChainProfile> local) {
    for (auto& profile : local) {
        auto found = std::find_if(inherited.begin(), inherited.end(), [&](const auto& existing) {
            return existing.name == profile.name;
        });
        if (found == inherited.end()) {
            inherited.push_back({.name = profile.name});
            found = inherited.end() - 1;
        }
        MergeBuilderEntries(found->entryCalls, std::move(profile.entryCalls));
        MergeBuilderEntries(found->scopes, std::move(profile.scopes));
        MergeBuilderEntries(found->bindToNext, std::move(profile.bindToNext));
    }
    std::map<std::string, std::string> entries;
    for (const auto& profile : inherited) {
        if (profile.entryCalls.empty()) {
            throw std::runtime_error("BuilderChains." + profile.name + " requires EntryCalls");
        }
        for (const auto& entry : profile.entryCalls) {
            if (entry.empty() || !entries.emplace(entry, profile.name).second) {
                throw std::runtime_error("BuilderChains entry call is empty or shared by multiple profiles: " + entry);
            }
        }
        std::map<std::string, std::string> opens;
        std::vector<std::string> closes;
        for (const auto& scope : profile.scopes) {
            if (!opens.emplace(scope.open, scope.close).second) {
                throw std::runtime_error("BuilderChains scope opener has multiple closing methods: " + scope.open);
            }
            closes.push_back(scope.close);
        }
        for (const auto& [open, close] : opens) {
            if (std::find(closes.begin(), closes.end(), open) != closes.end()) {
                throw std::runtime_error("BuilderChains method both opens and closes a scope: " + open);
            }
        }
        for (const auto& name : profile.bindToNext) {
            if (name.empty() || opens.contains(name) || std::find(closes.begin(), closes.end(), name) != closes.end()) {
                throw std::runtime_error("BuilderChains BindToNext method is empty or has a scope role: " + name);
            }
        }
    }
}

void ParseLintConfig(const std::vector<ConfigLine>& lines, size_t& index, FormatterConfigPatch& patch) {
    if (patch.lintPresent) {
        throw std::runtime_error("duplicate Lint configuration");
    }
    patch.lintPresent = true;
    const int rootIndent = lines[index].indent;
    int lintIndent = -1;
    int optionIndent = -1;
    bool namingSeen = false;
    int namingIndent = -1;
    int ruleIndent = -1;
    NamingRulePatch* rule = nullptr;
    for (++index; index < lines.size(); ++index) {
        const auto& line = lines[index];
        if (line.indent <= rootIndent) {
            --index;
            break;
        }
        const auto [key, value] = SplitKeyValue(line.text);
        if (lintIndent < 0) {
            lintIndent = line.indent;
        }
        if (namingIndent >= 0 && line.indent > namingIndent) {
            if (rule == nullptr || line.indent <= ruleIndent) {
                if (ruleIndent >= 0 && ruleIndent != line.indent) {
                    throw std::runtime_error("inconsistent lint rule indentation");
                }
                optionIndent = -1;
                if (!value.empty() || key.empty()) {
                    throw std::runtime_error("Lint.Naming requires named rule maps");
                }
                for (const auto& existing : patch.naming) {
                    if (existing.name == key) {
                        throw std::runtime_error("duplicate lint naming rule: " + key);
                    }
                }
                patch.naming.push_back({key, {}});
                rule = &patch.naming.back();
                ruleIndent = line.indent;
            } else {
                if (optionIndent < 0) {
                    optionIndent = line.indent;
                }
                if (optionIndent != line.indent) {
                    throw std::runtime_error("lint naming options must be scalars");
                }
                if (key.empty()) {
                    throw std::runtime_error("invalid lint naming option");
                }
                for (const auto& option : rule->options) {
                    if (option.first == key) {
                        throw std::runtime_error("duplicate lint naming option: " + key);
                    }
                }
                rule->options.emplace_back(key, UnquoteScalar(value));
            }
        } else {
            rule = nullptr;
            namingIndent = -1;
            if (line.indent != lintIndent) {
                throw std::runtime_error("inconsistent Lint indentation");
            }
            if (key == "Enabled") {
                if (patch.lintEnabled) {
                    throw std::runtime_error("duplicate Lint.Enabled");
                }
                patch.lintEnabled = ParseLintBoolean(UnquoteScalar(value));
            } else if (key == "Naming" && value.empty()) {
                if (namingSeen) {
                    throw std::runtime_error("duplicate Lint.Naming");
                }
                namingSeen = true;
                namingIndent = line.indent;
            } else {
                throw std::runtime_error("unknown lint configuration: " + key);
            }
        }
    }
}

FormatterConfigPatch ParseFormatterConfigPatch(std::string_view text) {
    FormatterConfigPatch patch;
    const std::vector<ConfigLine> lines = ReadConfigLines(text);
    for (size_t index = 0; index < lines.size(); ++index) {
        const ConfigLine& line = lines[index];
        if (line.indent != 0) {
            continue;
        }
        const auto [key, value] = SplitKeyValue(line.text);
        if (key == "Inherit") {
            patch.inherit = UnquoteScalar(value);
            if (patch.inherit->empty()) {
                throw std::runtime_error("Inherit must be Parent or a non-empty config path");
            }
        } else if (key == "Lint") {
            if (!value.empty()) {
                throw std::runtime_error("Lint requires a map");
            }
            ParseLintConfig(lines, index, patch);
        } else if (key == "ColumnLimit") {
            patch.columnLimit = ParseInt(value, key);
        } else if (key == "IndentWidth") {
            patch.indentWidth = ParseInt(value, key);
        } else if (key == "TabWidth") {
            patch.tabWidth = ParseInt(value, key);
        } else if (key == "SpacesBeforeTrailingComments") {
            patch.spacesBeforeTrailingComments = ParseInt(UnquoteScalar(value), key);
            if (*patch.spacesBeforeTrailingComments < 1) {
                throw std::runtime_error("SpacesBeforeTrailingComments must be positive");
            }
        } else if (key == "SpaceBeforeListColon") {
            const std::string boolean = UnquoteScalar(value);
            if (boolean != "true" && boolean != "false") {
                throw std::runtime_error("SpaceBeforeListColon must be true or false");
            }
            patch.spaceBeforeListColon = boolean == "true";
        } else if (key == "CompactFunctionBodies") {
            const std::string boolean = UnquoteScalar(value);
            if (boolean != "true" && boolean != "false") {
                throw std::runtime_error("CompactFunctionBodies must be true or false");
            }
            patch.compactFunctionBodies = boolean == "true";
        } else if (key == "PackedSplit") {
            if (!value.empty()) {
                throw std::runtime_error("PackedSplit requires a map");
            }
            ParsePackedSplit(lines, index, patch);
        } else if (key == "ColonListStyle") {
            const std::string style = UnquoteScalar(value);
            if (style == "Default") {
                patch.colonListStyle = ColonListStyle::Default;
            } else if (style == "ForceBeforeComma") {
                patch.colonListStyle = ColonListStyle::ForceBeforeComma;
            } else {
                throw std::runtime_error("ColonListStyle must be Default or ForceBeforeComma");
            }
        } else if (key == "TernaryStyle") {
            const std::string style = UnquoteScalar(value);
            if (style == "Default") {
                patch.ternaryStyle = TernaryStyle::Default;
            } else if (style == "OperatorsFirst") {
                patch.ternaryStyle = TernaryStyle::OperatorsFirst;
            } else {
                throw std::runtime_error("TernaryStyle must be Default or OperatorsFirst");
            }
        } else if (key == "MainIncludeChar") {
            patch.mainIncludeQuote = UnquoteScalar(value) == "Quote";
        } else if (key == "IncludeIsMainRegex") {
            patch.mainIncludeRegex = UnquoteScalar(value);
        } else if (key == "IncludeCategories" && value.empty()) {
            ParseIncludeCategories(lines, index, patch);
        } else if (key == "MacroCategories" && value.empty()) {
            ParseMacroCategories(lines, index, patch);
        } else if (key == "StreamShift" && value.empty()) {
            ParseStreamShift(lines, index, patch);
        } else if (key == "BuilderChains" && value.empty()) {
            ParseBuilderChains(lines, index, patch);
        }
    }
    return patch;
}

FormatterConfig ApplyConfigPatch(FormatterConfig config, FormatterConfigPatch patch) {
    if (patch.lintEnabled) {
        config.lint.enabled = *patch.lintEnabled;
    }
    for (const auto& entry : patch.naming) {
        auto rule = std::find_if(config.lint.naming.begin(), config.lint.naming.end(), [&](const auto& value) {
            return value.name == entry.name;
        });
        if (rule == config.lint.naming.end()) {
            config.lint.naming.push_back({entry.name, {}, {}});
            rule = std::prev(config.lint.naming.end());
        }
        for (const auto& [key, value] : entry.options) {
            SetNamingRuleOption(*rule, key, value);
        }
        if (rule->declarations.kinds == 0) {
            throw std::runtime_error("lint rule requires Kinds: " + entry.name);
        }
    }
    if (patch.columnLimit.has_value()) {
        config.columnLimit = *patch.columnLimit;
    }
    if (patch.indentWidth.has_value()) {
        config.indentWidth = *patch.indentWidth;
    }
    if (patch.tabWidth.has_value()) {
        config.tabWidth = *patch.tabWidth;
    }
    if (patch.spacesBeforeTrailingComments.has_value()) {
        config.spacesBeforeTrailingComments = *patch.spacesBeforeTrailingComments;
    }
    if (patch.spaceBeforeListColon.has_value()) {
        config.spaceBeforeListColon = *patch.spaceBeforeListColon;
    }
    if (patch.compactFunctionBodies.has_value()) {
        config.compactFunctionBodies = *patch.compactFunctionBodies;
    }
    if (patch.packedSplitParameters.has_value()) {
        config.packedSplitParameters = *patch.packedSplitParameters;
    }
    if (patch.colonListStyle.has_value()) {
        config.colonListStyle = *patch.colonListStyle;
    }
    if (patch.ternaryStyle.has_value()) {
        config.ternaryStyle = *patch.ternaryStyle;
    }
    if (patch.mainIncludeRegex.has_value()) {
        config.mainIncludeRegex = std::move(*patch.mainIncludeRegex);
    }
    if (patch.mainIncludeQuote.has_value()) {
        config.mainIncludeQuote = *patch.mainIncludeQuote;
    }
    for (size_t index = 0; index < MACRO_CATEGORY_CONFIGS.size(); ++index) {
        MergeConfigList(config.*MACRO_CATEGORY_CONFIGS[index].member, patch.macroCategories[index]);
    }
    MergeConfigList(config.streamShiftConfigurationMethods, patch.streamShiftConfigurationMethods);
    MergeBuilderProfiles(config.builderChains, std::move(patch.builderChains));
    if (patch.includeGroups.has_value()) {
        config.includeGroups = std::move(*patch.includeGroups);
    }
    return config;
}

std::string StartDirectory(std::string_view path) {
    const std::string absolute = AbsolutePath(path);
    if (DirectoryExists(absolute)) {
        return absolute;
    }
    return FilePath(absolute).ParentPath().string();
}

std::optional<std::string> FindUpwards(std::string_view startDirectory, std::string_view fileName) {
    std::string directory = AbsolutePath(startDirectory);
    while (!directory.empty()) {
        const std::string candidate = (FilePath(directory) / fileName).string();
        if (FileExists(candidate)) {
            return candidate;
        }
        const std::string parent = FilePath(directory).ParentPath().string();
        if (parent.empty() || NormalizePathKey(parent) == NormalizePathKey(directory)) {
            break;
        }
        directory = parent;
    }
    return std::nullopt;
}

std::optional<std::string> FindParentConfig(std::string_view configPath) {
    const std::string configDirectory = FilePath(AbsolutePath(configPath)).ParentPath().string();
    const std::string parentDirectory = FilePath(configDirectory).ParentPath().string();
    if (parentDirectory.empty() || NormalizePathKey(parentDirectory) == NormalizePathKey(configDirectory)) {
        return std::nullopt;
    }
    return FindUpwards(parentDirectory, ".cpp-format");
}

std::optional<FormatterConfig> LoadConfigFile(
    std::string_view path, std::string& error, std::vector<std::string>& loadingStack
) {
    const std::string absolutePath = AbsolutePath(path);
    const std::string pathKey = NormalizePathKey(absolutePath);
    if (std::find(loadingStack.begin(), loadingStack.end(), pathKey) != loadingStack.end()) {
        error = "formatter config inheritance cycle at " + absolutePath;
        return std::nullopt;
    }

    loadingStack.push_back(pathKey);
    const std::optional<std::string> text = FileExists(absolutePath) ? ReadFileBinary(absolutePath) : std::nullopt;
    if (!text.has_value()) {
        error = "could not read formatter config: " + absolutePath;
        loadingStack.pop_back();
        return std::nullopt;
    }
    FormatterConfigPatch patch;
    try {
        patch = ParseFormatterConfigPatch(*text);
    } catch (const std::exception& exception) {
        error = "invalid formatter config " + absolutePath + ": " + exception.what();
        loadingStack.pop_back();
        return std::nullopt;
    }

    FormatterConfig config;
    if (patch.inherit.has_value()) {
        const std::optional<std::string> parentConfigPath = *patch.inherit == "Parent" ?
            FindParentConfig(absolutePath) :
            (FilePath(absolutePath).ParentPath() / NormalizeSeparators(*patch.inherit)).string();
        if (parentConfigPath.has_value()) {
            std::optional<FormatterConfig> parentConfig = LoadConfigFile(*parentConfigPath, error, loadingStack);
            if (!parentConfig.has_value()) {
                loadingStack.pop_back();
                return std::nullopt;
            }
            config = std::move(*parentConfig);
        }
    }

    try {
        config = ApplyConfigPatch(std::move(config), std::move(patch));
    } catch (const std::exception& exception) {
        error = "invalid formatter config " + absolutePath + ": " + exception.what();
        loadingStack.pop_back();
        return std::nullopt;
    }
    loadingStack.pop_back();
    return config;
}

std::optional<FormatterConfig> LoadConfigFile(std::string_view path, std::string& error) {
    std::vector<std::string> loadingStack;
    return LoadConfigFile(path, error, loadingStack);
}

FormatterIgnoreFile ParseIgnoreFile(std::string_view path, std::string_view text) {
    FormatterIgnoreFile ignore;
    ignore.path = AbsolutePath(path);
    ignore.directory = FilePath(ignore.path).ParentPath().string();
    for (const std::string& line : SplitLines(text)) {
        std::string entry = StripYamlComment(line);
        entry = NormalizeSeparators(entry);
        while (StartsWith(entry, "./")) {
            entry.erase(0, 2);
        }
        while (!entry.empty() && entry.back() == '/') {
            entry.pop_back();
        }
        if (!entry.empty()) {
            ignore.entries.push_back(ToLower(entry));
        }
    }
    return ignore;
}

std::optional<FormatterIgnoreFile> LoadIgnoreFile(std::string_view path, std::string& error) {
    const std::optional<std::string> text = ReadFileBinary(path);
    if (!text.has_value()) {
        error = "could not read formatter ignore file: " + std::string(path);
        return std::nullopt;
    }
    return ParseIgnoreFile(path, *text);
}

}  // namespace

bool FormatterIgnoreFile::Ignores(std::string_view filePath) const {
    const std::string relative = ToLower(NormalizeSeparators(RelativePath(filePath, directory)));
    const std::vector<std::string> parts = Split(relative, '/');
    for (const std::string& entry : entries) {
        if (Contains(entry, "/")) {
            if (relative == entry || StartsWith(relative, entry + "/")) {
                return true;
            }
            continue;
        }
        for (const std::string& part : parts) {
            if (part == entry) {
                return true;
            }
        }
    }
    return false;
}

FormatStyleCache::FormatStyleCache(std::optional<std::string> explicitConfigPath) :
    explicitConfigPath_(std::move(explicitConfigPath)) {}

const FormatterConfig* FormatStyleCache::ConfigForPath(std::string_view path, std::string& error) {
    if (explicitConfigPath_.has_value()) {
        if (!explicitConfig_.has_value()) {
            explicitConfig_ = LoadConfigFile(*explicitConfigPath_, error);
        }
        return explicitConfig_.has_value() ? &*explicitConfig_ : nullptr;
    }

    const std::string start = StartDirectory(path);
    const std::string startKey = NormalizePathKey(start);
    auto cachedSearch = configSearchCache_.find(startKey);
    if (cachedSearch == configSearchCache_.end()) {
        cachedSearch = configSearchCache_.emplace(startKey, FindUpwards(start, ".cpp-format")).first;
    }
    if (!cachedSearch->second.has_value()) {
        error = "missing formatter config .cpp-format while searching upward from " + start;
        return nullptr;
    }

    const std::string configPath = AbsolutePath(*cachedSearch->second);
    const std::string configKey = NormalizePathKey(configPath);
    auto cachedConfig = configsByPath_.find(configKey);
    if (cachedConfig == configsByPath_.end()) {
        std::optional<FormatterConfig> loaded = LoadConfigFile(configPath, error);
        if (!loaded.has_value()) {
            return nullptr;
        }
        cachedConfig = configsByPath_.emplace(configKey, std::move(*loaded)).first;
    }
    return &cachedConfig->second;
}

bool FormatStyleCache::IsIgnored(std::string_view path, std::string& error) {
    const std::string start = StartDirectory(path);
    const std::string startKey = NormalizePathKey(start);
    auto cachedSearch = ignoreSearchCache_.find(startKey);
    if (cachedSearch == ignoreSearchCache_.end()) {
        cachedSearch = ignoreSearchCache_.emplace(startKey, FindUpwards(start, ".cpp-format-ignore")).first;
    }
    if (!cachedSearch->second.has_value()) {
        return false;
    }

    const std::string ignorePath = AbsolutePath(*cachedSearch->second);
    const std::string ignoreKey = NormalizePathKey(ignorePath);
    auto cachedIgnore = ignoresByPath_.find(ignoreKey);
    if (cachedIgnore == ignoresByPath_.end()) {
        std::optional<FormatterIgnoreFile> loaded = LoadIgnoreFile(ignorePath, error);
        if (!loaded.has_value()) {
            return false;
        }
        cachedIgnore = ignoresByPath_.emplace(ignoreKey, std::move(*loaded)).first;
    }
    return cachedIgnore->second.Ignores(path);
}

bool SaveMacroConfigurationSuggestions(
    std::string_view path,
    const std::vector<MacroConfigurationSuggestion>& suggestions,
    size_t& added,
    std::string& error
) {
    added = 0;
    if (suggestions.empty()) {
        return true;
    }
    std::string text;
    FormatterConfig config;
    if (FileExists(path)) {
        std::vector<std::string> stack;
        auto loaded = LoadConfigFile(path, error, stack);
        if (!loaded) {
            return false;
        }
        config = std::move(*loaded);
        auto original = ReadFileBinary(path);
        if (!original) {
            error = "could not read formatter config: " + std::string(path);
            return false;
        }
        text = std::move(*original);
    }
    const std::string newline = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    for (const auto& suggestion : suggestions) {
        const auto category =
            std::find_if(MACRO_CATEGORY_CONFIGS.begin(), MACRO_CATEGORY_CONFIGS.end(), [&](const auto& entry) {
                return entry.key == suggestion.category;
            });
        if (category == MACRO_CATEGORY_CONFIGS.end()) {
            error = "unknown inferred macro category: " + suggestion.category;
            return false;
        }
        auto& names = config.*category->member;
        if (std::any_of(names.begin(), names.end(), [&](const std::string& name) {
            return name == suggestion.name ||
                (name.ends_with('*') && suggestion.name.starts_with(std::string_view(name).substr(0, name.size() - 1)));
        })) {
            continue;
        }
        // Locate the last applicable section, matching the reader's override semantics.
        size_t macroOffset = std::string::npos;
        size_t categoryOffset = std::string::npos;
        int macroIndent = 0;
        int categoryIndent = 2;
        bool inMacros = false;
        if (!text.empty() && text.back() != '\n') {
            text += newline;
        }
        for (size_t offset = 0; offset < text.size();) {
            const size_t end = text.find('\n', offset);
            const size_t next = end == std::string::npos ? text.size() : end + 1;
            const std::string_view line(text.data() + offset, next - offset);
            const std::string stripped = StripYamlComment(line);
            if (!stripped.empty()) {
                const int indent = CountIndent(line);
                const auto [key, value] = SplitKeyValue(stripped);
                if (inMacros && indent <= macroIndent) {
                    inMacros = false;
                }
                if (key == "MacroCategories" && indent == 0) {
                    if (!value.empty()) {
                        error = "--auto-config requires a block-style MacroCategories section in " + std::string(path);
                        return false;
                    }
                    macroOffset = next;
                    macroIndent = indent;
                    inMacros = true;
                } else if (inMacros && key == suggestion.category && value.empty()) {
                    categoryOffset = next;
                    categoryIndent = indent;
                }
            }
            offset = next;
        }
        if (categoryOffset != std::string::npos) {
            text.insert(categoryOffset, std::string(categoryIndent + 2, ' ') + "- " + suggestion.name + newline);
        } else {
            if (macroOffset == std::string::npos) {
                text += "MacroCategories:" + newline;
                macroOffset = text.size();
            }
            text.insert(macroOffset, "  " + suggestion.category + ":" + newline + "    - " + suggestion.name + newline);
        }
        names.push_back(suggestion.name);
        ++added;
    }
    if (added != 0 && !WriteFileBinary(path, text)) {
        error = "could not write formatter config: " + std::string(path);
        return false;
    }
    return true;
}
