#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "format/impl/format_break_model.h"

// Materialized segment layout shared by solving, lowering and diagnostics. Node-indexed vectors retain default entries for decisions
// not explicitly selected; operator identities use original token source indexes.
struct FormatBreakSolution {
    std::vector<FormatBreakChoice> choices;
    // Selected structural choices record the render base used to solve their node.
    std::vector<int> indentLevels;
    // Selected chain continuation bases may depend on the condition's final line.
    std::vector<int> chainBaseIndents;
    // Selected operator indents, ordered by source index, for conditions that wrap independently.
    std::vector<std::pair<std::uint32_t, int>> chainOperatorIndents;
    // Operators whose adjacent operands form a selected literal-value pair.
    std::vector<std::uint32_t> attachedChainOperators;
    // Lists whose trailing comma was removed before selecting the final layout.
    std::vector<int> omittedTrailingCommaNodes;
};

inline int FormatSelectedOperatorIndent(const FormatBreakSolution& solution, std::uint32_t sourceIndex, int fallback) {
    const auto found = std::lower_bound(
        solution.chainOperatorIndents.begin(),
        solution.chainOperatorIndents.end(),
        sourceIndex,
        [](const auto& entry, std::uint32_t index) { return entry.first < index; }
    );
    return found != solution.chainOperatorIndents.end() && found->first == sourceIndex ? found->second : fallback;
}
