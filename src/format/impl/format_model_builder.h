#pragma once

#include <memory>
#include <string>
#include <tree_sitter/api.h>

#include "format/impl/format_model.h"

ParseResult ValidateParseTree(TSNode root, std::string_view source);

FormatModel BuildFormatModel(TSNode root, std::unique_ptr<std::string> sourceText, const FormatterConfig& config);
