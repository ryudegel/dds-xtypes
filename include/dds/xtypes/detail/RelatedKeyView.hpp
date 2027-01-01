// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeArena.hpp"
#include <vector>
#include <utility>

namespace dds::xtypes::detail {
// Local semantic views for XTypes 1.3 7.2.2.4.6/.7, not wire projections.
// Retain the original arena; no synthetic type identity or recursive copy.
enum class RelatedKeyKind { Erased, Holder };
class RelatedKeyView final {
public:
    RelatedKeyView(TypeArena::Ref arena, NodeId id, RelatedKeyKind kind,
                   std::size_t steps = 1000000)
        : arena_(std::move(arena)), kind_(kind) {
        if (!arena_) throw std::invalid_argument("null related key arena");
        if (kind != RelatedKeyKind::Erased && kind != RelatedKeyKind::Holder)
            throw std::invalid_argument("related key kind");
        root_ = resolve_alias_node(id, [&](NodeId node) -> const TypeSpec& {
            return arena_->at(node);
        }, steps);
        const auto& spec = arena_->at(root_);
        if (std::holds_alternative<UnionSpec>(spec)) {
            union_ = true;
            explicit_key_ = arena_->union_discriminator_is_key(root_);
            return;
        }
        if (!std::holds_alternative<StructSpec>(spec))
            throw std::invalid_argument("related key view requires structure or union");
        const auto charge = [&] {
            if (!steps) throw std::length_error("related key view budget");
            --steps;
        };
        std::vector<NodeId> chain;
        for (std::optional<NodeId> current = root_; current;) {
            // Base links may name aliases; retain the actual declaring node.
            const auto owner = resolve_alias_node(*current, [&](NodeId node) -> const TypeSpec& {
                return arena_->at(node);
            }, steps);
            const auto& st = std::get<StructSpec>(arena_->at(owner));
            chain.push_back(owner);
            for (const auto& member : st.members) {
                charge();
                explicit_key_ = explicit_key_ || member.key;
            }
            current = st.base;
        }
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
            const auto& st = std::get<StructSpec>(arena_->at(*it));
            for (std::size_t i = 0; i < st.members.size(); ++i) {
                charge();
                if (kind_ == RelatedKeyKind::Erased || !explicit_key_ || st.members[i].key)
                    members_.push_back({*it, i});
            }
        }
    }
    RelatedKeyView(const RelatedKeyView&) = default;
    RelatedKeyView& operator=(const RelatedKeyView&) = delete;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    NodeId root() const noexcept { return root_; }
    bool is_union() const noexcept { return union_; }
    bool original_has_key() const noexcept { return explicit_key_; }
    std::size_t struct_member_count() const {
        require_structure(); return members_.size();
    }
    // The descriptor retains source flags. Query the effective view key separately.
    const StructMember& struct_member_at(std::size_t index) const {
        require_structure();
        const auto loc = members_.at(index);
        return std::get<StructSpec>(arena_->at(loc.owner)).members.at(loc.index);
    }
    NodeId struct_member_owner(std::size_t index) const {
        require_structure(); return members_.at(index).owner;
    }
    bool struct_member_is_key(std::size_t index) const {
        struct_member_at(index); return kind_ == RelatedKeyKind::Holder;
    }
    // A promoted key implies must-understand; erasing the key designation
    // preserves the original resolved must-understand flag. This remains a
    // hypothetical relation, not a serializable type or key-path validator.
    bool struct_member_is_must_understand(std::size_t index) const {
        const auto& member = struct_member_at(index);
        return kind_ == RelatedKeyKind::Holder || member.must_understand;
    }
    NodeId discriminator_type() const {
        require_union(); return std::get<UnionSpec>(arena_->at(root_)).discriminator;
    }
    bool discriminator_is_key() const {
        require_union(); return kind_ == RelatedKeyKind::Holder && explicit_key_;
    }
    std::size_t union_branch_count() const {
        require_union();
        return discriminator_is_key() ? 0 : arena_->union_branch_count(root_);
    }
    const UnionBranch& union_branch_at(std::size_t index) const {
        if (index >= union_branch_count()) throw std::out_of_range("related union branch");
        return arena_->union_branch_at(root_, index);
    }
private:
    struct Location { NodeId owner; std::size_t index; };
    void require_structure() const {
        if (union_) throw std::invalid_argument("related key view requires structure");
    }
    void require_union() const {
        if (!union_) throw std::invalid_argument("related key view requires union");
    }
    TypeArena::Ref arena_;
    RelatedKeyKind kind_;
    NodeId root_ = 0;
    bool union_ = false, explicit_key_ = false;
    std::vector<Location> members_;
};
} // namespace dds::xtypes::detail
