#include "format/impl/format_parse_diagnostics.h"
#include <algorithm>

#include "syntax/tree_sitter.h"
#include "util/utf8.h"

namespace {

void AppendProblems(TSNode node, std::vector<TSNode>& problems) {
    if (ts_node_is_missing(node) || NodeType(node) == "ERROR") {
        problems.push_back(node);
        return;
    }
    if (!ts_node_has_error(node)) {
        return;
    }
    VisitChildren(node, [&](TSNode child, std::string_view) { AppendProblems(child, problems); });
}

}  // namespace

std::vector<TSNode> CollectParseProblems(TSNode root) {
    std::vector<TSNode> problems;
    AppendProblems(root, problems);
    return problems;
}

std::string FormatSourcePointer(std::string_view source, size_t offset) {
    offset = std::min(offset, source.size());
    const size_t previous = source.substr(0, offset).find_last_of("\r\n");
    const size_t start = previous == std::string_view::npos ? 0 : previous + 1;
    size_t end = source.find_first_of("\r\n", offset);
    if (end == std::string_view::npos) {
        end = source.size();
    }
    const std::string line(source.substr(start, end - start));
    const auto prefix = source.substr(start, offset - start);
    // Preserve tabs in both lines so the terminal uses the same tab stops.
    std::string pointer;
    size_t begin = 0;
    while (begin < prefix.size()) {
        size_t tab = prefix.find('\t', begin);
        if (tab == std::string::npos) {
            tab = prefix.size();
        }
        pointer.append(Utf8CharacterCount(std::string_view(prefix).substr(begin, tab - begin)), ' ');
        if (tab < prefix.size()) {
            pointer += '\t';
        }
        begin = tab + 1;
    }
    return "\n  | " + line + "\n  | " + pointer + "^";
}
