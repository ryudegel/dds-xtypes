// This translation unit sees only emitted headers and the static wire allowlist.
#include "Type_Classic.hpp"
#include "Type_Modern.hpp"
#include "Type_Choice.hpp"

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
    return 0;
}
