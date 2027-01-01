// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TopicPolicy.hpp"
#include <map>

namespace dds::xtypes::detail {
struct TypeUsageMetadata {
    std::optional<TopicAnnotation> topic;
    RepresentationRestriction representations;
};
// Local alias-use diagnostic, not a declaration or negotiated encoding.
struct AliasUsageResolution {
    NodeId base;
    bool base_can_be_topic;
    RepresentationMask conservative_allowed;
    RepresentationMask available(RepresentationMask implemented) const noexcept {
        return conservative_allowed & implemented & known_representations;
    }
};
// Sparse metadata bound to one immutable arena. Frontend must apply @topic
// before freezing; caller supplies resolved module mask and declaration sites.
class TypeUsage final {
public:
    using Ref=std::shared_ptr<const TypeUsage>;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    template<class Visitor> void visit_entries(Visitor&& v) const {
        for (const auto& e:entries_) v(e.first,e.second);
    }
    const TypeUsageMetadata& at(NodeId id) const {
        arena_->at(id);
        const auto it=entries_.find(id);
        static const TypeUsageMetadata empty{};
        return it==entries_.end()?empty:it->second;
    }
    // Direct declaration eligibility is distinct from the ultimate aliased type.
    bool can_be_topic(NodeId id) const { return topic_eligible(arena_->at(id)); }
    // Semantic base-type query only: no alias TypeSupport or topic registration.
    bool resolved_type_can_be_topic(NodeId id, std::size_t steps = 1000000) const {
        return topic_eligible(arena_->at(arena_->resolve_alias(id, steps)));
    }
    // Opt-in local intersection across the alias chain and ultimate base.
    // No member graph, codec, topic registration or QoS inference.
    AliasUsageResolution resolve_alias_usage(NodeId id, std::size_t steps = 1000000) const {
        auto allowed = all_representations;
        const auto base = resolve_alias_node(id, [&](NodeId node) -> const TypeSpec& {
            const auto& spec = arena_->at(node);
            const auto it = entries_.find(node);
            if (it != entries_.end()) allowed &= it->second.representations.effective();
            return spec;
        }, steps);
        return {base, topic_eligible(arena_->at(base)), allowed};
    }
private:
    friend class TypeUsageBuilder;
    using Entries=std::map<NodeId,TypeUsageMetadata>;
    TypeUsage(TypeArena::Ref arena,Entries entries):arena_(std::move(arena)),entries_(std::move(entries)) {}
    const TypeArena::Ref arena_;
    const Entries entries_;
};
class TypeUsageBuilder final {
public:
    explicit TypeUsageBuilder(TypeArena::Ref arena,TypeUsageLimits limits={})
        :arena_(std::move(arena)),remaining_(limits) {
        if (!arena_) throw std::invalid_argument("null type usage arena");
    }
    TypeUsageBuilder(const TypeUsageBuilder&)=delete;
    TypeUsageBuilder& operator=(const TypeUsageBuilder&)=delete;
    void add(NodeId id,const TypeUsageMetadata& usage) {
        const auto& type=arena_->at(id);
        if (entries_.count(id)) throw std::invalid_argument("duplicate type usage metadata");
        auto budget=remaining_;
        if (!budget.entries) throw std::length_error("type usage entry budget");
        --budget.entries;
        if (usage.topic) {
            if (!topic_eligible(type)) throw std::invalid_argument("topic not lowered before freeze");
            const auto debit=[&](std::size_t n) {
                if (n>budget.name_bytes) throw std::length_error("topic name budget");
                budget.name_bytes-=n;
            };
            debit(usage.topic->name.size()); debit(usage.topic->platform.size());
            validate_topic_annotation(*usage.topic);
        }
        entries_.emplace(id,usage);
        remaining_=budget;
    }
    TypeUsage::Ref freeze() const { return TypeUsage::Ref(new TypeUsage(arena_,entries_)); }
private:
    const TypeArena::Ref arena_;
    TypeUsageLimits remaining_;
    TypeUsage::Entries entries_;
};
} // namespace dds::xtypes::detail
