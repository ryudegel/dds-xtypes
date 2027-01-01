// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/dds.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

// Benchmark-only adapter from the common IDL parser to Cyclone's public C API.
// No idlc output or hand-maintained field lists participate in type creation.
namespace comparison {
namespace model=::dds::xtypes::detail;

struct CycloneUnsupported : std::runtime_error {using std::runtime_error::runtime_error;};
inline void cyclone_check(dds_return_t rc,const char* operation){
    if(rc==DDS_RETCODE_UNSUPPORTED)
        throw CycloneUnsupported(std::string("Cyclone DDS_RETCODE_UNSUPPORTED: ")+operation);
    if(rc!=DDS_RETCODE_OK)
        throw std::runtime_error(std::string("Cyclone ")+operation+": "+std::to_string(rc));
}

struct CycloneParticipant {
    dds_entity_t id=dds_create_participant(DDS_DOMAIN_DEFAULT,nullptr,nullptr);
    CycloneParticipant(){if(id<0)cyclone_check(id,"participant");}
    CycloneParticipant(const CycloneParticipant&)=delete;
    ~CycloneParticipant(){dds_delete(id);}
};

struct CycloneType {
    dds_dynamic_type_t value;
    bool owned=true;
    explicit CycloneType(dds_dynamic_type_t type):value(type){
        cyclone_check(value.ret,"create");
    }
    CycloneType(CycloneType&& other) noexcept
        :value(other.value),owned(std::exchange(other.owned,false)){}
    ~CycloneType(){if(owned)dds_dynamic_type_unref(&value);}
    explicit operator bool()const{return owned && value.ret==DDS_RETCODE_OK;}
    dds_dynamic_type_spec_t transfer(){
        dds_dynamic_type_spec_t spec{};
        spec.kind=DDS_DYNAMIC_TYPE_KIND_DEFINITION;
        spec.type.type=value;
        owned=false;
        return spec;
    }
};

inline dds_dynamic_type_kind_t primitive_kind(model::Kind kind){
    using K=model::Kind;
    switch(kind){
    case K::Int32:return DDS_DYNAMIC_INT32;
    case K::Int64:return DDS_DYNAMIC_INT64;
    case K::UInt32:return DDS_DYNAMIC_UINT32;
    case K::UInt64:return DDS_DYNAMIC_UINT64;
    case K::Byte:return DDS_DYNAMIC_BYTE;
    case K::Boolean:return DDS_DYNAMIC_BOOLEAN;
    case K::Float32:return DDS_DYNAMIC_FLOAT32;
    case K::Float64:return DDS_DYNAMIC_FLOAT64;
    default:throw std::runtime_error("unexpected benchmark primitive");
    }
}

inline CycloneType cyclone_build(dds_entity_t participant,const model::TypeRef& source,
                                 const std::string& path){
    const auto& spec=source.spec();
    auto child=[&](model::NodeId node,const std::string& label){
        auto ref=source.related(node);
        if(const auto* p=std::get_if<model::PrimitiveSpec>(&ref.spec())){
            dds_dynamic_type_spec_t result{};
            result.kind=DDS_DYNAMIC_TYPE_KIND_PRIMITIVE;
            result.type.primitive=primitive_kind(p->kind);
            return result;
        }
        return cyclone_build(participant,ref,label).transfer();
    };
    dds_dynamic_type_descriptor_t desc{};
    if(const auto* str=std::get_if<model::StringSpec>(&spec)){
        if(str->kind!=model::Kind::String8)throw std::runtime_error("non-narrow string");
        desc.kind=DDS_DYNAMIC_STRING8;
        desc.num_bounds=1;
        desc.bounds=&str->bound;
    }else if(const auto* a=std::get_if<model::ArraySpec>(&spec)){
        desc.kind=DDS_DYNAMIC_ARRAY;
        desc.name=path.c_str();
        desc.num_bounds=static_cast<uint32_t>(a->dimensions.size());
        desc.bounds=a->dimensions.data();
        desc.element_type=child(a->element,path+"_element");
    }else if(const auto* seq=std::get_if<model::SequenceSpec>(&spec)){
        desc.kind=DDS_DYNAMIC_SEQUENCE;
        desc.name=path.c_str();
        desc.num_bounds=1;
        desc.bounds=&seq->bound;
        desc.element_type=child(seq->element,path+"_element");
    }else{
        const auto& record=std::get<model::StructSpec>(spec);
        if((record.ext!=model::AggregateExt::Final && record.ext!=model::AggregateExt::Appendable) || record.base)
            throw std::runtime_error("unsupported benchmark struct");
        desc.kind=DDS_DYNAMIC_STRUCTURE;
        desc.name=record.name.c_str();
        CycloneType type(dds_dynamic_type_create(participant,desc));
        cyclone_check(dds_dynamic_type_set_extensibility(&type.value,
            record.ext==model::AggregateExt::Appendable?DDS_DYNAMIC_TYPE_EXT_APPENDABLE:DDS_DYNAMIC_TYPE_EXT_FINAL),"extensibility");
        if(record.nested)cyclone_check(dds_dynamic_type_set_nested(&type.value,true),"nested");
        for(const auto& f:record.members){
            if(f.optional || f.external || f.non_serialized)
                throw std::runtime_error("unsupported benchmark field flags");
            dds_dynamic_member_descriptor_t member{};
            member.name=f.name.c_str();
            member.id=f.id;
            member.index=DDS_DYNAMIC_MEMBER_INDEX_END;
            member.type=child(f.type,record.name+"_"+f.name);
            cyclone_check(dds_dynamic_type_add_member(&type.value,member),"member");
            if(f.key)cyclone_check(dds_dynamic_member_set_key(&type.value,f.id,true),"key");
            if(f.must_understand)cyclone_check(dds_dynamic_member_set_must_understand(&type.value,f.id,true),"must understand");
        }
        return type;
    }
    return CycloneType(dds_dynamic_type_create(participant,desc));
}

using RuntimeDescriptor=std::unique_ptr<dds_topic_descriptor_t,decltype(&dds_delete_topic_descriptor)>;
inline RuntimeDescriptor cyclone_descriptor(dds_entity_t participant,CycloneType& type){
    dds_typeinfo_t* info=nullptr;
    cyclone_check(dds_dynamic_type_register(&type.value,&info),"register");
    dds_topic_descriptor_t* descriptor=nullptr;
    const auto rc=dds_create_topic_descriptor(DDS_FIND_SCOPE_LOCAL_DOMAIN,participant,info,0,&descriptor);
    dds_free_typeinfo(info);
    cyclone_check(rc,"descriptor");
    if(!descriptor)throw std::runtime_error("missing runtime descriptor");
    return RuntimeDescriptor(descriptor,&dds_delete_topic_descriptor);
}
}
