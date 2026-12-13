#include "DynamicTypeSupport.hpp"
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok){if(!ok) std::abort();}
int main(){
    TypeArenaBuilder builder({{2,2},1000});
    builder.reserve_node();builder.reserve_node();
    builder.define_node(0,StringSpec{Kind::String8,0});
    builder.define_node(1,StringSpec{Kind::String16,2});
    const auto arena=builder.freeze();
    OperationBudget budget({20000000,20000000,64,128*1024*1024});
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        const BarePrimitiveProfile p{endian,1024*1024,100000,version};
        for(NodeId i=0;i<2;++i){
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(arena,i),{p,p,{1,0,0,1024*1024}},budget,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(budget,src)==Status::Ok);
            check(support.create_sample(budget,dst)==Status::Ok);
            const ValueInput v=i==0?ValueInput{Kind::String8,std::string(70000,'x')}:
                ValueInput{Kind::String16,std::u16string{char16_t{0xd83d},char16_t{0xde00}}};
            check(src.write({},v,budget)==Status::Ok);
            std::vector<std::uint8_t> wire;
            check(support.serialize(src,budget,wire)==Status::Ok);
            check(wire.size()==(i==0?70005u:8u));
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
            ValueInput out{};check(dst.read({},out,budget)==Status::Ok);
            if(i==0) check(std::get<std::string>(out.scalar)==std::get<std::string>(v.scalar));
            else check(std::get<std::u16string>(out.scalar)==std::get<std::u16string>(v.scalar));
            auto malformed=wire;malformed.push_back(0);
            check(support.deserialize_bare_exact({malformed.data(),malformed.size()},p,dst,budget)==Status::Malformed);
            if(i==0){
                malformed=wire;malformed[4]=0xc0;
                check(support.deserialize_bare_exact({malformed.data(),malformed.size()},p,dst,budget)==Status::Malformed);
            }
            std::uint8_t small[2]={0x55,0x55};std::size_t written=7;
            check(support.serialize_into(src,{small,2},budget,written)==Status::LimitExceeded);
            check(written==0 && small[0]==0x55 && small[1]==0x55);
        }
    }
}
