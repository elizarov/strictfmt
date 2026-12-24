#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <tree_sitter/api.h>
#include "format/impl/format_config.h"

// The callback returns a new, caller-owned tree. Trials never format or alter input.
using ConfigTrialParser = std::function<TSTree*(const FormatterConfig&)>;

struct MacroConfigurationDiagnostics {
    std::string message;
    bool replacesRecoveryErrors = false;
};

MacroConfigurationDiagnostics SuggestMacroConfiguration(
    TSNode root,
    std::string_view source,
    const FormatterConfig& config,
    const ConfigTrialParser& parse,
    std::vector<MacroConfigurationSuggestion>* entries = nullptr
);

void PrintMacroConfigurationTip(FILE* output, const std::vector<MacroConfigurationSuggestion>& suggestions);
