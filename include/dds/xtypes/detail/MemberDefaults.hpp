#pragma once
#include "Annotation.hpp"
#include <map>
#include <tuple>

namespace dds::xtypes::detail {
// Site is the declaring aggregate and local declaration index, not MemberId.
struct MemberDefaultSite {
    NodeId owner;
    std::size_t index;
    bool operator<(const MemberDefaultSite& other) const noexcept {
        return std::tie(owner,index)<std::tie(other.owner,other.index);
    }
};
struct MemberDefaultTarget { NodeId type; bool optional; };
inline MemberDefaultTarget member_default_target(const TypeArena& arena, MemberDefaultSite site) {
    const auto& spec=arena.at(site.owner);
    if (const auto* s=std::get_if<StructSpec>(&spec)) {
        const auto& m=s->members.at(site.index);
        return {m.type,m.optional};
    }
    if (const auto* u=std::get_if<UnionSpec>(&spec)) return {u->branches.at(site.index).type,false};
    throw std::invalid_argument("invalid member default target");
}
enum class MemberDefaultKind { Absent, TypeDefault, Explicit };
struct MemberDefaultSelection {
    MemberDefaultKind kind;
    NodeId type;
    // Borrowed from immutable snapshot, valid only while snapshot lives.
    const AnnotationValue* value;
};
struct MemberDefaultLimits {
    std::size_t entries=100000;
    std::size_t value_bytes=64u*1024u*1024u;
    std::size_t steps=1000000;
};
// Sparse explicit values; implicit composite defaults remain symbolic.
class MemberDefaults final {
public:
    using Ref=std::shared_ptr<const MemberDefaults>;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    // Visit sparse explicit values without scanning all arena nodes or copying.
    template<class Visitor> void visit_explicit(Visitor&& visitor) const {
        for (const auto& entry : entries_) visitor(entry.first, entry.second);
    }
    MemberDefaultSelection lookup(MemberDefaultSite site) const {
        const auto target=member_default_target(*arena_,site);
        if (target.optional) return {MemberDefaultKind::Absent,target.type,nullptr};
        const auto it=entries_.find(site);
        if (it==entries_.end()) return {MemberDefaultKind::TypeDefault,target.type,nullptr};
        return {MemberDefaultKind::Explicit,target.type,&it->second};
    }
private:
    friend class MemberDefaultBuilder;
    using Entries=std::map<MemberDefaultSite,AnnotationValue>;
    MemberDefaults(TypeArena::Ref arena, Entries entries)
        : arena_(std::move(arena)), entries_(std::move(entries)) {}
    const TypeArena::Ref arena_;
    const Entries entries_;
};
class MemberDefaultBuilder final {
public:
    explicit MemberDefaultBuilder(TypeArena::Ref arena, MemberDefaultLimits limits={})
        : arena_(std::move(arena)), remaining_(limits) {
        if (!arena_) throw std::invalid_argument("null member default arena");
    }
    MemberDefaultBuilder(const MemberDefaultBuilder&)=delete;
    MemberDefaultBuilder& operator=(const MemberDefaultBuilder&)=delete;
    // Explicit scalar/enum/string defaults only; frontend resolves constants.
    // No bare @default, alias-declaration default, or runtime initialization.
    void add(MemberDefaultSite site, const AnnotationValue& value) {
        const auto target=member_default_target(*arena_,site);
        if (target.optional) throw std::invalid_argument("optional member explicit default");
        if (entries_.find(site)!=entries_.end()) throw std::invalid_argument("duplicate member default");
        auto budget=remaining_;
        if (!budget.entries || !budget.steps) throw std::length_error("member default budget");
        --budget.entries;
        --budget.steps;
        AnnotationDeclaration::validate_constant(*arena_,target.type,value,budget.value_bytes,budget.steps);
        entries_.emplace(site,clone_annotation_value(value));
        remaining_=budget;
    }
    MemberDefaults::Ref freeze() const {
        MemberDefaults::Entries snapshot;
        for (const auto& entry : entries_)
            snapshot.emplace(entry.first,clone_annotation_value(entry.second));
        return MemberDefaults::Ref(new MemberDefaults(arena_,std::move(snapshot)));
    }
private:
    const TypeArena::Ref arena_;
    MemberDefaultLimits remaining_;
    MemberDefaults::Entries entries_;
};
} // namespace dds::xtypes::detail
