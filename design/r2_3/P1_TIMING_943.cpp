#include "DynamicTypeSupport.hpp"
#include <iostream>
#include <ctime>
#include <cstdlib>
using namespace dds::xtypes::detail;
void ok(Status st){if(st!=Status::Ok){std::cerr<<int(st)<<std::endl;std::abort();}}
template<class F> void timeit(const char* name,F action){
    for(int i=0;i<1000;++i)action();
    const auto start=std::clock();
    for(int i=0;i<50000;++i)action();
    std::cout<<name<<" "<<1e9*(std::clock()-start)/CLOCKS_PER_SEC/50000<<std::endl;
}
int main(){
 OperationBudget budget({100000000000ull,100000000000ull,128,1000000000000ull});
 DataAccessLimits quota{100,100,64,1048576};
 TypeArenaBuilder b({{3,12},10000});
 for(int i=0;i<3;++i)b.reserve_node();
 b.define_node(0,PrimitiveSpec{Kind::Int32});
 b.define_node(1,StructSpec{"Record",AggregateExt::Final,{},{{1,"number",0},{2,"n",0}}});
 b.define_node(2,StructSpec{"Record",AggregateExt::Final,{},{{1,"number",0},{2,"n",0}}});
 const auto arena=b.freeze();
 for(unsigned mode:{0u,1u,2u}){
   const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
   DynamicSupportOptions options{profile,profile,quota,mode==2};
   DynamicTypeSupport support;
   ok(DynamicTypeSupport::create(TypeRef(arena,mode),options,budget,support));
   NativeData a,c;
   ok(support.create_sample(budget,a));ok(support.create_sample(budget,c));
   std::vector<std::uint8_t> bytes;
   timeit(mode==0?"primitive":mode==1?"flat":"graph",[&]{OperationBudget budget({100000000,1000000,64,100000000});
       ok(support.serialize(a,budget,bytes));ok(support.deserialize_bare_exact({bytes.data(),bytes.size()},profile,c,budget));
   });
   if(mode==2){
      DynamicTypeSupport::DecodePolicy policy;
      const DynamicTypeSupport::ReceiveProfile hint{profile};
      ok(DynamicTypeSupport::DecodePolicy::bind(support.layout(),support.layout(),quota,{hint},{},SampleFraming::CoreTable60,budget,policy));
      timeit("bare_policy",[&]{OperationBudget budget({100000000,1000000,64,100000000});ok(policy.decode_bare_exact({bytes.data(),bytes.size()},hint,c,budget));});
      ValueLayout r;ok(ValueLayout::compile(TypeRef(arena,1),budget,r));
      NativeConversionPlan plan;ok(NativeConversionPlan::make(r,support.layout(),budget,plan,RepresentationId::Xcdr2));
      NativeData target;ok(NativeData::create(r,{},quota,budget,target));
      timeit("convert",[&]{OperationBudget budget({100000000,1000000,64,100000000});ok(NativeConversion::execute(plan,target,a,budget));});
   }
 }
}
