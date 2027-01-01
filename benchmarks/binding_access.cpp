// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "binding_samples.hpp"
#ifdef BENCH_UMAA
#include "vendors/umaa_values.hpp"
#endif
#include "schema.hpp"
#include <dds/xtypes/frontend/LocalTypeImport.hpp>
#include "TraditionalDynamicCodec.hpp"
#ifdef XTYPES_BENCH_MODERN
#include "ModernDynamicCodec.hpp"
#include <dds/core/xtypes/TypeProvider.hpp>
#else
namespace dds::core::xtypes { class DynamicData; }
#endif
#include <cstddef>
#include <fstream>
#include <iterator>
#include <functional>
#include <tuple>
#ifdef XTYPES_VENDOR_RUN
#include "vendors/codecs.hpp"
#include "vendors/cyclone_types.hpp"
#endif

#if defined(BENCH_UMAA) && defined(XTYPES_VENDOR_RUN)
extern "C" const unsigned char* bench_rewrite(const dds_topic_descriptor_t*,const void*,uint32_t);
#endif
namespace access_bench {
namespace tr=dds::xtypes::traditional;
namespace n=dds::xtypes::detail;

using Clock=std::chrono::steady_clock;
constexpr n::Limits work{100000000,10000000,64,512u*1024*1024};
constexpr n::DataAccessLimits storage{2000000,2000000,64,128u*1024*1024};
namespace mo=dds::core::xtypes;
template<class T> constexpr bool modern=std::is_same_v<std::decay_t<T>,mo::DynamicData>;
template<class T> bool valid_type(const T& type){return bool(type);}
#ifdef XTYPES_BENCH_MODERN
bool valid_type(const mo::DynamicType& type){return !type.is_nil();}
#endif
void ok(n::Status status){
    if(status!=n::Status::Ok)throw std::runtime_error("XTypes status "+std::to_string(static_cast<int>(status)));
}
namespace files=dds::xtypes::frontend;
namespace fs=std::filesystem;

static tr::DynamicTypeRef classic(const std::string& url,const std::string& name){
    auto builder=tr::DynamicTypeBuilderFactory::create_type_w_uri(url,name,{});
    require_ok(bool(builder));
    auto type=builder->build();
    require_ok(type && type->get_name()==name);
    return type;
}

// Keep idl_to_type comparable across vendors. Use the original tree for the
// SMART data objects; never substitute the flattened type on a failed import.
template<class Build>
auto load_public(const char* file,const std::string& name,const char* api,Build build){
    const bool report=name.rfind("UMAA::",0)==0;
    const std::string qualified=report?name:"Bench::"+name;
    const auto input=fs::absolute(file);
    const auto url=files::file_url(input);
    double elapsed=0;
    for(int i=-1;i<11;++i){
        const auto start=Clock::now();
        auto type=build(url,qualified);
        const auto stop=Clock::now();
        require_ok(valid_type(type));
        if(i>=0)elapsed+=std::chrono::duration<double,std::nano>(stop-start).count();
        if(i==10){
            std::cout<<name<<','<<api<<",idl_to_type,11,"<<elapsed/11<<'\n';
#ifndef BENCH_UMAA
            return type;
#endif
        }
    }
#ifdef BENCH_UMAA
    const auto base=input.parent_path()/(input.filename()=="vendor-runtime.idl"?"vendor-runtime-inputs":"original");
    fs::path source="Telemetry.idl";
    if(report){
        std::ifstream index(base/"roots.tsv");
        std::string row;
        source.clear();
        while(std::getline(index,row)){
            if(row.rfind(name+"\t",0)==0){
                require_ok(source.empty());
                source=fs::u8path(row.substr(name.size()+1));
            }
        }
        require_ok(!source.empty());
    }else if(name.rfind("Shape",0)==0 || name=="SparseReadings" || name=="OffsetReadings"){
        source="Extra.idl";
    }
    files::ScopedIdlImport original(base);
    auto result=build(files::file_url(base/source),qualified);
    require_ok(valid_type(result));
    return result;
#else
    throw std::runtime_error("No type built");
#endif
}
#ifdef XTYPES_VENDOR_RUN
template<class Build>
auto load_peer(const char* file,const std::string& name,const char* api,Build build){
    const auto url=files::file_url(file);
    const std::string qualified=name.rfind("UMAA::",0)==0?name:"Bench::"+name;
    double elapsed=0;
    for(int i=-1;i<11;++i){
        const auto start=Clock::now();
        auto type=classic(url,qualified);
        auto result=build(tr::preview_detail::Access::get(type)->model_type(),qualified);
        const auto stop=Clock::now();
        require_ok(valid_type(result));
        if(i>=0)elapsed+=std::chrono::duration<double,std::nano>(stop-start).count();
        if(i==10){
            std::cout<<name<<','<<api<<",idl_to_type,11,"<<elapsed/11<<'\n';
            return result;
        }
    }
    throw std::runtime_error("No peer type built");
}
#endif
#ifdef BENCH_UMAA
template<class Operation>
void wire_probe(const std::string& name,const char* api,unsigned version,const char* phase,
                const char* policy,Operation operation){
    struct Sample {n::OperationBudget budget{work};};
    std::vector<Sample> samples(bench_probe::trials+4);
    unsigned index=0;
    const bool bare=std::string(api).find("_body")!=std::string::npos;
    bench_probe::record(bare?"bare":"dynamic",name,api,version,phase,policy,
        [&]{operation(samples[index++].budget);});
}
#endif
template<class Operation>
void wire_time(const std::string& name,const char* api,unsigned batch,unsigned version,
               const char* phase,Operation operation){
    struct Sample {n::OperationBudget budget{work};};
    double total=0;
    const auto batches=plan(name,batch,phase,version);
    for(int k=-4;k<batches.rounds();++k){
        const unsigned width=batches.size(k);
        Sample samples[32];
        const auto start=Clock::now();
        for(unsigned i=0;i<width;++i)operation(samples[i].budget);
        const auto stop=Clock::now();
        if(k>=0)total+=std::chrono::duration<double,std::nano>(stop-start).count();
    }
#ifdef BENCH_UMAA
    wire_probe(name,api,version,phase,"reuse",operation);
#endif
    std::cout<<name<<','<<api<<','<<phase<<"_xcdr"<<version<<','<<batches.calls<<','<<total/batches.calls<<'\n';
}
#ifdef BENCH_UMAA
// Compare dynamic bodies to the same verified static reference.
void check_report(const std::string& name,unsigned version,const std::uint8_t* bytes,std::size_t length){
    const bool track=name.rfind("TrackData",0)==0;
    const bool extra=name.rfind("Shape",0)==0 || name=="SparseReadings" || name=="OffsetReadings";
    if(!track && !extra && name.rfind("Block",0)!=0 && !umaa_bench::report(name))return;
    const auto label=bench_count::body_label(name);
    require_ok(length>=4);
    std::vector<unsigned char> body(bytes+4,bytes+length);
    std::ifstream stream("XTypes-"+label+"-"+std::to_string(version)+".bin",std::ios::binary);
    require_ok(stream.good());
    std::vector<unsigned char> expected{std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
    require_ok(!stream.bad() && body.size()==expected.size() && body.size()>=(extra?16u:44u));
    if(track){
        const auto count=std::stoul(name.substr(9));
        require_ok(body.size()==84+count*(version==1?24:20));
        if(version==1){
            std::fill_n(body.begin()+4,4,0);
            for(unsigned i=0;i<count;++i)std::fill_n(body.begin()+84+i*24,4,0);
        }
        std::fill_n(body.begin()+(version==1?29:25),3,0);
        std::fill_n(body.begin()+(version==1?77:73),3,0);
    }
    if(version==1 && name==umaa_bench::pulse)std::fill_n(body.begin()+4,4,0);
    if(version==1 && name==umaa_bench::clock_report)std::fill_n(body.begin()+12,4,0);
    if(body!=expected)throw std::runtime_error(name+" static/dynamic body mismatch XCDR"+std::to_string(version));
}
#endif
template<class Data,class Bridge>
struct BindingWire {
    Data& input;
    static void project(n::BindingDataReference& ref,n::OperationBudget& budget,Data& output){
        if constexpr(modern<Data>)ok(Bridge::project_modern_data(ref,budget,output,{work,storage}));
        else ok(Bridge::project_traditional_data(ref,budget,output,{work,storage}));
    }
    std::array<std::vector<std::uint8_t>,2> bytes;
    template<class Validate>
    void operator()(const std::string& name,const char* api,unsigned batch,Validate validate){
        for(unsigned v:{1u,2u}){
            n::OperationBudget setup(work);
            const n::BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,2097152,1048576,
                v==1?dds::cdr::CdrVersion::XCDR1:dds::cdr::CdrVersion::XCDR2};
            n::DynamicSupportOptions opts{profile,profile,storage,true};
            // Match DynamicPubSubType encapsulation before RTPS tail padding.
            opts.tx_frame=opts.rx_frame=n::SampleFraming::CoreTable39FourOctet;
            n::DynamicTypeSupport support;
            ok(Bridge::bind(input,opts,setup,support));
            n::BindingDataReference received;
            ok(support.create_sample(setup,received));
            Data output;
            project(received,setup,output);
            auto& payload=bytes[v-1];
            wire_time(name,api,batch,v,"serialize",[&](auto& w){
                ok(Bridge::serialize_framed(support,input,w,payload));
            });
            // Table 39 PLAIN little-endian identifiers differ from RTPS
            // Table 60 for XCDR2. Validate each producer in its own context.
            const bool delimited=v==2 && name.rfind("UMAA::",0)==0;
            const unsigned id=v==1?0x01u:delimited?0x15u:0x11u;
#ifdef BENCH_UMAA
            check_report(name,v,payload.data(),payload.size());
            wire_probe(name,api,v,"serialize","fresh",[&](auto& w){
                std::vector<std::uint8_t> fresh;
                fresh.reserve(payload.size());
                ok(Bridge::serialize_framed(support,input,w,fresh));
                require_ok(fresh.size()==payload.size());
#ifdef _MSC_VER
                _ReadWriteBarrier();
#else
                asm volatile("" : : "m"(fresh) : "memory");
#endif
            });
#endif
            if(payload.size()<4 || payload[0]!=0 || payload[1]!=id || payload[2]!=0 || payload[3]!=0)
                throw std::runtime_error(name+" XTypes Table 39 XCDR"+std::to_string(v)+
                    " bytes="+std::to_string(payload.size())+" expected ID="+std::to_string(id)+
                    " actual ID="+(payload.size()<2?"missing":std::to_string(payload[1])));
            wire_time(name,api,batch,v,"deserialize",[&](auto& w){
                ok(Bridge::deserialize_framed_exact(support,{payload.data(),payload.size()},output,w));
            });
            validate(output);
        }
    }
};
using LocalWire=BindingWire<tr::DynamicDataRef,tr::preview_detail::DataCodecAccess>;
#ifdef XTYPES_VENDOR_RUN
template<class Data,class Bridge>
std::vector<std::uint8_t> block_bytes(const BindingWire<Data,Bridge>& local,const char* api){
    constexpr unsigned size=1048576;
    const std::string name="Block1048576";
    const n::BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,2097152,size,dds::cdr::CdrVersion::XCDR2};
    n::OperationBudget setup(work);
    n::DynamicTypeSupport support;
    ok(Bridge::bind(local.input,{profile,profile,storage,true},setup,support));
    n::BindingDataReference ref;
    ok(support.create_sample(setup,ref));
    Data output;
    BindingWire<Data,Bridge>::project(ref,setup,output);
    std::vector<std::uint8_t> body;
    wire_time(name,api,1,2,"serialize",[&](auto& w){
        ok(Bridge::serialize(support,local.input,w,body));
    });
    require_ok(body.size()==size && local.bytes[1].size()==size+4 &&
               std::equal(body.begin(),body.end(),local.bytes[1].begin()+4));
    wire_time(name,api,1,2,"deserialize",[&](auto& w){
        ok(Bridge::deserialize(support,{body.data(),body.size()},profile,output,w));
    });
    std::vector<std::uint8_t> received;
    if constexpr(modern<Data>)require_ok(output.template value<std::vector<std::uint8_t>>(0)==body);
    else require_ok(output->get_byte_values(received,0)==tr::RETCODE_OK && received==body);
    return body;
}
// Compare both PSM bodies with Cyclone's generated and runtime descriptors.
void block_body(const LocalWire& local,const dds_topic_descriptor_t* runtime){
    constexpr unsigned size=1048576;
    const std::string name="Block1048576";
    const auto body=block_bytes(local,"xtypes_body");
    require_ok(runtime && runtime->m_size==size && runtime->m_ops &&
               runtime->m_nops>=1 && runtime->m_ops[1]==offsetof(Bench_Block1048576,payload));
    const auto* desc=&Bench_Block1048576_desc;
    auto sample=std::make_unique<Bench_Block1048576>();
    auto decoded=std::make_unique<Bench_Block1048576>();
    static_assert(sizeof(sample->payload)==size);
    std::copy(body.begin(),body.end(),sample->payload);
    const unsigned char* data=nullptr;
    struct Release {~Release(){bench_cyclone_close();}} release;
#ifdef BENCH_UMAA
    data=bench_write(desc,2,sample.get(),size);
    require_ok(data!=nullptr);
#endif
    wire_time(name,"cyclone_body",1,2,"serialize",[&](auto&){
#ifdef BENCH_UMAA
        data=bench_rewrite(desc,sample.get(),size);
#else
        data=bench_write(desc,2,sample.get(),size);
#endif
        require_ok(data!=nullptr);
    });
    require_ok(std::equal(body.begin(),body.end(),data));
    wire_time(name,"cyclone_body",1,2,"deserialize",[&](auto&){
        require_ok(bench_read(desc,2,decoded.get()));
    });
    require_ok(std::equal(body.begin(),body.end(),decoded->payload));
    std::fill_n(decoded->payload,size,0);
#ifdef BENCH_UMAA
    data=bench_write(runtime,2,sample.get(),size);
    require_ok(data!=nullptr);
#endif
    wire_time(name,"cyclone_runtime_body",1,2,"serialize",[&](auto&){
#ifdef BENCH_UMAA
        data=bench_rewrite(runtime,sample.get(),size);
#else
        data=bench_write(runtime,2,sample.get(),size);
#endif
        require_ok(data!=nullptr);
    });
    require_ok(std::equal(body.begin(),body.end(),data));
    wire_time(name,"cyclone_runtime_body",1,2,"deserialize",[&](auto&){
        require_ok(bench_read(runtime,2,decoded.get()));
    });
    require_ok(std::equal(body.begin(),body.end(),decoded->payload));
}
struct FastWire {
    comparison::FastDynamic& fast;
    const LocalWire& reference;
    const dds_topic_descriptor_t* runtime;
    template<class Validate>
    void operator()(const std::string& name,const char* api,unsigned batch,Validate validate){
        using Repr=comparison::fd::DataRepresentationId_t;
        for(unsigned v:{1u,2u}){
            const auto& expected=reference.bytes[v-1];
            comparison::Payload payload(static_cast<std::uint32_t>(expected.size()));
            const auto repr=v==1?Repr::XCDR_DATA_REPRESENTATION:Repr::XCDR2_DATA_REPRESENTATION;
            wire_time(name,api,batch,v,"serialize",[&](auto&){
                if(!fast.codec.serialize(&fast.input,payload,repr))
                    throw std::runtime_error(name+" Fast DDS serialize XCDR"+std::to_string(v));
            });
            const unsigned id=v==1?0x01u:name.rfind("UMAA::",0)==0?0x09u:0x07u; // Fast DDS RTPS Table 60
            if(payload.length!=expected.size() || payload.data[0]!=0 || payload.data[1]!=id)
                throw std::runtime_error(name+" Fast DDS XCDR"+std::to_string(v)+
                    " expected bytes="+std::to_string(expected.size())+" actual="+std::to_string(payload.length)+
                    " expected ID="+std::to_string(id)+" actual ID="+
                    (payload.length<2?"missing":std::to_string(payload.data[1])));
#ifdef BENCH_UMAA
            check_report(name,v,payload.data,payload.length);
            wire_probe(name,api,v,"serialize","fresh",[&](auto&){
                comparison::Payload fresh(static_cast<std::uint32_t>(expected.size()));
                require_ok(fast.codec.serialize(&fast.input,fresh,repr) && fresh.length==expected.size());
#ifdef _MSC_VER
                _ReadWriteBarrier();
#else
                asm volatile("" : : "m"(fresh) : "memory");
#endif
            });
#endif
            wire_time(name,api,batch,v,"deserialize",[&](auto&){
                if(!fast.codec.deserialize(payload,&fast.output))
                    throw std::runtime_error(name+" Fast DDS deserialize XCDR"+std::to_string(v));
            });
            validate(fast.output);
        }
        if(name=="Block1048576")block_body(reference,runtime);
    }
};
#endif
template<class Data,class Check,class Wire>
void fields(const std::string& name,const char* api,Data& data,Check check,Wire& wire){
    const auto type=bench_schema::type(name);
    const auto& members=std::get<n::StructSpec>(type.spec()).members;
#ifdef BENCH_UMAA
    if(name.rfind("Shape",0)==0){
        const bool angle=name=="Shape2Final", spatial=name=="Shape3Final", reordered=name=="Shape4Final";
        const unsigned x=reordered?2:1,y=reordered?3:2,size=reordered?1:spatial?4:3;
        using Values=std::tuple<std::string,std::int32_t,std::int32_t,std::int32_t,std::int32_t,float>;
        access(name,api,data,Values{"RED",17,-8,12,spatial?9:0,angle?2.5f:0.f},
            Values{"BLUE",21,5,19,spatial?3:0,angle?1.25f:0.f},32,
            [&](auto& s,const Values& v){
                const auto& [color,a,b,diameter,z,f]=v;
                if constexpr(modern<Data>){
                    s.value(0,color);s.value(x,a);s.value(y,b);s.value(size,diameter);
                    if(spatial)s.value(3,z);
                    if(angle)s.value(4,f);
                }else{
                    check(s->set_string_value(0,color));check(s->set_int32_value(x,a));
                    check(s->set_int32_value(y,b));check(s->set_int32_value(size,diameter));
                    if(spatial)check(s->set_int32_value(3,z));
                    if(angle)check(s->set_float32_value(4,f));
                }
            },
            [&](auto& s,Values& v){
                auto& [color,a,b,diameter,z,f]=v;
                if constexpr(modern<Data>){
                    color=s.template value<std::string>(0);a=s.template value<std::int32_t>(x);
                    b=s.template value<std::int32_t>(y);diameter=s.template value<std::int32_t>(size);
                    if(spatial)z=s.template value<std::int32_t>(3);
                    if(angle)f=s.template value<float>(4);
                }else{
                    check(s->get_string_value(color,0));check(s->get_int32_value(a,x));
                    check(s->get_int32_value(b,y));check(s->get_int32_value(diameter,size));
                    if(spatial)check(s->get_int32_value(z,3));
                    if(angle)check(s->get_float32_value(f,4));
                }
            },std::ref(wire));
        return;
    }
#endif
    if(name=="Telemetry"){
        using Values=std::tuple<std::int32_t,std::int64_t,bool>;
        access(name,api,data,Values{17,10000000017LL,true},Values{18,10000000018LL,false},32,
            [&](auto& s,const Values& v){
                if constexpr(modern<Data>){
                    s.value(1,std::get<0>(v));
                    s.value(2,std::get<1>(v));
                    s.value(3,std::get<2>(v));
                }else{
                    check(s->set_int32_value(1,std::get<0>(v)));
                    check(s->set_int64_value(2,std::get<1>(v)));
                    check(s->set_boolean_value(3,std::get<2>(v)));
                }
            },
            // Input and decoded output share Data. Explicitly bind the status
            // checker so MSVC need not infer it in a nested generic lambda.
            [&check](Data& s,Values& v){
                if constexpr(modern<Data>){
                    v={s.template value<std::int32_t>(1),s.template value<std::int64_t>(2),s.template value<bool>(3)};
                }else{
                    check(s->get_int32_value(std::get<0>(v),1));
                    check(s->get_int64_value(std::get<1>(v),2));
                    check(s->get_boolean_value(std::get<2>(v),3));
                }
            },std::ref(wire));
        return;
    }
    if(name.find("Block")==0){
        const auto id=members.at(0).id;
        const auto size=std::get<n::ArraySpec>(type.arena()->at(members.at(0).type)).array_extent();
        using Bytes=std::vector<std::uint8_t>;
        Bytes a(size),b(size);
        for(std::size_t i=0;i<size;++i){
            a[i]=static_cast<std::uint8_t>((i*37u+(i>>8)+(i>>16))&255u);
            b[i]=static_cast<std::uint8_t>(a[i]^255u);
        }
        access(name,api,data,a,b,size<=1024?32u:size<=65536?4u:1u,
            [&](auto& s,const Bytes& v){
                if constexpr(modern<Data>)s.value(id,v);
                else check(s->set_byte_values(id,v));
            },
            [&](auto& s,Bytes& v){
                if constexpr(modern<Data>)v=s.template value<Bytes>(id);
                else check(s->get_byte_values(v,id));
            },std::ref(wire));
        return;
    }
    std::vector<std::uint32_t> ids;
    for(const auto& m:members)ids.push_back(m.id);
    record(name,api,data,static_cast<unsigned>(ids.size()),
        [&](auto& s,const Row& v){
            for(std::size_t i=0;i<ids.size();++i){
                if constexpr(modern<Data>)s.value(ids[i],v[i]);
                else check(s->set_int32_value(ids[i],v[i]));
            }
        },
        [&](auto& s,Row& v){
            for(std::size_t i=0;i<ids.size();++i){
                if constexpr(modern<Data>)v[i]=s.template value<std::int32_t>(ids[i]);
                else check(s->get_int32_value(v[i],ids[i]));
            }
        },std::ref(wire));
}
struct Point {
    double lat,lon;
    float alt;
    bool operator==(const Point& v) const {return lat==v.lat && lon==v.lon && alt==v.alt;}
};
struct Track {
    std::uint32_t id;
    std::uint64_t stamp;
    std::string label;
    bool valid;
    std::array<float,3> velocity,acceleration;
    std::vector<Point> points;
    bool operator==(const Track& v) const {
        return id==v.id && stamp==v.stamp && label==v.label && valid==v.valid &&
               velocity==v.velocity && acceleration==v.acceleration && points==v.points;
    }
};
template<class Ref,class Check,class F>
void loan(Ref& owner,unsigned id,Check check,F use){
    if constexpr(modern<Ref>){
        auto value=owner.loan_value(id);
        require_ok(!value.is_nil());
        try{use(value);}
        catch(...){owner.return_loaned_value(value);throw;}
        owner.return_loaned_value(value);
    }else{
        auto value=owner->loan_value(id);
        require_ok(bool(value));
        try{use(value);}
        catch(...){owner->return_loaned_value(value);throw;}
        check(owner->return_loaned_value(value));
    }
}
template<bool Write,class Ref,class T,class Check>
void track_fields(Ref& data,T& row,Check check){
    if constexpr(modern<Ref>){
        if constexpr(Write){
            data.value(0,row.id);
            data.value(1,row.stamp);
            data.value(2,row.label);
            data.value(6,row.valid);
        }else{
            row.id=data.template value<std::uint32_t>(0);
            row.stamp=data.template value<std::uint64_t>(1);
            row.label=data.template value<std::string>(2);
            row.valid=data.template value<bool>(6);
        }
    }else if constexpr(Write){
        check(data->set_uint32_value(0,row.id));
        check(data->set_uint64_value(1,row.stamp));
        check(data->set_string_value(2,row.label));
        check(data->set_boolean_value(6,row.valid));
    }else{
        check(data->get_uint32_value(row.id,0));
        check(data->get_uint64_value(row.stamp,1));
        check(data->get_string_value(row.label,2));
        check(data->get_boolean_value(row.valid,6));
    }
    for(unsigned id:{4u,5u})loan(data,id,check,[&](auto& array){
        auto& axes=id==4?row.velocity:row.acceleration;
        for(unsigned j=0;j<3;++j){
            if constexpr(modern<Ref>){
                if constexpr(Write)array.value(j,axes[j]);
                else axes[j]=array.template value<float>(j);
            }else if constexpr(Write)check(array->set_float32_value(j,axes[j]));
            else check(array->get_float32_value(axes[j],j));
        }
    });
    auto point=[&](auto& sample,auto& p){
        if constexpr(modern<Ref>){
            if constexpr(Write){
                sample.value(0,p.lat);
                sample.value(1,p.lon);
                sample.value(2,p.alt);
            }else{
                p.lat=sample.template value<double>(0);
                p.lon=sample.template value<double>(1);
                p.alt=sample.template value<float>(2);
            }
        }else if constexpr(Write){
            check(sample->set_float64_value(0,p.lat));
            check(sample->set_float64_value(1,p.lon));
            check(sample->set_float32_value(2,p.alt));
        }else{
            check(sample->get_float64_value(p.lat,0));
            check(sample->get_float64_value(p.lon,1));
            check(sample->get_float32_value(p.alt,2));
        }
    };
    loan(data,3,check,[&](auto& v){point(v,row.points[0]);});
    loan(data,7,check,[&](auto& history){
        if constexpr(!Write){
            if constexpr(modern<Ref>)row.points.resize(1u+history.item_count());
            else row.points.resize(1u+history->get_item_count());
        }
        for(unsigned j=1;j<row.points.size();++j)
            loan(history,j-1,check,[&](auto& v){point(v,row.points[j]);});
    });
}
template<class Ref,class Check,class Wire>
void track(unsigned count,const char* api,Ref& data,Check check,Wire& wire){
    const auto make=[&](unsigned i){
        const float x=static_cast<float>(i);
        Track r{4000000000u+i,1700000000000000ULL+i,"TRK-000"+std::to_string(i),
                i!=0,{x,-2+x,3+x},{x+0.25f,x-0.5f,x+1},{}};
        for(unsigned j=0;j<=count;++j)
            r.points.push_back({37.5+i+j*0.001,126.9-i-j*0.001,static_cast<float>(j)+x});
        return r;
    };
    access("TrackData"+std::to_string(count),api,data,make(0),make(1),8,
        [&](auto& sample,const Track& r){track_fields<true>(sample,r,check);},
        [&](auto& sample,Track& r){track_fields<false>(sample,r,check);},std::ref(wire));
}
#ifdef BENCH_UMAA
enum class ReportKind {Date,Power,Pulse,Clock};
template<bool Write,class Ref,class RowType,class Check>
void umaa_fields(ReportKind kind,Ref& data,RowType& row,Check check){
    auto stamp=[&](unsigned id,auto& value){
        loan(data,id,check,[&](auto& part){
            if constexpr(modern<Ref>){
                if constexpr(Write){
                    part.value(0,value.seconds);
                    part.value(1,value.nanos);
                }else{
                    value.seconds=part.template value<std::int64_t>(0);
                    value.nanos=part.template value<std::int32_t>(1);
                }
            }else if constexpr(Write){
                check(part->set_int64_value(0,value.seconds));
                check(part->set_int32_value(1,value.nanos));
            }else{
                check(part->get_int64_value(value.seconds,0));
                check(part->get_int32_value(value.nanos,1));
            }
        });
    };
    unsigned id=0;
    if(kind==ReportKind::Power){
        if constexpr(modern<Ref>){
            if constexpr(Write)data.value(0,row.watts);
            else row.watts=data.template value<double>(0);
        }else if constexpr(Write)check(data->set_float64_value(0,row.watts));
        else check(data->get_float64_value(row.watts,0));
        ++id;
    }else if(kind==ReportKind::Pulse){
        if constexpr(modern<Ref>){
            if constexpr(Write)data.value(0,row.beat);
            else row.beat=data.template value<std::int32_t>(0);
        }else if constexpr(Write)check(data->set_int32_value(0,row.beat));
        else check(data->get_int32_value(row.beat,0));
        ++id;
    }else if(kind==ReportKind::Clock)stamp(id++,row.sent);
    stamp(id++,row.stamp);
    loan(data,id,check,[&](auto& source){
        for(unsigned j:{0u,1u}){
            auto& bytes=j==0?row.id:row.parent;
            if constexpr(modern<Ref>){
                if constexpr(Write)source.value(j,bytes);
                else bytes=source.template value<umaa_bench::Bytes>(j);
            }else if constexpr(Write)check(source->set_byte_values(j,bytes));
            else check(source->get_byte_values(bytes,j));
        }
    });
}
template<class Ref,class Check,class Wire>
void umaa(const std::string& name,const char* api,Ref& data,Check check,Wire& wire){
    const auto kind=name==umaa_bench::pulse?ReportKind::Pulse:name==umaa_bench::power?
        ReportKind::Power:name==umaa_bench::clock_report?ReportKind::Clock:ReportKind::Date;
    auto first=umaa_bench::values(0),second=umaa_bench::values(1);
    if(name!=umaa_bench::power)second.watts=first.watts;
    if(name!=umaa_bench::pulse)second.beat=first.beat;
    if(name!=umaa_bench::clock_report)second.sent=first.sent;
    access(name,api,data,first,second,16,
        [&](auto& sample,const auto& r){umaa_fields<true>(kind,sample,r,check);},
        [&](auto& sample,auto& r){umaa_fields<false>(kind,sample,r,check);},std::ref(wire));
}
template<class Make>
void object_time(const std::string& name,const char* api,Make make){
    double total=0;
    const int calls=static_cast<int>(bench_count::target(name,"create_data"));
    for(int i=-4;i<calls;++i){
        const auto start=Clock::now();
        auto value=make();
        const auto stop=Clock::now();
        if constexpr(modern<decltype(value)>)require_ok(!value.is_nil());
        else require_ok(bool(value));
        if(i>=0)total+=std::chrono::duration<double,std::nano>(stop-start).count();
    }
    std::cout<<name<<','<<api<<",create_data,"<<calls<<','<<total/calls<<'\n';
}
#endif
void run(const char* file,unsigned trial){
    files::ScopedIdlImport imports(fs::absolute(file).parent_path());
    std::ifstream stream(file,std::ios::binary);
    require_ok(stream.good());
    const std::string actual{std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
    require_ok(!stream.bad() && actual==benchmark_idl);
    unsigned ordinal=trial;
    std::cout<<std::unitbuf<<"sample,api,phase,samples,mean_ns\n";
    generated_access();
#ifdef XTYPES_VENDOR_RUN
    comparison::CycloneParticipant participant;
#endif
    for(const std::string name:{"Block1048576","Telemetry","Record1","Record8","Record9","Record32","Record128",
                                "GnssFix","Imu6","Battery12","Block64","Block1024","Block65536","TrackData"
#ifdef BENCH_UMAA
                                ,"Shape1Final","Shape2Final","Shape3Final","Shape4Final","SparseReadings","OffsetReadings"
                ,umaa_bench::power,umaa_bench::date,umaa_bench::pulse,umaa_bench::clock_report
#endif
                                }){
#ifdef BENCH_UMAA
        if(!bench_count::plan().root_selected(name))continue;
#endif
        std::cerr<<"Loading "<<name<<'\n';
        const auto traditional_type=[&]{
            return load_public(file,name,"xtypes_dynamic",classic);
        };
#ifdef XTYPES_BENCH_MODERN
        const auto modern_type=[&]{
            return load_public(file,name,"xtypes_modern",[](const auto& url,const auto& root){
                auto result=mo::TypeProvider::load_type(url,root);
                require_ok(!result.is_nil() && result.name()==root);
                return result;
            });
        };
        const bool first_modern=(ordinal++%2)!=0;
        // Alternate the mapping measured first across samples and processes.
        auto types=first_modern ? [&]{
            auto m=modern_type();
            return std::make_pair(traditional_type(),std::move(m));
        }() : [&]{
            auto t=traditional_type();
            return std::make_pair(std::move(t),modern_type());
        }();
        auto& type=types.first;
#else
        (void)ordinal;
        auto type=traditional_type();
#endif
#ifdef XTYPES_VENDOR_RUN
#ifdef BENCH_UMAA
        auto unsupported=[&](const char* api,const char* phase,const std::exception& error){
            if(!umaa_bench::report(name))throw;
            std::cerr<<name<<" "<<api<<" "<<phase<<" 지원 안 됨 ("<<error.what()<<")\n";
            std::cout<<name<<','<<api<<",unsupported_"<<phase<<",0,\n";
        };
#endif
        auto build_fast=[&]{
            return load_peer(file,name,"fastdds_dynamic",[](const auto& model,const auto&){
                return comparison::make_type(model);
            });
        };
#ifdef BENCH_UMAA
        const char* cyclone_phase="type";
#endif
        auto build_descriptor=[&]{
            auto cyclone=load_peer(file,name,"cyclone_dynamic",[&](const auto& model,const auto& root){
                return comparison::cyclone_build(participant.id,model,root);
            });
#ifdef BENCH_UMAA
            cyclone_phase="registration";
#endif
            // Keep registration separate: the other builders do not register a topic.
            const auto start=Clock::now();
            auto result=comparison::cyclone_descriptor(participant.id,cyclone);
            const auto elapsed=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
            std::cout<<name<<",cyclone_dynamic,register_descriptor,1,"<<elapsed<<'\n';
            return result;
        };
#ifdef BENCH_UMAA
        comparison::FastType other;
        try{other=build_fast();}
        catch(const comparison::FastUnsupported& ex){unsupported("fastdds_dynamic","type",ex);}
        comparison::RuntimeDescriptor descriptor(nullptr,&dds_delete_topic_descriptor);
        try{descriptor=build_descriptor();}
        catch(const comparison::CycloneUnsupported& ex){unsupported("cyclone_dynamic",cyclone_phase,ex);}
#else
        auto other=build_fast();
        auto descriptor=build_descriptor();
#endif
#endif
#ifdef BENCH_UMAA
        const auto local_factory=tr::DynamicDataFactory::get_instance();

        object_time(name,"xtypes_dynamic",[&]{return local_factory->create_data(type,{work,storage});});
        object_time(name,"xtypes_modern",[&]{return mo::DynamicData(types.second,{work,storage});});
#ifdef XTYPES_VENDOR_RUN
        const auto fast_factory=comparison::fd::DynamicDataFactory::get_instance();
        if(other)object_time(name,"fastdds_dynamic",[&]{return fast_factory->create_data(other);});
#endif
#endif
        for(unsigned count:{0u,10u,100u
#ifdef BENCH_UMAA
                            ,1u,37u
#endif
                            }){
#ifdef BENCH_UMAA
            if(name=="TrackData" && !bench_count::plan().selected("TrackData-"+std::to_string(count)))continue;
#endif
            auto local=tr::DynamicDataFactory::get_instance()->create_data(type,{work,storage});
            require_ok(bool(local));
            LocalWire wire{local,{}};
            const auto check=[](auto rc){require_ok(rc==tr::RETCODE_OK);};
            const auto traditional_run=[&]{
#ifdef BENCH_UMAA
                if(umaa_bench::report(name))return umaa(name,"xtypes_dynamic",local,check,wire);
#endif
                if(name=="TrackData"){
                    // Fixed length reuse. Only setup uses the preview resize extension.
                    if(count)loan(local,7,check,[&](auto& h){check(h->resize(count));});
                    track(count,"xtypes_dynamic",local,check,wire);
                }else fields(name,"xtypes_dynamic",local,check,wire);
            };
#ifdef XTYPES_BENCH_MODERN
            mo::DynamicData sample(types.second,{work,storage});
            BindingWire<mo::DynamicData,mo::preview_detail::DataCodecAccess> modern_wire{sample,{}};
            const auto modern_run=[&]{
#ifdef BENCH_UMAA
                if(umaa_bench::report(name))return umaa(name,"xtypes_modern",sample,check,modern_wire);
#endif
                if(name=="TrackData"){
                    if(count)loan(sample,7,check,[&](auto& h){h.resize(count);});
                    track(count,"xtypes_modern",sample,check,modern_wire);
                }else fields(name,"xtypes_modern",sample,check,modern_wire);
            };
            if(first_modern){modern_run();traditional_run();}
            else {traditional_run();modern_run();}
            if(wire.bytes!=modern_wire.bytes)throw std::runtime_error(name+" PSM payload mismatch");
#ifdef XTYPES_VENDOR_RUN
            if(name=="Block1048576")block_bytes(modern_wire,"xtypes_modern_body");
#endif
#else
            traditional_run();
#endif
#ifdef XTYPES_VENDOR_RUN
#ifdef BENCH_UMAA
            if(!other)break; // Only an unsupported UMAA type reaches this point.
#endif
            comparison::FastDynamic fast(other);
            FastWire vendor{fast,wire,descriptor.get()};
#ifdef BENCH_UMAA
            if(umaa_bench::report(name)){
                try{umaa(name,"fastdds_dynamic",fast.input,comparison::check_rc,vendor);}
                catch(const comparison::FastUnsupported& ex){unsupported("fastdds_dynamic","fields",ex);}
            }
            else
#endif
            if(name=="TrackData")track(count,"fastdds_dynamic",fast.input,comparison::check_rc,vendor);
            else fields(name,"fastdds_dynamic",fast.input,comparison::check_rc,vendor);
#endif
            if(name!="TrackData")break;
        }
    }
}
}
int main(int argc,char** argv){
    if(argc!=2 && argc!=3)return 2;
    try{access_bench::run(argv[1],argc==3?static_cast<unsigned>(std::stoul(argv[2])):0u);}
    catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}
}
