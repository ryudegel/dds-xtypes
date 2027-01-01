// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// This translation unit sees only emitted headers and the static wire allowlist.
#include "Type_Classic.hpp"
#include "Type_Modern.hpp"
#include "Type_Choice.hpp"
#include "Type_Bound.hpp"
#include "Type_BoundChoice.hpp"
#include "Type_BoundArray.hpp"
#include "Type_BoundOctets.hpp"

int main() {
    using namespace dds::xtypes::detail;
    using Classic=fixture::traditional::Type_Classic;
    using Modern=fixture::modern::Type_Modern;
    using Choice=fixture::modern::Type_Choice;
    static_assert(sizeof(Classic::Support)>0 && sizeof(Modern::Support)>0);
    static_assert(Choice::Selector::select(-1).value()==7 && Choice::Selector::select(0).value()==9);
    Classic classic{};
    classic.field_inner.field_leaf.field_value=42;
    Modern modern{};
    modern.set_inner({{classic.field_inner.field_leaf.field_value}});
    if(modern.get_inner().get_leaf().get_value()!=42)return 1;

    OperationBudget budget({200000,200000,64,16*1024*1024});
    Choice sample{};
    sample.discriminator=-1;
    sample.field_record.field_inner.field_leaf.field_value=42;
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
        for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
            const StaticScalarProfile profile{version,endian,64};
            constexpr auto ext=dds::cdr::Extensibility::FINAL;
            std::vector<std::uint8_t> bytes;
            if(Choice::Codec::encode_atomic(sample,profile,budget,bytes,ext)!=Status::Ok ||
               bytes.size()!=8 || bytes[endian==dds::cdr::Endianness::BIG?7:4]!=42)return 2;
            Choice result{};
            if(Choice::Codec::decode_exact({bytes.data(),bytes.size()},profile,result,budget,ext)!=Status::Ok ||
               result.discriminator!=-1 || result.field_record.field_inner.field_leaf.field_value!=42)return 3;
            result.field_record.field_inner.field_leaf.field_value=17;
            if(Choice::Codec::decode_exact({bytes.data(),bytes.size()-1},profile,result,budget,ext)==Status::Ok ||
               result.field_record.field_inner.field_leaf.field_value!=17)return 4;
        }
    }
    using Factory=fixture::traditional::Type_Bound::Support;
    using Guarded=fixture::modern::Type_BoundChoice;
    using ArrayFactory=fixture::Type_BoundArray;
    using Version=dds::cdr::CdrVersion;
    using Endian=dds::cdr::Endianness;
    constexpr auto final_ext=dds::cdr::Extensibility::FINAL;
    const StaticScalarProfile good{Version::XCDR2,Endian::LITTLE,64};
    std::shared_ptr<const Factory::Instance> support;
    if(Factory::create("Bound",good,budget,support)!=Status::Ok || !support)return 5;
    const auto saved=support;
    Guarded value{};
    value.field_number=41;
    std::vector<std::uint8_t> wire;
    if(Guarded::Codec::encode_atomic(value,good,budget,wire,final_ext)!=Status::Ok)return 6;
    const auto original=wire;
    constexpr auto wrong_ext=dds::cdr::Extensibility::APPENDABLE;
    std::size_t sentinel=111;
    value.field_number=99;
    if(Guarded::Codec::size(value,good,budget,sentinel,wrong_ext)!=Status::Unsupported || sentinel!=111 ||
       Guarded::Codec::encode_atomic(value,good,budget,wire,wrong_ext)!=Status::Unsupported || wire!=original ||
       Guarded::Codec::decode_exact({wire.data(),wire.size()},good,value,budget,wrong_ext)!=Status::Unsupported ||
       value.field_number!=99)return 11;
    using Octets=fixture::Type_BoundOctets;
    const auto codec=Octets::codec(good.endian,good.max_bytes);
    const std::vector<std::byte> raw{std::byte{0},std::byte{0xff}};
    std::vector<std::byte> decoded;
    std::vector<std::uint8_t> encoded;
    if(codec.encode_atomic(raw,budget,encoded)!=Status::Ok ||
       encoded!=std::vector<std::uint8_t>{2,0,0,0,0,0xff} ||
       codec.decode_exact_atomic({encoded.data(),encoded.size()},decoded,budget)!=Status::Ok ||
       decoded!=raw)return 12;
    (void)ArrayFactory::codec(good.endian,good.max_bytes);
    for(auto bad:{StaticScalarProfile{Version::XCDR1,Endian::LITTLE,64},
                  StaticScalarProfile{Version::XCDR2,Endian::BIG,64},
                  StaticScalarProfile{Version::XCDR2,Endian::LITTLE,65}}){
        if(Factory::create("Bound",bad,budget,support)!=Status::Unsupported || support!=saved)return 7;
        std::size_t count=999;
        value.field_number=99;
        if(Guarded::Codec::size(value,bad,budget,count,final_ext)!=Status::Unsupported || count!=999 ||
           Guarded::Codec::encode_atomic(value,bad,budget,wire,final_ext)!=Status::Unsupported || wire!=original ||
           Guarded::Codec::decode_exact({wire.data(),wire.size()},bad,value,budget,final_ext)!=Status::Unsupported ||
           value.field_number!=99)return 8;
        if(bad.version==good.version){
            try{(void)ArrayFactory::codec(bad.endian,bad.max_bytes);return 9;}
            catch(const std::invalid_argument&){}
            try{(void)Octets::codec(bad.endian,bad.max_bytes);return 13;}
            catch(const std::invalid_argument&){}
        }
    }
    if(Guarded::Codec::decode_exact({wire.data(),wire.size()},good,value,budget,final_ext)!=Status::Ok ||
       value.field_number!=41)return 10;
    return 0;
}
