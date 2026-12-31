#include <dds/xtypes/detail/NativeData.hpp>
#include "test_check.hpp"
#include <sys/resource.h>
#include <cstdio>
using namespace dds::xtypes::detail;
int main(){
    TypeArenaBuilder b({{3,4},1000});
    for(unsigned i=0;i<3;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"Row",AggregateExt::Final,{},{{7,"value",0}}});
    b.define_node(2,SequenceSpec{1,4});
    OperationBudget setup({1000000,100000,64,1000000});
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(b.freeze(),2),setup,layout)==Status::Ok);
    NativeData sample;
    check(NativeData::create(layout,{},{5,4,2,65536},setup,sample)==Status::Ok);
    check(sample.resize({},1,setup)==Status::Ok);
    std::uint64_t last=0;
    const ValueSelector first{{IndexSelector{0}}},field{{MemberSelector{7}}};
    for(unsigned i=1;i<=100000;++i){
        OperationBudget work({1000000,100000,64,1000000});
        check(sample.resize({},4,work)==Status::Ok);
        ConstBoundAccess view;
        check(sample.bind_read(layout,view)==Status::Ok);
        std::uint64_t id=0;
        check(view.collection_child(1,3,id,work)==Status::Ok && id>last);
        last=id;
        LoanLease lease;
        check(sample.loan(first,LoanMode::ReadWrite,lease,work)==Status::Ok);
        check(lease.write(field,{Kind::Int32,std::int64_t{i}},work)==Status::Ok);
        check(sample.resize({},0,work)==Status::Precondition);
        ValueInput v{};
        check(lease.read(field,v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==i);
        check(sample.return_loan(lease)==Status::Ok);
        check(sample.resize({},1,work)==Status::Ok);
        DataStorageUsage usage{};
        check(sample.storage_usage(usage)==Status::Ok && usage.live_instances==2 && !usage.live_loans);
        if(i==1 || i==1000 || i%10000==0){
            rusage stats{};getrusage(RUSAGE_SELF,&stats);
            std::printf("%u,%zu,%zu,%ld,%llu\n",i,usage.charged_bytes,usage.peak_charged_bytes,stats.ru_maxrss,
                static_cast<unsigned long long>(last));
        }
    }
}
