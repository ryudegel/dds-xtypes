#include "TypeDiscoveryXcdr2.hpp"
namespace w=dds::xtypes::type_object_preview;
namespace d=dds::xtypes::detail;
int main(){
    d::TypeLookupStore store(8,1048576,8,1024,{{},[](const void*) noexcept{return std::uint64_t{1};}});
    d::LookupDeadline deadline;
    if(store.deadline_after(10,deadline)!=d::Status::Ok)return 1;
    d::OperationBudget budget({100000,100000,64,1048576});
    std::optional<w::VerifiedOrdinaryLookupSnapshot> out;
    return w::verify_ordinary_lookup_snapshot(store,deadline,{}, {},0,0,budget,out)!=d::Status::InvalidArgument || out;
}
