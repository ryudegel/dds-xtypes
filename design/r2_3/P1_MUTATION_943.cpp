#include <dds/xtypes/detail/NativeData.hpp>
#include "test_check.hpp"
#include <cstdio>
#include <cstdlib>
#include <new>
using namespace dds::xtypes::detail;
namespace {
bool tracking;
std::size_t calls,bytes,largest;
OperationBudget enough(){return OperationBudget({10000000,10000000,64,64*1024*1024});}
}
void* operator new(std::size_t n){
    if(tracking){++calls;bytes+=n;if(n>largest)largest=n;}
    if(auto* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept {std::free(p);}
void operator delete[](void* p,std::size_t) noexcept {std::free(p);}
int main(){
    for(unsigned count:{1u,20000u,250000u}){
        auto budget=enough();
        TypeArenaBuilder b({{6,12},10000});
        for(NodeId i=0;i<6;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StringSpec{Kind::String8,8});
        b.define_node(2,StructSpec{"Branch",AggregateExt::Final,{},{{1,"value",0}}});
        b.define_node(3,UnionSpec{"Choice",AggregateExt::Final,0,{
            {7,"number",0,{{std::int64_t{0},std::int64_t{1}}}},
            {8,"text",1,{{std::int64_t{2}}}},
            {9,"child",2,{{std::int64_t{3}}}}}});
        b.define_node(4,SequenceSpec{0,250000});
        b.define_node(5,StructSpec{"Root",AggregateExt::Final,{},{{1,"choice",3},{2,"large",4}}});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),5),budget,layout)==Status::Ok);
        NativeData sample;
        check(NativeData::create(layout,{},{8,8,4,32*1024*1024},budget,sample)==Status::Ok);
        const ValueSelector choice{{MemberSelector{1}}},large{{MemberSelector{2}}};
        const ValueSelector child{{MemberSelector{1},MemberSelector{9},MemberSelector{1}}};
        const ValueSelector last{{MemberSelector{2},IndexSelector{count-1}}};
        const auto integer=[](std::int64_t n){return ValueInput{Kind::Int32,n};};
        check(sample.resize(large,count,budget)==Status::Ok);
        check(sample.write(last,integer(123),budget)==Status::Ok);
        auto measure=[&](const char* name,auto action,Status expected=Status::Ok){
            auto work=enough();
            calls=bytes=largest=0;
            tracking=true;
            auto result=action(work);
            tracking=false;
            check(result==expected);
            std::printf("%u %s %zu %zu %zu\n",count,name,calls,bytes,largest);
        };
        measure("scalar",[&](auto& w){return sample.write_union_branch(choice,7,integer(0),integer(42),w);});
        measure("reselect",[&](auto& w){return sample.select_union(choice,integer(1),w);});
        measure("compound",[&](auto& w){return sample.select_union(choice,integer(3),w);});
        measure("leaf",[&](auto& w){return sample.write(child,integer(77),w);});
        auto tiny=OperationBudget({100000,100000,64,1});
        measure("rollback",[&](auto&){return sample.clear(ClearMode::Value,child,tiny);},Status::BudgetExceeded);
        ValueInput value{};
        check(sample.read(child,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);
        measure("clear",[&](auto& w){return sample.clear(ClearMode::Value,child,w);});
        check(sample.read(child,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
        check(sample.read(last,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==123);
        measure("all",[&](auto& w){return sample.clear(ClearMode::All,{},w);});
    }
}
