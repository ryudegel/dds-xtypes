// Stand-alone diagnostic. Link the static archive (not a second copy of the implementation).
#include "TypeDiscoveryXcdr2.cpp"
#include "test_check.hpp"
#include <ctime>
namespace w=dds::xtypes::type_object_preview;
namespace d=dds::xtypes::detail;
using d::Status;
using d::OperationBudget;
static w::CompleteHash key(unsigned i){
    w::CompleteHash h{};
    h.bytes[0]=static_cast<std::uint8_t>(i>>8);
    h.bytes[1]=static_cast<std::uint8_t>(i);
    return h;
}
static void lookup(unsigned n,bool sorted){
    std::vector<w::CompleteHash> ids;
    for(unsigned i=0;i<n;++i)ids.push_back(key(i));
    if(!sorted)std::reverse(ids.begin(),ids.end());
    w::AnnotationLookup index(ids);
    std::size_t cost=1;
    for(auto j=n;j;j>>=1)++cost;
    if(!sorted)cost=n;
    bool known=true;
    OperationBudget shortfall({n+cost-1,0,0,0});
    check(index.find(key(n).bytes,shortfall,known)==Status::BudgetExceeded && known);
    OperationBudget exact({cost,0,0,0});
    check(index.find(key(n).bytes,exact,known)==Status::Ok && !known && !exact.remaining().steps);
    constexpr unsigned count=100000;
    OperationBudget budget({count*cost,0,0,0});
    const auto start=std::clock();
    for(unsigned i=0;i<count;++i){
        const auto pos=i%(n+1);
        check(index.find(key(pos).bytes,budget,known)==Status::Ok && known==(pos<n));
    }
    const auto end=std::clock();
    check(!budget.remaining().steps);
    for(unsigned i=0;i<n;++i)check(ids[i].bytes==key(sorted?i:n-1-i).bytes);
    std::printf("search %u %u %.2f\n",n,unsigned(sorted),1e9*(end-start)/CLOCKS_PER_SEC/count);
}
static void schema(unsigned n,bool sorted){
    d::TypeArenaBuilder b({{2,n+1},10000000});
    b.reserve_node();b.reserve_node();
    b.define_node(0,d::PrimitiveSpec{d::Kind::Int32});
    d::StructSpec fields{"S",d::AggregateExt::Mutable,{},{}};
    for(unsigned i=0;i<n;++i)
        fields.members.push_back({sorted?i:n-1-i,"f"+std::to_string(i),0});
    b.define_node(1,std::move(fields));
    d::TypeRef type(b.freeze(),1);
    OperationBudget work({100000000,100000000,64,1000000000});
    d::ValueLayout layout;
    check(d::ValueLayout::compile(type,work,layout)==Status::Ok);
    d::WireSchema out;
    for(bool reused:{false,true}){
        const auto start=std::clock();
        for(unsigned i=0;i<100;++i){
            OperationBudget budget({10000000,1000000,64,64000000});
            check((reused?d::NativeSchema::from_layout(layout,budget,out):d::NativeSchema::from_type(type,budget,out))==Status::Ok);
            check(out.nodes()->at(out.root()).members.size()==n);
        }
        std::printf("schema %u %u %u %.2f\n",n,unsigned(sorted),unsigned(reused),1e6*(std::clock()-start)/CLOCKS_PER_SEC/100);
    }
}
int main(){
    lookup(0,true);
    for(bool sorted:{true,false}){
        for(unsigned n:{16u,256u,1024u})lookup(n,sorted);
        for(unsigned n:{16u,256u,1024u})schema(n,sorted);
    }
}
