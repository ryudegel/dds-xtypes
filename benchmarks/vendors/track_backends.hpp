// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
template<class F>
void track_loan(const comparison::fd::traits<comparison::fd::DynamicData>::ref_type& owner,
                unsigned id,F action){
    auto child=owner->loan_value(id);
    comparison::require(bool(child),"Fast DDS TrackData loan");
    try {action(child);}
    catch(...){owner->return_loaned_value(child);throw;}
    comparison::check_rc(owner->return_loaned_value(child));
}

template<class Check>
void track_fast(Version version,unsigned count,const std::string& name,unsigned body,
                const TrackRows& rows,Check cross_read){
    using comparison::check_rc;
    comparison::FastDynamic fast(bench_schema::type("TrackData"));
    const auto ver=version==Version::XCDR1?1u:2u;
    const auto set=[&](int i,OperationBudget&){
        const auto& r=rows[i-1];
        check_rc(fast.input->set_uint32_value(0,r.id));
        check_rc(fast.input->set_uint64_value(1,r.stamp));
        check_rc(fast.input->set_string_value(2,r.name));
        check_rc(fast.input->set_boolean_value(6,r.valid));
        for(unsigned id:{4u,5u})track_loan(fast.input,id,[&](const auto& array){
            const auto& values=id==4?r.velocity:r.acceleration;
            for(unsigned j=0;j<3;++j)check_rc(array->set_float32_value(j,values[j]));
        });
        const auto point=[](const auto& data,const TrackPoint& p){
            check_rc(data->set_float64_value(0,p.lat));
            check_rc(data->set_float64_value(1,p.lon));
            check_rc(data->set_float32_value(2,p.alt));
        };
        track_loan(fast.input,3,[&](const auto& data){point(data,r.points[0]);});
        track_loan(fast.input,7,[&](const auto& history){
            for(unsigned j=0;j<count;++j)
                track_loan(history,j,[&](const auto& data){point(data,r.points[j+1]);});
        });
    };
    record_phases<8>(version,"fastdds_"+name,body+4,set,
        [&](int,OperationBudget&){fast.encode(ver,body);},
        [&](int,OperationBudget&){fast.decode(ver);},
        [&](int i){
            comparison::require(fast.input->equals(fast.output),"Fast DDS TrackData round trip");
            cross_read(i,fast.wire.data);
        });
}

template<class Check>
void track_cyclone(Version version,unsigned count,const std::string& name,unsigned body,
                   const TrackRows& rows,Check cross_read){
    const auto ver=version==Version::XCDR1?1u:2u;
    Bench_TrackData input{},output{};
    struct Release {
        Bench_TrackData* sample;
        ~Release(){bench_track_fini(sample);}
    } release{&output};
    std::array<Bench_PositionData,100> history{};
    input.history._buffer=history.data();
    input.history._maximum=100;
    input.history._length=count;
    const unsigned char* data=nullptr;
    const auto set=[&](int i,OperationBudget&){
        const auto& r=rows[i-1];
        input.track_id=r.id;input.timestamp=r.stamp;input.valid=r.valid;
        std::copy_n(r.name.c_str(),r.name.size()+1,input.name);
        std::copy_n(r.velocity.data(),3,input.velocity);
        std::copy_n(r.acceleration.data(),3,input.acceleration);
        for(unsigned j=0;j<=count;++j){
            auto& p=j==0?input.position:history[j-1];
            p.latitude=r.points[j].lat;p.longitude=r.points[j].lon;p.altitude=r.points[j].alt;
        }
        __asm__ __volatile__("" : : "m"(input),"m"(history) : "memory");
    };
    record_phases<8>(version,"cyclone_"+name,body,set,
        [&](int,OperationBudget&){
            data=bench_write(&Bench_TrackData_desc,ver,&input,body);
            comparison::require(data!=nullptr,"Cyclone TrackData encode");
        },
        [&](int,OperationBudget&){verify(bench_read(&Bench_TrackData_desc,ver,&output));},
        [&](int i){
            const auto& r=rows[i-1];
            verify(output.track_id==r.id && output.timestamp==r.stamp && output.valid==r.valid &&
                   r.name==output.name && output.history._length==count);
            verify(std::equal(r.velocity.begin(),r.velocity.end(),output.velocity));
            verify(std::equal(r.acceleration.begin(),r.acceleration.end(),output.acceleration));
            for(unsigned j=0;j<=count;++j){
                const auto& p=j==0?output.position:output.history._buffer[j-1];
                verify(p.latitude==r.points[j].lat && p.longitude==r.points[j].lon && p.altitude==r.points[j].alt);
            }
            cross_read(i,data);
        });
}
