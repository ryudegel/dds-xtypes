#include "TelemetryPython.hpp"
#include "Device.hpp"
#include <iostream>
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
            auto y=std::make_unique<T>();
            CHECK(Wire::deserialize(bytes,v,e,*y));
            verify(*y);
            bytes.pop_back();
            CHECK(!Wire::deserialize(bytes,v,e,*y));
            verify(*y);
        }
    }
}
int main(){
    try{
        auto block=std::make_unique<Bench::Block1048576>();
        for(std::size_t i=0;i<1048576;++i)FIELD(*block,payload)[i]=static_cast<std::uint8_t>(i);
        roundtrip(*block,[&](const auto& y){CHECK(FIELD(y,payload)==FIELD(*block,payload));});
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
        for(unsigned count:{0u,10u,100u}){
            FIELD(track,history).assign(count,FIELD(track,position));
            CHECK(Wire::serialized_size(track,Version::XCDR1)==84u+24u*count);
            CHECK(Wire::serialized_size(track,Version::XCDR2)==84u+20u*count);
            roundtrip(track,[&](const auto& y){
                CHECK(FIELD(y,track_id)==0x01020304 && FIELD(y,valid));
                CHECK(FIELD(y,timestamp)==1234567890123ULL && FIELD(y,name)=="TRK-0001");
                CHECK(FIELD(y,velocity)[1]==1.5f && FIELD(y,acceleration)[2]==-2.0f);
                CHECK(FIELD(y,history).size()==count);
                for(const auto& point:FIELD(y,history))CHECK(FIELD(point,latitude)==37.5);
            });
        }
        Bytes retained{1};
        FIELD(track,history).resize(101);
        CHECK(!Wire::serialize(track,Version::XCDR2,Endian::LITTLE,retained));
        FIELD(track,history).clear();
        FIELD(track,name).assign(65,'x');
        CHECK(!Wire::serialize(track,Version::XCDR1,Endian::LITTLE,retained));
        CHECK(retained==Bytes{1});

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

        native::TypeLookupStore store(128,32*1024*1024,128);
        native::OperationBudget budget({500000000,100000000,128,512u*1024*1024});
        object::NativePublication result;
        const auto rc=publish_metadata<Bench::Telemetry>(store,budget,result);
        std::cout<<"Metadata status "<<static_cast<int>(rc)<<'\n';
        CHECK(rc==native::Status::Ok && result.information && !result.body.empty());
        std::cout<<"Generated C++ types, XCDR, keys and metadata passed\n";
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
