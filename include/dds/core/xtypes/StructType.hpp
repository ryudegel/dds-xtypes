#pragma once
#include "MemberType.hpp"

namespace dds::core::xtypes {
// Concrete preview of the historical TStructType surface. All published
// types are still validated by the common graph builder. The member list
// owns views of the same immutable snapshot, not an independent schema.
class StructType : public DynamicType {
    using Access=preview_detail::AnnotationAccess;
    using Model=dds::xtypes::detail::StructSpec;
    using Ref=dds::xtypes::detail::TypeRef;
    using Limits=dds::xtypes::detail::ArenaLimits;
    using Site=dds::xtypes::detail::AnnotationSiteKind;
    struct State final:Projection {
        explicit State(const Ref& root,bool known_defaults):plain_root_defaults(known_defaults) {
            using namespace dds::xtypes::detail;
            const auto all=TypeView(root).get_all_members();members.reserve(all.size());
            for (const auto& member:all) members.push_back(MemberType::reflect(member,known_defaults && member.declaring_type().same_snapshot(root)));
            annotations=Access::reflect(root,{root.node(),Site::Type,0});
        }
        std::vector<MemberType> members;
        std::vector<Annotation> annotations;
        // Source scope defaults are not recoverable from an imported TypeRef.
        bool plain_root_defaults;
    };
public:
    StructType()=default; // nil parent/reference preview
    explicit StructType(const std::string& name):StructType(name,StructType{},std::vector<MemberType>{}) {}
    StructType(const std::string& name,const StructType& parent,const std::vector<MemberType>& members)
        :StructType(name,parent,members,std::vector<Annotation>{}) {}
    StructType(const std::string& name,const StructType& parent,const std::vector<MemberType>& members,const Annotation& annotation)
        :StructType(name,parent,members,std::vector<Annotation>{annotation}) {}
    StructType(const std::string& name,const StructType& parent,const std::vector<MemberType>& members,const std::vector<Annotation>& annotations)
        :StructType(make(name,parent,members,annotations,limits()),true) {}
    template<class Iter> StructType(const std::string& name,const StructType& parent,const Iter& begin,const Iter& end)
        :StructType(name,parent,std::vector<MemberType>(begin,end)) {}
    template<class MemberIter,class AnnotationIter> StructType(const std::string& name,const StructType& parent,
            const MemberIter& mb,const MemberIter& me,const AnnotationIter& ab,const AnnotationIter& ae)
        :StructType(name,parent,std::vector<MemberType>(mb,me),std::vector<Annotation>(ab,ae)) {}
    StructType parent() const {
        const auto root=model_type();const auto base=std::get<Model>(root.spec()).base;
        return base?StructType(root.related(*base)):StructType{};
    }
    const std::vector<MemberType>& members() const {return state().members;}
    const MemberType& member(std::uint32_t id) const {
        for (const auto& m:members()) if (m.effective_id()==id) return m;
        throw std::out_of_range("struct member ID");
    }
    const MemberType& member(const std::string& name) const {
        for (const auto& m:members()) if (m.name()==name) return m;
        throw std::out_of_range("struct member name");
    }
    const std::vector<Annotation>& annotations() const {return state().annotations;}
    StructType add_member(const MemberType& member) const {
        using namespace dds::xtypes::detail;
        const auto root=model_type();const auto& spec=std::get<Model>(root.spec());
        if (spec.autoid!=AutoId::Sequential) throw psm2012::UnsupportedProjection();
        const auto cfg=limits();const auto id=member.choose_id(members().size());
        auto builder=TypeBuilderFactoryCore::create_type_copy(root,cfg);
        const auto local=spec.members.size();
        builder->insert_aggregate_member(local,StructMember{id,member.name(),0},member.model_type());
        member.apply(*builder,Site::StructMember,local,cfg);
        return StructType(builder->build().model_type(),state().plain_root_defaults);
    }
    StructType remove_member(const MemberType& member) const {
        using namespace dds::xtypes::detail;
        const auto root=model_type();
        for (const auto& current:members()) {
            if (!member.matches_removal(current)) continue;
            const auto& view=*current.view_;
            // Removing an inherited declaration would implicitly edit its
            // base type. This operation is local to the requested aggregate.
            if (!view.declaring_type().same_snapshot(root)) throw psm2012::UnsupportedProjection();
            return StructType(TypeGraphDraft::without_aggregate_member(root,view.site().index,limits()),state().plain_root_defaults);
        }
        throw std::invalid_argument("member not found in struct snapshot");
    }
    StructType add_annotation(const Annotation& annotation) const {
        using namespace dds::xtypes::detail;
        auto combined=annotations();combined.push_back(annotation);Access::validate_unique(combined);
        auto builder=TypeBuilderFactoryCore::create_type_copy(model_type(),limits());
        Access::apply(*builder,Site::Type,0,{annotation},limits());
        return StructType(builder->build().model_type(),state().plain_root_defaults);
    }
    StructType remove_annotation(const Annotation& annotation) const {
        if (!state().plain_root_defaults) throw dds::xtypes::detail::psm2012::UnsupportedProjection();
        return StructType(Access::remove_root(model_type(),annotation,limits()),true);
    }
private:
    friend struct dds::xtypes::extensions::BindingInteropAccess;
    friend bool isFinal(const StructType&);
    friend bool isMutable(const StructType&);
    friend bool isNested(const StructType&);
    explicit StructType(const Ref& root,bool known_defaults=false):DynamicType(Native(root),std::get<Model>(root.spec()).name,{},std::make_shared<const State>(root,known_defaults)) {}
    const State& state() const {return projection_as<State>(TypeKind::STRUCTURE_TYPE);}
    Ref model_type() const {
        (void)state();return native(*this).model_type();
    }
    static Ref make(const std::string& name,const StructType& parent,const std::vector<MemberType>& members,
            const std::vector<Annotation>& annotations,Limits cfg) {
        using namespace dds::xtypes::detail;
        if (!descriptor_identifier(name,true)) throw std::invalid_argument("struct name");
        if (members.size()>cfg.metadata_items || members.size()>cfg.validation_steps) throw std::length_error("struct member budget");
        TypeBuilderCore builder(cfg);Model spec{name,AggregateExt::Appendable,{}, {}};
        std::vector<TypeGraphDraft::Id> dependencies;
        std::size_t ordinal=0;
        if (!parent.is_nil()) {
            const auto base=parent.model_type();const auto& parent_spec=std::get<Model>(base.spec());
            if (parent_spec.autoid!=AutoId::Sequential) throw psm2012::UnsupportedProjection();
            ordinal=parent.members().size();
            const auto imported=builder.import_type(base);spec.base=builder.local_id(imported);
            spec.ext=parent_spec.ext;dependencies.push_back(imported);
        }
        for (const auto& member:members) {
            const auto id=member.choose_id(ordinal++);const auto imported=builder.import_type(member.model_type());
            spec.members.push_back({id,member.name(),builder.local_id(imported)});dependencies.push_back(imported);
        }
        builder.define_type(std::move(spec),dependencies);
        Access::apply(builder,Site::Type,0,annotations,cfg);
        for (std::size_t i=0;i<members.size();++i) members[i].apply(builder,Site::StructMember,i,cfg);
        return builder.build().model_type();
    }
};
inline bool isFinal(const StructType& type) {
    const auto ref=type.model_type();
    return std::get<dds::xtypes::detail::StructSpec>(ref.spec()).ext==dds::xtypes::detail::AggregateExt::Final;
}
inline bool isMutable(const StructType& type) {
    const auto ref=type.model_type();
    return std::get<dds::xtypes::detail::StructSpec>(ref.spec()).ext==dds::xtypes::detail::AggregateExt::Mutable;
}
inline bool isNested(const StructType& type) {
    const auto ref=type.model_type();
    return std::get<dds::xtypes::detail::StructSpec>(ref.spec()).nested;
}
} // namespace dds::core::xtypes
