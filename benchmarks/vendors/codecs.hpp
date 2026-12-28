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
bool bench_record_open(unsigned);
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
inline void check_rc(fd::ReturnCode_t rc){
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
inline auto make_type(unsigned count){
    auto factory=fd::DynamicTypeBuilderFactory::get_instance();
    auto td=fd::traits<fd::TypeDescriptor>::make_shared();
    td->kind(fd::TK_STRUCTURE);
    const std::string label=count?"Record"+std::to_string(count):"RuntimeTelemetry";
    td->name(label.c_str());
    td->extensibility_kind(fd::ExtensibilityKind::FINAL);
    auto builder=factory->create_type(td);
    require(bool(builder),"Fast DDS builder");
    const auto member=[&](unsigned id,const char* name,fd::TypeKind kind){
        auto md=fd::traits<fd::MemberDescriptor>::make_shared();
        md->id(id);
        md->name(name);
        md->type(factory->get_primitive_type(kind));
        check_rc(builder->add_member(md));
    };
    if(count){
        for(unsigned j=1;j<=count;++j)member(j,("v"+std::to_string(j)).c_str(),fd::TK_INT32);
    }else{
        member(1,"id",fd::TK_INT32);
        member(2,"ticks",fd::TK_INT64);
        member(3,"active",fd::TK_BOOLEAN);
    }
    auto type=builder->build();
    require(bool(type),"Fast DDS type");
    return type;
}
struct FastDynamic {
    fd::traits<fd::DynamicType>::ref_type type;
    fd::DynamicPubSubType codec{type};
    fd::traits<fd::DynamicData>::ref_type input=fd::DynamicDataFactory::get_instance()->create_data(type);
    fd::traits<fd::DynamicData>::ref_type output=fd::DynamicDataFactory::get_instance()->create_data(type);
    Payload wire;
    explicit FastDynamic(unsigned count=0):type(make_type(count)){require(input && output,"Fast DDS data");}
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
