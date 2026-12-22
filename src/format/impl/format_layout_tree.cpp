#include "format/impl/format_layout_tree.h"

#include <algorithm>
#include <stdexcept>

#include "format/impl/format_break_model_builder.h"
#include "format/impl/format_layout_projection.h"
#include "format/impl/format_list_continuation.h"
#include "format/impl/format_chain_continuation.h"
#include "format/impl/format_config.h"

FormatLayoutTree::FormatLayoutTree(
    std::span<const PrintToken> tokens, std::span<const SyntaxNode> syntaxNodes, const FormatterConfig* config
) :
    tokens_(tokens),
    config_(config),
    syntaxNodes_(syntaxNodes),
    ownerByNode_(syntaxNodes.size()),
    syntaxWorkspace_(syntaxNodes)
{
    owners_.reserve((syntaxNodes.empty() ? tokens.size() : syntaxNodes.size()) + 1);
    if (syntaxNodes.empty()) {
        ownerIds_.Reserve(tokens.size());
    }
    owners_.push_back({});
    for (size_t index = 0; index < tokens.size(); ++index) {
        const FormatLayoutOwnerId id = AddOwner(tokens[index].node);
        if (id != 0) {
            FormatLayoutOwner& owner = owners_[id];
            ++owner.tokenCount;
            owner.begin = std::min(owner.begin, index);
            owner.end = index + 1;
        }
    }
    // Parents are created before children. Propagating each finished range once
    // is equivalent to walking every token's ancestors, without repeated updates.
    for (size_t id = owners_.size(); --id > 0;) {
        const FormatLayoutOwner& owner = owners_[id];
        if (owner.parent != 0) {
            FormatLayoutOwner& parent = owners_[owner.parent];
            parent.begin = std::min(parent.begin, owner.begin);
            parent.end = std::max(parent.end, owner.end);
            parent.tokenCount += owner.tokenCount;
        }
    }
    structuralIndents_.resize(owners_.size());
    lists_ = std::make_unique<FormatListContinuation>(*this, config);
    chains_ = std::make_unique<FormatChainContinuation>(*this);
}

FormatLayoutTree::~FormatLayoutTree() = default;
FormatListContinuation& FormatLayoutTree::Lists() { return *lists_; }
FormatChainContinuation& FormatLayoutTree::Chains() { return *chains_; }

FormatLayoutOwnerId FormatLayoutTree::AddOwner(const SyntaxNode* syntax) {
    if (syntax == nullptr) {
        return 0;
    }
    if (const auto found = FindOwner(syntax)) {
        return found;
    }
    const FormatLayoutOwnerId parent = AddOwner(syntax->parent);
    const FormatLayoutOwnerId id = owners_.size();
    owners_.push_back({.parent = parent, .syntax = syntax, .begin = tokens_.size()});
    if (syntaxNodes_.empty()) {
        ownerIds_.Insert(syntax, id);
    } else {
        ownerByNode_[static_cast<size_t>(syntax - syntaxNodes_.data())] = id;
    }
    return id;
}

std::span<const PrintToken> FormatLayoutTree::Tokens() const { return tokens_; }
const FormatLayoutOwner& FormatLayoutTree::Owner(FormatLayoutOwnerId id) const { return owners_.at(id); }

FormatLayoutOwnerId FormatLayoutTree::FindOwner(const SyntaxNode* syntax) const {
    if (!syntaxNodes_.empty()) {
        // The parsed model's node storage is contiguous and immutable. External
        // syntax queries still return no owner without subtracting unrelated pointers.
        const auto offset =
            reinterpret_cast<std::uintptr_t>(syntax) - reinterpret_cast<std::uintptr_t>(syntaxNodes_.data());
        return offset < syntaxNodes_.size_bytes() ? ownerByNode_[offset / sizeof(SyntaxNode)] : 0;
    }
    const auto* found = ownerIds_.Find(syntax);
    return found == nullptr ? 0 : *found;
}

FormatLayoutOwnerId FormatLayoutTree::SourceItem(const SyntaxNode* syntax) const {
    for (auto id = FindOwner(syntax); id != 0; id = owners_[id].parent) {
        const auto parent = owners_[id].parent;
        if (parent != 0 && SyntaxNodeHasClass(*owners_[parent].syntax, SyntaxNodeClass::SourceItemScope)) {
            return id;
        }
    }
    return 0;
}

void FormatLayoutTree::BeginToken(const PrintToken& token, int structuralIndent) {
    for (auto id = FindOwner(token.node); id != 0 && !structuralIndents_[id]; id = owners_[id].parent) {
        structuralIndents_[id] = structuralIndent;
    }
}

void FormatLayoutTree::ConstrainBodyHeader(
    FormatLayoutRegionContext& context, std::span<const PrintToken> tokens
) const {
    if (tokens.empty()) {
        return;
    }
    for (const auto& token : tokens) {
        const auto* body = token.node == nullptr ? nullptr : token.node->parent;
        const auto* declaration = body == nullptr ? nullptr : body->parent;
        if (
            token.node == nullptr ||
            token.node->kind != SyntaxNodeKind::LeftBrace ||
            declaration == nullptr ||
            !SyntaxNodeHasClass(*body, SyntaxNodeClass::CompoundBlock) || (
                declaration->kind != SyntaxNodeKind::FunctionDefinition &&
                !SyntaxNodeHasClass(*declaration, SyntaxNodeClass::DeclaredTypeSpecifier)
            )
        ) {
            continue;
        }
        const auto owner = FindOwner(declaration);
        if (owner == 0 || owners_[owner].begin >= tokens.front().sourceIndex) {
            continue;
        }
        if (!structuralIndents_[owner]) {
            throw std::logic_error("layout header owner has no structural indentation");
        }
        context.continuedBodyHeader = body;
        context.continuedBodyHeaderOwnerIndent = *structuralIndents_[owner];
        return;
    }
}

const FormatBreakModel& FormatLayoutTree::CompleteModel(FormatLayoutOwnerId owner) {
    const auto found = completeModels_.find(owner);
    if (found != completeModels_.end()) {
        return found->second;
    }
    const FormatLayoutOwner& item = owners_.at(owner);
    return completeModels_
        .emplace(owner, BuildFormatBreakModel(
            tokens_.subspan(item.begin, item.end - item.begin),
            syntaxNodes_.empty() ? nullptr : &syntaxWorkspace_,
            &modelStorage_,
            config_
        ))
        .first
        ->second;
}

FormatLayoutRegion& FormatLayoutTree::AddRegion(
    std::span<const PrintToken> tokens, const FormatLayoutRegionContext& context
) {
    FormatLayoutRegion& region = regions_.emplace_back();
    region.owner = tokens.empty() ? 0 : SourceItem(tokens.front().node);
    region.tokens.assign(tokens.begin(), tokens.end());
    auto common = tokens.empty() ? 0 : FindOwner(tokens.front().node);
    for (const auto& token : tokens) {
        const auto& owner = owners_[common];
        // A gapless source range proves containment without walking the token's
        // ancestors again. Reordered selections retain their original positions.
        if (
            owner.tokenCount == owner.end - owner.begin &&
            token.sourceIndex >= owner.begin &&
            token.sourceIndex < owner.end &&
            token.sourceIndex < tokens_.size() &&
            tokens_[token.sourceIndex].node == token.node
        ) {
            continue;
        }
        auto other = FindOwner(token.node);
        while (common != other) {
            if (common > other) {
                common = owners_[common].parent;
            } else {
                other = owners_[other].parent;
            }
        }
    }
    if (
        config_ != nullptr &&
        !config_->builderChains.empty() &&
        region.owner != 0 &&
        CompleteModel(region.owner).hasBuilderChains
    ) {
        // A segment can end before a closing builder call. Classify roles on the
        // complete source item so every projection sees the same scope stack.
        common = region.owner;
    }
    region.model = ProjectFormatLayout(
        CompleteModel(common),
        region.tokens,
        context,
        syntaxNodes_.empty() ? nullptr : &syntaxWorkspace_,
        &modelStorage_
    );
    return region;
}

void FormatLayoutTree::Complete(FormatLayoutProgram program) {
    if (program_) {
        throw std::logic_error("layout tree is already complete");
    }
    program_ = std::move(program);
}
const FormatLayoutProgram& FormatLayoutTree::Program() const { return program_.value(); }
void FormatLayoutTree::RecordBlockIndent(const SyntaxNode* token, int indent) {
    blockIndents_.insert_or_assign(token, indent);
}
std::optional<int> FormatLayoutTree::BlockIndent(const SyntaxNode* token) const {
    const auto found = blockIndents_.find(token);
    return found == blockIndents_.end() ? std::nullopt : std::optional(found->second);
}
