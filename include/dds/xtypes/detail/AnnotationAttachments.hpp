// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Annotation.hpp"
#include "AnnotationOrder.hpp"
#include <map>
#include <tuple>

namespace dds::xtypes::detail {
// Local declaration sites, not wire member IDs. Inherited members are
// addressed at their original declaring node.
enum class AnnotationSiteKind {
    Type, StructMember, UnionBranch, Discriminator, CollectionElement,
    MapKey, AliasBase, EnumLiteral, BitFlag, Bitfield, AnnotationParameter
};
struct AnnotationSite {
    NodeId node;
    AnnotationSiteKind kind;
    std::size_t index = 0;
    bool operator<(const AnnotationSite& other) const noexcept {
        return std::tie(node,kind,index)<std::tie(other.node,other.kind,other.index);
    }
};
inline void validate_annotation_site(const TypeSpec& spec, AnnotationSite site) {
    bool ok=false;
    switch(site.kind) {
    case AnnotationSiteKind::Type: ok=site.index==0; break;
    case AnnotationSiteKind::StructMember:
        if (const auto* s=std::get_if<StructSpec>(&spec)) ok=site.index<s->members.size();
        break;
    case AnnotationSiteKind::UnionBranch:
        if (const auto* u=std::get_if<UnionSpec>(&spec)) ok=site.index<u->branches.size();
        break;
    case AnnotationSiteKind::Discriminator:
        ok=site.index==0 && std::holds_alternative<UnionSpec>(spec); break;
    case AnnotationSiteKind::CollectionElement:
        ok=site.index==0 && (std::holds_alternative<ArraySpec>(spec) ||
            std::holds_alternative<SequenceSpec>(spec) || std::holds_alternative<MapSpec>(spec)); break;
    case AnnotationSiteKind::MapKey:
        ok=site.index==0 && std::holds_alternative<MapSpec>(spec); break;
    case AnnotationSiteKind::AliasBase:
        ok=site.index==0 && std::holds_alternative<AliasSpec>(spec); break;
    case AnnotationSiteKind::EnumLiteral:
        if (const auto* e=std::get_if<EnumSpec>(&spec)) ok=site.index<e->literals.size();
        break;
    case AnnotationSiteKind::BitFlag:
        if (const auto* b=std::get_if<BitmaskSpec>(&spec)) ok=site.index<b->flags.size();
        break;
    case AnnotationSiteKind::AnnotationParameter:
        if (const auto* a=std::get_if<AnnotationSpec>(&spec)) ok=site.index<a->parameters.size();
        break;
    case AnnotationSiteKind::Bitfield:
        if (const auto* b=std::get_if<BitsetSpec>(&spec)) ok=site.index<b->fields.size();
        break;
    }
    if (!ok) throw std::invalid_argument("invalid annotation site");
}
inline void validate_annotation_site(const TypeArena& arena, AnnotationSite site) {
    validate_annotation_site(arena.at(site.node),site);
}
// Null means lexical provenance is unavailable; a non-null empty map means
// every parameter was omitted. The map owns no arena or declaration.
using AnnotationLexicalValues=std::map<std::string,std::string,std::less<>>;
// Received Complete annotation identity and parameter-list presence. These
// are decoded observations, not verified wire bytes or IDL source omission.
struct DecodedAnnotationOrigin {
    std::array<std::uint8_t,14> type_hash;
    std::optional<std::vector<std::size_t>> parameter_indices;
};
struct AppliedAnnotation {
    std::shared_ptr<const AnnotationDeclaration> declaration;
    std::vector<AnnotationValue> values;
    std::shared_ptr<const AnnotationLexicalValues> lexical={};
    AnnotationOrder order={};
    std::shared_ptr<const DecodedAnnotationOrigin> decoded_origin={};
};
// Only the lexical descriptor can validate and create this immutable token.
// No public constructor from arbitrary strings plus independently typed values.
class ResolvedLexicalAnnotation final {
public:
    ResolvedLexicalAnnotation(const ResolvedLexicalAnnotation&)=default;
    ResolvedLexicalAnnotation& operator=(const ResolvedLexicalAnnotation&)=default;
private:
    friend class AnnotationStringDescriptor;
    friend class AnnotationAttachmentBuilder;
    friend class TypeGraphDraft;
    friend class TypeBuilderCore;
    explicit ResolvedLexicalAnnotation(std::shared_ptr<const AppliedAnnotation> application)
        :application_(std::move(application)) {}
    std::shared_ptr<const AppliedAnnotation> application_;
};
struct AttachmentLimits {
    std::size_t applications=100000;
    std::size_t parameters=1000000;
    std::size_t value_bytes=64u*1024u*1024u;
};
// Shared retained-value storage for arena sites and source-only sites. The
// caller validates site identity before mutation; no scope dependency here.
template<class Site>
class AnnotationApplicationStorage final {
public:
    using List=std::vector<AppliedAnnotation>;
    using Entries=std::map<Site,List>;
    explicit AnnotationApplicationStorage(AttachmentLimits quota):remaining_(quota) {}
    AnnotationApplicationStorage(const AnnotationApplicationStorage&)=delete;
    AnnotationApplicationStorage& operator=(const AnnotationApplicationStorage&)=delete;
    template<class Apply>
    void add(Site site,std::shared_ptr<const AnnotationDeclaration> declaration,Apply apply,
            std::shared_ptr<const AnnotationLexicalValues> lexical={},AnnotationOrder order={},
            std::shared_ptr<const DecodedAnnotationOrigin> origin={}) {
        if (!declaration) throw std::invalid_argument("null annotation declaration");
        auto it=entries_.find(site);
        validate_annotation_order_append(it==entries_.end()?AnnotationOrder{}:it->second.back().order,order);
        auto budget=remaining_;
        debit(budget.applications,1);
        debit(budget.parameters,declaration->parameters().size());
        auto values=apply(*declaration);
        // Declaration-local limits bound temporary apply() allocations; the
        // cumulative limits below bound retained logical values, not RSS.
        for (const auto& value:values) {
            if (const auto* s=std::get_if<std::string>(&value)) debit(budget.value_bytes,s->size());
            else if (const auto* w=std::get_if<std::u16string>(&value)) {
                if (w->size()>budget.value_bytes/2) throw std::length_error("attachment value budget");
                debit(budget.value_bytes,w->size()*2);
            } else debit(budget.value_bytes,16);
        }
        if (lexical) for (const auto& entry:*lexical) {
            debit(budget.value_bytes,entry.first.size());debit(budget.value_bytes,entry.second.size());
        }
        if (origin) {
            debit(budget.value_bytes,14);
            if (origin->parameter_indices) {
                const auto count=origin->parameter_indices->size();
                debit(budget.parameters,count);
                if (count>budget.value_bytes/sizeof(std::size_t)) throw std::length_error("annotation origin budget");
                debit(budget.value_bytes,count*sizeof(std::size_t));
            }
        }
        AppliedAnnotation item{std::move(declaration),std::move(values),std::move(lexical),order,std::move(origin)};
        static_assert(std::is_nothrow_move_constructible_v<AppliedAnnotation>);
        if (it==entries_.end()) {
            List list;
            list.push_back(std::move(item));
            entries_.emplace(site,std::move(list));
        } else it->second.push_back(std::move(item));
        remaining_=budget;
    }
    Entries snapshot() const {
        Entries snapshot;
        for (const auto& entry : entries_) {
            List list;
            list.reserve(entry.second.size());
            for (const auto& applied : entry.second) {
                AppliedAnnotation copy{applied.declaration,{},applied.lexical,applied.order,applied.decoded_origin};
                copy.values.reserve(applied.values.size());
                for (const auto& value : applied.values)
                    copy.values.push_back(clone_annotation_value(value));
                list.push_back(std::move(copy));
            }
            snapshot.emplace(entry.first,std::move(list));
        }
        return snapshot;
    }
private:
    static void debit(std::size_t& remaining,std::size_t n) {
        if (n>remaining) throw std::length_error("annotation attachment budget");
        remaining-=n;
    }
    AttachmentLimits remaining_;
    Entries entries_;
};
// Separate immutable metadata snapshot. No reverse ownership from TypeArena.
class AnnotationAttachments final {
public:
    using Ref=std::shared_ptr<const AnnotationAttachments>;
    using List=std::vector<AppliedAnnotation>;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    template<class Visitor> void visit_applications(Visitor&& visitor) const {
        for (const auto& entry : entries_)
            for (const auto& applied : entry.second) visitor(entry.first, applied);
    }
    const List& at(AnnotationSite site) const {
        validate_annotation_site(*arena_,site);
        const auto it=entries_.find(site);
        static const List empty;
        return it==entries_.end()?empty:it->second;
    }
private:
    friend class AnnotationAttachmentBuilder;
    using Entries=AnnotationApplicationStorage<AnnotationSite>::Entries;
    AnnotationAttachments(TypeArena::Ref arena, Entries entries)
        : arena_(std::move(arena)),entries_(std::move(entries)) {}
    const TypeArena::Ref arena_;
    const Entries entries_;
};
class AnnotationAttachmentBuilder final {
public:
    explicit AnnotationAttachmentBuilder(TypeArena::Ref arena, AttachmentLimits limits={})
        : arena_(std::move(arena)),storage_(limits) {
        if (!arena_) throw std::invalid_argument("null annotation target arena");
    }
    AnnotationAttachmentBuilder(const AnnotationAttachmentBuilder&)=delete;
    AnnotationAttachmentBuilder& operator=(const AnnotationAttachmentBuilder&)=delete;
    // Resolved custom metadata only. Built-in semantics belong to the frontend;
    // this operation cannot change TypeArena flags. A source adapter may
    // provide a shared site-local ordinal for both custom and builtin records.
    // Omission explicitly retains unknown source chronology.
    void add_custom(AnnotationSite site, std::shared_ptr<const AnnotationDeclaration> declaration,
                    const std::vector<AnnotationArgument>& arguments={},
                    AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13,AnnotationOrder order={}) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply(arguments,policy);},order);
    }
    void add_custom_named(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
        const std::vector<NamedAnnotationArgument>& arguments,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13,AnnotationOrder order={}) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply_named(arguments,policy);},order);
    }
    void add_custom_bare(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13,AnnotationOrder order={}) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply_bare(policy);},order);
    }
    void add_custom_positional(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
        const AnnotationValue& value,AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13,AnnotationOrder order={}) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply_positional(value,policy);},order);
    }
    void add_lexical(AnnotationSite site,const ResolvedLexicalAnnotation& resolved,AnnotationOrder order={}) {
        const auto& a=*resolved.application_;
        validate_annotation_site(*arena_,site);
        storage_.add(site,a.declaration,[&](const AnnotationDeclaration&) {
            std::vector<AnnotationValue> values;values.reserve(a.values.size());
            for (const auto& value:a.values) values.push_back(clone_annotation_value(value));
            return values;
        },a.lexical,order);
    }
private:
    friend class TypeGraphDraft;
    friend class CompleteObjectImport;
    // Only the decoded import boundary can create received provenance.
    void add_decoded(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
            const std::vector<AnnotationArgument>& args,const std::array<std::uint8_t,14>& hash,bool present) {
        validate_annotation_site(*arena_,site);
        if (!present && !args.empty()) throw std::invalid_argument("absent annotation parameter list");
        DecodedAnnotationOrigin origin{hash,{}};
        if (present) {
            origin.parameter_indices.emplace();
            origin.parameter_indices->reserve(args.size());
            for (const auto& arg:args) origin.parameter_indices->push_back(arg.index);
        }
        storage_.add(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply(args);},
            {},{},std::make_shared<const DecodedAnnotationOrigin>(std::move(origin)));
    }
    // Draft publication has already verified the remapped constant schemas.
    void add_remapped(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
            const std::vector<AnnotationArgument>& args,std::shared_ptr<const AnnotationLexicalValues> lexical,AnnotationOrder order,
            std::shared_ptr<const DecodedAnnotationOrigin> origin={},std::size_t* shared=nullptr) {
        validate_annotation_site(*arena_,site);
        storage_.add(site,std::move(declaration),[&](const AnnotationDeclaration& d){
            return shared?d.apply_with_budget(args,*shared):d.apply(args);
        },std::move(lexical),order,std::move(origin));
    }
    template<class Apply>
    void add_custom_impl(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,Apply apply,AnnotationOrder order) {
        validate_annotation_site(*arena_,site);
        storage_.add(site,std::move(declaration),std::move(apply),{},order);
    }
public:
    AnnotationAttachments::Ref freeze() const {
        return AnnotationAttachments::Ref(new AnnotationAttachments(arena_,storage_.snapshot()));
    }
private:
    const TypeArena::Ref arena_;
    AnnotationApplicationStorage<AnnotationSite> storage_;
};
} // namespace dds::xtypes::detail
