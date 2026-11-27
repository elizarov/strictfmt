#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <tree_sitter/api.h>

std::vector<TSNode> CollectParseProblems(TSNode root);
std::string FormatSourcePointer(std::string_view source, size_t offset);
