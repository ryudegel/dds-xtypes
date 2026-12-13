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
    // root 멤버의 owning 교체와 read-only loan의 읽기는 동일 typed block을 사용한다.
    std::vector<ValueInput> input{{Kind::Int32,std::int64_t{11}},{Kind::Int32,std::int64_t{22}}};
    check(root.write_values(7,input,budget)==Status::Ok);
    std::vector<ValueInput> values;
    check(root.read_values(7,Kind::Int32,budget,values)==Status::Ok && values.size()==2);
    check(std::get<std::int64_t>(values[1].scalar)==22);
    input[1]={Kind::Boolean,true};
    check(root.write_values(7,input,budget)!=Status::Ok);
    check(root.read_values(7,Kind::Boolean,budget,values)!=Status::Ok && values.size()==2);
    check(std::get<std::int64_t>(values[1].scalar)==22);
    check(root.loan(7,LoanMode::ReadOnly,loan,budget)==Status::Ok);
    check(loan.read_values(BindingDataReference::self_id,Kind::Int32,budget,values)==Status::Ok);
    check(loan.read_values(0,Kind::Int32,budget,values)==Status::InvalidArgument);
    check(loan.write_values(BindingDataReference::self_id,input,budget)==Status::Precondition);
    check(root.read_values(7,Kind::Int32,budget,values)==Status::Precondition);
    std::size_t needed=99;
    check(loan.measure_bulk(BindingDataReference::self_id,{0,2,Kind::Int32},needed,budget)==Status::Ok && needed==2);
    check(loan.measure_bulk(BindingDataReference::self_id,{0,3,Kind::Int32},needed,budget)!=Status::Ok && needed==2);
    check(root.return_loan(loan)==Status::Ok);
    check(root.loan(7,LoanMode::ReadWrite,loan,budget)==Status::Ok);
    input[1]={Kind::Int32,std::int64_t{33}};
    check(loan.write_values(BindingDataReference::self_id,input,budget)==Status::Ok);
    check(root.return_loan(loan)==Status::Ok);
    check(root.read_values(7,Kind::Int32,budget,values)==Status::Ok && std::get<std::int64_t>(values[1].scalar)==33);
    BindingDataReference copy;check(root.clone(budget,copy)==Status::Ok);
    check(binding_write(copy,9,std::int32_t{99},budget)==Status::Ok);
    check(binding_read(root,9,out,budget)==Status::Ok && out==17);
}
