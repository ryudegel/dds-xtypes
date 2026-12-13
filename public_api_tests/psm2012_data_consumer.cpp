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
}
