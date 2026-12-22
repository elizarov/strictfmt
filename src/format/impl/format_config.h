#pragma once

#include <map>
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include "lint/lint_config.h"

struct IncludeGroup {
    std::string name;
    std::regex regex;
    int priority = 0;
};

struct BuilderScope {
    std::string open;
    std::string close;

    bool operator==(const BuilderScope&) const = default;
};

struct BuilderChainProfile {
    std::string name;
    std::vector<std::string> entryCalls;
    std::vector<BuilderScope> scopes;
    std::vector<std::string> bindToNext;
};

struct MacroConfigurationSuggestion {
    std::string category;
    std::string name;
};

// Merge inferred entries without changing unrelated configuration text.
bool SaveMacroConfigurationSuggestions(
    std::string_view path,
    const std::vector<MacroConfigurationSuggestion>& suggestions,
    size_t& added,
    std::string& error
);

enum class ColonListStyle {
    Default,
    ForceBeforeComma,
};

enum class TernaryStyle {
    Default,
    OperatorsFirst,
};

struct FormatterConfig {
    LintConfig lint;
    int columnLimit = 120;
    int indentWidth = 4;
    int tabWidth = 4;
    int spacesBeforeTrailingComments = 2;
    bool spaceBeforeListColon = true;
    bool compactFunctionBodies = true;
    bool packedSplitParameters = true;
    ColonListStyle colonListStyle = ColonListStyle::Default;
    TernaryStyle ternaryStyle = TernaryStyle::Default;
    std::string mainIncludeRegex = "(Test)?$";
    bool mainIncludeQuote = true;
    std::vector<std::string> expressionContinuationMacros;
    std::vector<std::string> expressionPrefixMacros;
    std::vector<std::string> declarationModifierMacros;
    std::vector<std::string> statementPrefixMacros;
    std::vector<std::string> ifHeaderMacros;
    std::vector<std::string> methodDeclarationMacros;
    std::vector<std::string> itemMacros;
    std::vector<std::string> itemSuffixMacros;
    std::vector<std::string> namespaceMacros;
    std::vector<std::string> classBeginMacros;
    std::vector<std::string> classEndMacros;
    std::vector<std::string> statementArgumentMacros;
    std::vector<std::string> typeSpecifierMacros;
    std::vector<std::string> preprocessorArgumentMacros;
    std::vector<std::string> streamShiftConfigurationMethods;
    std::vector<BuilderChainProfile> builderChains;
    std::vector<IncludeGroup> includeGroups;
};

struct FormatterIgnoreFile {
    std::string path;
    std::string directory;
    std::vector<std::string> entries;

    bool Ignores(std::string_view filePath) const;
};

class FormatStyleCache {
public:
    explicit FormatStyleCache(std::optional<std::string> explicitConfigPath);

    const FormatterConfig* ConfigForPath(std::string_view path, std::string& error);
    bool IsIgnored(std::string_view path, std::string& error);

private:
    std::optional<std::string> explicitConfigPath_;
    std::optional<FormatterConfig> explicitConfig_;
    std::map<std::string, FormatterConfig> configsByPath_;
    std::map<std::string, FormatterIgnoreFile> ignoresByPath_;
    std::map<std::string, std::optional<std::string>> configSearchCache_;
    std::map<std::string, std::optional<std::string>> ignoreSearchCache_;
};
