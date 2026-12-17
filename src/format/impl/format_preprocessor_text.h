#pragma once

#include <optional>
#include <string>
#include <string_view>

struct FormatPreprocessorTextPolicy {
    std::optional<int> payloadIndent;
    int indentWidth = 4;
    int tabWidth = 4;
    int spacesBeforeTrailingComments = 2;
};

// Canonicalizes directive spelling and comment spacing in an identified source
// region. With payloadIndent, preserves source lines, places directives at column
// zero, and indents payload lines. Enclosing syntax, mandatory breaks, and raw
// macro replacement layout remain the caller's responsibility.
std::string FormatPreprocessorText(std::string_view text, const FormatPreprocessorTextPolicy& policy = {});
