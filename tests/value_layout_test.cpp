// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "test_check.hpp"
#include <dds/xtypes/detail/ValueLayout.hpp>
#include <dds/xtypes/detail/NativeSchema.hpp>
#include <dds/xtypes/detail/SerializationIR.hpp>
#include <dds/xtypes/detail/WireAssignability.hpp>
#include <dds/xtypes/detail/NativeConversionPlan.hpp>
#include <cstdlib>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() { return OperationBudget({100000,100000,64,1024*1024}); }
template<class T,class=void> struct can_borrow_temporary : std::false_type {};
template<class T> struct can_borrow_temporary<T,std::void_t<decltype(std::declval<T&&>().nodes())>>
    : std::true_type {};
}

int main() {
    // Base chains and distinct child nodes share one temporary resource.
    // Keep every declaration valid after both local and overflow storage die.
    {
        constexpr unsigned count=24;
        TypeArenaBuilder builder({{2*count,2*count},1000000});
        for(unsigned i=0;i<2*count;++i)builder.reserve_node();
        for(unsigned i=0;i<count;++i){
            builder.define_node(i,PrimitiveSpec{Kind::Int32});
            StructSpec level{"Level"+std::to_string(i),AggregateExt::Mutable,{},{}};
            if(i)level.base=count+i-1;
            level.members.push_back({i,"field"+std::to_string(i),(7*i)%count});
            builder.define_node(count+i,std::move(level));
        }
        const TypeRef root(builder.freeze(),2*count-1);
        auto work=enough();
        ValueLayout layout;
        check(ValueLayout::compile(root,work,layout)==Status::Ok);
        const auto remaining=work.remaining();
        const auto identity=layout.identity();
        const auto bytes=enough().remaining().bytes-remaining.bytes;
        OperationBudget short_by_one({100000,100000,64,bytes-1});
        check(ValueLayout::compile(root,short_by_one,layout)==Status::BudgetExceeded);
        check(layout.identity()==identity && layout.nodes()->size()==count+1);
        for(unsigned i=0;i<count;++i){
            LayoutAddress address{};
            check(layout.resolve_declared(i,address)==Status::Ok && address.slot==i);
            const auto child=layout.nodes()->at(address.node).slots.at(i).child;
            check(layout.model_type_at(child).node()==(7*i)%count);
            LayoutMemberDeclaration field;
            check(layout.structure_member_declaration(address,work,field)==Status::Ok);
            check(field.owner.node()==count+i && field.index==0);
        }
    }
    // 등록 순서와 번호 순서가 다른 그래프에서 연속 참조와 기존 노드의
    // 재참조를 혼합한다. 동일 kind라도 원래 노드가 다르면 합치지 않는다.
    for (unsigned n : {1u,4u,32u}) {
        TypeArenaBuilder b({{n+1,3*n},100000});
        for(unsigned i=0;i<=n;++i)b.reserve_node();
        StructSpec group{"Group",AggregateExt::Final,{},{}};
        for(unsigned i=0;i<n;++i){
            b.define_node(i,PrimitiveSpec{Kind::Int32});
            const auto next=n-1-i;
            group.members.push_back({3*i,"x"+std::to_string(i),next,true,false,true});
            group.members.push_back({1+3*i,"y"+std::to_string(i),next,false,true,false});
            group.members.push_back({2+3*i,"z"+std::to_string(i),n-1});
        }
        b.define_node(n,std::move(group));
        const TypeRef type(b.freeze(),n);
        auto first=enough();
        auto second=enough();
        ValueLayout original,other;
        check(ValueLayout::compile(type,first,original)==Status::Ok);
        check(ValueLayout::compile(type,second,other)==Status::Ok);
        check(original.identity()!=other.identity() && original.nodes()->size()==n+1);
        const auto remaining=first.remaining();
        check(remaining.bytes==second.remaining().bytes);
        auto exact=enough().remaining();
        exact.bytes-=remaining.bytes;
        const auto old=original.identity();
        OperationBudget short_by_one({exact.steps,exact.items,exact.depth,exact.bytes-1});
        check(ValueLayout::compile(type,short_by_one,original)==Status::BudgetExceeded);
        check(original.identity()==old);
        for(unsigned i=0;i<3*n;++i){
            LayoutAddress address{};
            check(original.resolve_declared(i,address)==Status::Ok && address.slot==i);
            const auto& slot=original.nodes()->at(address.node).slots.at(i);
            check(slot.child==(i%3==2 ? 1u : 1u+i/3));
            check(slot.member==i && slot.declaration_index==i);
            check(slot.key==(i%3==0) && slot.optional==(i%3==1));
            LayoutMemberDeclaration declaration;
            check(original.structure_member_declaration(address,first,declaration)==Status::Ok);
            check(declaration.owner.same_snapshot(type) && declaration.index==i);
            check(other.structure_member_declaration(address,second,declaration)==Status::InvalidArgument);
        }
        OperationBudget tight(exact);
        check(ValueLayout::compile(type,tight,original)==Status::Ok && tight.remaining().bytes==0);
    }
    {
        TypeArenaBuilder builder_for_order({{1,8},2000});
        builder_for_order.reserve_node();
        builder_for_order.define_node(0,EnumSpec{"Unsorted",16,Extensibility::Final,{{"B",2},{"A",1}}});
        const TypeRef root_for_order(builder_for_order.freeze(),0);
        auto work_for_order=enough();
        WireSchema ordered;
        check(NativeSchema::from_type(root_for_order,work_for_order,ordered)==Status::Ok);
        const auto& entries=(*ordered.nodes())[ordered.root()].enumerated;
        check(entries.size()==2 && entries[0].value==1 && entries[1].value==2);
    }
    static_assert(!can_borrow_temporary<ValueLayout>::value);
    static_assert(!can_borrow_temporary<WireSchema>::value);
    // IR의 full-sample schema 경로는 DAT layout 없이도 동작하며 unknown
    // bound와 재귀 edge를 원본 snapshot에 그대로 보존한다.
    {
        auto work=enough();
        std::vector<WireSchemaNode> nodes(3);
        nodes[0].kind=Kind::Alias;nodes[0].related=1;
        nodes[1].kind=Kind::Sequence;nodes[1].element=2;
        nodes[2].kind=Kind::Sequence;nodes[2].element=1;nodes[2].bound=0;
        WireSchema schema;
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        SerializationIR ir;
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        check(!ir.layout() && ir.schema().same_snapshot(schema));
        check(ir.root()==1 && ir.entry_count()==3 && !ir.entry(3));
        check(ir.entry(0)->op==SerializationIR::Op::Alias && ir.entry(0)->resolved==1);
        check(ir.entry(1)->op==SerializationIR::Op::Sequence && ir.entry(1)->resolved==1);
        const auto saved=ir;
        schema=WireSchema{};
        nodes.clear();
        const auto retained=ir.schema();
        check(!(*retained.nodes())[1].bound && (*retained.nodes())[2].bound==0u &&
            (*retained.nodes())[2].element==1u);
        OperationBudget denied({0,0,0,0});
        check(SerializationIR::lower_full_sample(retained,denied,ir)==Status::BudgetExceeded &&
            ir.same_snapshot(saved));
        check(SerializationIR::lower_full_sample({},work,ir)==Status::InvalidArgument &&
            ir.same_snapshot(saved));
    }
    // 같은 native graph를 투영한 schema와 기존 layout 경로는 node index,
    // opcode 및 alias 해소 결과가 일치하되 source 권한은 서로 섞지 않는다.
    {
        auto work=enough();
        TypeArenaBuilder b({{3,2},1000});
        for(unsigned i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,SequenceSpec{0,8});
        b.define_node(2,AliasSpec{"SeqAlias",1});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),2),work,layout)==Status::Ok);
        const auto original=layout.root();
        auto index=original;
        OperationBudget denied({0,0,0,0});
        check(layout.resolve_alias(index,denied)==Status::BudgetExceeded && index==original);
        check(ValueLayout{}.resolve_alias(index,work)==Status::Precondition && index==original);
        auto invalid=(std::numeric_limits<std::uint32_t>::max)();
        check(layout.resolve_alias(invalid,work)==Status::InvalidArgument &&
            invalid==(std::numeric_limits<std::uint32_t>::max)());
        check(layout.resolve_alias(index,work)==Status::Ok && index!=original &&
            (*layout.nodes())[index].kind==Kind::Sequence);
        const auto resolved=index;
        check(layout.resolve_alias(index,denied)==Status::Ok && index==resolved);
        WireSchema schema;
        check(NativeSchema::from_layout(layout,work,schema)==Status::Ok);
        SerializationIR native,wire;
        check(SerializationIR::lower_native(layout,work,native)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,wire)==Status::Ok);
        check(native.layout().identity()==layout.identity() && !native.schema() &&
            !wire.layout() && wire.schema().same_snapshot(schema));
        check(native.root()==wire.root() && native.entry_count()==wire.entry_count());
        for(std::uint32_t i=0;i<native.entry_count();++i){
            const auto n=native.entry(i),w=wire.entry(i);
            check(n && w && n->op==w->op && n->resolved==w->resolved);
        }
    }
    {
        TypeArenaBuilder b({{3,2},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
        b.define_node(0,StringSpec{Kind::String8,8});
        b.define_node(1,SequenceSpec{0,0});
        b.define_node(2,AliasSpec{"WireRoot",1});
        auto arena=b.freeze();
        auto budget=enough();
        WireSchema schema;
        check(NativeSchema::from_type(TypeRef(arena,2),budget,schema)==Status::Ok);
        const auto& nodes=*schema.nodes();
        const auto& seq=nodes[*nodes[schema.root()].related];
        check(seq.kind==Kind::Sequence && seq.bound && *seq.bound==0u && seq.element_flags.external==false &&
            nodes[*seq.element].bound==8u);
        const auto saved=schema;
        auto incorrect=nodes;
        incorrect[schema.root()].related=schema.root();
        check(WireSchema::validate_graph(incorrect,schema.root(),budget,schema)==Status::Malformed &&
            schema.same_snapshot(saved));
    }
    // 직렬화 대상 순번은 native 선언 순번과 다르다. 상속/local-only gap을 보존하고
    // schema IR 자체는 native LayoutAddress를 발행하지 않는다.
    {
        auto work=enough();
        TypeArenaBuilder b({{3,8},1000});
        for(NodeId i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        StructMember local_only{2,"local_only",0};local_only.non_serialized=true;
        b.define_node(1,StructSpec{"Base",AggregateExt::Final,{},{{7,"base",0},local_only}});
        b.define_node(2,StructSpec{"Derived",AggregateExt::Final,1,{{4,"local",0}}});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),2),work,layout)==Status::Ok);
        WireSchema schema;
        check(NativeSchema::from_layout(layout,work,schema)==Status::Ok);
        const auto& members=(*schema.nodes())[schema.root()].members;
        check(members.size()==2 && members[0].id==7u && members[0].source_declaration_index==0u &&
            members[1].id==4u && members[1].source_declaration_index==2u);
        LayoutAddress address{};
        check(layout.resolve_declared(4,address)==Status::Ok && address.slot==2);
        const auto& slot=(*layout.nodes())[address.node].slots[address.slot];
        check(slot.declaration_index==*members[1].source_declaration_index && slot.child==members[1].child);
        SerializationIR ir;
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok && !ir.layout());
        const auto retained=ir.schema();
        check((*retained.nodes())[retained.root()].members[1].source_declaration_index==2u);
    }
    // Native union의 action/ID policy와 signed label은 독립 선언 정보다.
    {
        auto work=enough();
        TypeArenaBuilder b({{2,2},1000});
        for(NodeId i=0;i<2;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        UnionSpec choice{"Choice",AggregateExt::Mutable,0,{{8,"pick",0,{{std::int64_t{-2}}}}}};
        choice.id_policy=UnionIdPolicy::ReserveZero;
        choice.discriminator_try_construct=TryConstruct::UseDefault;
        b.define_node(1,choice);
        WireSchema schema;
        check(NativeSchema::from_type(TypeRef(b.freeze(),1),work,schema)==Status::Ok);
        const auto& node=(*schema.nodes())[schema.root()];
        check(node.union_id_policy==UnionIdPolicy::ReserveZero &&
            node.discriminator_try_construct==TryConstruct::UseDefault && node.members.size()==1 &&
            node.members[0].source_declaration_index==0u &&
            node.members[0].labels==std::vector<std::uint64_t>{static_cast<std::uint64_t>(-2)});
    }
    // base의 상속 slot과 derived local slot은 서로 다른 실제 선언 owner/index를 유지한다.
    {
        TypeArenaBuilder b({{3,8},1000});
        for(NodeId i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"Base",AggregateExt::Final,{},{{7,"base",0}}});
        b.define_node(2,StructSpec{"Derived",AggregateExt::Final,1,{{4,"local",0}}});
        const auto model=TypeRef(b.freeze(),2);
        auto budget=enough();
        ValueLayout layout,other;
        check(ValueLayout::compile(model,budget,layout)==Status::Ok);
        check(ValueLayout::compile(model,budget,other)==Status::Ok);
        LayoutAddress base{},local{},foreign{};
        check(layout.resolve_declared(7,base)==Status::Ok && layout.resolve_declared(4,local)==Status::Ok);
        check(other.resolve_declared(7,foreign)==Status::Ok);
        LayoutMemberDeclaration declaration;
        check(layout.structure_member_declaration(base,budget,declaration)==Status::Ok &&
            declaration.owner.same_snapshot(model.related(1)) && declaration.index==0);
        check(layout.structure_member_declaration(local,budget,declaration)==Status::Ok &&
            declaration.owner.same_snapshot(model) && declaration.index==0);
        check(layout.structure_member_declaration(foreign,budget,declaration)==Status::InvalidArgument &&
            declaration.owner.same_snapshot(model));
    }
    // 같은 MemberId가 다른 구조체에 있을 때 지정한 child alias의 선언만 해소한다.
    {
        TypeArenaBuilder b({{4,8},1000});
        for(NodeId i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"Child",AggregateExt::Final,{},{{7,"count",0}}});
        b.define_node(2,AliasSpec{"ChildAlias",1});
        b.define_node(3,StructSpec{"Root",AggregateExt::Final,{},{{7,"child",2}}});
        const auto model=TypeRef(b.freeze(),3);
        auto budget=enough();
        ValueLayout layout;
        check(ValueLayout::compile(model,budget,layout)==Status::Ok);
        LayoutAddress root{},child{};
        check(layout.resolve_structure_member(layout.root(),7,budget,root)==Status::Ok);
        const auto child_alias=(*layout.nodes())[root.node].slots[root.slot].child;
        check(layout.resolve_structure_member(child_alias,7,budget,child)==Status::Ok && root.node!=child.node);
        LayoutMemberDeclaration declaration;
        check(layout.structure_member_declaration(child,budget,declaration)==Status::Ok &&
            declaration.owner.same_snapshot(model.related(1)) && declaration.index==0);
        const auto old=child;
        auto denied=OperationBudget({0,0,0,0});
        check(layout.resolve_structure_member(child_alias,7,denied,child)==Status::BudgetExceeded &&
            child.layout_id==old.layout_id && child.node==old.node && child.slot==old.slot);
        check(layout.resolve_structure_member(child_alias,8,budget,child)==Status::NotFound && child.node==old.node);
    }
    // 중첩 대형 구조체: sparse 역순 ID, alias, 선언 순서 보존 및 로그 비교 예산.
    {
        TypeArenaBuilder b({{4,66},10000});
        for(NodeId i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        std::vector<StructMember> members;
        for(unsigned i=0;i<64;++i)
            members.push_back({static_cast<MemberId>(1000-3*i),"field"+std::to_string(i),0});
        b.define_node(1,StructSpec{"LargeChild",AggregateExt::Final,{},std::move(members)});
        b.define_node(2,AliasSpec{"LargeAlias",1});
        b.define_node(3,StructSpec{"Outer",AggregateExt::Final,{},{{7,"child",2}}});
        auto budget=enough();
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),3),budget,layout)==Status::Ok);
        LayoutAddress root{},child{};
        check(layout.resolve_declared(7,root)==Status::Ok);
        const auto alias=layout.nodes()->at(root.node).slots[root.slot].child;
        OperationBudget small({9,0,64,0});
        check(layout.resolve_structure_member(alias,811,small,child)==Status::Ok && child.slot==63);
        const auto saved=child;
        OperationBudget missing({9,0,64,0});
        check(layout.resolve_structure_member(alias,812,missing,child)==Status::NotFound &&
            child.node==saved.node && child.slot==saved.slot);
        OperationBudget denied({8,0,64,0});
        check(layout.resolve_structure_member(alias,1000,denied,child)==Status::BudgetExceeded &&
            child.node==saved.node && child.slot==saved.slot);
        check(layout.nodes()->at(saved.node).slots.front().member==1000u);
    }
    // 문자열 타입 호환성과 실제 값 bound 보장은 방향별로 별도 판단한다.
    {
        auto budget=enough();
        const auto schema=[&](Kind kind,std::optional<std::uint32_t> bound){
            WireSchemaNode n;n.kind=kind;n.bound=bound;
            WireSchema result;
            check(WireSchema::validate_graph({n},0,budget,result)==Status::Ok);
            return result;
        };
        auto narrow=schema(Kind::String8,8),unlimited=schema(Kind::String8,0);
        auto wide=schema(Kind::String16,8),unknown=schema(Kind::String8,{});
        WireAssignment outcome;
        check(WireAssignability::compare(narrow,unlimited,budget,outcome)==Status::Ok &&
            outcome.verdict==WireAssignmentVerdict::Assignable && outcome.all_source_string_lengths_fit==false);
        check(WireAssignability::compare(unlimited,narrow,budget,outcome)==Status::Ok &&
            outcome.verdict==WireAssignmentVerdict::Assignable && outcome.all_source_string_lengths_fit==true);
        check(WireAssignability::compare(narrow,unknown,budget,outcome)==Status::Ok &&
            outcome.verdict==WireAssignmentVerdict::Assignable && !outcome.all_source_string_lengths_fit);
        check(WireAssignability::compare(narrow,wide,budget,outcome)==Status::Ok &&
            outcome.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(schema(Kind::Int32,{}),schema(Kind::Int16,{}),budget,outcome)==Status::Ok &&
            outcome.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // 배열 차원, collection의 타입과 값 길이 및 map key의 strong rule을 분리한다.
    {
        auto budget=enough();
        const auto make=[&](Kind collection,Kind key,std::vector<std::uint32_t> dims,std::uint32_t bound){
            WireSchemaNode container;container.kind=collection;container.element=1;
            container.dimensions=std::move(dims);
            if(collection==Kind::Map)container.key=1;
            if(collection!=Kind::Array)container.bound=bound;
            WireSchemaNode child;child.kind=key;
            WireSchema schema;
            check(WireSchema::validate_graph({container,child},0,budget,schema)==Status::Ok);
            return schema;
        };
        WireAssignment verdict;
        auto a=make(Kind::Array,Kind::Int32,{2,3},0),b=make(Kind::Array,Kind::Int32,{3,2},0);
        check(WireAssignability::compare(a,b,budget,verdict)==Status::Ok &&
            verdict.verdict==WireAssignmentVerdict::NotAssignable);
        auto x=make(Kind::Sequence,Kind::Int32,{},2),y=make(Kind::Sequence,Kind::Int32,{},4);
        check(WireAssignability::compare(x,y,budget,verdict)==Status::Ok &&
            verdict.verdict==WireAssignmentVerdict::Assignable && verdict.all_source_collection_lengths_fit==false);
        auto m=make(Kind::Map,Kind::Int32,{},0),n=make(Kind::Map,Kind::Int16,{},0);
        check(WireAssignability::compare(m,n,budget,verdict)==Status::Ok &&
            verdict.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // FINAL은 선언 순서와 optional 여부가 일치해야 하며 writer key bound 보존은 별도다.
    {
        auto budget=enough();
        const auto make=[&](std::uint32_t limit,bool reverse){
            TypeArenaBuilder b({{3,2},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
            b.define_node(0,StringSpec{Kind::String8,limit});
            b.define_node(1,PrimitiveSpec{Kind::Boolean});
            std::vector<StructMember> fields{{4,"key",0,true,false,true},{1,"flag",1}};
            if(reverse)std::swap(fields[0],fields[1]);
            b.define_node(2,StructSpec{"Record",AggregateExt::Final,{},std::move(fields)});
            WireSchema schema;
            check(NativeSchema::from_type(TypeRef(b.freeze(),2),budget,schema)==Status::Ok);
            return schema;
        };
        const auto short_key=make(4,false),long_key=make(8,false),reordered=make(4,true);
        WireAssignment result;
        check(WireAssignability::compare(long_key,short_key,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(short_key,long_key,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(short_key,reordered,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // Table 19: APPENDABLE은 common prefix, 필수 MU, ID/name 및
    // primitive/string의 강한 호환성을 확인한다.
    {
        auto budget=enough();
        const auto make=[&](std::vector<StructMember> fields){
            TypeArenaBuilder b({{2,fields.size()},1000});b.reserve_node();b.reserve_node();
            b.define_node(0,PrimitiveSpec{Kind::Int32});
            b.define_node(1,StructSpec{"AppendRecord",AggregateExt::Appendable,{},std::move(fields)});
            WireSchema schema;
            check(NativeSchema::from_type(TypeRef(b.freeze(),1),budget,schema)==Status::Ok);
            return schema;
        };
        const auto old=make({{1,"x",0}}),extended=make({{1,"x",0},{2,"y",0}}),
            reordered=make({{2,"y",0},{1,"x",0}}),renamed=make({{1,"renamed",0}});
        StructMember required{2,"y",0};required.must_understand=true;
        const auto required_extension=make({{1,"x",0},required});
        WireAssignment result;
        check(WireAssignability::compare(old,extended,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(extended,old,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(old,reordered,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(old,renamed,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(old,required_extension,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(required_extension,old,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // MUTABLE의 declaration order는 호환성 조건이 아니다. ID/name
    // 관계와 필수 MU/key 존재는 APPENDABLE과 동일하게 적용된다.
    {
        auto budget=enough();
        const auto make=[&](std::vector<StructMember> fields){
            TypeArenaBuilder b({{2,fields.size()},1000});b.reserve_node();b.reserve_node();
            b.define_node(0,PrimitiveSpec{Kind::Int32});
            b.define_node(1,StructSpec{"MutableRecord",AggregateExt::Mutable,{},std::move(fields)});
            WireSchema schema;
            check(NativeSchema::from_type(TypeRef(b.freeze(),1),budget,schema)==Status::Ok);
            return schema;
        };
        const auto old=make({{1,"x",0},{2,"y",0}}),reordered=make({{2,"y",0},{1,"x",0}}),
            disjoint=make({{3,"z",0}}),collision=make({{3,"x",0},{2,"y",0}}),
            reduced=make({{2,"y",0}});
        StructMember required{1,"x",0};required.must_understand=true;
        const auto with_required=make({required,{2,"y",0}});
        WireAssignment result;
        check(WireAssignability::compare(old,reordered,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(old,reduced,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(reduced,old,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(old,disjoint,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(old,collision,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(with_required,reduced,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        OperationBudget exhausted({0,0,0,0});
        check(WireAssignability::compare(old,reordered,exhausted,result)==Status::BudgetExceeded &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // §7.2.4.2/3: nested APPENDABLE의 강한 호환성은 XCDR2일 때만
    // 증명하고 MUTABLE은 두 CDR에서 가능하다. FINAL은 별도 MINIMAL proof가 필요하다.
    {
        auto budget=enough();
        const auto make=[&](AggregateExt ext,bool extended){
            TypeArenaBuilder b({{3,3},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
            b.define_node(0,PrimitiveSpec{Kind::Int32});
            std::vector<StructMember> fields{{1,"x",0}};
            if(extended)fields.push_back({2,"y",0});
            b.define_node(1,StructSpec{"Nested",ext,{},std::move(fields)});
            b.define_node(2,StructSpec{"Outer",AggregateExt::Final,{},{{1,"inner",1}}});
            WireSchema schema;
            check(NativeSchema::from_type(TypeRef(b.freeze(),2),budget,schema)==Status::Ok);
            return schema;
        };
        const auto a=make(AggregateExt::Appendable,false),ae=make(AggregateExt::Appendable,true);
        const auto m=make(AggregateExt::Mutable,false),me=make(AggregateExt::Mutable,true);
        const auto f=make(AggregateExt::Final,false);
        WireAssignment result;
        check(WireAssignability::compare(a,ae,budget,result,RepresentationId::Xcdr2)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(a,ae,budget,result,RepresentationId::Xcdr1)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Indeterminate);
        check(WireAssignability::compare(a,ae,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Indeterminate);
        check(WireAssignability::compare(m,me,budget,result,RepresentationId::Xcdr1)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(f,f,budget,result,RepresentationId::Xcdr2)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Indeterminate);
    }
    // 동일한 FINAL union case layout를 증명하고 discriminator 종류 불일치를 거부한다.
    {
        auto budget=enough();
        const auto make=[&](Kind discriminator,std::int64_t label){
            TypeArenaBuilder b({{3,2},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
            b.define_node(0,PrimitiveSpec{discriminator});
            b.define_node(1,PrimitiveSpec{Kind::Int32});
            b.define_node(2,UnionSpec{"Choice",AggregateExt::Final,0,{{8,"pick",1,{{label}}}}});
            WireSchema schema;
            check(NativeSchema::from_type(TypeRef(b.freeze(),2),budget,schema)==Status::Ok);
            return schema;
        };
        const auto a=make(Kind::Int32,4),b=make(Kind::Int32,4),different=make(Kind::Int16,4),
            moved=make(Kind::Int32,7);
        WireAssignment result;
        check(WireAssignability::compare(a,b,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(a,different,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(a,moved,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // direct copy와 target owner의 string TryConstruct를 독립적으로 고정한다.
    {
        auto budget=enough();
        const auto layout=[&](std::uint32_t bound,TryConstruct policy){
            TypeArenaBuilder b({{2,1},1000});b.reserve_node();b.reserve_node();
            b.define_node(0,StringSpec{Kind::String8,bound});
            StructMember text{5,"text",0};text.try_construct=policy;
            b.define_node(1,StructSpec{"Sample",AggregateExt::Final,{}, {text}});
            ValueLayout result;
            check(ValueLayout::compile(TypeRef(b.freeze(),1),budget,result)==Status::Ok);
            return result;
        };
        const auto target=layout(4,TryConstruct::Trim),source=layout(8,TryConstruct::Discard);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(target,source,budget,plan)==Status::Ok);
        const auto& step=plan.steps()->front();
        check(step.member==5u && step.target_bound==4u && step.on_failure==TryConstruct::Trim &&
            step.action==NativeConversionPlan::Action::CheckStringLength &&
            step.target && step.target->layout_id==target.identity() &&
            step.source && step.source->layout_id==source.identity());
    }
    // 기존 Arena의 재귀 구조체, 상속, alias 및 컬렉션의 연결을 그대로 보존한다.
    TypeArenaBuilder builder({{12,24},10000});
    for (unsigned i=0;i<12;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,StructSpec{"Node",AggregateExt::Mutable,{},{
        {8,"id",0,true,false,true},{3,"children",2}}});
    builder.define_node(2,SequenceSpec{1,0});
    builder.define_node(3,StringSpec{Kind::String16,64});
    builder.define_node(4,StructSpec{"Derived",AggregateExt::Mutable,1,{
        {9,"text",3,false,true,false},{5,"table",6}}});
    builder.define_node(5,AliasSpec{"Root",4});
    builder.define_node(6,ArraySpec{7,{2,3}});
    builder.define_node(7,MapSpec{0,1,16});
    builder.define_node(8,EnumSpec{"E",16,Extensibility::Final,{{"A",0},{"B",1}}});
    builder.define_node(9,BitmaskSpec{"Flags",32,Extensibility::Final,{{"X",0}}});
    builder.define_node(10,BitsetSpec{"Bits",1,{{"flag",0,1,Kind::Boolean}}});
    builder.define_node(11,UnionSpec{"Choice",AggregateExt::Final,0,{
        {7,"first",8,{{std::int64_t{1}}}},{4,"second",9,{{},true}}}});
    const auto arena=builder.freeze();
    const TypeRef root_type(arena,5);
    ValueLayout layout;
    LayoutAddress address{99,98,97};
    check(!layout && layout.identity()==0 && !layout.nodes());
    check(layout.resolve_declared(8,address)==Status::Precondition && address.layout_id==99);
    auto budget=enough();
    check(ValueLayout::compile(root_type,budget,layout)==Status::Ok);
    check(layout && layout.identity()!=0 && layout.model_type().same_snapshot(root_type));
    const auto& nodes=*layout.nodes();
    const auto& alias=nodes.at(layout.root());
    check(alias.kind==Kind::Alias && alias.related.has_value());
    const auto root_index=*alias.related;
    const auto& root=nodes.at(root_index);
    check(root.kind==Kind::Structure && root.slots.size()==4);
    check(root.slots[0].member==8u && root.slots[0].key && !root.slots[0].optional);
    check(root.slots[1].member==3u && root.slots[2].member==9u && root.slots[2].optional);
    check(root.slots[3].member==5u);
    check(layout.resolve_declared(3,address)==Status::Ok);
    check(address.layout_id==layout.identity() && address.node==root_index && address.slot==1);
    const auto saved=address;
    check(layout.resolve_declared(99,address)==Status::NotFound);
    check(address.layout_id==saved.layout_id && address.node==saved.node && address.slot==saved.slot);
    const auto& sequence=nodes.at(root.slots[1].child);
    check(sequence.kind==Kind::Sequence && sequence.bound==0u && sequence.element);
    const auto& recursive=nodes.at(*sequence.element);
    check(recursive.kind==Kind::Structure && recursive.slots.size()==2);
    check(recursive.slots[1].child==root.slots[1].child);
    check(recursive.slots[0].child==root.slots[0].child);
    const auto& text=nodes.at(root.slots[2].child);
    check(text.kind==Kind::String16 && text.bound==64u);
    const auto& array=nodes.at(root.slots[3].child);
    check(array.kind==Kind::Array && array.bound==6u &&
        array.dimensions==std::vector<std::uint32_t>({2,3}));
    const auto& map=nodes.at(*array.element);
    check(map.kind==Kind::Map && map.bound==16u && map.key==root.slots[0].child);
    check(map.element==sequence.element);
    check(nodes.size()==8); // 도달 가능한 값 노드만 등록하고 재귀/공유 노드 중복 없음
    check(budget.remaining().depth==64 && budget.remaining().steps<100000);
    const auto copied=layout;
    check(copied.identity()==layout.identity() && copied.nodes()==layout.nodes());
    auto second_budget=enough();
    ValueLayout second;
    check(ValueLayout::compile(root_type,second_budget,second)==Status::Ok);
    check(second.identity()!=layout.identity());

    // Union branch 순서는 MemberId 정렬 순서와 다르며 discriminator는 별도 주소다.
    auto union_budget=enough();
    check(ValueLayout::compile(TypeRef(arena,11),union_budget,second)==Status::Ok);
    const auto& choice=second.nodes()->at(second.root());
    check(choice.kind==Kind::Union && choice.discriminator && choice.slots.size()==2);
    check(choice.slots[0].member==7u && choice.slots[1].member==4u);
    check(second.nodes()->at(*choice.discriminator).kind==Kind::Int32);
    check(second.nodes()->at(choice.slots[0].child).bound==16u);
    check(second.nodes()->at(choice.slots[1].child).bound==32u);
    check(second.resolve_declared(4,address)==Status::Ok && address.slot==1);

    // 실패는 기존 결과를 보존하고 차감된 누적 작업량을 되돌리지 않는다.
    const auto old=layout.identity();
    OperationBudget no_steps({0,100,1,1000});
    check(ValueLayout::compile(root_type,no_steps,layout)==Status::BudgetExceeded);
    check(layout.identity()==old);
    OperationBudget short_budget({100,100,1,1});
    check(ValueLayout::compile(root_type,short_budget,layout)==Status::BudgetExceeded);
    // A PMR container may allocate a sentinel before the first graph step.
    check(layout.identity()==old);
    OperationBudget one_step({1,100,64,1024*1024});
    check(ValueLayout::compile(root_type,one_step,layout)==Status::BudgetExceeded);
    check(layout.identity()==old && one_step.remaining().steps==0);
    OperationBudget no_items({100,0,1,1000});
    check(ValueLayout::compile(root_type,no_items,layout)==Status::BudgetExceeded);
    check(layout.identity()==old);
    auto invalid_budget=enough();
    check(ValueLayout::compile(TypeRef{},invalid_budget,layout)==Status::InvalidArgument);
    auto bitset_budget=enough();
    check(ValueLayout::compile(TypeRef(arena,10),bitset_budget,layout)==Status::Ok);
    check(layout.nodes()->at(layout.root()).bound==1u);
    check(layout.nodes()->at(layout.root()).bitfields.empty()); // MemberId 미확정
    check(layout.resolve_declared(0,address)==Status::NotFound);

    // 스칼라 root에는 합성 멤버 ID를 부여하지 않는다.
    auto scalar_budget=enough();
    check(ValueLayout::compile(TypeRef(arena,0),scalar_budget,second)==Status::Ok);
    check(second.nodes()->size()==1 && second.nodes()->at(0).kind==Kind::Int32);
    check(second.resolve_declared(0,address)==Status::NotFound);
}
