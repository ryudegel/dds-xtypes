// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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

namespace native_projection {
// The enclosing member already reserves one step for its root identifier.
// MinimalProjection additionally debits each bound and child identifier.
inline detail::Status reserve_inline_steps(const TypeIdentifier& id,detail::OperationBudget& budget,
                                           std::size_t& steps,std::size_t depth=0){
    using detail::Status;
    if(depth>64)return Status::LimitExceeded;
    const auto* collection=std::get_if<TypeIdentifier::PlainCollection>(&id.value);
    if(!collection)return Status::Ok;
    const auto extra=collection->bounds.size()+collection->children.size();
    if(extra>(std::numeric_limits<std::size_t>::max)()-steps)return Status::LimitExceeded;
    const auto rc=budget.charge(extra,0,0);
    if(rc!=Status::Ok)return rc;
    steps+=extra;
    for(const auto& child:collection->children){
        const auto nested=reserve_inline_steps(child,budget,steps,depth+1);
        if(nested!=Status::Ok)return nested;
    }
    return Status::Ok;
}

inline bool unsupported_structure_annotation(const detail::TypeRef& root,detail::AnnotationSite site){
    if(!root.custom_annotations(site).empty())return true;
    const bool type=site.kind==detail::AnnotationSiteKind::Type;
    const auto& occurrences=root.builtin_occurrences(site);
    if(occurrences.size()>16)return true;
    const auto metadata=root.metadata();
    const auto* text=metadata && metadata->parts().builtin?metadata->parts().builtin->text_at(site):nullptr;
    for(const auto& occurrence:occurrences){
        const auto& id=occurrence->name;
        if(type){
            if(id=="verbatim" && text && text->verbatim().size()==1)continue;
            if(id=="final" || id=="appendable" || id=="mutable" || id=="extensibility" ||
               id=="nested" || id=="autoid" || id=="topic" || id=="data_representation")continue;
        }else{
            if(id=="unit" && text && text->unit())continue;
            if(id=="id" || id=="key" || id=="optional" || id=="external" ||
               id=="must_understand" || id=="try_construct")continue;
        }
        return true;
    }
    if(!text)return false;
    if(type)return text->unit() || text->decoded_hash_id() || text->verbatim().size()>1;
    return !text->verbatim().empty();
}

template<class Resolve>
detail::Status structure(const detail::TypeRef& root,
        detail::OperationBudget& budget,NativeLeafObjects& out,const CompleteToMinimalIds& ids,Resolve resolve) noexcept {
    using detail::Status;
    using detail::AnnotationSiteKind;
    if(!root)return Status::InvalidArgument;
    try {
        const auto* spec=std::get_if<detail::StructSpec>(&root.spec());
        if(!spec)return Status::Unsupported;
        const auto metadata=root.metadata();
        const auto unsupported_site=[&](detail::AnnotationSite site){
            if(!metadata)return false;
            if(site.node==root.node())return unsupported_structure_annotation(root,site);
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
        if(metadata && metadata->parts().builtin){
            const auto* text=metadata->parts().builtin->text_at({root.node(),AnnotationSiteKind::Type});
            if(text && !text->verbatim().empty()){
                const auto& v=text->verbatim().front();
                detail::validate_verbatim_placement(v.placement);
                constexpr const char* placements[]={"BEGIN_FILE","BEFORE_DECLARATION","BEGIN_DECLARATION",
                    "END_DECLARATION","AFTER_DECLARATION","END_FILE"};
                st=budget.charge(v.text.size(),1,v.text.size());if(st!=Status::Ok)return st;
                st=budget.charge(v.language.size(),1,v.language.size());if(st!=Status::Ok)return st;
                dto.detail.ann_builtin.emplace().verbatim=AppliedVerbatimAnnotation{
                    placements[static_cast<std::size_t>(v.placement)],v.language,v.text};
            }
        }
        dto.base.value=detail::Kind::None;
        if(spec->base){
            st=resolve(*spec->base,dto.base);
            if(st!=Status::Ok)return st;
        }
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
            }else {
                st=resolve(m.type,id);
                if(st!=Status::Ok)return st;
                st=reserve_inline_steps(id,budget,projection_steps);
                if(st!=Status::Ok)return st;
            }
            if((std::holds_alternative<detail::PrimitiveSpec>(child) ||
                std::holds_alternative<detail::StringSpec>(child)) &&
                unsupported_site({m.type,AnnotationSiteKind::Type}))return Status::Unsupported;
            const auto flags=static_cast<std::uint16_t>(
                (m.try_construct==detail::TryConstruct::Discard?1u:
                 m.try_construct==detail::TryConstruct::UseDefault?2u:3u) |
                (m.external?4u:0u) | (m.optional?8u:0u) |
                (m.must_understand?16u:0u) | (m.key?32u:0u));
            dto.members.push_back({m.id,flags,std::move(id),m.name});
            if(metadata && metadata->parts().builtin){
                const auto* text=metadata->parts().builtin->text_at({root.node(),AnnotationSiteKind::StructMember,i});
                if(text && (text->unit() || text->decoded_hash_id())){
                    auto& builtin=dto.members.back().ann_builtin.emplace();
                    if(text->unit()){
                        const auto size=text->unit()->size();
                        st=budget.charge(size,1,size);if(st!=Status::Ok)return st;
                        builtin.unit=text->unit();
                    }
                    if(text->decoded_hash_id()){
                        const auto size=text->decoded_hash_id()->size();
                        st=budget.charge(size,1,size);if(st!=Status::Ok)return st;
                        builtin.hash_id=text->decoded_hash_id();
                    }
                }
            }
            projection_steps+=3+m.name.size();
        }
        auto validation_steps=n;
        detail::CompleteAggregateValidation::validate(dto,detail::MemberIdRange::StrictV13,validation_steps);
        CompleteTypeObject complete{std::move(dto)};
        auto minimal=MinimalProjection::project(complete,ids,projection_steps);
        static_assert(std::is_nothrow_move_assignable_v<NativeLeafObjects>);
        out=NativeLeafObjects{std::move(complete),std::move(minimal)};
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

} // namespace native_projection

inline detail::Status project_leaf_objects(const detail::TypeRef& root,
        detail::OperationBudget& budget,NativeLeafObjects& out) noexcept {
    return native_projection::structure(root,budget,out,CompleteToMinimalIds{},
        [](detail::NodeId,TypeIdentifier&){return detail::Status::Unsupported;});
}

} // namespace dds::xtypes::type_object_preview
