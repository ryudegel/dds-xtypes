// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/wire/DynamicCodec.hpp>
#include <dds/xtypes/extensions/BindingInterop.hpp>
#include <dds/core/xtypes/DynamicData.hpp>
#include <type_traits>
namespace t=dds::xtypes::traditional;
namespace m=dds::core::xtypes;
namespace e=dds::xtypes::extensions;
int main(){
    static_assert(std::is_abstract_v<t::DynamicData>&&std::is_abstract_v<t::DynamicType>);
    auto type=t::DynamicTypeBuilderFactory::get_primitive_type(t::TK_INT32);
    auto data=t::DynamicDataFactory::create_data(type);
    constexpr auto self=t::MEMBER_ID_INVALID;
    if(!data||data->set_int32_value(self,0x01020304))return 1;
    dds::xtypes::wire::DynamicCodec codec;
    if(codec.bind(data,false,true,65536,1024))return 2;
    std::vector<std::uint8_t> bytes;
    if(codec.serialize(data,bytes)||bytes!=std::vector<std::uint8_t>{1,2,3,4})return 3;
    if(codec.deserialize(data,{4,3,2,1},true))return 4;
    std::int32_t out=0;
    if(data->get_int32_value(out,self)||out!=0x01020304)return 5;
    if(!codec.deserialize(data,{4,3,2},true))return 6;
    if(data->get_int32_value(out,self)||out!=0x01020304)return 7;
    if(!type->equals(e::to_traditional(e::to_modern(type))))return 8;
    m::StructType aggregate("Telemetry",{}, {m::MemberType("rpm",m::PrimitiveType<std::int32_t>())});
    auto reflected=e::to_modern_struct(e::to_traditional(aggregate));
    if(reflected.member("rpm").name()!="rpm")return 9;
    m::DynamicData modern(reflected);modern.value<std::int32_t>("rpm",100);
    return modern.value<std::int32_t>("rpm")==100?0:10;
}
