#include <smartdds/xtypes/DynamicData.hpp>
#ifdef XT_BULK
#include <smartdds/xtypes/PrimitiveCollectionAccess.hpp>
#endif
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
namespace xt = smartdds::xtypes;
using R = xt::ReturnCode_t;
using Clock = std::chrono::steady_clock;
void check(bool b) { if (!b) throw std::runtime_error("collection benchmark failed"); }
int main() { try {
    auto& f = xt::DynamicTypeBuilderFactory::get_instance();
    auto u32 = f.get_primitive_type(xt::TK_UINT32);
    std::cout << "elements,payload_bytes,path,run,iterations,mean_ns\n";
    for (uint32_t n : {64u,16384u,262144u}) {
        auto seq = xt::DynamicDataFactory::get_instance().create_data(f.create_sequence_type(u32,n)->build());
        auto arr = xt::DynamicDataFactory::get_instance().create_data(f.create_array_type(u32,{n})->build());
        const size_t count = n==64 ? 10000 : n==16384 ? 100 : 10;
        std::vector<uint32_t> first(n),second(n);
        for(uint32_t i=0;i<n;++i){first[i]=1000+i;second[i]=2000+i;}
        auto input = [&](uint32_t seed) -> const std::vector<uint32_t>& {return seed==1000?first:second;};
        auto append = [&](uint32_t seed) {
#ifdef XT_BULK
            check(xt::PrimitiveCollectionAccess::set_values(*seq,input(seed))==R::RETCODE_OK);
#else
            seq->resize_sequence(n); for (uint32_t v:input(seed)) check(seq->append_element(v)==R::RETCODE_OK);
#endif
        };
        auto update = [&](xt::DynamicData& d,uint32_t seed) {
#ifdef XT_BULK
            check(xt::PrimitiveCollectionAccess::set_values(d,input(seed))==R::RETCODE_OK);
#else
            const auto& v=input(seed);for (uint32_t i=0;i<n;++i) check(d.set_element(i,v[i])==R::RETCODE_OK);
#endif
        };
        append(1000);
        for(int run=0;run<5;++run) for(int k=0;k<3;++k) {
            const int path=(run+k)%3;
            auto once=[&](uint32_t seed) { if(path==0) append(seed); else update(path==1?*seq:*arr,seed); };
            auto verify=[&](uint32_t seed) {const auto& elems=(path==2?*arr:*seq).elements();check(elems.size()==n);for(uint32_t i=0;i<n;++i)check(std::get<uint32_t>(elems[i])==seed+i);};
            once(1000);verify(1000);once(2000);verify(2000);
            auto start=Clock::now();for(size_t i=0;i<count;++i)once(i%2?2000:1000);auto stop=Clock::now();verify((count-1)%2?2000:1000);
            std::cout<<n<<','<<n*4<<','<<(path==0?"sequence_clear_append":path==1?"sequence_update":"array_update")<<','<<run<<','<<count<<','<<std::chrono::duration<double,std::nano>(stop-start).count()/count<<'\n';
        }
    }
    std::cerr << "sizeof(ValueVariant)=" << sizeof(xt::DynamicData::ValueVariant) << '\n';
    return 0;
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; } }
