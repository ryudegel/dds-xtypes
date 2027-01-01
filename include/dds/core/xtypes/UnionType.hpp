// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "PrimitiveTypes.hpp"
#include "UnionCase.hpp"
#include <dds/xtypes/detail/UnionMemberIds.hpp>

namespace dds::core::xtypes {
// Concrete single-label preview, not a lossy projection of all 1.3 unions.
template<class T> class UnionType : public DynamicType {
    using Access=preview_detail::AnnotationAccess;
    using Model=dds::xtypes::detail::UnionSpec;
    using Ref=dds::xtypes::detail::TypeRef;
    using Limits=dds::xtypes::detail::ArenaLimits;
    using Site=dds::xtypes::detail::AnnotationSiteKind;
    using NativeUnion=dds::xtypes::detail::psm2012::UnionReference<T>;
    struct State final:Projection {
        explicit State(const Ref& root,bool known_defaults):plain_root_defaults(known_defaults) {
            const auto all=NativeUnion(root).cases();members.reserve(all.size());
            for (const auto& item:all) members.emplace_back(item.discriminator,MemberType::reflect(item.member,known_defaults && item.member.declaring_type().same_snapshot(root)));
        }
        std::vector<UnionCase<T>> members;
        // Source scope defaults are not recoverable from an imported TypeRef.
        bool plain_root_defaults;
    };
public:
    UnionType(const std::string& name,const TPrimitiveType<T>& discriminator,const std::vector<UnionCase<T>>& members)
        :UnionType(name,discriminator,members,std::vector<Annotation>{}) {}
    UnionType(const std::string& name,const TPrimitiveType<T>& discriminator,const std::vector<UnionCase<T>>& members,const Annotation& annotation)
        :UnionType(name,discriminator,members,std::vector<Annotation>{annotation}) {}
    UnionType(const std::string& name,const TPrimitiveType<T>& discriminator,const std::vector<UnionCase<T>>& members,const std::vector<Annotation>& annotations)
        :UnionType(make(name,discriminator,members,annotations,limits()),true) {}
    const std::vector<UnionCase<T>>& members() const {return state().members;}
    const MemberType& member(std::uint32_t id) const {
        for (const auto& c:members()) if (c.member().effective_id()==id) return c.member();
        throw std::out_of_range("union member ID");
    }
    const MemberType& member(const std::string& name) const {
        for (const auto& c:members()) if (c.member().name()==name) return c.member();
        throw std::out_of_range("union member name");
    }
    const std::vector<Annotation>& annotations() const {
        (void)state();
        return DynamicType::annotations();
    }
    UnionType add_member(const UnionCase<T>& input) const {
        using namespace dds::xtypes::detail;
        const auto root=model_type();const auto& spec=std::get<Model>(root.spec());
        if (spec.base || spec.id_policy!=UnionIdPolicy::SeparateDiscriminator || spec.autoid!=AutoId::Sequential) throw psm2012::UnsupportedProjection();
        const auto cfg=limits();
        auto builder=TypeBuilderFactoryCore::create_type_copy(root,cfg);
        const auto& member=input.member();
        // 런타임 편집은 기존 선언의 최대 ID에서 이어가며 선언 목록의 ordinal을 바꾸지 않는다.
        const auto [id,local]=builder->aggregate_insertion(member.name(),member.explicit_id(),spec.branches.size(),cfg.validation_steps);
        builder->insert_aggregate_member(local,branch(input,id,0),member.model_type());
        member.apply(*builder,Site::UnionBranch,local,cfg);
        return UnionType(builder->build().model_type(),state().plain_root_defaults);
    }
    UnionType remove_member(const UnionCase<T>& input) const {
        using namespace dds::xtypes::detail;
        const auto root=model_type();
        if (input.is_nil()) throw std::invalid_argument("nil union case");
        for (const auto& current:members()) {
            if (current.discriminator()!=input.discriminator() || !input.member().matches_removal(current.member())) continue;
            const auto& view=*current.member().view_;
            if (!view.declaring_type().same_snapshot(root)) throw psm2012::UnsupportedProjection();
            return UnionType(TypeGraphDraft::without_aggregate_member(root,view.site().index,limits()),state().plain_root_defaults);
        }
        throw std::invalid_argument("case not found in union snapshot");
    }
    UnionType add_annotation(const Annotation& annotation) const {
        const auto& existing=annotations();
        return UnionType(Access::add_root(model_type(),existing,annotation,limits()),state().plain_root_defaults);
    }
    UnionType remove_annotation(const Annotation& annotation) const {
        if (!state().plain_root_defaults) throw dds::xtypes::detail::psm2012::UnsupportedProjection();
        return UnionType(Access::remove_root(model_type(),annotation,limits()),true);
    }
private:
    friend struct dds::xtypes::extensions::BindingInteropAccess;
    explicit UnionType(const Ref& root,bool known_defaults=false):DynamicType(Native(root),std::get<Model>(root.spec()).name,{},std::make_shared<const State>(root,known_defaults)) { (void)annotations(); }
    const State& state() const {return projection_as<State>(TypeKind::UNION_TYPE);}
    Ref model_type() const {(void)state();return native(*this).model_type();}
    static dds::xtypes::detail::UnionBranch branch(const UnionCase<T>& c,std::uint32_t id,dds::xtypes::detail::NodeId node) {
        using namespace dds::xtypes::detail;
        const auto& member=c.member();
        if (ascii_iequals(member.name(),"discriminator")) throw std::invalid_argument("reserved discriminator name");
        DiscriminatorValue label;
        if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) label=static_cast<std::int64_t>(c.discriminator());
        else if constexpr (std::is_integral_v<T>) label=static_cast<std::uint64_t>(c.discriminator());
        else throw psm2012::UnsupportedProjection();
        return {id,member.name(),node,{{label},false}};
    }
    static Ref make(const std::string& name,const TPrimitiveType<T>& discriminator,const std::vector<UnionCase<T>>& cases,
            const std::vector<Annotation>& annotations,Limits cfg) {
        using namespace dds::xtypes::detail;
        if (!psm2012::primitive_kind<T>() || !std::is_integral_v<T> || std::is_same_v<T,char>) throw psm2012::UnsupportedProjection();
        const auto disc=native(discriminator).model_type();
        if (binding_kind(disc.spec())!=*psm2012::primitive_kind<T>() || !descriptor_identifier(name,true)) throw std::invalid_argument("union descriptor");
        if (cases.size()>cfg.metadata_items || cases.size()>cfg.validation_steps) throw std::length_error("union member budget");
        TypeBuilderCore builder(cfg);const auto d=builder.import_type(disc);
        Model spec{name,AggregateExt::Appendable,builder.local_id(d),{}};
        // Declaration order uses the preceding ID. Runtime insertion into
        // a published snapshot continues to use aggregate_insertion().
        std::vector<MemberIdInput> declarations;
        declarations.reserve(cases.size());
        for (const auto& c:cases) {
            const auto& member=c.member();
            declarations.push_back({member.name(),member.explicit_id(),{}});
        }
        const auto ids=assign_union_branch_ids(spec.id_policy,spec.autoid,{},declarations,cfg.member_id_range);
        std::vector<TypeGraphDraft::Id> dependencies{d};
        dependencies.reserve(cases.size()+1);
        spec.branches.reserve(cases.size());
        for (std::size_t i=0;i<cases.size();++i) {
            const auto& c=cases[i];const auto imported=builder.import_type(c.member().model_type());
            spec.branches.push_back(branch(c,ids[i],builder.local_id(imported)));dependencies.push_back(imported);
        }
        builder.define_type(std::move(spec),dependencies);
        Access::apply(builder,Site::Type,0,annotations,cfg);
        for (std::size_t i=0;i<cases.size();++i) cases[i].member().apply(builder,Site::UnionBranch,i,cfg);
        return builder.build().model_type();
    }
};
} // namespace dds::core::xtypes
