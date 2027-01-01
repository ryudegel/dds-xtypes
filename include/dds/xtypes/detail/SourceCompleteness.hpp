// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopeSession.hpp"
#include "TypeArena.hpp"
#include "SourceUsage.hpp"
#include <unordered_map>

namespace dds::xtypes::detail {
// IDL 4.2 7.4.1.4 source-time completeness, not graph storage recursion.
// A syntactically closed aggregate may still depend on an open/forward one.
enum class SourceTypeStatus { Complete, IncompleteAggregate, IncompleteSequence, Unavailable };
struct SourceDefinitionOptions {
    // Explicit frontend evidence for an inline constructed member/branch type.
    // Entries are strictly increasing local declaration-order indices.
    std::vector<std::size_t> inline_members;
    // Optional original IDL tokens for local members/branches/flags/fields.
    // Empty means the descriptor names themselves are unescaped tokens.
    std::vector<std::string> member_tokens = {};
    SourceUsageSettings usage = {};
};
class SourceCompleteness final {
public:
    SourceCompleteness(const TypeArenaBuilder& arena, const ScopeSession& scope, std::size_t steps)
        : arena_(arena), scope_(scope), steps_(steps) {}
    SourceCompleteness(const SourceCompleteness&) = delete;
    SourceCompleteness& operator=(const SourceCompleteness&) = delete;
    SourceTypeStatus status(NodeId id) {
        auto remaining = steps_;
        return classify(id, remaining);
    }
    void validate(NodeId id, const TypeSpec& spec, const SourceDefinitionOptions& options) {
        auto remaining = steps_;
        // Negative evidence is valid only during this immutable validation.
        // Repeated member roots share a result, but closing a declaration
        // between calls can make the same root complete.
        std::unordered_map<NodeId, SourceTypeStatus> incomplete;
        const auto member_status = [&](NodeId node) {
            const auto found = incomplete.find(node);
            if (found != incomplete.end()) {
                debit(remaining);
                return found->second;
            }
            const auto state = classify(node, remaining);
            if (state != SourceTypeStatus::Complete) incomplete.emplace(node, state);
            return state;
        };
        std::visit([&](const auto& s) {
            using T = std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T, StructSpec> || std::is_same_v<T, UnionSpec>) {
                if (s.base) require_complete(*s.base, remaining);
                if constexpr (std::is_same_v<T, UnionSpec>) require_complete(s.discriminator, remaining);
                const auto& members = [&]() -> const auto& {
                    if constexpr (std::is_same_v<T, StructSpec>) return s.members;
                    else return s.branches;
                }();
                std::size_t next = 0;
                for (std::size_t i = 0; i < members.size(); ++i) {
                    const bool inlined = next < options.inline_members.size() && options.inline_members[next] == i;
                    if (inlined) {
                        validate_inline(id, members[i].type);
                        ++next;
                    }
                    const auto state = member_status(members[i].type);
                    if (state != SourceTypeStatus::Complete && state != SourceTypeStatus::IncompleteSequence &&
                        !((inlined || members[i].external) && state == SourceTypeStatus::IncompleteAggregate))
                        throw std::invalid_argument("incomplete aggregate member type");
                }
                if (next != options.inline_members.size()) throw std::invalid_argument("inline member evidence order/index");
            } else {
                if (!options.inline_members.empty()) throw std::invalid_argument("inline member evidence on non-aggregate");
                if constexpr (std::is_same_v<T, SequenceSpec>) {
                    if (classify(s.element, remaining) == SourceTypeStatus::Unavailable)
                        throw std::invalid_argument("unavailable sequence element type");
                } else if constexpr (std::is_same_v<T, AliasSpec>) {
                    const auto state = classify(s.base, remaining);
                    // The typedef introducing an anonymous sequence is legal;
                    // aliasing an already named incomplete type is not assumed legal.
                    if (state != SourceTypeStatus::Complete &&
                        !(state == SourceTypeStatus::IncompleteSequence && !scope_.symbol_for(s.base) &&
                          std::holds_alternative<SequenceSpec>(arena_.defined_at(s.base))))
                        throw std::invalid_argument("incomplete typedef target");
                } else if constexpr (std::is_same_v<T, ArraySpec>) require_complete(s.element, remaining);
                else if constexpr (std::is_same_v<T, MapSpec>) {
                    require_complete(s.key, remaining);
                    require_complete(s.element, remaining);
                } else if constexpr (std::is_same_v<T, BitsetSpec>) {
                    if (s.base) require_complete(*s.base, remaining);
                }
            }
        }, spec);
    }
private:
    static void debit(std::size_t& remaining) {
        if (!remaining) throw std::length_error("source completeness work budget");
        --remaining;
    }
    static bool aggregate(ScopeSymbolKind kind) noexcept {
        return kind == ScopeSymbolKind::Structure || kind == ScopeSymbolKind::Union;
    }
    bool closed(NodeId id) const {
        const auto symbol = scope_.symbol_for(id);
        return !symbol || !aggregate(scope_.at(*symbol).kind) || scope_.at(*symbol).state == DeclarationState::Complete;
    }
    // Positive proofs are monotonic in the append-only builder. Do not cache
    // incomplete results; closing a declaration can complete an entire cycle.
    bool complete(NodeId root, std::size_t& remaining) {
        proven_.resize(arena_.size(), false);
        std::unordered_set<NodeId> visited;
        std::vector<NodeId> work;
        const auto enqueue = [&](NodeId id) {
            debit(remaining);
            if (!proven_.at(id) && visited.insert(id).second) work.push_back(id);
        };
        enqueue(root);
        for (std::size_t i = 0; i < work.size(); ++i) {
            const auto id = work[i];
            if (!closed(id) || !arena_.try_defined_at(id)) return false;
            for (const auto& dependency : arena_.defined_dependencies(id)) enqueue(dependency.target);
        }
        for (auto id : work) proven_[id] = true;
        return true;
    }
    SourceTypeStatus classify(NodeId id, std::size_t& remaining) {
        if (complete(id, remaining)) return SourceTypeStatus::Complete;
        for (;;) {
            debit(remaining);
            const auto* spec = arena_.try_defined_at(id);
            if (!spec) {
                const auto symbol = scope_.symbol_for(id);
                if (symbol && aggregate(scope_.at(*symbol).kind) && !closed(id))
                    return SourceTypeStatus::IncompleteAggregate;
                return SourceTypeStatus::Unavailable;
            }
            if (const auto* alias = std::get_if<AliasSpec>(spec)) { id = alias->base; continue; }
            if (std::holds_alternative<SequenceSpec>(*spec)) return SourceTypeStatus::IncompleteSequence;
            if (std::holds_alternative<StructSpec>(*spec) || std::holds_alternative<UnionSpec>(*spec))
                return SourceTypeStatus::IncompleteAggregate;
            return SourceTypeStatus::Unavailable;
        }
    }
    void require_complete(NodeId id, std::size_t& remaining) {
        if (classify(id, remaining) != SourceTypeStatus::Complete) throw std::invalid_argument("complete type required");
    }
    void validate_inline(NodeId owner, NodeId child) const {
        const auto parent = scope_.symbol_for(owner), symbol = scope_.symbol_for(child);
        if (!parent || !symbol || scope_.at(*symbol).parent != *parent ||
            !aggregate(scope_.at(*symbol).kind) || !closed(child) || !arena_.try_defined_at(child))
            throw std::invalid_argument("inline constructed member evidence mismatch");
    }
    const TypeArenaBuilder& arena_;
    const ScopeSession& scope_;
    const std::size_t steps_;
    std::vector<bool> proven_;
};
} // namespace dds::xtypes::detail
