// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberDefaults.hpp"
#include "AnnotationAttachments.hpp"
#include <algorithm>
#include <cmath>

namespace dds::xtypes::detail {
// Resolved numeric subset of IDL min/max/range; no automatic wire checks.
struct NumericRange { std::optional<AnnotationValue> min, max; };
inline void range_step(std::size_t& steps) {
    debit_validation_steps(steps,1,"numeric range work budget");
}
inline int compare_range_value(const AnnotationValue& a,const AnnotationValue& b) {
    if (a.index()!=b.index()) throw std::invalid_argument("range value type mismatch");
    return std::visit([&](const auto& x)->int {
        using T=std::decay_t<decltype(x)>;
        const auto& y=std::get<T>(b);
        if constexpr (std::is_same_v<T,std::array<std::uint8_t,16>>) {
            // Canonical MSB-first IEEE binary128; no native long double conversion.
            const auto nan=[](const T& v) {
                return (v[0]&0x7fu)==0x7fu && v[1]==0xffu &&
                    std::any_of(v.begin()+2,v.end(),[](auto c){return c!=0;});
            };
            if (nan(x)||nan(y)) throw std::invalid_argument("unordered range value");
            auto mx=x,my=y;
            const bool sx=(mx[0]&0x80u)!=0,sy=(my[0]&0x80u)!=0;
            mx[0]=static_cast<std::uint8_t>(mx[0]&0x7fu);
            my[0]=static_cast<std::uint8_t>(my[0]&0x7fu);
            if (mx==T{} && my==T{}) return 0;
            if (sx!=sy) return sx?-1:1;
            const int cmp=mx<my?-1:my<mx?1:0;
            return sx?-cmp:cmp;
        } else if constexpr (std::is_same_v<T,std::int64_t> || std::is_same_v<T,std::uint64_t> ||
                             std::is_same_v<T,float> || std::is_same_v<T,double>) {
            if constexpr (std::is_floating_point_v<T>)
                if (std::isnan(x)||std::isnan(y)) throw std::invalid_argument("unordered range value");
            return x<y?-1:y<x?1:0;
        } else throw std::invalid_argument("unsupported numeric range value");
    },a);
}
inline void intersect_range(NumericRange& out,const NumericRange& next) {
    if (next.min && (!out.min || compare_range_value(*out.min,*next.min)<0)) out.min=next.min;
    if (next.max && (!out.max || compare_range_value(*out.max,*next.max)>0)) out.max=next.max;
    if (out.min && out.max && compare_range_value(*out.min,*out.max)>0)
        throw std::invalid_argument("empty numeric range");
}
inline void validate_numeric_range(const TypeArena& arena,NodeId type,const NumericRange& r,std::size_t& steps) {
    if (!r.min && !r.max) throw std::invalid_argument("empty range declaration");
    auto id=type;
    for (;;) {
        range_step(steps);
        const auto& spec=arena.at(id);
        if (const auto* a=std::get_if<AliasSpec>(&spec)) {id=a->base;continue;}
        const auto* p=std::get_if<PrimitiveSpec>(&spec);
        if (!p || p->kind==Kind::Boolean || p->kind==Kind::Char8 || p->kind==Kind::Char16)
            throw std::invalid_argument("unsupported numeric range type");
        break;
    }
    std::size_t bytes=32;
    for (const auto* v:{&r.min,&r.max}) if (*v) {
        AnnotationDeclaration::validate_constant(arena,type,**v,bytes,steps);
        compare_range_value(**v,**v);
    }
    if (r.min && r.max && compare_range_value(*r.min,*r.max)>0)
        throw std::invalid_argument("reversed numeric range");
}
// Collection constraints use existing arena sites, not synthetic members.
inline NodeId collection_range_target(const TypeArena& arena,AnnotationSite site) {
    validate_annotation_site(arena,site);
    const auto& spec=arena.at(site.node);
    if (site.kind==AnnotationSiteKind::MapKey) return std::get<MapSpec>(spec).key;
    if (site.kind==AnnotationSiteKind::CollectionElement) {
        if (const auto* sequence=std::get_if<SequenceSpec>(&spec)) return sequence->element;
        if (const auto* array=std::get_if<ArraySpec>(&spec)) return array->element;
        return std::get<MapSpec>(spec).element;
    }
    throw std::invalid_argument("not a collection range site");
}
// A declaration-level diagnostic, not a runtime initializer or validation policy.
// An absent optional has no value; an unconstrained default need not be numeric.
enum class DefaultRangeStatus { Absent, Unconstrained, WithinRange, OutsideRange, Unknown };
struct DefaultRangeAssessment {
    MemberDefaultKind kind;
    DefaultRangeStatus status;
};
// Sparse immutable constraints. Inherited alias restrictions are intersected.
class NumericRanges final {
public:
    using Ref=std::shared_ptr<const NumericRanges>;
    const TypeArena::Ref& arena() const noexcept {return arena_;}
    template<class Visitor> void visit_aliases(Visitor&& v) const {
        for (const auto& e:aliases_) v(e.first,e.second);
    }
    template<class Visitor> void visit_members(Visitor&& v) const {
        for (const auto& e:members_) v(e.first,e.second);
    }
    template<class Visitor> void visit_collections(Visitor&& v) const {
        for (const auto& e:collections_) v(e.first,e.second);
    }
    const NumericRange* declared_collection(AnnotationSite site) const {
        (void)collection_range_target(*arena_,site);
        const auto it=collections_.find(site);return it==collections_.end()?nullptr:&it->second;
    }
    NumericRange effective_collection(AnnotationSite site,std::size_t steps=1000000) const {
        return collection_effective(site,steps);
    }
    bool contains_collection(AnnotationSite site,const AnnotationValue& value,std::size_t steps=1000000) const {
        const auto r=collection_effective(site,steps);
        if (!r.min && !r.max) throw std::invalid_argument("no numeric range constraint");
        return contains_type_range(collection_range_target(*arena_,site),value,r,steps);
    }
    const NumericRange* declared_member(MemberDefaultSite site) const {
        const auto it=members_.find(site);return it==members_.end()?nullptr:&it->second;
    }
    const NumericRange* declared_alias(NodeId id) const {
        const auto it=aliases_.find(id);return it==aliases_.end()?nullptr:&it->second;
    }
    NumericRange effective(MemberDefaultSite site,std::size_t steps=1000000) const {
        return effective_member(site,steps);
    }
    bool contains(MemberDefaultSite site,const AnnotationValue& value,std::size_t steps=1000000) const {
        const auto r=effective_member(site,steps);
        if (!r.min && !r.max) throw std::invalid_argument("no numeric range constraint");
        return contains_range(site,value,r,steps);
    }
    // Inspect the default for a local declaration without clamping it, constructing
    // a runtime sample, or requiring an exhaustive scan at metadata publication.
    DefaultRangeAssessment assess_default(MemberDefaultSite site,
        const MemberDefaults* defaults=nullptr,std::size_t steps=1000000) const {
        if (defaults && defaults->arena().get()!=arena_.get())
            throw std::invalid_argument("default range arena mismatch");
        range_step(steps);
        const auto target=member_default_target(*arena_,site);
        const auto selected=defaults ? defaults->lookup_with_budget(site,steps) : MemberDefaultSelection{
            target.optional ? MemberDefaultKind::Absent : MemberDefaultKind::TypeDefault,
            target.type,nullptr};
        if (selected.kind==MemberDefaultKind::Absent)
            return {selected.kind,DefaultRangeStatus::Absent};
        if (selected.kind==MemberDefaultKind::Unknown)
            return {selected.kind,DefaultRangeStatus::Unknown};
        const auto r=effective_member(site,steps);
        if (!r.min && !r.max) return {selected.kind,DefaultRangeStatus::Unconstrained};
        const bool within=selected.value
            ? contains_range(site,*selected.value,r,steps)
            : contains_range(site,AnnotationDeclaration::scalar_type_default_with_budget(
                *arena_,selected.type,steps),r,steps);
        return {selected.kind,within ? DefaultRangeStatus::WithinRange : DefaultRangeStatus::OutsideRange};
    }
    // Publication consistency: no numeric constraint is not an error.
    // Use the caller's remaining budget across every explicit default.
    void validate_explicit_default(MemberDefaultSite site,const AnnotationValue& value,std::size_t& steps) const {
        const auto r=effective_member(site,steps);
        if ((r.min || r.max) && !contains_range(site,value,r,steps))
            throw std::invalid_argument("explicit default outside effective numeric range");
    }
    void validate_alias_default(NodeId id,const AnnotationValue& value,std::size_t& steps) const {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id)))
            throw std::invalid_argument("default target is not alias");
        const auto r=effective_type(id,steps);
        if ((r.min || r.max) && !contains_type_range(id,value,r,steps))
            throw std::invalid_argument("alias default outside effective numeric range");
    }
private:
    bool contains_range(MemberDefaultSite site,const AnnotationValue& value,const NumericRange& r,std::size_t& steps) const {
        return contains_type_range(member_default_target(*arena_,site).type,value,r,steps);
    }
    bool contains_type_range(NodeId type,const AnnotationValue& value,const NumericRange& r,std::size_t& steps) const {
        std::size_t bytes=16;
        AnnotationDeclaration::validate_constant(*arena_,type,value,bytes,steps);
        compare_range_value(value,value);
        return (!r.min || compare_range_value(value,*r.min)>=0) && (!r.max || compare_range_value(value,*r.max)<=0);
    }
    friend class NumericRangeBuilder;
    using Aliases=std::map<NodeId,NumericRange>;
    using Members=std::map<MemberDefaultSite,NumericRange>;
    using Collections=std::map<AnnotationSite,NumericRange>;
    NumericRanges(TypeArena::Ref arena,Aliases aliases,Members members,Collections collections)
        :arena_(std::move(arena)),aliases_(std::move(aliases)),members_(std::move(members)),collections_(std::move(collections)) {}
    NumericRange effective_type(NodeId id,std::size_t& steps) const {
        NumericRange out;
        for (;;) {
            range_step(steps);
            const auto* a=std::get_if<AliasSpec>(&arena_->at(id));
            if (!a) return out;
            const auto it=aliases_.find(id);
            if (it!=aliases_.end()) intersect_range(out,it->second);
            id=a->base;
        }
    }
    NumericRange effective_member(MemberDefaultSite site,std::size_t& steps) const {
        auto out=effective_type(member_default_target(*arena_,site).type,steps);
        const auto it=members_.find(site);
        if (it!=members_.end()) intersect_range(out,it->second);
        return out;
    }
    NumericRange collection_effective(AnnotationSite site,std::size_t& steps) const {
        range_step(steps);
        auto out=effective_type(collection_range_target(*arena_,site),steps);
        const auto it=collections_.find(site);
        if (it!=collections_.end()) intersect_range(out,it->second);
        return out;
    }
    const TypeArena::Ref arena_;
    const Aliases aliases_;
    const Members members_;
    const Collections collections_;
};
class NumericRangeBuilder final {
public:
    explicit NumericRangeBuilder(TypeArena::Ref arena,std::size_t entries=100000,std::size_t steps=1000000)
        :arena_(std::move(arena)),entries_(entries),steps_(steps) {
        if (!arena_) throw std::invalid_argument("null range arena");
    }
    NumericRangeBuilder(const NumericRangeBuilder&) = delete;
    NumericRangeBuilder& operator=(const NumericRangeBuilder&) = delete;
    void add_alias(NodeId id,const NumericRange& r) {add_alias_impl(id,r,nullptr);}
    void add_member(MemberDefaultSite site,const NumericRange& r) {add_member_impl(site,r,nullptr);}
    void add_alias_with_budget(NodeId id,const NumericRange& r,std::size_t& steps) {
        add_alias_impl(id,r,&steps);
    }
    void add_member_with_budget(MemberDefaultSite site,const NumericRange& r,std::size_t& steps) {
        add_member_impl(site,r,&steps);
    }
    NumericRanges::Ref freeze_with_budget(std::size_t& steps) const {return freeze_impl(steps);}
    void add_collection(AnnotationSite site,const NumericRange& r) {add_collection_impl(site,r,nullptr);}
private:
    friend class TypeGraphDraft;
    void add_alias_impl(NodeId id,const NumericRange& r,std::size_t* shared) {
        if (!std::holds_alternative<AliasSpec>(arena_->at(id))) throw std::invalid_argument("range target is not alias");
        add(aliases_,id,id,r,shared);
    }
    void add_member_impl(MemberDefaultSite site,const NumericRange& r,std::size_t* shared) {
        add(members_,site,member_default_target(*arena_,site).type,r,shared);
    }
    void add_collection_impl(AnnotationSite site,const NumericRange& r,std::size_t* shared) {
        add(collections_,site,collection_range_target(*arena_,site),r,shared);
    }
public:
    NumericRanges::Ref freeze(std::size_t steps=1000000) const {return freeze_impl(steps);}
private:
    NumericRanges::Ref freeze_shared(std::size_t* shared) const {
        std::size_t local=1000000;
        return with_validation_step_limit(local,shared,[&](std::size_t& steps){return freeze_impl(steps);});
    }
    NumericRanges::Ref freeze_impl(std::size_t& steps) const {
        auto result=NumericRanges::Ref(new NumericRanges(arena_,aliases_,members_,collections_));
        for (const auto& e:aliases_) result->effective_type(e.first,steps);
        for (const auto& e:members_) result->effective_member(e.first,steps);
        for (const auto& e:collections_) result->collection_effective(e.first,steps);
        return result;
    }
private:
    template<class Map,class Key> void add(Map& map,Key key,NodeId type,const NumericRange& r,std::size_t* shared) {
        if (map.count(key)) throw std::invalid_argument("duplicate range declaration");
        if (!entries_) throw std::length_error("range entry budget");
        auto steps=steps_;
        with_validation_step_limit(steps,shared,[&](std::size_t& active){
            validate_numeric_range(*arena_,type,r,active);
            map.emplace(key,r);
        });
        --entries_;steps_=steps;
    }
    const TypeArena::Ref arena_;
    std::size_t entries_,steps_;
    NumericRanges::Aliases aliases_;
    NumericRanges::Members members_;
    NumericRanges::Collections collections_;
};
} // namespace dds::xtypes::detail
