#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <cstdlib>
using namespace dds::core::xtypes;
static void check(bool v){if(!v) std::abort();}
int main(){
    const SequenceType seq(PrimitiveType<std::int32_t>(),16);
    DynamicData data(seq);data.resize(2);
    data.value<std::int32_t>(0,17);data.value<std::int32_t>(1,23);
    auto alias=data;alias.value<std::int32_t>(1,-7);
    check(data.value<std::int32_t>(1)==-7 && data.item_count()==2);
    auto copy=data.clone();copy.value<std::int32_t>(0,99);
    check(data.value<std::int32_t>(0)==17);
    check(data.type().kind()==seq.kind());
    // Modern value<T>의 owning vector 경로와 기존 scalar 원소 접근의 일치.
    const std::vector<std::int32_t> input{1,2,3};
    data.value(DynamicData::collection_self_id,input);
    check(data.value<std::vector<std::int32_t>>(DynamicData::collection_self_id)==input);
    check(data.value<std::int32_t>(2)==3 && data.item_count()==3);
    bool failed=false;
    try {data.value(DynamicData::collection_self_id,std::vector<std::int32_t>(17));}
    catch(...) {failed=true;}
    check(failed && data.value<std::vector<std::int32_t>>(DynamicData::collection_self_id)==input);
    failed=false;
    try {data.value(DynamicData::collection_self_id,std::vector<std::uint32_t>{});}
    catch(...) {failed=true;}
    check(failed && data.value<std::vector<std::int32_t>>(DynamicData::collection_self_id)==input);
}
