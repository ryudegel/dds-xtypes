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
inline MemberDefaultTarget member_default_target(const TypeSpec& spec, MemberDefaultSite site) {
    if (const auto* s=std::get_if<StructSpec>(&spec)) {
        const auto& m=s->members.at(site.index);
        return {m.type,m.optional};
    }
    if (const auto* u=std::get_if<UnionSpec>(&spec)) return {u->branches.at(site.index).type,false};
    throw std::invalid_argument("invalid member default target");
}
inline MemberDefaultTarget member_default_target(const TypeArena& arena, MemberDefaultSite site) {
    return member_default_target(arena.at(site.owner),site);
}
enum class MemberDefaultKind { Absent, TypeDefault, Explicit, AliasDefault };
struct MemberDefaultSelection {
    MemberDefaultKind kind;
    NodeId type;
    // Borrowed from immutable snapshot, valid only while snapshot lives.
    const AnnotationValue* value;
    std::optional<NodeId> declaring_alias = {};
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
    template<class Visitor> void visit_alias_explicit(Visitor&& visitor) const {
        for (const auto& entry : aliases_) visitor(entry.first, entry.second);
    }
    const AnnotationValue* explicit_at(MemberDefaultSite site) const {
        const auto it=entries_.find(site);return it==entries_.end()?nullptr:&it->second;
    }
    const AnnotationValue* explicit_alias(NodeId id) const {
        const auto it=aliases_.find(id);return it==aliases_.end()?nullptr:&it->second;
    }
    MemberDefaultSelection lookup(MemberDefaultSite site, std::size_t steps=1000000) const {
        return lookup_with_budget(site,steps);
    }
    MemberDefaultSelection lookup_with_budget(MemberDefaultSite site,std::size_t& steps) const {
        const auto target=member_default_target(*arena_,site);
        if (target.optional) return {MemberDefaultKind::Absent,target.type,nullptr};
        const auto it=entries_.find(site);
        if (it!=entries_.end()) return {MemberDefaultKind::Explicit,target.type,&it->second};
        return resolve_type_default(target.type,steps);
    }
    MemberDefaultSelection lookup_alias(NodeId id,std::size_t steps=1000000) const {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id)))
            throw std::invalid_argument("default target is not alias");
        return resolve_type_default(id,steps);
    }
private:
    friend class MemberDefaultBuilder;
    using Entries=std::map<MemberDefaultSite,AnnotationValue>;
    using Aliases=std::map<NodeId,AnnotationValue>;
    MemberDefaults(TypeArena::Ref arena, Entries entries, Aliases aliases)
        : arena_(std::move(arena)), entries_(std::move(entries)), aliases_(std::move(aliases)) {}
    // IDL typedef metadata: nearest annotated alias wins; a direct member
    // default overrides it. Optional absence is handled before traversal.
    MemberDefaultSelection resolve_type_default(NodeId type,std::size_t& steps) const {
        if (!aliases_.empty()) {
            auto id=type;
            for (;;) {
                if (!steps) throw std::length_error("alias default work budget");
                --steps;
                const auto* alias=std::get_if<AliasSpec>(&arena_->at(id));
                if (!alias) break;
                const auto it=aliases_.find(id);
                if (it!=aliases_.end()) return {MemberDefaultKind::AliasDefault,type,&it->second,id};
                id=alias->base;
            }
        }
        return {MemberDefaultKind::TypeDefault,type,nullptr};
    }
    const TypeArena::Ref arena_;
    const Entries entries_;
    const Aliases aliases_;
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
    // No bare @default or runtime initialization.
    void add(MemberDefaultSite site, const AnnotationValue& value) {
        const auto target=member_default_target(*arena_,site);
        if (target.optional) throw std::invalid_argument("optional member explicit default");
        add_value(entries_,site,target.type,value);
    }
    void add_alias(NodeId id,const AnnotationValue& value) {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id)))
            throw std::invalid_argument("default target is not alias");
        add_value(aliases_,id,id,value);
    }
    MemberDefaults::Ref freeze() const {
        MemberDefaults::Entries snapshot;
        MemberDefaults::Aliases aliases;
        for (const auto& entry : entries_)
            snapshot.emplace(entry.first,clone_annotation_value(entry.second));
        for (const auto& entry : aliases_)
            aliases.emplace(entry.first,clone_annotation_value(entry.second));
        return MemberDefaults::Ref(new MemberDefaults(arena_,std::move(snapshot),std::move(aliases)));
    }
private:
    template<class Map,class Key>
    void add_value(Map& map,Key key,NodeId type,const AnnotationValue& value) {
        if (map.count(key)) throw std::invalid_argument("duplicate default");
        auto budget=remaining_;
        if (!budget.entries || !budget.steps) throw std::length_error("member default budget");
        --budget.entries;
        --budget.steps;
        AnnotationDeclaration::validate_constant(*arena_,type,value,budget.value_bytes,budget.steps);
        map.emplace(key,clone_annotation_value(value));
        remaining_=budget;
    }
    const TypeArena::Ref arena_;
    MemberDefaultLimits remaining_;
    MemberDefaults::Entries entries_;
    MemberDefaults::Aliases aliases_;
};
} // namespace dds::xtypes::detail
