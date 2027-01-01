// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Included by sample_matrix.hpp. Keep construction, input preparation,
// boundary checks and independent verification out of the timed batches.
struct TrackPoint { double lat,lon; float alt; };
struct TrackRow {
    std::uint32_t id;
    std::uint64_t stamp;
    std::string name;
    std::array<float,3> velocity,acceleration;
    bool valid;
    std::array<TrackPoint,101> points; // current position, then history
};
using TrackRows=std::array<TrackRow,8>;

struct TrackPaths {
    const ValueSelector history{{MemberSelector{7}}};
    std::vector<ValueSelector> paths;
    explicit TrackPaths(unsigned count){
        for(unsigned id:{0u,1u,2u,6u})paths.push_back({{MemberSelector{id}}});
        for(unsigned id:{4u,5u})
            for(unsigned axis=0;axis<3;++axis)
                paths.push_back({{MemberSelector{id},IndexSelector{axis}}});
        for(unsigned k=0;k<=count;++k){
            for(unsigned id=0;id<3;++id){
                if(k==0)paths.push_back({{MemberSelector{3},MemberSelector{id}}});
                else paths.push_back({{MemberSelector{7},IndexSelector{k-1},MemberSelector{id}}});
            }
        }
    }
    template<class F>
    void visit(const TrackRow& r,unsigned count,F field) const {
        std::size_t n=0;
        field(paths[n++],Kind::UInt32,std::uint64_t{r.id});
        field(paths[n++],Kind::UInt64,r.stamp);
        field(paths[n++],Kind::String8,r.name);
        field(paths[n++],Kind::Boolean,r.valid);
        for(auto v:r.velocity)field(paths[n++],Kind::Float32,v);
        for(auto a:r.acceleration)field(paths[n++],Kind::Float32,a);
        for(unsigned j=0;j<=count;++j){
            field(paths[n++],Kind::Float64,r.points[j].lat);
            field(paths[n++],Kind::Float64,r.points[j].lon);
            field(paths[n++],Kind::Float32,r.points[j].alt);
        }
    }
};

#ifdef XTYPES_VENDOR_RUN
#include "vendors/track_backends.hpp"
#endif

void track_profile(Version version,unsigned count){
    const std::string name="TrackData"+std::to_string(count);
    std::cerr<<name<<" XCDR"<<(version==Version::XCDR1?1:2)<<'\n';
    TrackRows rows{};
    for(unsigned i=0;i<rows.size();++i){
        auto& r=rows[i];
        r.id=4000000000u+i;
        r.stamp=1700000000000000ULL+i;
        r.name="TRK-000"+std::to_string(i);
        r.valid=(i%2)!=0;
        const float speed=static_cast<float>(i)+0.25f;
        r.velocity={speed,-2.5f,0.75f};
        r.acceleration={-0.125f,speed,-1.25f};
        for(unsigned j=0;j<=count;++j)
            r.points[j]={37.5+i*0.01-j*0.001,127.0-i*0.02+j*0.0001,100.5f+speed-static_cast<float>(j)};
    }
    // XCDR1 aligns each PositionData to eight. XCDR2 adds a sequence DHEADER.
    const unsigned body=84+count*(version==Version::XCDR1?24u:20u);
    const BarePrimitiveProfile dp{dds::cdr::Endianness::LITTLE,65536,1024,version};
    const auto type=bench_schema::type("TrackData");
    const auto& members=std::get<StructSpec>(type.spec()).members;
    verify(members.size()==8 && members[0].key);
    for(unsigned id=0;id<8;++id)verify(members[id].id==id && members[id].key==(id==0));
    const auto& position=std::get<StructSpec>(type.arena()->at(members[3].type));
    verify(position.members.size()==3 && position.name=="Bench::PositionData");
    for(unsigned id=0;id<3;++id)verify(position.members[id].id==id);
    const auto& history=std::get<SequenceSpec>(type.arena()->at(members[7].type));
    verify(history.bound==100 && history.element==members[3].type);
    verify(std::get<StringSpec>(type.arena()->at(members[2].type)).bound==64);
    const TrackPaths fields(count);
    for(bool framed:{false,true}){
        SampleWork setup;
        auto& w=setup.budget;
        DynamicSupportOptions opts{dp,dp,{512,512,32,8*1024*1024},true};
        if(framed)opts.tx_frame=opts.rx_frame=SampleFraming::CoreTable60;
        DynamicTypeSupport support;
        ok(DynamicTypeSupport::create(type,opts,w,support));
        bool keyed=false;
        ok(support.is_keyed(keyed));verify(keyed);
        NativeData src,dst;
        ok(support.create_sample(w,src));ok(support.create_sample(w,dst));
        ok(src.resize(fields.history,count,w));
        verify(src.resize(fields.history,101,w)==Status::LimitExceeded);
        const auto bytes=body+(framed?4u:0u);
        std::vector<std::uint8_t> wire;
        const auto set=[&](int i,OperationBudget& budget){
            fields.visit(rows[i-1],count,[&](const ValueSelector& path,Kind kind,const auto& v){
                ok(src.write(path,{kind,v},budget));
            });
        };
        const auto tx=[&](int,OperationBudget& budget){
            ok(framed?support.serialize_framed(src,budget,wire):support.serialize(src,budget,wire));
        };
        const auto decode=[&](ByteView input,OperationBudget& budget){
            return framed?support.deserialize_framed_exact(input,dst,budget):
                          support.deserialize_bare_exact(input,dp,dst,budget);
        };
        const auto rx=[&](int,OperationBudget& budget){ok(decode({wire.data(),wire.size()},budget));};
        const auto validate=[&](int i){
            std::size_t length=0;
            ok(dst.item_count(fields.history,length,w));verify(length==count);
            fields.visit(rows[i-1],count,[&](const ValueSelector& path,Kind kind,const auto& v){
                ValueInput actual{};
                ok(dst.read(path,actual,w));
                verify(actual.kind==kind && std::get<std::decay_t<decltype(v)>>(actual.scalar)==v);
            });
        };
        record_phases<8>(version,(framed?"dynamic_":"bare_")+name,bytes,set,tx,rx,
            [&](int i){verify(wire.size()==bytes);validate(i);});
        SampleWork short_input;
        verify(decode({wire.data(),wire.size()-1},short_input.budget)!=Status::Ok);
        validate(8);
#ifdef XTYPES_VENDOR_RUN
        // Compare decoded fields, since XCDR1 alignment bytes may differ.
        const auto cross_read=[&](int i,const unsigned char* ptr){
            SampleWork cross;
            ok(decode({ptr,bytes},cross.budget));validate(i);
        };
        if(framed)track_fast(version,count,name,body,rows,cross_read);
        else track_cyclone(version,count,name,body,rows,cross_read);
#endif
    }
}
