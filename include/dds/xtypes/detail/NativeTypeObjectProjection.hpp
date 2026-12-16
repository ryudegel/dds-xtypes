#pragma once
#include "TypeRef.hpp"
#include "NameValidation.hpp"
#include "CompleteAggregateValidation.hpp"
#include "MinimalTypeObject.hpp"
#include <new>
#include <type_traits>

namespace dds::xtypes::type_object_preview {

// A dependency-free DTO pair. No hash, verified evidence or registration
// authority is implied by a successful projection.
struct NativeLeafObjects {
    CompleteTypeObject complete;
    MinimalTypeObject minimal;
};

inline detail::Status project_leaf_objects(const detail::TypeRef& root,
        detail::OperationBudget& budget,NativeLeafObjects& out) noexcept {
    using detail::Status;
    using detail::AnnotationSiteKind;
    if(!root)return Status::InvalidArgument;
    try {
        const auto* spec=std::get_if<detail::StructSpec>(&root.spec());
        if(!spec || spec->base)return Status::Unsupported;
        const auto metadata=root.metadata();
        const auto unsupported_site=[&](detail::AnnotationSite site){
            if(!metadata)return false;
            const auto& parts=metadata->parts();
            return !root.custom_annotations(site).empty() ||
                   (parts.builtin && parts.builtin->text_at(site)) ||
                   !root.builtin_occurrences(site).empty();
        };
        auto st=budget.charge(2,1,sizeof(NativeLeafObjects));
        if(st!=Status::Ok)return st;
        if(unsupported_site({root.node(),AnnotationSiteKind::Type}))return Status::Unsupported;
        const auto n=spec->members.size();
        constexpr auto per_member=sizeof(CompleteStructMember)+sizeof(MinimalStructMember);
        if(n>(std::numeric_limits<std::size_t>::max)()/per_member)return Status::LimitExceeded;
        st=budget.charge(n,n,per_member*n);
        if(st!=Status::Ok)return st;
        st=budget.charge(spec->name.size(),0,spec->name.size());
        if(st!=Status::Ok)return st;
        if(!detail::valid_complete_name(spec->name))return Status::Unsupported;
        CompleteStructType dto{};
        dto.flags=static_cast<std::uint16_t>(
            (spec->ext==detail::AggregateExt::Final?1u:spec->ext==detail::AggregateExt::Appendable?2u:4u) |
            (spec->nested?8u:0u) | (spec->autoid==detail::AutoId::Hash?16u:0u));
        dto.detail.type_name=spec->name;
        dto.base.value=detail::Kind::None;
        dto.members.reserve(n);
        // Reserve the shared validators' work before invoking their local counters.
        std::size_t projection_steps=1;
        for(std::size_t i=0;i<n;++i){
            const auto& m=spec->members[i];
            if(m.name.size()>detail::max_name_bytes)return Status::LimitExceeded;
            st=budget.charge(8+2*m.name.size(),2,m.name.size());
            if(st!=Status::Ok)return st;
            if(m.non_serialized || unsupported_site({root.node(),AnnotationSiteKind::StructMember,i}))
                return Status::Unsupported;
            if(metadata){
                const auto& parts=metadata->parts();
                if((parts.defaults && parts.defaults->explicit_at({root.node(),i})) ||
                   (parts.ranges && parts.ranges->declared_member({root.node(),i})))
                    return Status::Unsupported;
            }
            TypeIdentifier id{};
            const auto& child=root.spec_at(m.type);
            if(const auto* primitive=std::get_if<detail::PrimitiveSpec>(&child)){
                id.value=primitive->kind;
            }else if(const auto* str=std::get_if<detail::StringSpec>(&child)){
                const auto tag=(str->kind==detail::Kind::String8?0x70u:0x72u)+(str->bound>255?1u:0u);
                id.value=StringIdentifier{static_cast<std::uint8_t>(tag),str->bound};
            }else return Status::Unsupported;
            if(unsupported_site({m.type,AnnotationSiteKind::Type}))return Status::Unsupported;
            const auto flags=static_cast<std::uint16_t>(
                (m.try_construct==detail::TryConstruct::Discard?1u:
                 m.try_construct==detail::TryConstruct::UseDefault?2u:3u) |
                (m.external?4u:0u) | (m.optional?8u:0u) |
                (m.must_understand?16u:0u) | (m.key?32u:0u));
            dto.members.push_back({m.id,flags,std::move(id),m.name});
            projection_steps+=3+m.name.size();
        }
        auto validation_steps=n;
        detail::CompleteAggregateValidation::validate(dto,detail::MemberIdRange::StrictV13,validation_steps);
        CompleteTypeObject complete{std::move(dto)};
        auto minimal=MinimalProjection::project(complete,CompleteToMinimalIds{},projection_steps);
        static_assert(std::is_nothrow_move_assignable_v<NativeLeafObjects>);
        out=NativeLeafObjects{std::move(complete),std::move(minimal)};
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

} // namespace dds::xtypes::type_object_preview
