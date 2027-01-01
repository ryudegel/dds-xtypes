// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <fastcdr/Cdr.h>
#include <fastdds/dds/xtypes/dynamic_types/DynamicDataFactory.hpp>
#include <fastdds/dds/xtypes/dynamic_types/DynamicTypeBuilderFactory.hpp>
#include <fastdds/dds/xtypes/dynamic_types/DynamicTypeBuilder.hpp>
#include <fastdds/dds/xtypes/dynamic_types/MemberDescriptor.hpp>
#include <fastdds/dds/xtypes/dynamic_types/DynamicPubSubType.hpp>
#include <fastdds/rtps/common/SerializedPayload.hpp>
#include "Telemetry.h"
#include <memory>

extern "C" {
const unsigned char* bench_write(const dds_topic_descriptor_t*,uint32_t,const void*,uint32_t);
bool bench_read(const dds_topic_descriptor_t*,uint32_t,void*);
bool bench_record_open(const dds_topic_descriptor_t*,unsigned);
void bench_track_fini(Bench_TrackData*);
const dds_topic_descriptor_t* bench_record_descriptor(void);
bool bench_cyclone_open(void);
void bench_cyclone_close(void);
const unsigned char* bench_cyclone_encode(bool,uint32_t,const Bench_Telemetry*,uint32_t);
bool bench_cyclone_decode(bool,uint32_t,Bench_Telemetry*);
}

namespace comparison {
namespace fd=eprosima::fastdds::dds;
namespace fc=eprosima::fastcdr;
using Payload=eprosima::fastdds::rtps::SerializedPayload_t;
inline void require(bool ok,const char* message){
    if(!ok)throw std::runtime_error(message);
}
struct FastUnsupported : std::runtime_error {using std::runtime_error::runtime_error;};
inline void check_rc(fd::ReturnCode_t rc){
    if(rc==fd::RETCODE_UNSUPPORTED)throw FastUnsupported("Fast DDS RETCODE_UNSUPPORTED");
    require(rc==fd::RETCODE_OK,"Fast DDS DynamicData operation failed");
}
struct FastStatic {
    Bench_Telemetry input{},output{};
    std::vector<unsigned char> wire;
    const unsigned char* encode(unsigned version,unsigned size){
        std::vector<unsigned char> tmp(size);
        fc::FastBuffer buffer(reinterpret_cast<char*>(tmp.data()),size);
        fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,version==1?fc::XCDRv1:fc::XCDRv2);
        cdr << input.id << input.ticks << input.active;
        require(cdr.get_serialized_data_length()==size,"Fast-CDR length");
        wire.swap(tmp);
        return wire.data();
    }
    void decode(unsigned version){
        fc::FastBuffer buffer(reinterpret_cast<char*>(wire.data()),wire.size());
        fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,version==1?fc::XCDRv1:fc::XCDRv2);
        cdr >> output.id >> output.ticks >> output.active;
        require(cdr.get_serialized_data_length()==wire.size(),"Fast-CDR input extent");
    }
};
struct Cyclone {
    bool runtime;
    Bench_Telemetry input{},output{};
    const unsigned char* encode(unsigned version,unsigned size){
        auto ptr=bench_cyclone_encode(runtime,version,&input,size);
        require(ptr!=nullptr,"Cyclone stream write");
        return ptr;
    }
    void decode(unsigned version){
        require(bench_cyclone_decode(runtime,version,&output),"Cyclone stream read");
    }
};
// Translate only the benchmark's IDL subset. No second list of members.
using FastType=fd::traits<fd::DynamicType>::ref_type;
inline FastType make_type(const ::dds::xtypes::detail::TypeRef& source){
    using namespace ::dds::xtypes::detail;
    auto factory=fd::DynamicTypeBuilderFactory::get_instance();
    const auto build=[](const auto& builder){
        require(bool(builder),"Fast DDS type builder");
        auto t=builder->build();
        require(bool(t),"Fast DDS type build");
        return t;
    };
    const auto& spec=source.spec();
    if(const auto* p=std::get_if<PrimitiveSpec>(&spec)){
        switch(p->kind){
        case Kind::Byte:return factory->get_primitive_type(fd::TK_BYTE);
        case Kind::Int32:return factory->get_primitive_type(fd::TK_INT32);
        case Kind::Int64:return factory->get_primitive_type(fd::TK_INT64);
        case Kind::UInt32:return factory->get_primitive_type(fd::TK_UINT32);
        case Kind::UInt64:return factory->get_primitive_type(fd::TK_UINT64);
        case Kind::Float32:return factory->get_primitive_type(fd::TK_FLOAT32);
        case Kind::Float64:return factory->get_primitive_type(fd::TK_FLOAT64);
        case Kind::Boolean:return factory->get_primitive_type(fd::TK_BOOLEAN);
        default:throw std::runtime_error("Unsupported benchmark primitive");
        }
    }
    if(const auto* s=std::get_if<StringSpec>(&spec)){
        require(s->kind==Kind::String8,"Expected narrow string");
        return build(factory->create_string_type(s->bound));
    }
    if(const auto* a=std::get_if<ArraySpec>(&spec))
        return build(factory->create_array_type(make_type(source.related(a->element)),a->dimensions));
    if(const auto* seq=std::get_if<SequenceSpec>(&spec))
        return build(factory->create_sequence_type(make_type(source.related(seq->element)),seq->bound));
    const auto& structure=std::get<StructSpec>(spec);
    require((structure.ext==AggregateExt::Final || structure.ext==AggregateExt::Appendable) && !structure.base,"Unsupported structure");
    auto td=fd::traits<fd::TypeDescriptor>::make_shared();
    td->kind(fd::TK_STRUCTURE);
    td->name(structure.name.c_str());
    td->extensibility_kind(structure.ext==AggregateExt::Appendable?
        fd::ExtensibilityKind::APPENDABLE:fd::ExtensibilityKind::FINAL);
    if(structure.nested)td->is_nested(true);
    auto builder=factory->create_type(td);
    require(bool(builder),"Fast DDS builder");
    for(const auto& field:structure.members){
        require(!field.optional && !field.external && !field.non_serialized,"Unsupported member flags");
        auto md=fd::traits<fd::MemberDescriptor>::make_shared();
        md->id(field.id);
        md->name(field.name.c_str());
        md->type(make_type(source.related(field.type)));
        md->is_key(field.key);
        md->is_must_understand(field.must_understand);
        check_rc(builder->add_member(md));
    }
    return build(builder);
}
struct FastDynamic {
    fd::traits<fd::DynamicType>::ref_type type;
    fd::DynamicPubSubType codec{type};
    fd::traits<fd::DynamicData>::ref_type input=fd::DynamicDataFactory::get_instance()->create_data(type);
    fd::traits<fd::DynamicData>::ref_type output=fd::DynamicDataFactory::get_instance()->create_data(type);
    Payload wire;
    explicit FastDynamic(const ::dds::xtypes::detail::TypeRef& schema):FastDynamic(make_type(schema)){}
    explicit FastDynamic(FastType built):type(std::move(built)){
        require(input && output,"Fast DDS data");
    }
    void set(int i){
        check_rc(input->set_int32_value(1,i));
        check_rc(input->set_int64_value(2,10000000000LL+i));
        check_rc(input->set_boolean_value(3,(i&1)!=0));
    }
    const unsigned char* encode(unsigned version,unsigned body){
        using Repr=fd::DataRepresentationId_t;
        Payload next(body+4);
        require(codec.serialize(&input,next,version==1?Repr::XCDR_DATA_REPRESENTATION:Repr::XCDR2_DATA_REPRESENTATION),
                "Fast DDS serialize");
        require(next.length==body+4 && next.data[0]==0 && next.data[1]==(version==1?1:7),"Fast DDS header");
        wire=std::move(next);
        return wire.data+4;
    }
    void decode(unsigned){require(codec.deserialize(wire,&output),"Fast DDS deserialize");}
    void validate(int i){
        int32_t id=0;int64_t ticks=0;bool active=false;
        check_rc(output->get_int32_value(id,1));
        check_rc(output->get_int64_value(ticks,2));
        check_rc(output->get_boolean_value(active,3));
        require(id==i && ticks==10000000000LL+i && active==((i&1)!=0),"Fast DDS round trip");
    }
};
}
