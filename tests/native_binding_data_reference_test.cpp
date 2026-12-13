#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok){if(!ok) std::abort();}
int main(){
    TypeArenaBuilder b({{4,8},1000});
    for(unsigned i=0;i<4;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,SequenceSpec{0,16});
    b.define_node(2,StructSpec{"Base",AggregateExt::Mutable,{},{{9,"id",0}}});
    b.define_node(3,StructSpec{"Derived",AggregateExt::Mutable,2,{{7,"seq",1},{8,"optional",0,false,true,false}}});
    const auto arena=b.freeze();
    OperationBudget budget({100000,100000,64,4*1024*1024});
    BindingDataReference root;
    check(BindingDataReference::create(TypeRef(arena,3),{2,0,2,1024*1024},budget,root)==Status::Ok);
    MemberId id=0;check(root.member_by_name("id",id,budget)==Status::Ok && id==9);
    check(binding_write(root,id,std::int32_t{17},budget)==Status::Ok);
    auto shared=root;std::int32_t out=0;
    check(binding_read(shared,id,out,budget)==Status::Ok && out==17);
    auto moved=std::move(shared);check(!shared);
    check(binding_read(shared,9,out,budget)==Status::Precondition && out==17);
    check(binding_read(moved,9,out,budget)==Status::Ok && out==17);
    std::optional<MemberView> member;
    check(root.describe(9,member,budget)==Status::Ok && member && member->declaring_type().node()==2);
    check(member->get_name()=="id" && member->get_id()==9);
    check(root.describe(8,member,budget)==Status::Ok && member && member->get_id()==8);
    check(root.describe(999,member,budget)==Status::NotFound && member->get_id()==8);
    check(root.member_by_index(1,id,budget)==Status::Ok && id==7);
    check(root.member_by_index(2,id,budget)==Status::NotFound);
    BindingDataReference loan;check(root.loan(7,LoanMode::ReadWrite,loan,budget)==Status::Ok);
    check(loan.resize(2,budget)==Status::Ok);
    check(binding_write(loan,1,std::int32_t{42},budget)==Status::Ok);
    check(binding_read(root,9,out,budget)==Status::Precondition);
    auto loan_copy=loan;check(root.return_loan(loan)==Status::Ok);
    check(binding_read(loan_copy,1,out,budget)==Status::Precondition);
    BindingDataReference copy;check(root.clone(budget,copy)==Status::Ok);
    check(binding_write(copy,9,std::int32_t{99},budget)==Status::Ok);
    check(binding_read(root,9,out,budget)==Status::Ok && out==17);
}
