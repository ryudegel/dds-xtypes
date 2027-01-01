// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Annotation.hpp"
#include <map>
#include <set>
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
// Unknown: the original declaration default cannot be reconstructed.
// This is not a runtime fallback policy.
enum class MemberDefaultKind { Absent, TypeDefault, Explicit, AliasDefault, Unknown };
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
    template<class Visitor> void visit_unknown_members(Visitor&& visitor) const {
        for (const auto& site:unknown_members_) visitor(site);
    }
    template<class Visitor> void visit_unknown_aliases(Visitor&& visitor) const {
        for (auto id:unknown_aliases_) visitor(id);
    }
    bool unknown_member(MemberDefaultSite site) const {return unknown_members_.count(site)!=0;}
    bool unknown_alias(NodeId id) const {return unknown_aliases_.count(id)!=0;}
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
        if (unknown_member(site)) return {MemberDefaultKind::Unknown,target.type,nullptr};
        return resolve_type_default(target.type,steps);
    }
    MemberDefaultSelection lookup_alias(NodeId id,std::size_t steps=1000000) const {
        return lookup_alias_with_budget(id,steps);
    }
    // 실제 alias 순회 소비량을 상위 연산의 누적 예산에 전달한다.
    MemberDefaultSelection lookup_alias_with_budget(NodeId id,std::size_t& steps) const {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id)))
            throw std::invalid_argument("default target is not alias");
        return resolve_type_default(id,steps);
    }
private:
    friend class MemberDefaultBuilder;
    using Entries=std::map<MemberDefaultSite,AnnotationValue>;
    using Aliases=std::map<NodeId,AnnotationValue>;
    using UnknownMembers=std::set<MemberDefaultSite>;
    using UnknownAliases=std::set<NodeId>;
    MemberDefaults(TypeArena::Ref arena, Entries entries, Aliases aliases,
                   UnknownMembers unknown_members, UnknownAliases unknown_aliases)
        : arena_(std::move(arena)), entries_(std::move(entries)), aliases_(std::move(aliases)),
          unknown_members_(std::move(unknown_members)), unknown_aliases_(std::move(unknown_aliases)) {}
    // IDL typedef metadata: nearest annotated alias wins; a direct member
    // default overrides it. Optional absence is handled before traversal.
    MemberDefaultSelection resolve_type_default(NodeId type,std::size_t& steps) const {
        if (!aliases_.empty() || !unknown_aliases_.empty()) {
            auto id=type;
            for (;;) {
                if (!steps) throw std::length_error("alias default work budget");
                --steps;
                const auto* alias=std::get_if<AliasSpec>(&arena_->at(id));
                if (!alias) break;
                const auto it=aliases_.find(id);
                if (it!=aliases_.end()) return {MemberDefaultKind::AliasDefault,type,&it->second,id};
                if (unknown_alias(id)) return {MemberDefaultKind::Unknown,type,nullptr,id};
                id=alias->base;
            }
        }
        return {MemberDefaultKind::TypeDefault,type,nullptr};
    }
    const TypeArena::Ref arena_;
    const Entries entries_;
    const Aliases aliases_;
    const UnknownMembers unknown_members_;
    const UnknownAliases unknown_aliases_;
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
    void add(MemberDefaultSite site, const AnnotationValue& value) {add_impl(site,value,nullptr);}
    void add_alias(NodeId id,const AnnotationValue& value) {add_alias_impl(id,value,nullptr);}
    void add_with_budget(MemberDefaultSite site,const AnnotationValue& value,std::size_t& steps) {
        add_impl(site,value,&steps);
    }
    void add_alias_with_budget(NodeId id,const AnnotationValue& value,std::size_t& steps) {
        add_alias_impl(id,value,&steps);
    }
private:
    friend class TypeGraphDraft;
    void add_impl(MemberDefaultSite site,const AnnotationValue& value,std::size_t* shared) {
        const auto target=member_default_target(*arena_,site);
        if (target.optional) throw std::invalid_argument("optional member explicit default");
        if (unknown_members_.count(site)) throw std::invalid_argument("conflicting default knowledge");
        add_value(entries_,site,target.type,value,shared);
    }
    void add_alias_impl(NodeId id,const AnnotationValue& value,std::size_t* shared) {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id)))
            throw std::invalid_argument("default target is not alias");
        if (unknown_aliases_.count(id)) throw std::invalid_argument("conflicting default knowledge");
        add_value(aliases_,id,id,value,shared);
    }
public:
    // Record a lost declaration fact, not a guessed value. Optional members
    // cannot have explicit defaults, hence their absence is always known.
    void mark_unknown_member(MemberDefaultSite site) {mark_unknown_member_impl(site,nullptr);}
    void mark_unknown_alias(NodeId id) {mark_unknown_alias_impl(id,nullptr);}
private:
    void mark_unknown_member_impl(MemberDefaultSite site,std::size_t* shared) {
        if (member_default_target(*arena_,site).optional || entries_.count(site))
            throw std::invalid_argument("invalid unknown member default");
        add_unknown(unknown_members_,site,shared);
    }
    void mark_unknown_alias_impl(NodeId id,std::size_t* shared) {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id)) || aliases_.count(id))
            throw std::invalid_argument("invalid unknown alias default");
        add_unknown(unknown_aliases_,id,shared);
    }
public:
    MemberDefaults::Ref freeze() const {
        MemberDefaults::Entries snapshot;
        MemberDefaults::Aliases aliases;
        for (const auto& entry : entries_)
            snapshot.emplace(entry.first,clone_annotation_value(entry.second));
        for (const auto& entry : aliases_)
            aliases.emplace(entry.first,clone_annotation_value(entry.second));
        return MemberDefaults::Ref(new MemberDefaults(arena_,std::move(snapshot),std::move(aliases),unknown_members_,unknown_aliases_));
    }
private:
    template<class Set,class Key> void add_unknown(Set& set,Key key,std::size_t* shared) {
        if (set.count(key)) throw std::invalid_argument("duplicate unknown default");
        auto budget=remaining_;
        if (!budget.entries) throw std::length_error("member default entry budget");
        with_validation_step_limit(budget.steps,shared,[&](std::size_t& active){
            debit_validation_steps(active,1,"member default work budget");
            set.insert(key);
        });
        --budget.entries;
        remaining_=budget;
    }
    template<class Map,class Key>
    void add_value(Map& map,Key key,NodeId type,const AnnotationValue& value,std::size_t* shared) {
        if (map.count(key)) throw std::invalid_argument("duplicate default");
        auto budget=remaining_;
        if (!budget.entries) throw std::length_error("member default entry budget");
        --budget.entries;
        with_validation_step_limit(budget.steps,shared,[&](std::size_t& active){
            debit_validation_steps(active,1,"member default work budget");
            AnnotationDeclaration::validate_constant(*arena_,type,value,budget.value_bytes,active);
            map.emplace(key,clone_annotation_value(value));
        });
        remaining_=budget;
    }
    const TypeArena::Ref arena_;
    MemberDefaultLimits remaining_;
    MemberDefaults::Entries entries_;
    MemberDefaults::Aliases aliases_;
    MemberDefaults::UnknownMembers unknown_members_;
    MemberDefaults::UnknownAliases unknown_aliases_;
};
} // namespace dds::xtypes::detail
