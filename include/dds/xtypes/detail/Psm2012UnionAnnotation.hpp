// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Psm2012Reference.hpp"
#include "BuiltinApplication.hpp"

namespace dds::xtypes::detail::psm2012 {
// Detached single-label input matches the historical UnionCase<T> shape.
// No fabricated default-label sentinel or multi-label flattening.
template<class T> struct PlainUnionCaseInput {
    T discriminator;
    PlainMemberInput member;
};
template<class T> struct UnionCaseReference {
    T discriminator;
    MemberView member;
};
template<class T> class UnionReference final : public TypeReference {
public:
    explicit UnionReference(TypeRef type):TypeReference(std::move(type)) {
        const auto ref=model_type();const auto* u=std::get_if<UnionSpec>(&ref.spec());
        if (!u) throw std::invalid_argument("union type required");
        if (!primitive_kind<T>() || !std::is_integral_v<T> || std::is_same_v<T,char>) throw UnsupportedProjection();
        const auto disc=ref.related(u->discriminator);
        if (binding_kind(disc.spec())!=*primitive_kind<T>()) throw std::invalid_argument("discriminator type mismatch");
    }
    UnionReference(std::string name,const TypeReference& discriminator,const std::vector<PlainUnionCaseInput<T>>& cases,ArenaLimits limits)
        :UnionReference(make(std::move(name),discriminator,cases,limits)) {}
    TypeReference discriminator_type() const {
        const auto ref=model_type();return TypeReference(ref.related(std::get<UnionSpec>(ref.spec()).discriminator));
    }
    // Preserve the native owning member view, even for default and multi-label
    // branches that cannot be represented by historical UnionCase<T>.
    MemberView member(std::uint32_t id,std::size_t steps=1000000) const {
        auto result=TypeView(model_type()).get_member(id,steps);
        if (!result) throw std::out_of_range("union member ID");
        return std::move(*result);
    }
    MemberView member(std::string_view name,std::size_t steps=1000000) const {
        auto result=TypeView(model_type()).get_member_by_name(name,steps);
        if (!result) throw std::out_of_range("union member name");
        return std::move(*result);
    }
    std::vector<UnionCaseReference<T>> cases(std::size_t steps=1000000) const {
        const auto members=TypeView(model_type()).get_all_members(steps);
        std::vector<UnionCaseReference<T>> result;result.reserve(members.size());
        for (const auto& m:members) {
            const auto owner=m.declaring_type();
            const auto& branch=std::get<UnionSpec>(owner.spec()).branches.at(m.site().index);
            if (branch.cases.is_default || branch.cases.labels.size()!=1) throw UnsupportedProjection();
            const auto label=branch.cases.labels.front();
            // The frozen union already validated the label domain. Recheck at
            // this typed boundary before narrowing or changing signedness.
            DiscriminatorDomain::primitive(*primitive_kind<T>()).normalize(label);
            const auto value=std::visit([](auto v){return static_cast<T>(v);},label);
            result.push_back({value,m});
        }
        return result;
    }
    UnionReference add_member(const PlainUnionCaseInput<T>& input,ArenaLimits limits) const {
        const auto ref=model_type();const auto& spec=std::get<UnionSpec>(ref.spec());
        if (spec.base || spec.id_policy!=UnionIdPolicy::SeparateDiscriminator || spec.autoid!=AutoId::Sequential) throw UnsupportedProjection();
        for (std::size_t i=0;i<spec.branches.size();++i) {
            if (i>=limits.validation_steps) throw std::length_error("union edit budget");
            if (spec.branches[i].id!=i) throw UnsupportedProjection();
        }
        if (spec.branches.size()>max_application_member_id) throw std::length_error("union member ID exhaustion");
        auto builder=TypeBuilderFactoryCore::create_type_copy(ref,limits);
        builder->insert_aggregate_member(spec.branches.size(),branch(input,static_cast<std::uint32_t>(spec.branches.size()),0),input.member.type.model_type());
        return UnionReference(builder->build().model_type());
    }
private:
    static UnionBranch branch(const PlainUnionCaseInput<T>& input,std::uint32_t id,NodeId node) {
        if (!descriptor_identifier(input.member.name,false) || ascii_iequals(input.member.name,"discriminator")) throw std::invalid_argument("union member name");
        DiscriminatorValue label;
        if constexpr (std::is_signed_v<T>) label=static_cast<std::int64_t>(input.discriminator);
        else if constexpr (std::is_integral_v<T>) label=static_cast<std::uint64_t>(input.discriminator);
        else throw UnsupportedProjection();
        return {id,input.member.name,node,{{label},false}};
    }
    static TypeRef make(std::string name,const TypeReference& discriminator,const std::vector<PlainUnionCaseInput<T>>& inputs,ArenaLimits limits) {
        if (!primitive_kind<T>() || !std::is_integral_v<T> || std::is_same_v<T,char>) throw UnsupportedProjection();
        const auto disc=discriminator.model_type();
        if (binding_kind(disc.spec())!=*primitive_kind<T>()) throw std::invalid_argument("discriminator type mismatch");
        if (!descriptor_identifier(name,true)) throw std::invalid_argument("union name");
        if (inputs.size()>limits.metadata_items || inputs.size()>limits.validation_steps || inputs.size()>std::size_t(max_application_member_id)+1) throw std::length_error("union member budget");
        TypeBuilderCore builder(limits);const auto d=builder.import_type(disc);
        UnionSpec spec{std::move(name),AggregateExt::Appendable,builder.local_id(d),{}};
        std::vector<TypeGraphDraft::Id> dependencies{d};
        std::uint32_t id=0;
        for (const auto& input:inputs) {
            const auto type=builder.import_type(input.member.type.model_type());
            spec.branches.push_back(branch(input,id++,builder.local_id(type)));dependencies.push_back(type);
        }
        builder.define_type(std::move(spec),dependencies);return builder.build().model_type();
    }
};
// Internal typed input for the unambiguous subset of 2012 annotation classes.
// Application goes through the existing 1.3 builtin transaction; this input
// is not an annotation type model or a public safe_enum mapping.
class AnnotationInput final {
public:
    static AnnotationInput id(std::uint32_t value) {return AnnotationInput("id",{{"value",std::to_string(value)}});}
    static AnnotationInput key() {return AnnotationInput("key",{});}
    static AnnotationInput nested() {return AnnotationInput("nested",{});}
    static AnnotationInput must_understand() {return AnnotationInput("must_understand",{});}
    static AnnotationInput final_type() {return AnnotationInput("final",{});}
    static AnnotationInput mutable_type() {return AnnotationInput("mutable",{});}
    static AnnotationInput bit_bound(std::uint32_t bound) {return AnnotationInput("bit_bound",{{"value",std::to_string(bound)}});}
    void apply(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,ArenaLimits limits) const {
        apply_builtin_lexical_annotation(builder,site,index,name_,values_,limits);
    }
private:
    AnnotationInput(std::string name,AnnotationLexicalValues values):name_(std::move(name)),values_(std::move(values)) {}
    std::string name_;
    AnnotationLexicalValues values_;
};
inline TypeReference with_annotation(const TypeReference& type,const AnnotationInput& annotation,ArenaLimits limits) {
    auto builder=TypeBuilderFactoryCore::create_type_copy(type.model_type(),limits);
    annotation.apply(*builder,AnnotationSiteKind::Type,0,limits);
    return TypeReference(builder->build().model_type());
}
inline TypeReference with_member_annotation(const TypeReference& type,std::uint32_t id,const AnnotationInput& annotation,ArenaLimits limits) {
    const auto root=type.model_type();const auto member=TypeView(root).get_member(id,limits.validation_steps);
    if (!member) throw std::out_of_range("annotation member ID");
    if (!member->declaring_type().same_snapshot(root)) throw UnsupportedProjection();
    const auto site=member->site();
    if (site.kind!=AnnotationSiteKind::StructMember && site.kind!=AnnotationSiteKind::UnionBranch) throw UnsupportedProjection();
    auto builder=TypeBuilderFactoryCore::create_type_copy(root,limits);
    annotation.apply(*builder,site.kind,site.index,limits);
    return TypeReference(builder->build().model_type());
}
} // namespace dds::xtypes::detail::psm2012
