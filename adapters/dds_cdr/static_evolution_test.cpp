// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/wire/StaticTypeSupport.hpp>
#include <cstdlib>
#include "../../tests/test_check.hpp"

enum class Mode : std::int32_t { Off=0, On=7 };
namespace dds::xtypes::detail {
template<> struct StaticEnumTraits<Mode> : StaticEnumValues<Mode,8,Mode::Off,Mode::On> {};
}
using namespace dds::xtypes::detail;
namespace {

struct Choice { std::int32_t tag; std::uint16_t a; Mode b; };
struct Select {
    static constexpr bool discriminator_key=true;
    static std::optional<std::uint32_t> select(std::int32_t d) noexcept {
        if(d==1 || d==2)return static_cast<std::uint32_t>(d);
        return std::nullopt;
    }
};
using Union=StaticUnionCodec<Choice,&Choice::tag,Select,StaticField<1,&Choice::a>,StaticField<2,&Choice::b>>;
struct Writer { Mode mode; std::optional<std::int32_t> number; };
struct Reader { Mode mode; };
using Long=StaticFinalStructCodec<Writer,StaticField<3,&Writer::mode>,StaticField<8,&Writer::number>>;
using Short=StaticFinalStructCodec<Reader,StaticField<3,&Reader::mode>>;
using Required=StaticFinalStructCodec<Writer,StaticField<3,&Writer::mode>,StaticMustUnderstandField<8,&Writer::number>>;
}
static void static_failures(){
    using namespace dds::cdr;
    using Support=StaticTypeSupport<std::int32_t>;
    for(auto version:{CdrVersion::XCDR1,CdrVersion::XCDR2})for(auto endian:{Endianness::LITTLE,Endianness::BIG}){
        OperationBudget work({100000,100000,64,1024*1024});
        std::shared_ptr<const Support> support,other;
        const StaticScalarProfile profile{version,endian,64};
        check(Support::create("Counter",profile,work,support)==Status::Ok);
        check(Support::create("Counter",profile,work,other)==Status::Ok);
        ValidatedProfile bound;
        check(support->get_profile(bound)==Status::Ok);
        std::int32_t value=17;
        std::size_t consumed=91;
        const auto make_frame=[](CdrVersion v,Endianness e){
            CdrBuffer buf(v,e,4);
            check(write_encapsulation(buf,Encoding::PLAIN,*sample_frame_context(SampleFraming::CoreTable60)));
            std::vector<std::uint8_t> bytes;
            check(buf.exchange_output(bytes));
            bytes.resize(8);
            bytes[e==Endianness::LITTLE?4:7]=42;
            return bytes;
        };
        const auto frame=make_frame(version,endian);
        const auto read=[&](const auto& bytes,std::size_t n,OperationBudget& budget){
            return support->deserialize_framed_prefix({bytes.data(),bytes.size()},n,SampleFraming::CoreTable60,
                                                       value,budget,consumed);
        };
        for(const auto& invalid:{make_frame(version,endian==Endianness::LITTLE?Endianness::BIG:Endianness::LITTLE),
            make_frame(version==CdrVersion::XCDR1?CdrVersion::XCDR2:CdrVersion::XCDR1,endian)}){
            const auto before=work.remaining();
            check(read(invalid,8,work)!=Status::Ok && value==17 && consumed==91);
            const auto after=work.remaining();
            check(after.depth==before.depth && after.items==before.items &&
                  after.bytes+4==before.bytes && after.steps+1==before.steps);
        }
        const auto before=work.remaining();
        check(read(frame,3,work)==Status::Malformed && value==17 && consumed==91);
        check(other->deserialize_bare({frame.data()+4,4},bound,value,work)==Status::Unsupported && value==17);
        check(before.bytes==work.remaining().bytes && before.steps==work.remaining().steps);
        OperationBudget header_only({1,0,1,4});
        check(read(frame,8,header_only)==Status::BudgetExceeded && value==17 && consumed==91);
        check(!header_only.remaining().steps && !header_only.remaining().bytes);
        check(read(frame,8,work)==Status::Ok && value==42 && consumed==8);
        auto owner=std::make_shared<std::int32_t>(17);
        SampleRef ref;
        check(support->borrow_sample(owner,ref)==Status::Ok);
        owner.reset();
        check(support->deserialize({frame.data()+4,4},ref,work)==Status::Precondition);
    }
}
int main(){
    static_failures();
    using namespace dds::cdr;
    OperationBudget work({100000,100000,64,1024*1024});
    std::vector<std::uint8_t> bytes;
    for(auto version:{CdrVersion::XCDR1,CdrVersion::XCDR2}){
        const StaticScalarProfile p{version,Endianness::BIG,1024};
        using Ext=dds::cdr::Extensibility;
        for(auto ext:{Ext::FINAL,Ext::APPENDABLE,Ext::MUTABLE}){
            for(auto tag:{1,2,3}){
                const Choice source{tag,55,Mode::On};
                Choice dest{0,0,Mode::Off};
                check(Union::encode_atomic(source,p,work,bytes,ext)==Status::Ok);
                check(Union::decode_exact({bytes.data(),bytes.size()-1},p,dest,work,ext)!=Status::Ok && dest.tag==0);
                check(Union::decode_exact({bytes.data(),bytes.size()},p,dest,work,ext)==Status::Ok);
                check(dest.tag==tag && dest.a==(tag==1?55:0) && dest.b==(tag==2?Mode::On:Mode::Off));
                // 판별자만 키이므로 활성 분기의 유무와 값은 키 크기에 영향을 주지 않는다.
                CdrSizeCalculator key_size(version);
                check(Union::measure(key_size,&dest,work)==Status::Ok && key_size.size()==sizeof(dest.tag));
            }
        }
        using Support=StaticTypeSupport<Reader,StaticField<3,&Reader::mode>>;
        std::shared_ptr<const Support> support;
        std::size_t bound=12345;
        check(Support::create_mutable("Reader",p,work,support)==Status::Ok);
        check(support->max_appendable_serialized_size(work,bound)==Status::Unsupported && bound==12345);
        check(Support::create("Reader",p,work,support)==Status::Ok);
        check(support->max_appendable_serialized_size(work,bound)==Status::Unsupported && bound==12345);
        const auto created=version==CdrVersion::XCDR1
            ? Support::create_plain_appendable_exact("Reader",p,work,support)
            : Support::create_delimited_exact("Reader",p,work,support);
        check(created==Status::Ok);
        std::size_t expected=0;
        check(support->maximum_serialized_size(work,expected)==Status::Ok);
        check(support->max_appendable_serialized_size(work,bound)==Status::Ok && bound==expected);
        const auto mut=StaticAggregateFraming::Mutable;
        Writer value{Mode::On,12};
        check(Long::encode_atomic(value,p,work,bytes,mut)==Status::Ok);
        Reader reader{Mode::Off};
        check(Short::decode_exact({bytes.data(),bytes.size()},p,reader,work,mut)==Status::Ok && reader.mode==Mode::On);
        check(Required::encode_atomic(value,p,work,bytes,mut)==Status::Ok);
        reader.mode=Mode::Off;
        check(Short::decode_exact({bytes.data(),bytes.size()},p,reader,work,mut)==Status::Malformed && reader.mode==Mode::Off);
        check(Short::encode_atomic({Mode::On},p,work,bytes,mut)==Status::Ok);
        check(Long::decode_exact({bytes.data(),bytes.size()},p,value,work,mut)==Status::Ok && !value.number);
        const auto framing=version==CdrVersion::XCDR2?StaticAggregateFraming::DelimitedExact:
            StaticAggregateFraming::PlainAppendableExact;
        check(Short::encode_atomic({Mode::On},p,work,bytes,framing)==Status::Ok);
        value.number=7;
        check(StaticAppendableReader<Long,Short>::decode_exact({bytes.data(),bytes.size()},p,value,work)==Status::Ok &&
              value.mode==Mode::On && !value.number);
        if(version==CdrVersion::XCDR2){
            const auto exact=StaticAggregateFraming::DelimitedExact;
            check(Long::encode_atomic({Mode::On,31},p,work,bytes,exact)==Status::Ok);
            check(Short::decode_exact({bytes.data(),bytes.size()},p,reader,work,exact)==Status::Malformed);
            check(StaticAppendableReader<Short,Long>::decode_exact({bytes.data(),bytes.size()},p,reader,work)==Status::Ok && reader.mode==Mode::On);
            check(StaticAppendableReader<Short,Required>::decode_exact({bytes.data(),bytes.size()},p,reader,work)==Status::Unsupported);
            const auto flag=bytes[5];bytes[5]=2;
            check(StaticAppendableReader<Short,Long>::decode_exact({bytes.data(),bytes.size()},p,reader,work)==Status::Malformed);
            bytes[5]=flag;
            bytes.pop_back();
            check(StaticAppendableReader<Short,Long>::decode_exact({bytes.data(),bytes.size()},p,reader,work)==Status::Malformed);
        }
    }
}
