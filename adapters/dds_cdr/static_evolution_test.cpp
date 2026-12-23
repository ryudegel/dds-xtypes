#include <dds/xtypes/wire/StaticTypeSupport.hpp>
#include <cstdlib>

enum class Mode : std::int32_t { Off=0, On=7 };
namespace dds::xtypes::detail {
template<> struct StaticEnumTraits<Mode> : StaticEnumValues<Mode,8,Mode::Off,Mode::On> {};
}
using namespace dds::xtypes::detail;
namespace {
void check(bool ok){if(!ok)std::abort();}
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
int main(){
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
