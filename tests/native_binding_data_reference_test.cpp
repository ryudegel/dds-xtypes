// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include "allocation_failure_fixture.hpp"
#include <cstdlib>

static_assert(dds::xtypes::detail::binding_candidate::common_status(
    dds::xtypes::detail::Status::Malformed)==dds::xtypes::detail::binding_candidate::Status::BadParameter);
using namespace dds::xtypes::detail;
static void independent_values(){
    OperationBudget budget({100000,100000,64,1024*1024});
    const auto make=[&](NodeId scalar,BindingDataReference& out){
        TypeArenaBuilder b({{2,2},1000});b.reserve_node();b.reserve_node();
        b.define_node(scalar,PrimitiveSpec{Kind::Float128});
        b.define_node(1-scalar,StructSpec{"Independent",AggregateExt::Final,{},{{9,"amount",scalar}}});
        check(BindingDataReference::create(TypeRef(b.freeze(),1-scalar),{2,0,0,65536},budget,out)==Status::Ok);
    };
    BindingDataReference a,b;
    make(0,a);make(1,b);
    bool equal=false;
    check(a.equals(b,equal,budget)==Status::Ok && equal);
    Binary128 one{};one.bits[0]=0x3f;one.bits[1]=0xff;
    check(binding_write(a,9,one,budget)==Status::Ok);
    Binary128 copy{};
    check(binding_read(a,9,copy,budget)==Status::Ok && copy.bits==one.bits);
    check(a.equals(b,equal,budget)==Status::Ok && !equal);
    using Host=std::numeric_limits<long double>;
    if constexpr(Host::is_iec559 && Host::radix==2 && Host::digits<=113){
        long double sample=5;
        check(binding_read(a,9,sample,budget)==Status::Ok && sample==1.0L);
        check(binding_write(a,9,-1.5L,budget)==Status::Ok);
        auto expected=one;expected.bits[0]=0xbf;expected.bits[2]=0x80;
        check(binding_read(a,9,copy,budget)==Status::Ok && copy.bits==expected.bits);
        if constexpr(Host::digits<113){
            auto narrow=one;narrow.bits[15]=1;
            check(binding_write(a,9,narrow,budget)==Status::Ok);
            sample=7;
            check(binding_read(a,9,sample,budget)==Status::Unsupported && sample==7);
        }
        std::vector<Binary128> raw;
        const std::vector<long double> input{0.0L,-0.0L,1.5L,Host::infinity()};
        check(exact_float128_values(input,raw,budget)==Status::Ok && raw.size()==4 &&
              raw[1].bits[0]==0x80 && raw[3].bits[1]==0xff);
        std::vector<long double> decoded;
        check(exact_float128_values(raw,decoded,budget)==Status::Ok && decoded==input);
        raw.back().bits[15]=1;
        check(exact_float128_values(raw,decoded,budget)==Status::Unsupported && decoded==input);
    }
    OperationBudget denied({1,1,1,0});
    check(a.equals(b,equal,denied)==Status::BudgetExceeded && !equal);
    check(a.clear(ClearMode::Value,9,budget)==Status::Ok);
    check(a.equals(b,equal,budget)==Status::Ok && equal);
}

static void map_bits_union(){
    OperationBudget budget({100000,100000,64,1024*1024});
    TypeArenaBuilder b({{6,8},1000});for(unsigned i=0;i<6;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,MapSpec{0,0,4});
    b.define_node(2,BitsetSpec{"Bits",16,{{"part",6,5,Kind::UInt16}}});
    b.define_node(3,BitmaskSpec{"Mask",8,Extensibility::Final,{{"ready",3}}});
    UnionSpec u{"Choice",AggregateExt::Final,0,{{1,"number",0,{{std::int64_t{1}}}}}};
    u.id_policy=UnionIdPolicy::ReserveZero;b.define_node(4,std::move(u));
    b.define_node(5,UnionSpec{"Separate",AggregateExt::Final,0,{{0,"zero",0,{{std::int64_t{2}}}}}});
    const auto arena=b.freeze();
    const DataAccessLimits quota{4,0,0,65536};
    BindingDataReference map,bits,mask,choice;
    check(BindingDataReference::create(TypeRef(arena,1),quota,budget,map)==Status::Ok);
    check(map.insert_map({Kind::Int32,std::int64_t{7}},{Kind::Int32,std::int64_t{12}},budget)==Status::Ok);
    MemberId id=0;
    check(map.member_by_name("7",id,budget)==Status::Ok && id==0u);
    std::int32_t number=0;
    check(binding_read(map,id,number,budget)==Status::Ok && number==12);
    check(map.clear(ClearMode::Value,id,budget)==Status::Ok);
    std::size_t count=1;
    check(map.item_count(count,budget)==Status::Ok && count==0);
    BindingDataReference pending;
    check(BindingDataReference::create(TypeRef(arena,1),{4,1,0,65536},budget,pending)==Status::Ok);
    MemberId ticket=0;
    check(pending.member_by_name("9",ticket,budget)==Status::Ok && ticket!=BindingDataReference::self_id);
    check(pending.member_by_name("9",id,budget)==Status::Ok && id==ticket);
    check(pending.member_by_name("10",id,budget)==Status::LimitExceeded && id==ticket);
    check(pending.item_count(count,budget)==Status::Ok && count==0);
    check(binding_write(pending,ticket,std::int32_t{25},budget)==Status::Ok);
    check(binding_write(pending,ticket,std::int32_t{26},budget)==Status::Precondition);
    check(pending.member_by_name("9",id,budget)==Status::Ok && id!=ticket);
    check(binding_read(pending,id,number,budget)==Status::Ok && number==25);
    const auto removed=id;
    check(pending.insert_map({Kind::Int32,std::int64_t{4}},{Kind::Int32,std::int64_t{41}},budget)==Status::Ok);
    MemberId kept=0;
    check(pending.member_by_index(1,kept,budget)==Status::Ok && kept!=removed);
    check(pending.clear(ClearMode::Value,removed,budget)==Status::Ok);
    check(pending.member_by_index(0,id,budget)==Status::Ok && id==kept);
    BindingDataReference::ElementDescriptor info{};
    check(pending.describe_element(kept,info,budget)==Status::Ok && info.index==0 &&
          info.type.same_snapshot(TypeRef(arena,0)));
    check(pending.describe_element(removed,info,budget)==Status::NotFound && info.index==0);
    check(binding_write(pending,removed,std::int32_t{1},budget)==Status::NotFound);
    check(binding_read(pending,kept,number,budget)==Status::Ok && number==41);
    check(BindingDataReference::create(TypeRef(arena,2),quota,budget,bits)==Status::Ok);
    check(bits.member_by_name("part",id,budget)==Status::Ok && id==6u);
    check(bits.describe_element(id,info,budget)==Status::Ok && info.index==6 &&
          binding_kind(info.type.spec())==Kind::UInt16);
    check(binding_write(bits,id,std::uint16_t{19},budget)==Status::Ok);
    std::uint16_t part=0;
    check(binding_read(bits,id,part,budget)==Status::Ok && part==19);
    check(bits.clear(ClearMode::Value,id,budget)==Status::Ok);
    check(binding_read(bits,id,part,budget)==Status::Ok && part==0);
    check(BindingDataReference::create(TypeRef(arena,3),quota,budget,mask)==Status::Ok);
    check(mask.member_by_name("ready",id,budget)==Status::Ok && id==3u);
    check(mask.describe_element(id,info,budget)==Status::Ok && info.index==3 &&
          binding_kind(info.type.spec())==Kind::Boolean);
    check(binding_write(mask,id,true,budget)==Status::Ok);
    check(mask.item_count(count,budget)==Status::Ok && count==1);
    check(mask.clear(ClearMode::Value,id,budget)==Status::Ok);
    check(mask.item_count(count,budget)==Status::Ok && count==0);
    check(BindingDataReference::create(TypeRef(arena,4),quota,budget,choice)==Status::Ok);
    check(choice.member_by_name("discriminator",id,budget)==Status::Ok && id==0u);
    std::optional<MemberView> descriptor;
    check(choice.describe(0,descriptor,budget)==Status::Ok && descriptor && descriptor->get_id()==0u);
    check(choice.describe(1,descriptor,budget)==Status::Ok && descriptor && descriptor->get_id()==1u);
    check(binding_write(choice,1,std::int16_t{19},budget)==Status::Ok);
    check(binding_read(choice,0,number,budget)==Status::Ok && number==1);
    double wider=0;
    check(binding_read(choice,1,wider,budget)==Status::Ok && wider==19.0);
    float narrow=3;
    check(binding_read(choice,1,narrow,budget)==Status::InvalidArgument && narrow==3);
    check(binding_write(choice,id,std::int32_t{1},budget)==Status::Ok);
    check(choice.member_by_index(1,id,budget)==Status::Ok && id==1u);
    check(binding_write(choice,id,std::int32_t{42},budget)==Status::Ok);
    check(binding_read(choice,id,number,budget)==Status::Ok && number==42);
    BindingDataReference separate;
    check(BindingDataReference::create(TypeRef(arena,5),quota,budget,separate)==Status::Ok);
    check(separate.member_by_name("discriminator",id,budget)==Status::Ok &&
          id==BindingDataReference::separate_discriminator_id);
    MemberId index=0;
    check(separate.member_by_index(0,index,budget)==Status::Ok && index==id);
    check(separate.describe(id,descriptor,budget)==Status::Ok && descriptor && !descriptor->get_id());
    check(binding_write(separate,id,std::int32_t{2},budget)==Status::Ok);
    check(binding_write(separate,0,std::int32_t{17},budget)==Status::Ok);
    check(binding_read(separate,id,number,budget)==Status::Ok && number==2);
    check(binding_read(separate,0,number,budget)==Status::Ok && number==17);
}

int main(){
    map_bits_union();
    {
        OperationBudget work({200000,200000,64,1024*1024});
        TypeArenaBuilder builder({{60,61},10000});
        for(unsigned i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Child",AggregateExt::Final,{},{{7,"n",0}}});
        builder.define_node(2,MapSpec{0,1,2});
        builder.define_node(3,SequenceSpec{1,2});
        builder.define_node(4,UnionSpec{"Choice",AggregateExt::Mutable,0,{
            {1,"number",0,{{std::int64_t{0}}}},{2,"child",1,{{std::int64_t{4}}}}}});
        const auto arena=builder.freeze();
        const DataAccessLimits limits{16,4,4,262144};
        BindingDataReference src,wrong;
        check(BindingDataReference::create(TypeRef(arena,1),limits,work,src)==Status::Ok);
        check(BindingDataReference::create(TypeRef(arena,3),limits,work,wrong)==Status::Ok);
        // Exact primitive writes with a nonzero first ID must charge the
        // same lookup, selector and value costs as the general binding.
        OperationBudget short_write({4,3,1,3});
        check(binding_write(src,7,std::int32_t{42},short_write)==Status::BudgetExceeded);
        std::int32_t prior=-1;
        check(binding_read(src,7,prior,work)==Status::Ok && prior==0);
        OperationBudget exact_write({4,3,1,4});
        check(binding_write(src,7,std::int32_t{65},exact_write)==Status::Ok);
        check(!exact_write.remaining().steps && !exact_write.remaining().items &&
              !exact_write.remaining().bytes);
        check(binding_write(src,6,std::int32_t{54},work)==Status::NotFound);
        check(binding_read(src,7,prior,work)==Status::Ok && prior==65);
        for(NodeId type:{2u,3u,4u}){
            BindingDataReference dst,result;
            check(BindingDataReference::create(TypeRef(arena,type),limits,work,dst)==Status::Ok);
            MemberId id=type==4?2u:0u;
            if(type==2)check(dst.member_by_name("42",id,work)==Status::Ok);
            check(dst.write_complex_copy(id,wrong,work)==Status::InvalidArgument);
            std::size_t count=0;
            if(type!=4)check(dst.item_count(count,work)==Status::Ok && !count);
            else {
                std::int32_t old=1;
                check(binding_read(dst,1,old,work)==Status::Ok && old==0);
            }
            check(dst.write_complex_copy(id,src,work)==Status::Ok);
            if(type==2)check(dst.member_by_name("42",id,work)==Status::Ok);
            check(dst.read_complex_copy(id,work,result)==Status::Ok);
            std::int32_t n=0;
            check(binding_read(result,7,n,work)==Status::Ok && n==65);
        }
    }
    {
        OperationBudget work({10000,10000,64,65536});
        TypeArenaBuilder text({{8,9},1000});
        text.reserve_node();text.define_node(0,StringSpec{Kind::String8,16});
        BindingDataReference ref;
        check(BindingDataReference::create(TypeRef(text.freeze(),0),{1,0,0,65536},work,ref)==Status::Ok);
        const auto self=BindingDataReference::self_id;
        check(binding_write(ref,self,std::string("a\xc3\xa9"),work)==Status::Ok);
        std::size_t units=0;MemberId index=99;char c=0;
        check(ref.item_count(units,work)==Status::Ok && units==3);
        check(ref.member_by_index(0,index,work)==Status::Ok && index==0);
        BindingDataReference::ElementDescriptor unit{};
        check(ref.describe_element(index,unit,work)==Status::Ok && unit.index==0 &&
              binding_kind(unit.type.spec())==Kind::Char8);
        check(ref.describe_element(3,unit,work)==Status::NotFound && unit.index==0);
        check(binding_read(ref,index,c,work)==Status::Ok && c=='a');
        check(binding_write(ref,index,'b',work)==Status::Ok);
        check(ref.clear(ClearMode::Value,1,work)==Status::InvalidArgument);
        std::string output;
        check(binding_read(ref,self,output,work)==Status::Ok && output=="b\xc3\xa9");
        check(ref.clear(ClearMode::Value,0,work)==Status::Ok);
        check(ref.item_count(units,work)==Status::Ok && units==2);
        check(ref.member_by_index(2,index,work)==Status::Ok && index==2);
        check(binding_write(ref,index,'z',work)==Status::Ok);
        check(binding_read(ref,index,c,work)==Status::Ok && c=='z');
    }
    independent_values();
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
    MemberId id=0;check(root.member_by_name("id",id,budget)==Status::Ok && id==9u);
    {
        FailAllocation fail(0);
        check(binding_write(root,id,std::int32_t{17},budget)==Status::Ok);
    }
    auto shared=root;std::int32_t out=0;
    {
        FailAllocation fail(0);
        check(binding_read(shared,id,out,budget)==Status::Ok && out==17);
    }
    OperationBudget no_depth({100,100,0,1024});
    check(binding_write(root,id,std::int32_t{18},no_depth)==Status::BudgetExceeded);
    check(binding_read(root,id,out,budget)==Status::Ok && out==17);
    check(binding_read(root,8,out,budget)==Status::NotFound && out==17);
    // Exercise the same promotion and commit path on an inherited member.
    check(binding_write(root,id,std::int16_t{23},budget)==Status::Ok);
    check(binding_read(root,id,out,budget)==Status::Ok && out==23);
    check(binding_write(root,99,std::int32_t{7},budget)==Status::NotFound);
    check(binding_write(root,id,std::string("invalid"),budget)==Status::InvalidArgument);
    check(binding_read(root,id,out,budget)==Status::Ok && out==23);
    check(binding_write(root,id,std::int32_t{17},budget)==Status::Ok);
    out=17;
    auto moved=std::move(shared);check(!shared);
    check(binding_read(shared,9,out,budget)==Status::Precondition && out==17);
    check(binding_read(moved,9,out,budget)==Status::Ok && out==17);
    std::optional<MemberView> member;
    check(root.describe(9,member,budget)==Status::Ok && member && member->declaring_type().node()==2);
    check(member->get_name()=="id" && member->get_id()==9u);
    check(root.describe(8,member,budget)==Status::Ok && member && member->get_id()==8u);
    check(root.describe(999,member,budget)==Status::NotFound && member->get_id()==8u);
    check(root.member_by_index(1,id,budget)==Status::Ok && id==7u);
    check(root.member_by_index(2,id,budget)==Status::NotFound && id==7u);
    check(root.member_by_name("optional",id,budget)==Status::Ok && id==8u);
    check(root.member_by_name("missing",id,budget)==Status::NotFound && id==8u);
    OperationBudget no_name_work({0,0,64,0});
    check(root.member_by_name("id",id,no_name_work)==Status::BudgetExceeded && id==8u);
    static_assert(binary_lookup_steps(0)==1 && binary_lookup_steps(1)==2 &&
        binary_lookup_steps(64)==8,"shared lookup work upper bound");
    // 소유 경로는 byte budget 및 allocation 실패 시 기존 root를 변경하지 않는다.
    BindingDataReference loan;
    OperationBudget no_selector_bytes({100,100,64,0});
    check(root.loan(7,LoanMode::ReadWrite,loan,no_selector_bytes)==Status::BudgetExceeded && !loan);
    check(root.loan(BindingDataReference::self_id,LoanMode::ReadWrite,loan,budget)==Status::InvalidArgument && !loan);
    {
        FailAllocation fail(0);
        check(root.loan(7,LoanMode::ReadWrite,loan,budget)==Status::NoMemory && !loan);
    }
    check(root.loan(7,LoanMode::ReadWrite,loan,budget)==Status::Ok);
    check(loan.resize(2,budget)==Status::Ok);
    {
        FailAllocation fail(0);
        check(binding_write(loan,1,std::int32_t{42},budget)==Status::Ok);
        check(binding_read(loan,1,out,budget)==Status::Ok && out==42);
    }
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
    check(binding_write(loan,0,std::int32_t{99},budget)==Status::Precondition);
    check(binding_read(loan,0,out,budget)==Status::Ok && out==11);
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
    // typed vector는 variant 목록 없이 동일 저장소의 root 및 loan에 접근한다.
    std::vector<std::int32_t> typed{4,5,6},typed_out{99};
    check(root.write_typed_values(7,typed,budget)==Status::Ok);
    check(root.read_typed_values(7,typed_out,budget)==Status::Ok && typed_out==typed);
    std::vector<std::uint32_t> wrong{99};
    check(root.read_typed_values(7,wrong,budget)==Status::InvalidArgument && wrong[0]==99);
    check(root.write_typed_values(7,std::vector<std::uint32_t>{},budget)==Status::InvalidArgument);
    OperationBudget no_work({0,0,64,0});
    check(root.read_typed_values(7,typed_out,no_work)==Status::BudgetExceeded && typed_out==typed);
    check(root.loan(7,LoanMode::ReadOnly,loan,budget)==Status::Ok);
    check(loan.read_typed_values(BindingDataReference::self_id,typed_out,budget)==Status::Ok);
    check(loan.write_typed_values(BindingDataReference::self_id,typed,budget)==Status::Precondition);
    BindingDataReference loan_snapshot;
    check(loan.clone(budget,loan_snapshot)==Status::Ok);
    bool same_loan=false;
    check(loan.equals(loan_snapshot,same_loan,budget)==Status::Ok && same_loan);
    const std::vector<std::int32_t> changed_copy{12};
    check(loan_snapshot.write_typed_values(BindingDataReference::self_id,changed_copy,budget)==Status::Ok);
    check(loan.equals(loan_snapshot,same_loan,budget)==Status::Ok && !same_loan);
    check(loan.read_typed_values(BindingDataReference::self_id,typed_out,budget)==Status::Ok && typed_out==typed);
    const auto returned_alias=loan;
    check(root.return_loan(loan)==Status::Ok);
    check(returned_alias.clone(budget,loan_snapshot)==Status::Precondition);
    // Nil and expired references are both invalid ownership contexts,
    // not an unsupported operation. Failure must not replace the output.
    BindingDataReference nil;
    check(nil.clone(budget,loan_snapshot)==Status::Precondition);
    check(returned_alias.read_typed_values(BindingDataReference::self_id,typed_out,budget)==Status::Precondition && typed_out==typed);
    check(loan_snapshot.read_typed_values(BindingDataReference::self_id,typed_out,budget)==Status::Ok && typed_out==changed_copy);
    check(root.loan(7,LoanMode::ReadWrite,loan,budget)==Status::Ok);
    check(loan.write_typed_values(BindingDataReference::self_id,std::vector<std::int32_t>{7},budget)==Status::Ok);
    check(root.return_loan(loan)==Status::Ok);
    check(root.read_typed_values(7,typed_out,budget)==Status::Ok && typed_out==std::vector<std::int32_t>{7});
    BindingDataReference copy;check(root.clone(budget,copy)==Status::Ok);
    check(copy.write_typed_values(7,std::vector<std::int32_t>{88},budget)==Status::Ok);
    check(root.loan(7,LoanMode::ReadOnly,loan,budget)==Status::Ok);
    check(copy.write_complex_copy(7,loan,budget)==Status::Ok);
    check(copy.read_typed_values(7,typed_out,budget)==Status::Ok && typed_out==std::vector<std::int32_t>{7});
    check(loan.write_typed_values(BindingDataReference::self_id,typed,budget)==Status::Precondition);
    const auto expired_source=loan;
    check(root.return_loan(loan)==Status::Ok);
    check(copy.write_complex_copy(7,expired_source,budget)==Status::Precondition);
    check(copy.read_typed_values(7,typed_out,budget)==Status::Ok && typed_out==std::vector<std::int32_t>{7});
    check(binding_write(copy,9,std::int32_t{99},budget)==Status::Ok);
    check(binding_read(root,9,out,budget)==Status::Ok && out==17);
    // 문자열 vector projection은 중간 ValueInput 목록 없이 동일 owner를 사용한다.
    TypeArenaBuilder strings({{3,4},1000});
    for(unsigned i=0;i<3;++i) strings.reserve_node();
    strings.define_node(0,StringSpec{Kind::String8,32});
    strings.define_node(1,SequenceSpec{0,4});
    strings.define_node(2,StructSpec{"TextRoot",AggregateExt::Final,{},{{1,"values",1}}});
    const auto sa=strings.freeze();
    BindingDataReference sr,sl;
    check(BindingDataReference::create(TypeRef(sa,2),{2,0,2,1024*1024},budget,sr)==Status::Ok);
    std::vector<std::string> input_text{"hello","world"},output_text;
    check(sr.write_typed_values(1,input_text,budget)==Status::Ok);
    check(sr.read_typed_values(1,output_text,budget)==Status::Ok && output_text==input_text);
    check(sr.loan(1,LoanMode::ReadOnly,sl,budget)==Status::Ok);
    check(sl.read_typed_values(BindingDataReference::self_id,output_text,budget)==Status::Ok);
    check(sl.write_typed_values(BindingDataReference::self_id,input_text,budget)==Status::Precondition);
    check(sr.return_loan(sl)==Status::Ok);
    check(sr.write_typed_values(1,std::vector<std::string>{std::string(33,'x')},budget)==Status::LimitExceeded);
    check(sr.read_typed_values(1,output_text,budget)==Status::Ok && output_text==input_text);
}
