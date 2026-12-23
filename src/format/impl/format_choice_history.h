#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

#include "format/impl/format_break_solution.h"

// Immutable, arena-owned choice histories shared by solver candidates. Handles
// belong to this arena and remain valid until it is destroyed. Appending and
// concatenating preserve old handles. Lookup uses the last matching record;
// materialization keeps the first choice/render base per node and deduplicates
// attached operators. This module owns no candidate costs or layout search.
class FormatChoiceHistory {
public:
    struct Entry;

    using Handle = const Entry*;

    FormatChoiceHistory();
    ~FormatChoiceHistory();
    Handle Concat(Handle left, Handle right);
    Handle AddChoice(
        Handle history, int nodeId, FormatBreakChoice choice, int indentLevel = -1, int chainBaseIndent = -1
    );
    Handle AddAttachedOperator(Handle history, std::uint32_t sourceIndex);
    Handle AddOperatorIndent(Handle history, std::uint32_t sourceIndex, int indent);
    std::optional<FormatBreakChoice> Find(Handle history, int nodeId);
    static FormatBreakSolution Materialize(Handle history, size_t choiceCount);

private:
    struct Impl;

    std::unique_ptr<Impl> impl_;
};
