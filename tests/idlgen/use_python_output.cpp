// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "TelemetryPython.hpp"
#include "Device.hpp"
#include "DynamicTypeSupport.hpp"
#include <iostream>
#ifdef XTYPES_SAMPLE_XML
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include <fstream>
#include <iterator>
#endif
#include <stdexcept>

#ifdef CHECK_MODERN
#define FIELD(obj, name) ((obj).name())
#else
#define FIELD(obj, name) ((obj).name)
#endif
#define CHECK(x) do { if(!(x))throw std::runtime_error(#x); } while(false)
using namespace xtypes_gen;

template<class T,class Verify>
void roundtrip(const T& x,Verify verify){
    using Wire=typename T::TypeSupport;
    for(auto v:{Version::XCDR1,Version::XCDR2}){
        for(auto e:{Endian::BIG,Endian::LITTLE}){
            Bytes bytes{42};
            const auto size=Wire::serialized_size(x,v);
            const auto max=Wire::maximum_size(v);
            CHECK(size && max && *size<=*max);
            CHECK(Wire::serialize(x,v,e,bytes));
            CHECK(bytes.size()==*size);
            Buffer scratch(v,e,byte_limit);
            Bytes reused;
            for(int i=0;i<3;++i){
                CHECK(Wire::serialize_reusing(x,scratch,reused));
                CHECK(reused==bytes);
            }
            auto y=std::make_unique<T>();
            CHECK(Wire::deserialize(bytes,v,e,*y));
            verify(*y);
            bytes.pop_back();
            CHECK(!Wire::deserialize(bytes,v,e,*y));
            verify(*y);
        }
    }
}
// Reference path always invokes the original Core element callback, even
// when both optimized serializers would otherwise agree on the same error.
Bytes reference_track(const Bench::TrackData& track,Version version,Endian endian){
    Buffer stream(version,endian,65536);
    CHECK(stream.set_string_validation(c::StringValidation::Strict));
    CHECK(each(Bench::TrackData::xt_fields(),[&](auto field){
        if constexpr(decltype(field)::id!=7)return field.write(stream,track,false);
        else{
            const auto* points=&FIELD(track,history);
            return Collection::write(stream,CK::SEQUENCE,false,points->size(),100,
                [](Buffer& b,std::size_t i,void* arg){
                    const auto& values=**static_cast<const std::vector<Bench::PositionData>**>(arg);
                    return Bench::PositionData::xt_schema::write(b,values[i]);
                },&points);
        }
    }));
    Bytes result;
    CHECK(stream.exchange_output(result));
    return result;
}
void cross_read(const native::TypeRef& schema,const Bench::TrackData& track,unsigned count){
    const native::ValueSelector history{{native::MemberSelector{7}}};
    for(auto version:{Version::XCDR1,Version::XCDR2}){
        for(auto endian:{Endian::LITTLE,Endian::BIG}){
            native::OperationBudget work({100000000,10000000,64,512u*1024*1024});
            const native::BarePrimitiveProfile profile{endian,65536,1024,version};
            native::DynamicTypeSupport support;
            CHECK(native::DynamicTypeSupport::create(schema,{profile,profile,{512,512,32,8*1024*1024},true},work,support)==native::Status::Ok);
            native::NativeData data;
            CHECK(support.create_sample(work,data)==native::Status::Ok);
            Bytes body,again;
            CHECK(Bench::TrackData::TypeSupport::serialize(track,version,endian,body));
            CHECK(body==reference_track(track,version,endian));
            if(version==Version::XCDR2){
                // The count must fit the delimiter, even with more input available.
                CHECK(body.size()>=8+20*count);
                const auto prefix=body.size()-8-20*count;
                for(unsigned word:{0u,4u}){
                    auto malformed=body;
                    const auto offset=prefix+word;
                    std::fill_n(malformed.begin()+offset,4,0);
                    malformed[offset+(endian==Endian::LITTLE?0:3)]=word?101:3;
                    Bench::TrackData prior;
                    FIELD(prior,track_id)=77;
                    FIELD(prior,history).resize(2);
                    CHECK(!Bench::TrackData::TypeSupport::deserialize(malformed,version,endian,prior));
                    CHECK(FIELD(prior,track_id)==77 && FIELD(prior,history).size()==2);
                }
            }
            CHECK(support.deserialize_bare_exact({body.data(),body.size()},profile,data,work)==native::Status::Ok);
            std::size_t n=0;
            CHECK(data.item_count(history,n,work)==native::Status::Ok && n==count);
            std::size_t measured=0;
            CHECK(support.size(data,work,measured)==native::Status::Ok && measured==body.size());
            CHECK(support.serialize(data,work,again)==native::Status::Ok && body==again);
            // Same extent, changed early members, then a late failure. Never
            // publish partial strings, fixed arrays or nested fields.
            auto alternate=track;
            FIELD(alternate,name)="ALT-2222";
            FIELD(alternate,track_id)=17;
            FIELD(alternate,velocity)[0]=3.25f;
            FIELD(FIELD(alternate,position),latitude)=-3.125;
            Bytes updated;
            CHECK(Bench::TrackData::TypeSupport::serialize(alternate,version,endian,updated));
            CHECK(updated!=body);
            updated.push_back(0);
            CHECK(support.deserialize_bare_exact({updated.data(),updated.size()},profile,data,work)!=native::Status::Ok);
            CHECK(support.serialize(data,work,again)==native::Status::Ok && body==again);
            updated.pop_back();
            CHECK(support.deserialize_bare_exact({updated.data(),updated.size()},profile,data,work)==native::Status::Ok);
            CHECK(support.serialize(data,work,again)==native::Status::Ok && updated==again);
            CHECK(support.deserialize_bare_exact({body.data(),body.size()},profile,data,work)==native::Status::Ok);
            if(!count){
                // A missing count byte must not replace either published sample.
                Bytes short_body(body.begin(),body.end()-1);
                Bench::TrackData previous;
                FIELD(previous,track_id)=99;
                CHECK(!Bench::TrackData::TypeSupport::deserialize(short_body,version,endian,previous));
                CHECK(FIELD(previous,track_id)==99);
                CHECK(support.deserialize_bare_exact({short_body.data(),short_body.size()},profile,data,work)!=native::Status::Ok);
                CHECK(support.serialize(data,work,again)==native::Status::Ok && again==body);
            }
            if(!count && version==Version::XCDR2){
                // Empty history must consume exactly the count inside its DHEADER.
                Bytes bad=body;
                CHECK(bad.size()>=8);
                bad[bad.size()-8+(endian==Endian::LITTLE?0:3)]=5;
                bad.push_back(0);
                Bench::TrackData untouched;
                FIELD(untouched,track_id)=77;
                CHECK(!Bench::TrackData::TypeSupport::deserialize(bad,version,endian,untouched));
                CHECK(FIELD(untouched,track_id)==77);
                CHECK(support.deserialize_bare_exact({bad.data(),bad.size()},profile,data,work)!=native::Status::Ok);
                CHECK(support.deserialize_bare_exact({body.data(),body.size()},profile,data,work)==native::Status::Ok);
                CHECK(support.serialize(data,work,again)==native::Status::Ok && again==body);
            }
            if(count){
                // Reuse a populated target so the next child range no longer
                // starts at 2. A partial or trailing sample must not publish.
                auto changed=track;
                FIELD(FIELD(changed,history).back(),altitude)=-12.5f;
                Bytes replacement;
                CHECK(Bench::TrackData::TypeSupport::serialize(changed,version,endian,replacement));
                CHECK(replacement!=body);
                Bench::TrackData preserved;
                FIELD(preserved,track_id)=77;
                Bytes over=body;
                const auto prefix=over.size()-count*(version==Version::XCDR1?24u:20u)-4;
                over[prefix+(endian==Endian::LITTLE?0:3)]=101;
                CHECK(!Bench::TrackData::TypeSupport::deserialize(over,version,endian,preserved));
                CHECK(FIELD(preserved,track_id)==77);
                CHECK(support.deserialize_bare_exact({replacement.data(),replacement.size()-1},profile,data,work)!=native::Status::Ok);
                replacement.push_back(0);
                CHECK(support.deserialize_bare_exact({replacement.data(),replacement.size()},profile,data,work)!=native::Status::Ok);
                replacement.pop_back();
                CHECK(support.serialize(data,work,again)==native::Status::Ok && again==body);
                CHECK(support.deserialize_bare_exact({replacement.data(),replacement.size()},profile,data,work)==native::Status::Ok);
                CHECK(support.serialize(data,work,again)==native::Status::Ok && again==replacement);
                native::OperationBudget shallow({1000000,1000000,2,8*1024*1024});
                Bytes retained{11,22};
                CHECK(support.serialize(data,shallow,retained)==native::Status::BudgetExceeded);
                CHECK(retained==Bytes({11,22}));
            }
        }
    }
}

int main(){
    try{
#ifdef XTYPES_SAMPLE_XML
        std::ifstream file(XTYPES_SAMPLE_XML);
        CHECK(file.good());
        const std::string document{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        ::dds::xtypes::frontend::XmlTypeSource reader;
        CHECK(reader.load_document(document,{},{}).size()==15);
#endif
        static_assert(DirectBytes<Bench::Block1048576>::direct);
        static_assert(!DirectBytes<Bench::TrackData>::direct);
        static_assert(!DirectBytes<Example::Reading>::direct);
        auto block=std::make_unique<Bench::Block1048576>();
        for(std::size_t i=0;i<1048576;++i)FIELD(*block,payload)[i]=static_cast<std::uint8_t>(i);
        roundtrip(*block,[&](const auto& y){CHECK(FIELD(y,payload)==FIELD(*block,payload));});
        // A failed decode must not touch the destination even if all input
        // bytes differ. Check both truncation and trailing bytes.
        using BlockWire=Bench::Block1048576::TypeSupport;
        for(auto v:{Version::XCDR1,Version::XCDR2}){
            for(auto e:{Endian::LITTLE,Endian::BIG}){
                Bytes malformed(1048577,0xa5);
                for(unsigned length:{1048577u,1048575u,0u}){
                    malformed.resize(length);
                    CHECK(!BlockWire::deserialize(malformed,v,e,*block));
                    for(std::size_t i=0;i<1048576;++i)
                        CHECK(FIELD(*block,payload)[i]==static_cast<std::uint8_t>(i));
                }
            }
        }
        {
            // 같은 폭의 정수로만 구성한 FINAL 형식도 키, 정렬, 반대 엔디언과
            // 실패 복구는 일반 필드 경로와 같은 계약을 지킨다.
            using Dense=Bench::Record128;
            static_assert(!DenseInteger<Bench::TrackData>::value);
            static_assert(!DenseInteger<Additional::ScalarGroups>::value);
            static_assert(GroupedWrite<Dense>::value);
            Dense sample;
            FIELD(sample,v1)=-1;
            FIELD(sample,v2)=0x1020304;
            FIELD(sample,v64)=-9167;
            FIELD(sample,v65)=0x7fffffff;
            FIELD(sample,v128)=-123456;
            for(auto version:{Version::XCDR1,Version::XCDR2}){
                for(auto order:{Endian::BIG,Endian::LITTLE}){
                    Buffer reference(version,order,1024);
                    CHECK(each(Dense::xt_fields(),[&](auto f){return f.write(reference,sample,false);}));
                    Bytes actual;
                    CHECK(Dense::TypeSupport::serialize(sample,version,order,actual));
                    CHECK(actual.size()==512 && reference.position()==actual.size());
                    CHECK(std::memcmp(actual.data(),reference.input_data(),actual.size())==0);
                    Dense restored;
                    CHECK(Dense::TypeSupport::deserialize(actual,version,order,restored));
                    CHECK(FIELD(restored,v1)==-1 && FIELD(restored,v2)==0x1020304);
                    CHECK(FIELD(restored,v64)==-9167 && FIELD(restored,v65)==0x7fffffff);
                    CHECK(FIELD(restored,v128)==-123456);
                    for(unsigned prefix:{0u,1u,2u,3u}){
                        Buffer out(version,order,1024);
                        const std::uint8_t lead[3]={1,2,3};
                        if(prefix)CHECK(out.write_bytes(lead,prefix));
                        CHECK(Dense::xt_schema::write(out,sample));
                        const auto start=prefix?4u:0u;
                        CHECK(out.position()==start+actual.size());
                        CHECK(std::memcmp(out.input_data()+start,actual.data(),actual.size())==0);
                        Buffer limited(version,order,start+actual.size()-1);
                        if(prefix)CHECK(limited.write_bytes(lead,prefix));
                        CHECK(!Dense::xt_schema::write(limited,sample));
                        CHECK(limited.position()==prefix);
                        if(prefix)CHECK(std::memcmp(limited.input_data(),lead,prefix)==0);
                    }
                }
            }
        }
#ifdef CHECK_MODERN
        {
            Bench::TrackData value;
            value.name("TRK-0000");
            value.name("TRK-1234");
            CHECK(value.name()=="TRK-1234");
            char mutable_name[]="changed!";
            value.name(mutable_name);
            mutable_name[0]='x';
            CHECK(value.name()=="changed!");
            value.name("a\0b");
            CHECK(value.name()=="a");
            value.name("");
            value.name("");
            CHECK(value.name().empty() && value.name().c_str()[0]=='\0');
            const std::string next(128,'y');
            char text[129]{};
            for (int i=0;i<128;++i) text[i]='x';
            value.name(text);
            auto* const storage=value.name().data();
            for (int i=0;i<128;++i) text[i]='y';
            value.name(text);
            CHECK(value.name().data()==storage && value.name()==next && storage[128]=='\0');
            const char* self=value.name().c_str();
            value.name(self);
            CHECK(value.name()==next);
            value.name(value.name().data()+8);
            CHECK(value.name()==next.substr(8));
            const std::string embedded("xy\0z",4);
            value.name(embedded);
            CHECK(value.name()==embedded);
            value.name(std::string("moved"));
            CHECK(value.name()=="moved");
            value.name({});
            CHECK(value.name().empty());
            char missing[3]={'b','a','d'};
            try { value.name(missing); CHECK(false); } catch(const std::invalid_argument&) {}
            CHECK(value.name().empty());
        }
#endif
        Bench::TrackData track;
        FIELD(track,track_id)=0x01020304;
        FIELD(track,timestamp)=1234567890123ULL;
        FIELD(track,name)="TRK-0001";
        FIELD(track,valid)=true;
        FIELD(track,velocity)[1]=1.5f;
        FIELD(track,acceleration)[2]=-2.0f;
        FIELD(FIELD(track,position),latitude)=37.5;
        using Wire=Bench::TrackData::TypeSupport;
        native::KeyHash key{};
        CHECK(Wire::key_hash(track,key));
        const native::KeyHash expected{1,2,3,4};
        CHECK(key==expected);
        native::TypeRef schema;
        native::OperationBudget setup({500000000,100000000,128,512u*1024*1024});
        CHECK(load_schema<Bench::TrackData>(setup,schema)==native::Status::Ok);
        static_assert(Bench::PositionData::xt_packed_width==20);
        static_assert(CanReadRows<Bench::PositionData>::value);
#ifdef CHECK_MODERN
        static_assert(!KnownSequenceLength<Bench::PositionData>::value);
#else
        static_assert(KnownSequenceLength<Bench::PositionData>::value);
#endif
        {
            using History=List<Bench::PositionData::xt_schema,100,false>;
            // The 20-byte row crosses the 1 KiB chunk boundary at row 52.
            // Check a non-aligned sequence start and rollback on a short output.
            for(unsigned n:{0u,1u,51u,52u,100u}){
                History::value points(n,FIELD(track,position));
                for(auto endian:{Endian::LITTLE,Endian::BIG}){
                    const auto total=12u+20u*n;
                    const std::uint8_t prefix=42;
                    Buffer small(Version::XCDR2,endian,total-1);
                    CHECK(small.write_scalar(&prefix,1));
                    CHECK(!History::write(small,points));
                    CHECK(small.position()==1 && small.input_data()[0]==prefix);
                    Buffer exact(Version::XCDR2,endian,total);
                    CHECK(exact.write_scalar(&prefix,1) && History::write(exact,points));
                    CHECK(exact.position()==total);
                    CHECK(exact.seek(1));
                    std::uint32_t header[2]{};
                    CHECK(exact.read_array(header,2,4));
                    CHECK(header[0]==4u+20u*n && header[1]==n);
                    CHECK(exact.seek(1));
                    Read readState{exact};
                    History::value decoded;
                    CHECK(History::read(readState,decoded));
                    CHECK(decoded.size()==n && exact.position()==total);
                    for(const auto& point:decoded)CHECK(FIELD(point,latitude)==37.5);
                    // The payload has spare bytes: a wrong DHEADER must still
                    // fail independently of the outer buffer's remaining size.
                    for(auto length:{header[0]-1,header[0]+1}){
                        Bytes bad(exact.input_data(),exact.input_data()+total);
                        bad.push_back(0);
                        bad[endian==Endian::LITTLE?4:7]=static_cast<std::uint8_t>(length);
                        Buffer source(Version::XCDR2,endian,total+1);
                        CHECK(source.configure_decode_budgets(100,total+1,2));
                        CHECK(source.borrow_input(bad.data(),bad.size()) && source.seek(1));
                        Read badState{source};
                        History::value rejected;
                        CHECK(!History::read(badState,rejected));
                        CHECK(source.position()==1 && source.consume_elements(100));
                    }
                }
            }
            // An empty sequence needs one depth level. A row needs a second.
            for(unsigned n:{0u,1u}){
                Bytes input(8+20*n);
                input[0]=static_cast<std::uint8_t>(4+20*n);
                input[4]=static_cast<std::uint8_t>(n);
                Buffer stream(Version::XCDR2,Endian::LITTLE,64);
                CHECK(stream.configure_decode_budgets(1,64,1));
                CHECK(stream.borrow_input(input.data(),input.size()));
                Read state{stream};
                History::value points;
                CHECK(History::read(state,points)==(n==0));
                CHECK(stream.position()==(n?0u:8u));
                CHECK(stream.consume_elements(1) && points.empty());
            }
        }
        {
            std::vector<Bench::PositionData> points(2);
            Bytes rows(44);
            CHECK(!Bench::PositionData::xt_unpack_rows(rows.data(),43,24,points));
            CHECK(!Bench::PositionData::xt_unpack_rows(rows.data(),44,19,points));
            const double lat=-17.25;
            std::memcpy(rows.data()+24,&lat,sizeof(lat));
            CHECK(Bench::PositionData::xt_unpack_rows(rows.data(),44,24,points));
            CHECK(FIELD(points[0],latitude)==0 && FIELD(points[1],latitude)==lat);
        }
        for(unsigned count:{0u,1u,10u,42u,43u,51u,52u,100u}){
            FIELD(track,history).assign(count,FIELD(track,position));
            for(unsigned i=0;i<count;++i){
                auto& point=FIELD(track,history)[i];
                FIELD(point,longitude)=-127.25+i;
                FIELD(point,altitude)=i*0.5f;
            }
            cross_read(schema,track,count);
            CHECK(Wire::serialized_size(track,Version::XCDR1)==84u+24u*count);
            CHECK(Wire::serialized_size(track,Version::XCDR2)==84u+20u*count);
            roundtrip(track,[&](const auto& y){
                CHECK(FIELD(y,track_id)==0x01020304 && FIELD(y,valid));
                CHECK(FIELD(y,timestamp)==1234567890123ULL && FIELD(y,name)=="TRK-0001");
                CHECK(FIELD(y,velocity)[1]==1.5f && FIELD(y,acceleration)[2]==-2.0f);
                CHECK(FIELD(y,history).size()==count);
                for(unsigned i=0;i<count;++i){
                    const auto& point=FIELD(y,history)[i];
                    CHECK(FIELD(point,latitude)==37.5);
                    CHECK(FIELD(point,longitude)==-127.25+i);
                    CHECK(FIELD(point,altitude)==i*0.5f);
                }
            });
        }
        Bytes retained{1};
        FIELD(track,history).resize(101);
        CHECK(!Wire::serialize(track,Version::XCDR2,Endian::LITTLE,retained));
        FIELD(track,history).clear();
        FIELD(track,name).assign(65,'x');
        CHECK(!Wire::serialize(track,Version::XCDR1,Endian::LITTLE,retained));
        CHECK(retained==Bytes{1});

        {
            using Group=Additional::ScalarGroups;
            static_assert(GroupedWrite<Group>::value);
            Group sample;
            FIELD(sample,label)="ab";
            FIELD(sample,number)=-7;
            FIELD(sample,weight)=3.25f;
            FIELD(sample,count)=0x11223344u;
            FIELD(sample,delta)=-222;
            FIELD(sample,extra4)=314;
            FIELD(sample,enabled)=true;
            FIELD(sample,code)=0xa5;
            for(bool present:{false,true}){
                if(present)FIELD(sample,marker)=19;
                for(auto version:{Version::XCDR1,Version::XCDR2}){
                    for(auto order:{Endian::BIG,Endian::LITTLE}){
                        Buffer reference(version,order,256);
                        CHECK(each(Group::xt_fields(),[&](auto field){
                            return field.write(reference,sample,false);
                        }));
                        Bytes actual;
                        CHECK(Group::TypeSupport::serialize(sample,version,order,actual));
                        CHECK(actual.size()==reference.position());
                        CHECK(std::memcmp(actual.data(),reference.input_data(),actual.size())==0);
                        Buffer small(version,order,actual.size()-1);
                        CHECK(!Group::xt_schema::write(small,sample));
                        CHECK(small.position()==0);
                    }
                }
                roundtrip(sample,[&](const auto& result){
                    CHECK(FIELD(result,number)==-7 && FIELD(result,weight)==3.25f);
                    CHECK(FIELD(result,count)==0x11223344u && FIELD(result,enabled));
                    CHECK(FIELD(result,delta)==-222 && FIELD(result,extra4)==314);
                    CHECK(FIELD(result,code)==0xa5 && FIELD(result,marker)==FIELD(sample,marker));
                });
            }
        }
        Example::Device device;
        FIELD(device,device)=42;
        FIELD(device,flags)=Example::Flags::Ready|Example::Flags::Warning;
        FIELD(device,mode)=Example::Mode::Fault;
        FIELD(device,samples)={-12,9};
        FIELD(device,counters)["ok"]=11;
        FIELD(device,reading).label(1,"test");
        FIELD(device,grid)[1][2]=-7;
        FIELD(device,caption)=u"시험";
        roundtrip(device,[](const auto& y){
            CHECK(FIELD(y,device)==42 && FIELD(y,mode)==Example::Mode::Fault);
            CHECK(static_cast<unsigned>(FIELD(y,flags))==257);
            CHECK(FIELD(y,samples).at(0)==-12 && FIELD(y,counters).at("ok")==11);
            CHECK(FIELD(y,reading).label()=="test" && FIELD(y,grid)[1][2]==-7);
            CHECK(FIELD(y,caption)==u"시험");
        });
        Example::Settings settings;
        FIELD(settings,revision)=19;
        FIELD(settings,title)="run";
        roundtrip(settings,[](const auto& y){
            CHECK(FIELD(y,revision)==19 && FIELD(y,title).value()=="run");
        });
        Example::Options options;
        FIELD(options,level)=3;
        roundtrip(options,[](const auto& y){CHECK(FIELD(y,level).value()==3);});
        FIELD(options,level).reset();
        roundtrip(options,[](const auto& y){CHECK(!FIELD(y,level));});

        Additional::Sample sample;
        FIELD(FIELD(sample,identity),number)=0x01020304;
        CHECK(Additional::Sample::TypeSupport::key_hash(sample,key) && key==expected);
        FIELD(FIELD(sample,identity),ignored)=99;
        CHECK(Additional::Sample::TypeSupport::key_hash(sample,key) && key==expected);
        CHECK(!Additional::Sample::TypeSupport::serialized_size(sample,Version::XCDR2));
        FIELD(sample,counter)=std::make_shared<std::int32_t>(17);
        roundtrip(sample,[](const auto& y){
            CHECK(FIELD(y,counter) && *FIELD(y,counter)==17);
            CHECK(FIELD(FIELD(y,identity),ignored)==99);
        });
        Additional::Before old_sample;
        FIELD(old_sample,number)=81;
        roundtrip(old_sample,[](const auto& y){CHECK(FIELD(y,number)==81);});
        for(auto v:{Version::XCDR1,Version::XCDR2}){
            Bytes body;
            Additional::After upgraded;
            CHECK(Additional::Before::TypeSupport::serialize(old_sample,v,Endian::LITTLE,body));
            CHECK(Additional::After::TypeSupport::deserialize(body,v,Endian::LITTLE,upgraded));
            CHECK(FIELD(upgraded,number)==81 && !FIELD(upgraded,quality));
            FIELD(upgraded,quality)=5;
            CHECK(Additional::After::TypeSupport::serialize(upgraded,v,Endian::LITTLE,body));
            CHECK(Additional::Before::TypeSupport::deserialize(body,v,Endian::LITTLE,old_sample));
            CHECK(FIELD(old_sample,number)==81);
        }
        {
            Additional::MixedRun mixed;
            FIELD(mixed,first)=-8;
            FIELD(mixed,stamp)=8.5;
            FIELD(mixed,counts)[1]=-5;
            FIELD(mixed,scales)[0]=0.125f;
            FIELD(mixed,label)="valid";
            for(bool present:{false,true}){
                if(present)FIELD(mixed,marker)=11;
                roundtrip(mixed,[&](const auto& y){
                    CHECK(FIELD(y,first)==-8 && FIELD(y,stamp)==8.5);
                    CHECK(FIELD(y,marker)==FIELD(mixed,marker));
                    CHECK(FIELD(y,counts)[1]==-5 && FIELD(y,scales)[0]==0.125f);
                    CHECK(FIELD(y,label)=="valid");
                });
            }
            using Nested=Additional::NestedReport;
            Nested nested;
            FIELD(nested,code)=77;
            FIELD(FIELD(nested,first),valid)=true;
            FIELD(FIELD(nested,second),number)=-42;
            roundtrip(nested,[](const auto& y){
                CHECK(FIELD(y,code)==77 && FIELD(FIELD(y,first),valid));
                CHECK(FIELD(FIELD(y,second),number)==-42);
            });
            Buffer limited(Version::XCDR2,Endian::LITTLE,256);
            CHECK(limited.configure_decode_limits(64,1));
            Bytes previous{42};
            CHECK(!Nested::TypeSupport::serialize_reusing(nested,limited,previous));
            CHECK(previous==Bytes{42} && limited.position()==0);
        }
        // Both generated mappings must honor the declared XCDR2 boundary.
        using Report=Additional::FixedReport;
        static_assert(ReadDelimitedBody<Report>::value);
        Report report;
        FIELD(report,valid)=true;
        FIELD(report,raw)[2]=0xfe;
        FIELD(report,number)=81;
        roundtrip(report,[](const auto& y){
            CHECK(FIELD(y,valid) && FIELD(y,raw)[2]==0xfe && FIELD(y,number)==81);
        });
        for(auto endian:{Endian::LITTLE,Endian::BIG}){
            Bytes body;
            CHECK(Report::TypeSupport::serialize(report,Version::XCDR2,endian,body));
            CHECK(body.size()==12);
            Report unchanged;
            FIELD(unchanged,number)=99;
            body[4]=2;
            CHECK(!Report::TypeSupport::deserialize(body,Version::XCDR2,endian,unchanged));
            CHECK(FIELD(unchanged,number)==99);
            body[4]=1;
            const auto low=endian==Endian::LITTLE?0:3;
            body[low]=4;
            CHECK(!Report::TypeSupport::deserialize(body,Version::XCDR2,endian,unchanged));
            CHECK(FIELD(unchanged,number)==99);
            body[low]=12;
            body.resize(16,0xab);
            CHECK(Report::TypeSupport::deserialize(body,Version::XCDR2,endian,unchanged));
            CHECK(FIELD(unchanged,number)==81 && FIELD(unchanged,valid));
        }
        {
            Bytes rows(10);
            std::vector<Additional::FlagRow> flags_in(2);
            rows[9]=2;
            CHECK(!Additional::FlagRow::xt_unpack_rows(rows.data(),rows.size(),5,flags_in));
            rows[9]=1;
            CHECK(Additional::FlagRow::xt_unpack_rows(rows.data(),rows.size(),5,flags_in));
            CHECK(!FIELD(flags_in[0],valid) && FIELD(flags_in[1],valid));
        }
        {
            // The generated native-order decoder validates the span once.
            // Boolean values still have to be checked before publication.
            using Row=Additional::FlagRow;
            Row source{},out{};
            FIELD(source,number)=-12345;
            FIELD(source,valid)=true;
            Bytes bytes(Row::xt_packed_width);
            CHECK(source.xt_pack(bytes.data(),bytes.size()));
            CHECK(!out.xt_unpack(nullptr,bytes.size()));
            for(std::size_t n=0;n<bytes.size();++n){
                CHECK(!out.xt_unpack(bytes.data(),n));
                CHECK(FIELD(out,number)==0 && !FIELD(out,valid));
            }
            CHECK(out.xt_unpack(bytes.data(),bytes.size()));
            CHECK(FIELD(out,number)==-12345 && FIELD(out,valid));
            for(auto v:{Version::XCDR1,Version::XCDR2}){
                for(auto e:{Endian::BIG,Endian::LITTLE}){
                    CHECK(Row::TypeSupport::serialize(source,v,e,bytes));
                    CHECK(bytes.size()==5);
                    for(unsigned invalid:{2u,255u}){
                        bytes.back()=static_cast<std::uint8_t>(invalid);
                        FIELD(out,number)=78;
                        FIELD(out,valid)=false;
                        CHECK(!Row::TypeSupport::deserialize(bytes,v,e,out));
                        CHECK(FIELD(out,number)==78 && !FIELD(out,valid));
                    }
                }
            }
        }
        {
            // Validate whole-body publication, buffer limits and active guards
            // for both byte arrays and exact-width integer records.
            auto verify=[](const auto& value){
                using T=std::decay_t<decltype(value)>;
                using Support=typename T::TypeSupport;
                for(auto version:{Version::XCDR1,Version::XCDR2}){
                    for(auto order:{Endian::LITTLE,Endian::BIG}){
                        Bytes reference;
                        CHECK(Support::serialize(value,version,order,reference));
                        CHECK(!reference.empty());
                        Buffer exact(version,order,reference.size());
                        CHECK(exact.configure_decode_budgets(1,1,1));
                        Buffer short_buffer(version,order,reference.size()-1);
                        const Bytes sentinel{0xff,0xee};
                        Bytes out=sentinel;
                        CHECK(!Support::serialize_reusing(value,short_buffer,out));
                        CHECK(out==sentinel && short_buffer.position()==0 && short_buffer.idle());
                        {
                            Buffer::WriteTransaction held(exact);
                            CHECK(held.valid());
                            CHECK(!Support::serialize_reusing(value,exact,out));
                            CHECK(exact.position()==0 && out==sentinel);
                        }
                        CHECK(Support::serialize_reusing(value,exact,out));
                        CHECK(out==reference && exact.position()==0 && exact.idle());
                        CHECK(Support::serialize_reusing(value,exact,out));
                        CHECK(out==reference && exact.position()==0 && exact.idle());
                    }
                }
            };
            Bench::Block64 small{};
            for(std::size_t i=0;i<64;++i)FIELD(small,payload)[i]=static_cast<std::uint8_t>(i+1);
            verify(small);
            verify(*block);
            Additional::Id value{};
            FIELD(value,ignored)=-1234;
            FIELD(value,number)=0x123456;
            verify(value);
        }
        {
            // Sparse IDs and keys do not change the declaration order on the wire.
            using Pair=Additional::Id;
            static_assert(!DenseInteger<Example::Options>::value);
            static_assert(!DenseInteger<Additional::FlagRow>::value);
            static_assert(!DenseInteger<Additional::Sample>::value);
            static_assert(!DenseInteger<Bench::PositionData>::value);
            static_assert(!GroupedWrite<Pair>::value);
            static_assert(DenseInteger<Pair>::value);
            for(auto v:{Version::XCDR1,Version::XCDR2}){
                for(auto e:{Endian::BIG,Endian::LITTLE}){
                    Pair source{},out{};
                    FIELD(source,ignored)=-16777215;
                    FIELD(source,number)=0x12345678;
                    Buffer reference(v,e,64);
                    CHECK(each(Pair::xt_fields(),[&](auto f){return f.write(reference,source,false);}));
                    Bytes bytes(reference.input_data(),reference.input_data()+reference.position());
                    CHECK(bytes.size()==8 && Pair::TypeSupport::deserialize(bytes,v,e,out));
                    CHECK(FIELD(out,ignored)==FIELD(source,ignored));
                    CHECK(FIELD(out,number)==FIELD(source,number));
                    FIELD(out,ignored)=75;
                    FIELD(out,number)=-99;
                    auto reject=[&](const Bytes& input,Version ver,Endian order){
                        CHECK(!Pair::TypeSupport::deserialize(input,ver,order,out));
                        CHECK(FIELD(out,ignored)==75 && FIELD(out,number)==-99);
                    };
                    for(std::size_t n=0;n<bytes.size();++n)
                        reject(Bytes(bytes.begin(),bytes.begin()+n),v,e);
                    // The direct reader rejects invalid enumeration values.
                    reject(bytes,static_cast<Version>(255),e);
                    reject(bytes,v,static_cast<Endian>(255));
                    bytes.push_back(0);
                    reject(bytes,v,e);
                }
            }
        }
        {
            // Root size and both nested boundaries must remain independent.
            using Envelope=Additional::NestedReport;
            static_assert(ReadDelimitedChildren<Envelope>::value);
            for(auto e:{Endian::LITTLE,Endian::BIG}){
                Envelope source,received;
                FIELD(source,code)=7;
                FIELD(FIELD(source,first),valid)=true;
                FIELD(FIELD(source,second),number)=-31;
                Bytes data;
                CHECK(Envelope::TypeSupport::serialize(source,Version::XCDR2,e,data));
                CHECK(data.size()==32);
                const unsigned low=e==Endian::LITTLE?0:3;
                auto accept=[&]{
                    CHECK(Envelope::TypeSupport::deserialize(data,Version::XCDR2,e,received));
                    CHECK(FIELD(received,code)==7 && FIELD(FIELD(received,first),valid));
                    CHECK(FIELD(FIELD(received,second),number)==-31);
                };
                auto reject=[&]{
                    FIELD(received,code)=99;
                    CHECK(!Envelope::TypeSupport::deserialize(data,Version::XCDR2,e,received));
                    CHECK(FIELD(received,code)==99);
                };
                accept();
                data[12]=2;
                reject();
                data[12]=1;
                data[8+low]=7;
                reject();
                data[8+low]=9;
                // A one-byte extension shifts the next header past three padding bytes.
                data.insert(data.begin()+20,4,0xab);
                reject();
                data[low]=32;
                accept();
                data[24+low]=9;
                reject();
                data.push_back(0x55);
                data[low]=33;
                accept();
                data.push_back(0x66);
                reject();
                data[low]=34;
                accept();
                data[8+low]=255;
                reject();
            }
        }
        {
            // Gap-free native bodies can have trailing padding in C++.
            Bench::PositionData point_value;
            FIELD(point_value,latitude)=1.5;
            FIELD(point_value,longitude)=-9.25;
            FIELD(point_value,altitude)=77.5f;
            using PointWire=Bench::PositionData::TypeSupport;
            for(auto v:{Version::XCDR1,Version::XCDR2}){
                for(auto e:{Endian::BIG,Endian::LITTLE}){
                    Bytes point_wire, published{42};
                    CHECK(PointWire::serialize(point_value,v,e,point_wire));
                    CHECK(point_wire.size()==20);
                    Buffer short_buffer(v,e,19);
                    CHECK(!PointWire::serialize_reusing(point_value,short_buffer,published));
                    CHECK(short_buffer.position()==0 && published==Bytes{42});
                    Buffer exact(v,e,20);
                    CHECK(exact.configure_decode_limits(16,1));
                    {
                        Buffer::WriteTransaction busy(exact);
                        CHECK(busy.valid() && !PointWire::serialize_reusing(point_value,exact,published));
                        CHECK(exact.position()==0 && published==Bytes{42});
                    }
                    CHECK(PointWire::serialize_reusing(point_value,exact,published));
                    CHECK(published==point_wire && exact.string_validation()==c::StringValidation::Strict);
                }
            }
        }
        {
            using BatchReport=Additional::NestedReport;
            static_assert(PackedChildren<BatchReport>::value);
            BatchReport sample_batch;
            FIELD(sample_batch,code)=8;
            FIELD(FIELD(sample_batch,first),valid)=true;
            FIELD(FIELD(sample_batch,second),number)=-777;
            for(auto e:{Endian::BIG,Endian::LITTLE}){
                constexpr auto ver=Version::XCDR2;
                Buffer reference_batch(ver,e,256);
                const std::uint32_t batch_size=BatchReport::xt_body_size_v2;
                CHECK(reference_batch.write_scalar(&batch_size,4));
                CHECK(each(BatchReport::xt_fields(),[&](auto f){return f.write(reference_batch,sample_batch,false);}));
                Bytes wire_batch,expected_batch;
                CHECK(reference_batch.exchange_output(expected_batch));
                Buffer exact_batch(ver,e,expected_batch.size());
                CHECK(exact_batch.configure_decode_limits(64,2));
                CHECK(BatchReport::TypeSupport::serialize_reusing(sample_batch,exact_batch,wire_batch));
                CHECK(wire_batch==expected_batch);
                Buffer short_batch(ver,e,expected_batch.size()-1);
                CHECK(!BatchReport::TypeSupport::serialize_reusing(sample_batch,short_batch,wire_batch));
                CHECK(wire_batch==expected_batch && short_batch.position()==0);
            }
        }
        {
            static_assert(RootPrefix<Bench::Telemetry>::value);
            static_assert(RootPrefix<Bench::TrackData>::value);
            static_assert(GroupedWrite<Additional::TextTail>::value);
            Bench::Telemetry status_value;
            FIELD(status_value,id)=-321;
            FIELD(status_value,ticks)=0x123456789abcdefLL;
            FIELD(status_value,active)=true;
            Bench::TrackData tracked;
            FIELD(tracked,track_id)=1234;
            FIELD(tracked,timestamp)=0x12345678ffffabcdULL;
            FIELD(tracked,velocity)[1]=1.75f;
            FIELD(tracked,acceleration)[2]=-6.5f;
            FIELD(tracked,valid)=true;
            FIELD(tracked,history).resize(1);
            FIELD(FIELD(tracked,history)[0],longitude)=3.5;
            Additional::TextTail tail_value;
            FIELD(tail_value,count)=-12;
            FIELD(tail_value,weight)=7.25f;
            for(auto v:{Version::XCDR1,Version::XCDR2}){
                for(auto e:{Endian::BIG,Endian::LITTLE}){
                    const auto check_root=[&](const auto& value_to_write,bool valid_text){
                        using Type=std::decay_t<decltype(value_to_write)>;
                        using RootWire=typename Type::TypeSupport;
                        Buffer ref_root(v,e,4096),scratch_root(v,e,4096);
                        Bytes expected_root,published_root{42};
                        CHECK(ref_root.set_string_validation(c::StringValidation::Strict));
                        CHECK(each(Type::xt_fields(),[&](auto f){return f.write(ref_root,value_to_write,false);})==valid_text);
                        CHECK(RootWire::serialize_reusing(value_to_write,scratch_root,published_root)==valid_text);
                        if(!valid_text){
                            CHECK(scratch_root.position()==0 && published_root==Bytes{42});
                            return;
                        }
                        CHECK(ref_root.exchange_output(expected_root));
                        CHECK(published_root==expected_root);
                        Type decoded_root{};
                        CHECK(RootWire::deserialize(expected_root,v,e,decoded_root));
                        Bytes roundtrip_root;
                        CHECK(RootWire::serialize(decoded_root,v,e,roundtrip_root));
                        CHECK(roundtrip_root==expected_root);
                        for(std::size_t cut=0;cut<expected_root.size();++cut){
                            Bytes partial(expected_root.begin(),expected_root.begin()+cut);
                            CHECK(!RootWire::deserialize(partial,v,e,decoded_root));
                        }
                        CHECK(RootWire::serialize(decoded_root,v,e,roundtrip_root));
                        CHECK(roundtrip_root==expected_root);
                        Buffer short_root(v,e,expected_root.size()-1);
                        CHECK(!RootWire::serialize_reusing(value_to_write,short_root,published_root));
                        CHECK(short_root.position()==0 && published_root==expected_root);
                    };
                    check_root(status_value,true);
                    for(const auto& text_value:std::array<std::string,7>{"","a","bc","한","01234567",std::string("a\0b",3),"\xc0\x80"}){
                        FIELD(tracked,name)=text_value;
                        FIELD(tail_value,label)=text_value;
                        const bool good_text=text_value.find('\0')==std::string::npos && text_value!="\xc0\x80";
                        check_root(tracked,good_text);
                        check_root(tail_value,good_text);
                    }
                    FIELD(tail_value,label)="123456789";
                    check_root(tail_value,false);
                }
            }
        }
        static_assert(!RootPrefix<Additional::xt_prefix_owner>::value);
        static_assert(!RootPrefix<Additional::xt_read_prefix>::value);
        static_assert(!GroupedWrite<Additional::xt_write_owner>::value);
        static_assert(!TextTail<Additional::xt_text_tail_owner>::value);
        static_assert(!Packed<Record<Additional::xt_pack>>::width);
        static_assert(!KnownSequenceLength<Additional::xt_known_sequence_length>::value);
        static_assert(!PackedDelimiter<Additional::xt_pack_delimited>::value);
        static_assert(!ReadDelimitedBody<Additional::xt_read_body_v2>::value);
        static_assert(!DelimitedSize<Additional::xt_body_size_v2>::value);
        {
            Additional::xt_pack row{};
            FIELD(row,number)=-453;
            FIELD(row,valid)=true;
            roundtrip(row,[](const auto& y){CHECK(FIELD(y,number)==-453 && FIELD(y,valid));});
            Additional::xt_body_size_v2 leaf{};
            FIELD(leaf,number)=213;
            roundtrip(leaf,[](const auto& y){CHECK(FIELD(y,number)==213);});
        }
        static_assert(!ReadDelimitedChildren<Additional::xt_read_children_v2>::value);
        static_assert(!PackedChildren<Additional::xt_pack_children_v2>::value);
        Additional::Flags flags;
        FIELD(flags,entries)={true,false,true};
        roundtrip(flags,[](const auto& y){CHECK(FIELD(y,entries)==std::vector<bool>({true,false,true}));});
        Additional::SparseChoice inactive;
        inactive.discriminator=2;
        inactive.data.emplace<0>();
        roundtrip(inactive,[](const auto& y){CHECK(y.discriminator==2 && y.data.index()==0);});
        roundtrip(Additional::ZeroChoice{},[](const auto& y){CHECK(y.discriminator==0 && y.item()==0);});
        roundtrip(Additional::DefaultChoice{},[](const auto& y){CHECK(y.discriminator==0 && y.other()==0);});
        roundtrip(Additional::ModeChoice{},[](const auto& y){
            CHECK(y.discriminator==Additional::ModeKind::READY && y.item()==0);
        });
        for(auto version:{Version::XCDR1,Version::XCDR2}){
            const Bytes input{1,2,3,4,5,6,7,8};
            Buffer buffer(version,Endian::LITTLE,64);
            CHECK(buffer.configure_decode_budgets(7,64,16));
            CHECK(buffer.borrow_input(input.data(),input.size()));
            Read read{buffer};
            read.fixed_left=7;
            using Four=List<Scalar<std::uint8_t>,4,true>;
            Four::value a{},b{};
            CHECK(Four::read(read,a));
            CHECK(!Four::read(read,b));
            CHECK(buffer.position()==4 && b[0]==0);
            const Bytes sequence{4,0,0,0,1,2,3,4};
            Buffer limited(version,Endian::LITTLE,64);
            CHECK(limited.configure_decode_budgets(3,64,16));
            CHECK(limited.borrow_input(sequence.data(),sequence.size()));
            Read state{limited};
            using Octets=List<Scalar<std::uint8_t>,8,false>;
            Octets::value unchanged{9};
            CHECK(!Octets::read(state,unchanged));
            CHECK(unchanged.size()==1 && unchanged.front()==9);
            Bytes published{9};
            Buffer small(version,Endian::LITTLE,4);
            CHECK(!Additional::Flags::TypeSupport::serialize_reusing(flags,small,published));
            CHECK(published==Bytes{9});
        }
        Additional::Choice variant;
        variant.number(1,123);
        roundtrip(variant,[](const auto& y){CHECK(y.number()==123);});
        variant.label(2,"example");
        roundtrip(variant,[](const auto& y){CHECK(y.label()=="example");});
        Additional::Node tree;
        FIELD(tree,children).resize(1);
        FIELD(FIELD(tree,children)[0],_cxx_class)=21;
        for(auto v:{Version::XCDR1,Version::XCDR2}){
            using Tree=Additional::Node::TypeSupport;
            CHECK(!Tree::maximum_size(v));
            for(auto endian:{Endian::BIG,Endian::LITTLE}){
                Bytes body;
                Additional::Node other;
                CHECK(Tree::serialize(tree,v,endian,body));
                CHECK(Tree::serialized_size(tree,v)==body.size());
                CHECK(Tree::deserialize(body,v,endian,other));
                CHECK(FIELD(other,children).size()==1);
                CHECK(FIELD(FIELD(other,children)[0],_cxx_class)==21);
            }
        }

        native::TypeLookupStore store(128,32*1024*1024,128);
        native::OperationBudget budget({500000000,100000000,128,512u*1024*1024});
        object::NativePublication result;
        const auto rc=publish_metadata<Bench::Telemetry>(store,budget,result);
        std::cout<<"Metadata status "<<static_cast<int>(rc)<<'\n';
        CHECK(rc==native::Status::Ok && result.information && !result.body.empty());
        object::NativePublication track_info;
        CHECK(object::project_objects(schema,store,Endian::LITTLE,{},1048576,1048576,budget,track_info)
              ==native::Status::InsufficientInformation);
        const auto track_rc=publish_metadata<Bench::TrackData>(store,budget,track_info);
        std::cout<<"TrackData metadata status "<<static_cast<int>(track_rc)<<'\n';
        CHECK(track_rc==native::Status::Ok && track_info.information && !track_info.body.empty());
        object::NativePublication block_info;
        CHECK(publish_metadata<Bench::Block1048576>(store,budget,block_info)==native::Status::Ok);
        CHECK(block_info.information && !block_info.body.empty());
        std::cout<<"Generated C++ types, XCDR, keys and metadata passed\n";
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
