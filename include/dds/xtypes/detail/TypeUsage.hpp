#pragma once
#include "TypeArena.hpp"
#include <map>

namespace dds::xtypes::detail {
using RepresentationMask = std::uint32_t;
enum class RepresentationId : std::int16_t { Xcdr1=0, Xml=1, Xcdr2=2 };
inline constexpr RepresentationMask all_representations = 0xffffffffu;
inline constexpr RepresentationMask known_representations = 0x7u;
inline RepresentationMask representation_bit(RepresentationId id) {
    switch (id) {
    case RepresentationId::Xcdr1: return 1u;
    case RepresentationId::Xml: return 2u;
    case RepresentationId::Xcdr2: return 4u;
    }
    throw std::invalid_argument("unknown standard representation ID");
}
// Local conservative scope policy: intersection, not a claim of a normative
// override rule. Preserve unknown bits; support negotiation is separate.
inline RepresentationMask restrict_representation_scope(RepresentationMask enclosing,
    std::optional<RepresentationMask> declared = {}) noexcept {
    return enclosing & declared.value_or(all_representations);
}
struct RepresentationRestriction {
    RepresentationMask enclosing = all_representations;
    std::optional<RepresentationMask> declared;
    RepresentationMask effective() const noexcept {
        return restrict_representation_scope(enclosing,declared);
    }
    RepresentationMask available(RepresentationMask implemented) const noexcept {
        return effective() & implemented & known_representations;
    }
    bool permits(RepresentationId id) const { return (effective() & representation_bit(id)) != 0; }
};
struct TopicAnnotation {
    std::string name;
    std::string platform = "*";
};
inline void validate_topic_annotation(const TopicAnnotation& a) {
    if (!valid_utf8_no_nul(a.name) || (a.platform != "*" && a.platform != "DDS"))
        throw std::invalid_argument("invalid topic annotation");
}
inline bool topic_eligible(const TypeSpec& type) noexcept {
    if (const auto* s=std::get_if<StructSpec>(&type)) return !s->nested;
    if (const auto* u=std::get_if<UnionSpec>(&type)) return !u->nested;
    return false;
}
// Lower explicit @topic before arena publication. Direct aggregate declarations
// only; typedef annotation semantics are deferred. No DDS entity creation.
inline void apply_topic_annotation(TypeSpec& type,const TopicAnnotation& annotation) {
    validate_topic_annotation(annotation);
    if (auto* s=std::get_if<StructSpec>(&type)) s->nested=false;
    else if (auto* u=std::get_if<UnionSpec>(&type)) u->nested=false;
    else throw std::invalid_argument("topic requires aggregate declaration");
}
struct TypeUsageMetadata {
    std::optional<TopicAnnotation> topic;
    RepresentationRestriction representations;
};
struct TypeUsageLimits { std::size_t entries=100000; std::size_t name_bytes=16u*1024u*1024u; };
// Sparse metadata bound to one immutable arena. Frontend must apply @topic
// before freezing; caller supplies resolved module mask and declaration sites.
class TypeUsage final {
public:
    using Ref=std::shared_ptr<const TypeUsage>;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    const TypeUsageMetadata& at(NodeId id) const {
        arena_->at(id);
        const auto it=entries_.find(id);
        static const TypeUsageMetadata empty{};
        return it==entries_.end()?empty:it->second;
    }
    bool can_be_topic(NodeId id) const { return topic_eligible(arena_->at(id)); }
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
