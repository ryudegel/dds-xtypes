// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/NativeConversion.hpp>
#include "allocation_failure_fixture.hpp"
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() { return OperationBudget({100000,100000,64,1024*1024}); }
constexpr DataAccessLimits limits{0,0,0,65536};
std::int64_t read_int(const NativeData& data,OperationBudget& budget) {
    ValueInput result{};
    check(data.read({},result,budget)==Status::Ok && result.kind==Kind::Int32);
    return std::get<std::int64_t>(result.scalar);
}
}
static void enum_policy_conversion(){
    auto budget=enough();
    TypeArenaBuilder b({{4,8},1000});for(unsigned i=0;i<4;++i)b.reserve_node();
    b.define_node(0,EnumSpec{"WriterEnum",32,Extensibility::Appendable,{{"first",0},{"fallback",1,true},{"added",2}}});
    b.define_node(1,EnumSpec{"ReaderEnum",32,Extensibility::Appendable,{{"first",0},{"fallback",1,true}}});
    b.define_node(2,StructSpec{"Writer",AggregateExt::Final,{},{{1,"number",0}}});
    b.define_node(3,StructSpec{"Reader",AggregateExt::Final,{},{
        {1,"number",1,false,false,false,false,TryConstruct::UseDefault}}});
    const auto arena=b.freeze();
    ValueLayout w,r;
    check(ValueLayout::compile(TypeRef(arena,2),budget,w)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,3),budget,r)==Status::Ok);
    NativeData from,to;
    const DataAccessLimits quota{2,0,0,65536};
    check(NativeData::create(w,{},quota,budget,from)==Status::Ok);
    check(NativeData::create(r,{},quota,budget,to)==Status::Ok);
    const ValueSelector path{{MemberSelector{1}}};
    check(from.write(path,{Kind::Enum,std::int64_t{2}},budget)==Status::Ok);
    check(to.write(path,{Kind::Enum,std::int64_t{0}},budget)==Status::Ok);
    NativeConversionPlan plan;
    check(NativeConversionPlan::make(r,w,budget,plan)==Status::Ok);
    check(NativeConversion::execute(plan,to,from,budget)==Status::Ok);
    ValueInput actual{};
    check(to.read(path,actual,budget)==Status::Ok && std::get<std::int64_t>(actual.scalar)==1);
}

static void sequence_policy_conversion(){
    for(auto policy:{TryConstruct::Discard,TryConstruct::Trim,TryConstruct::UseDefault}){
        auto budget=enough();
        TypeArenaBuilder b({{5,6},1000});for(unsigned i=0;i<5;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,SequenceSpec{0,4});
        b.define_node(2,SequenceSpec{0,2});
        b.define_node(3,StructSpec{"WriterSeq",AggregateExt::Final,{},{{1,"items",1}}});
        b.define_node(4,StructSpec{"ReaderSeq",AggregateExt::Final,{},{{1,"items",2,false,false,false,false,policy}}});
        const auto arena=b.freeze();
        ValueLayout w,r;
        check(ValueLayout::compile(TypeRef(arena,3),budget,w)==Status::Ok);
        check(ValueLayout::compile(TypeRef(arena,4),budget,r)==Status::Ok);
        const DataAccessLimits quota{4,0,0,65536};
        NativeData from,to;
        check(NativeData::create(w,{},quota,budget,from)==Status::Ok);
        check(NativeData::create(r,{},quota,budget,to)==Status::Ok);
        const ValueSelector items{{MemberSelector{1}}};
        const ValueSelector first{{MemberSelector{1},IndexSelector{0}}};
        check(from.resize(items,3,budget)==Status::Ok);
        check(to.resize(items,1,budget)==Status::Ok);
        check(from.write(first,{Kind::Int32,std::int64_t{42}},budget)==Status::Ok);
        check(to.write(first,{Kind::Int32,std::int64_t{9}},budget)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(r,w,budget,plan)==Status::Ok);
        check(NativeConversion::execute(plan,to,from,budget)==
              (policy==TryConstruct::Discard?Status::LimitExceeded:Status::Ok));
        std::size_t count=0;
        check(to.item_count(items,count,budget)==Status::Ok);
        check(count==(policy==TryConstruct::Discard?1u:policy==TryConstruct::Trim?2u:0u));
        if(count){
            ValueInput value{};
            check(to.read(first,value,budget)==Status::Ok &&
                std::get<std::int64_t>(value.scalar)==(policy==TryConstruct::Discard?9:42));
        }
    }
}

static void collection_conversion(){
    auto budget=enough();
    TypeArenaBuilder b({{6,10},1000});for(unsigned i=0;i<6;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,SequenceSpec{0,4});
    b.define_node(2,MapSpec{0,0,4});
    b.define_node(3,ArraySpec{0,{2}});
    b.define_node(4,BitsetSpec{"NativeFlags",16,{{"field",6,5,Kind::UInt16}}});
    b.define_node(5,SequenceSpec{0,2});
    const auto arena=b.freeze();
    const DataAccessLimits quota{8,0,0,65536};
    const ValueInput number{Kind::Int32,std::int64_t{27}};
    for(NodeId id:{1u,2u,3u,4u}){
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(arena,id),budget,layout)==Status::Ok);
        NativeData from,to;
        check(NativeData::create(layout,{},quota,budget,from)==Status::Ok);
        check(NativeData::create(layout,{},quota,budget,to)==Status::Ok);
        if(id==1 || id==3){
            if(id==1)check(from.resize({},3,budget)==Status::Ok);
            check(from.write(ValueSelector{{IndexSelector{1}}},number,budget)==Status::Ok);
        }else if(id==2){
            check(from.insert_map({},{Kind::Int32,std::int64_t{3}},number,budget)==Status::Ok);
            check(to.insert_map({},{Kind::Int32,std::int64_t{4}},number,budget)==Status::Ok);
        }else check(from.write_bitfield({},6,{Kind::UInt16,std::uint64_t{29}},budget)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(layout,layout,budget,plan)==Status::Ok);
        check(NativeConversion::execute(plan,to,from,budget)==Status::Ok);
        bool equal=false;
        check(to.equals(from,equal,budget)==Status::Ok && equal);
        if(id==1){
            ValueLayout narrow;
            check(ValueLayout::compile(TypeRef(arena,5),budget,narrow)==Status::Ok);
            NativeData result;
            check(NativeData::create(narrow,{},quota,budget,result)==Status::Ok);
            check(NativeConversionPlan::make(narrow,layout,budget,plan)==Status::Ok);
            check(NativeConversion::execute(plan,result,from,budget)==Status::LimitExceeded);
            std::size_t count=1;
            check(result.item_count({},count,budget)==Status::Ok && count==0);
        }
    }
}

static void skipped_after_construction_failure(){
    // A string conversion fails before the decoder reaches the next child.
    // The enclosing default must not absorb that child's unknown MU value.
    auto budget=enough();
    TypeArenaBuilder b({{9,14},10000});
    for(unsigned i=0;i<9;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StringSpec{Kind::String8,16});
    b.define_node(2,StringSpec{Kind::String8,2});
    b.define_node(3,StructSpec{"Item",AggregateExt::Mutable,{},{
        {1,"number",0},{2,"extra",0,false,true,true}}});
    b.define_node(4,StructSpec{"Item",AggregateExt::Mutable,{},{{1,"number",0}}});
    b.define_node(5,StructSpec{"Group",AggregateExt::Mutable,{},{{1,"text",1},{2,"item",3}}});
    b.define_node(6,StructSpec{"Group",AggregateExt::Mutable,{},{{1,"text",2},{2,"item",4}}});
    b.define_node(7,StructSpec{"Envelope",AggregateExt::Final,{},{{1,"group",5}}});
    b.define_node(8,StructSpec{"Envelope",AggregateExt::Final,{},{
        {1,"group",6,false,false,false,false,TryConstruct::UseDefault}}});
    const auto arena=b.freeze();
    ValueLayout w,r;
    check(ValueLayout::compile(TypeRef(arena,7),budget,w)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,8),budget,r)==Status::Ok);
    NativeConversionPlan plan;
    check(NativeConversionPlan::make(r,w,budget,plan,RepresentationId::Xcdr2)==Status::Ok);
    NativeData from,to;
    const DataAccessLimits quota{100,100,64,1048576};
    check(NativeData::create(w,{},quota,budget,from)==Status::Ok);
    check(NativeData::create(r,{},quota,budget,to)==Status::Ok);
    const ValueSelector text{{MemberSelector{1},MemberSelector{1}}};
    const ValueSelector extra{{MemberSelector{1},MemberSelector{2},MemberSelector{2}}};
    check(from.write(text,{Kind::String8,std::string("overflow")},budget)==Status::Ok);
    check(NativeConversion::execute(plan,to,from,budget)==Status::Ok);
    check(to.write(text,{Kind::String8,std::string("ok")},budget)==Status::Ok);
    check(from.write(extra,{Kind::Int32,std::int64_t{7}},budget)==Status::Ok);
    check(NativeConversion::execute(plan,to,from,budget)==Status::Unsupported);
    ValueInput value{};
    check(to.read(text,value,budget)==Status::Ok && std::get<std::string>(value.scalar)=="ok");
}
int main() {
    skipped_after_construction_failure();
    collection_conversion();
    sequence_policy_conversion();
    enum_policy_conversion();
    // RFA-003a: 전용 Int32 Union 표본의 의미를 공통 NativeData에서 검증한다.
    // 동일 branch 전환, 실패 시 값/활성 branch/revision 보존 및 Unknown default를 확인한다.
    {
        auto budget=enough();
        TypeArenaBuilder builder({{4,8},100});
        const auto scalar=builder.reserve_node();
        const auto choice=builder.reserve_node();
        builder.define_node(scalar,PrimitiveSpec{Kind::Int32});
        builder.define_node(choice,UnionSpec{"SampleUnion",AggregateExt::Final,scalar,
            {{5,"known",scalar,{{std::int64_t{1},std::int64_t{2}}}},
             {7,"unknown",scalar,{{std::int64_t{3}}}}}});
        const auto arena=builder.freeze();
        MemberDefaultBuilder defaults(arena);
        defaults.mark_unknown_member({choice,1});
        DeclarationMetadataParts parts;
        parts.defaults=defaults.freeze();
        const TypeRef type(arena,choice,std::make_shared<const DeclarationMetadata>(arena,parts));
        ValueLayout layout;
        check(ValueLayout::compile(type,budget,layout)==Status::Ok);
        NativeData sample;
        const ValueSelector root{},disc{{DiscriminatorSelector{}}};
        const ValueSelector known{{MemberSelector{5}}},unknown{{MemberSelector{7}}};
        const auto integer=[](std::int64_t n){return ValueInput{Kind::Int32,n};};
        // 생성 시 명시 discriminator와 branch 값을 같은 미발행 후보에서 적용한다.
        const InitialValues initial{{disc,integer(1)},{known,integer(42)}};
        const DataAccessLimits union_limits{1,0,0,65536};
        check(NativeData::create(layout,initial,union_limits,budget,sample)==Status::Ok);
        const auto check_state=[&](std::int64_t expected_disc,std::optional<MemberId> expected_branch,
                                   std::int64_t expected_value) {
            std::optional<MemberId> active;
            std::size_t count=0;
            ValueInput value{};
            check(sample.union_active_member(root,active,budget)==Status::Ok && active==expected_branch);
            check(sample.item_count(root,count,budget)==Status::Ok && count==(active?2u:1u));
            check(sample.read(disc,value,budget)==Status::Ok && value.kind==Kind::Int32 &&
                std::get<std::int64_t>(value.scalar)==expected_disc);
            if(active) {
                const ValueSelector branch{{MemberSelector{*active}}};
                check(sample.read(branch,value,budget)==Status::Ok && value.kind==Kind::Int32 &&
                    std::get<std::int64_t>(value.scalar)==expected_value);
            }
        };
        check_state(1,MemberId{5},42);
        check(sample.select_union(root,integer(2),budget)==Status::Ok);
        check_state(2,MemberId{5},42);

        // 명시 값을 제공한 no-active 선택 및 비활성 branch 쓰기는 실패해야 한다.
        ConstBoundAccess before;
        check(sample.bind_read(layout,before)==Status::Ok);
        const auto check_preserved=[&] {
            std::uint64_t id=0;
            check(before.root_instance(id)==Status::Ok);
            check_state(2,MemberId{5},42);
        };
        check(sample.write_union_branch(root,5,integer(4),integer(9),budget)==Status::InvalidArgument);
        check_preserved();
        check(sample.write(unknown,integer(9),budget)==Status::NotFound);
        check_preserved();
        // Unknown은 임의 0으로 대체하지 않는다. 이전 root와 revision도 유지한다.
        check(sample.select_union(root,integer(3),budget)==Status::InsufficientInformation);
        check_preserved();
        const InitialValues missing_default{{disc,integer(3)}};
        check(NativeData::create(layout,missing_default,union_limits,budget,sample)==Status::InsufficientInformation);
        check_preserved();

        // 활성 branch에 대한 일반 쓰기와 Unknown branch에 대한 명시 값 쓰기는 유효하다.
        check(sample.write(known,integer(43),budget)==Status::Ok);
        check_state(2,MemberId{5},43);
        std::uint64_t stale=0;
        check(before.root_instance(stale)==Status::Precondition);
        check(sample.write_union_branch(root,7,integer(3),integer(9),budget)==Status::Ok);
        check_state(3,MemberId{7},9);
        // 값 없는 no-active 선택은 정상이며 항목 수는 discriminator 하나다.
        check(sample.select_union(root,integer(4),budget)==Status::Ok);
        check_state(4,std::nullopt,0);
        ValueInput out{};
        check(sample.read(unknown,out,budget)==Status::NotFound);
    }

    // 명시 Union scalar/text branch의 국소 후보는 큰 sibling을 복제하지 않는다.
    {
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
        b.define_node(4,SequenceSpec{0,20000});
        b.define_node(5,StructSpec{"Root",AggregateExt::Final,{},{{1,"choice",3},{2,"large",4}}});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),5),budget,layout)==Status::Ok);
        NativeData sample;
        check(NativeData::create(layout,{},{8,8,4,1024*1024},budget,sample)==Status::Ok);
        const ValueSelector choice{{MemberSelector{1}}},large{{MemberSelector{2}}};
        const ValueSelector number{{MemberSelector{1},MemberSelector{7}}};
        const ValueSelector text{{MemberSelector{1},MemberSelector{8}}};
        const ValueSelector child{{MemberSelector{1},MemberSelector{9},MemberSelector{1}}};
        const ValueSelector disc{{MemberSelector{1},DiscriminatorSelector{}}};
        const ValueSelector last{{MemberSelector{2},IndexSelector{19999}}};
        const auto integer=[](std::int64_t n){return ValueInput{Kind::Int32,n};};
        check(sample.resize(large,20000,budget)==Status::Ok);
        check(sample.write(last,integer(123),budget)==Status::Ok);
        // 80KB sibling이 존재해도 512바이트 실행 예산 안에서 고정 값 변경 가능.
        auto small=OperationBudget({100000,100000,64,512});
        check(sample.write_union_branch(choice,7,integer(0),integer(42),small)==Status::Ok);
        // Int32 discriminator + branch 각각 4 bytes: 검증을 두 번 하지 않는다.
        auto same=OperationBudget({100000,100000,64,8});
        check(sample.write_union_branch(choice,7,integer(1),integer(43),same)==Status::Ok);
        ValueInput value{};
        check(sample.read(number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==43);
        check(sample.read(disc,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==1);
        ConstBoundAccess before;
        check(sample.bind_read(layout,before)==Status::Ok);
        check(sample.write_union_branch(choice,8,integer(0),{Kind::String8,std::string("x")},budget)==Status::InvalidArgument);
        check(sample.write_union_branch(choice,8,integer(2),{Kind::String8,std::string("too-long-value")},budget)!=Status::Ok);
        std::uint64_t root_id=0;
        check(before.root_instance(root_id)==Status::Ok);
        check(sample.read(number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==43);
        auto text_budget=OperationBudget({100000,100000,64,512});
        check(sample.write_union_branch(choice,8,integer(2),{Kind::String8,std::string("ok")},text_budget)==Status::Ok);
        check(sample.read(text,value,budget)==Status::Ok && std::get<std::string>(value.scalar)=="ok");
        check(before.root_instance(root_id)==Status::Precondition);
        // discriminator만 변경해도 scalar default와 no-active를 작은 예산에서 발행한다.
        auto default_budget=OperationBudget({100000,100000,64,512});
        check(sample.select_union(choice,integer(0),default_budget)==Status::Ok);
        check(sample.read(number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
        auto inactive_budget=OperationBudget({100000,100000,64,512});
        check(sample.select_union(choice,integer(99),inactive_budget)==Status::Ok);
        std::optional<MemberId> active;
        check(sample.union_active_member(choice,active,budget)==Status::Ok && !active);
        // 기존 compound branch 회수도 사전 예산 검증 실패 시 원본을 보존한다.
        auto failed_grow=OperationBudget({100000,100000,64,1});
        check(sample.select_union(choice,integer(3),failed_grow)==Status::BudgetExceeded);
        check(sample.union_active_member(choice,active,budget)==Status::Ok && !active);
        auto local_grow=OperationBudget({100000,100000,64,16384});
        check(sample.select_union(choice,integer(3),local_grow)==Status::Ok);
        auto switch_budget=enough();
        check(sample.write(child,integer(77),switch_budget)==Status::Ok);
        auto tiny_clear=OperationBudget({1000,1000,64,1});
        check(sample.clear(ClearMode::Value,child,tiny_clear)==Status::BudgetExceeded);
        check(sample.read(child,value,switch_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);
        auto local_clear=OperationBudget({1000,1000,64,512});
        check(sample.clear(ClearMode::Value,child,local_clear)==Status::Ok);
        check(sample.read(child,value,switch_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
        check(sample.read(last,value,switch_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==123);
        check(sample.write(child,integer(77),switch_budget)==Status::Ok);
        DataStorageUsage old_usage{},new_usage{};
        check(sample.storage_usage(old_usage)==Status::Ok);
        auto no_reclaim=OperationBudget({1000,1000,64,512});
        check(sample.write_union_branch(choice,7,integer(0),integer(55),no_reclaim)==Status::BudgetExceeded);
        check(sample.read(child,value,switch_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);
        auto reclaim=OperationBudget({100000,100000,64,512});
        check(sample.write_union_branch(choice,7,integer(0),integer(55),reclaim)==Status::Ok);
        check(sample.storage_usage(new_usage)==Status::Ok && new_usage.live_instances+1==old_usage.live_instances);
        check(sample.read(number,value,switch_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==55);
        check(sample.read(last,value,switch_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==123);
    }
    // child lookup은 실제 instance/node를 같은 bound revision으로 반환한다.
    {
        auto budget=enough();
        TypeArenaBuilder b({{4,8},1000});
        for(NodeId i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"Inner",AggregateExt::Final,{},{{3,"value",0}}});
        b.define_node(2,AliasSpec{"InnerAlias",1});
        b.define_node(3,StructSpec{"Outer",AggregateExt::Final,{},{{7,"child",2},{9,"absent",1,false,true}}});
        const auto model=TypeRef(b.freeze(),3);
        ValueLayout layout,foreign_layout;
        check(ValueLayout::compile(model,budget,layout)==Status::Ok &&
            ValueLayout::compile(model,budget,foreign_layout)==Status::Ok);
        NativeData data;
        check(NativeData::create(layout,{},{4,8,0,8192},budget,data)==Status::Ok);
        ConstBoundAccess bound;
        check(data.bind_read(layout,bound)==Status::Ok);
        std::uint64_t root=0;
        check(bound.root_instance(root)==Status::Ok);
        LayoutAddress child{},absent{},foreign{};
        check(layout.resolve_declared(7,child)==Status::Ok && layout.resolve_declared(9,absent)==Status::Ok &&
            foreign_layout.resolve_declared(7,foreign)==Status::Ok);
        std::optional<ConstBoundAccess::ChildLocation> actual;
        check(bound.resolve_child_location(root,child,actual,budget)==Status::Ok && actual &&
            actual->instance!=root && (*layout.nodes())[actual->node].kind==Kind::Structure);
        const auto saved=*actual;
        check(bound.resolve_child_location(root,foreign,actual,budget)==Status::InvalidArgument &&
            actual && actual->instance==saved.instance && actual->node==saved.node);
        LayoutAddress value_address{};
        check(layout.resolve_structure_member(actual->node,3,budget,value_address)==Status::Ok);
        ValueInput value{};
        check(bound.read_slot(actual->instance,value_address,value,budget)==Status::Ok &&
            value.kind==Kind::Int32 && std::get<std::int64_t>(value.scalar)==0);
        check(bound.resolve_child_location(root,absent,actual,budget)==Status::Ok && !actual);
        // 같은 layout의 선언과 candidate 자식의 소유권을 확인하며 abort는 원본을 보존한다.
        StagedWrite stage;
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        std::uint64_t selected=0;
        check(stage.prepare_structure_child(root,child,saved.node,selected,budget)==Status::Ok &&
            selected==saved.instance);
        auto no_work=OperationBudget({0,0,0,0});
        check(stage.prepare_structure_child(root,child,saved.node,selected,no_work)==Status::BudgetExceeded &&
            selected==saved.instance);
        check(stage.prepare_structure_child(root,absent,saved.node,selected,budget,false)==Status::NotFound &&
            selected==saved.instance);
        check(stage.prepare_structure_child(root,foreign,saved.node,selected,budget)==Status::InvalidArgument &&
            selected==saved.instance);
        check(stage.prepare_structure_child(root,absent,layout.root(),selected,budget)==Status::InvalidArgument &&
            selected==saved.instance);
        check(stage.prepare_structure_child(root,absent,saved.node,selected,budget)==Status::Ok &&
            selected!=saved.instance && selected!=root);
        const auto aborted_id=selected;
        stage.abort();
        check(data.bind_read(layout,bound)==Status::Ok);
        check(bound.resolve_child_location(root,absent,actual,budget)==Status::Ok && !actual);
        // 부재 clear는 새 instance를 만들지 않으며 필수 자식은 제거할 수 없다.
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.clear_structure_child(root,child,saved.node,budget)==Status::Precondition);
        check(stage.clear_structure_child(root,foreign,saved.node,budget)==Status::InvalidArgument);
        check(stage.clear_structure_child(root,absent,layout.root(),budget)==Status::InvalidArgument);
        check(stage.clear_structure_child(root,absent,saved.node,budget)==Status::Ok);
        check(stage.prepare_structure_child(root,absent,saved.node,selected,budget)==Status::Ok &&
              selected>aborted_id);
        const auto committed_id=selected;
        check(stage.commit_checked(budget)==Status::Ok);
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.clear_structure_child(root,absent,saved.node,budget)==Status::Ok);
        stage.abort();
        check(data.bind_read(layout,bound)==Status::Ok);
        check(bound.resolve_child_location(root,absent,actual,budget)==Status::Ok && actual);
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.clear_structure_child(root,absent,saved.node,budget)==Status::Ok);
        check(stage.clear_structure_child(root,absent,saved.node,budget)==Status::Ok);
        check(stage.commit_checked(budget)==Status::Ok);
        check(data.bind_read(layout,bound)==Status::Ok);
        check(bound.resolve_child_location(root,absent,actual,budget)==Status::Ok && !actual);
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.prepare_structure_child(root,absent,saved.node,selected,budget)==Status::Ok &&
              selected>committed_id);
        stage.abort();
    }
    // 앞 필드를 후보에서 변경한 뒤 문자열 위반이 나도 기존 대상은 유지된다.
    {
        auto budget=enough();
        const auto layout=[&](std::uint32_t bound,TryConstruct failure){
            TypeArenaBuilder b({{3,2},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
            b.define_node(0,PrimitiveSpec{Kind::Int32});
            b.define_node(1,StringSpec{Kind::String8,bound});
            StructMember text{2,"text",1};text.try_construct=failure;
            b.define_node(2,StructSpec{"Sample",AggregateExt::Final,{},{{1,"number",0},text}});
            ValueLayout result;
            check(ValueLayout::compile(TypeRef(b.freeze(),2),budget,result)==Status::Ok);
            return result;
        };
        const auto source_layout=layout(8,TryConstruct::Discard);
        const ValueSelector number{{MemberSelector{1}}},text{{MemberSelector{2}}};
        NativeData source;
        check(NativeData::create(source_layout,{},{1,0,0,65536},budget,source)==Status::Ok);
        check(source.write(number,{Kind::Int32,std::int64_t{9}},budget)==Status::Ok);
        check(source.write(text,{Kind::String8,std::string("a\xc3\xa9x")},budget)==Status::Ok);
        for(const auto policy:{TryConstruct::Discard,TryConstruct::Trim,TryConstruct::UseDefault}){
            const auto target_layout=layout(2,policy);
            NativeData target;
            check(NativeData::create(target_layout,{},{1,0,0,65536},budget,target)==Status::Ok);
            check(target.write(number,{Kind::Int32,std::int64_t{1}},budget)==Status::Ok);
            check(target.write(text,{Kind::String8,std::string("ok")},budget)==Status::Ok);
            NativeConversionPlan plan;
            check(NativeConversionPlan::make(target_layout,source_layout,budget,plan)==Status::Ok);
            const auto status=NativeConversion::execute(plan,target,source,budget);
            const bool discarded=policy==TryConstruct::Discard;
            check(status==(discarded?Status::LimitExceeded:Status::Ok));
            ValueInput actual;
            check(target.read(number,actual,budget)==Status::Ok &&
                std::get<std::int64_t>(actual.scalar)==(discarded?1:9));
            check(target.read(text,actual,budget)==Status::Ok &&
                std::get<std::string>(actual.scalar)==(discarded?"ok":policy==TryConstruct::Trim?"a":""));
        }
    }
    // Wire relation이 양성이어도 flat native plan의 지원 범위는 별도로 검증한다.
    {
        auto work=enough();
        const auto make_layout=[&](AggregateExt ext,std::vector<StructMember> members){
            TypeArenaBuilder types({{2,4},1000});
            const auto scalar=types.reserve_node(),record=types.reserve_node();
            types.define_node(scalar,PrimitiveSpec{Kind::Int32});
            types.define_node(record,StructSpec{"ConversionRecord",ext,{},std::move(members)});
            ValueLayout result;
            check(ValueLayout::compile(TypeRef(types.freeze(),record),work,result)==Status::Ok);
            return result;
        };
        const StructMember first{11,"first",0},second{22,"second",0},third{33,"third",0};
        StructMember local_only{44,"local_only",0};local_only.non_serialized=true;
        const auto prove=[&](const ValueLayout& to,const ValueLayout& from){
            WireSchema reader,writer;
            check(NativeSchema::from_layout(to,work,reader)==Status::Ok);
            check(NativeSchema::from_layout(from,work,writer)==Status::Ok);
            WireAssignment relation;
            check(WireAssignability::compare(reader,writer,work,relation)==Status::Ok &&
                relation.verdict==WireAssignmentVerdict::Assignable);
        };
        const auto mutable_target=make_layout(AggregateExt::Mutable,{first,local_only,second});
        const auto mutable_source=make_layout(AggregateExt::Mutable,{second,first});
        prove(mutable_target,mutable_source);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(mutable_target,mutable_source,work,plan)==Status::Ok);
        NativeData from,to;
        check(NativeData::create(mutable_source,{},{1,0,0,65536},work,from)==Status::Ok);
        check(NativeData::create(mutable_target,{},{1,0,0,65536},work,to)==Status::Ok);
        const ValueSelector a{{MemberSelector{11}}},b{{MemberSelector{22}}},local{{MemberSelector{44}}};
        check(from.write(a,{Kind::Int32,std::int64_t{111}},work)==Status::Ok);
        check(from.write(b,{Kind::Int32,std::int64_t{222}},work)==Status::Ok);
        check(to.write(local,{Kind::Int32,std::int64_t{444}},work)==Status::Ok);
        check(NativeConversion::execute(plan,to,from,work)==Status::Ok);
        ValueInput result{};
        check(to.read(a,result,work)==Status::Ok && std::get<std::int64_t>(result.scalar)==111);
        check(to.read(b,result,work)==Status::Ok && std::get<std::int64_t>(result.scalar)==222);
        check(to.read(local,result,work)==Status::Ok && std::get<std::int64_t>(result.scalar)==444);

        // MissingTarget/SkipSource는 아직 지원하지 않는다. 기존 plan은 그대로 유지한다.
        const auto* saved=plan.steps();
        const auto short_layout=make_layout(AggregateExt::Appendable,{first});
        const auto long_layout=make_layout(AggregateExt::Appendable,{first,second});
        prove(long_layout,short_layout);prove(short_layout,long_layout);
        check(NativeConversionPlan::make(long_layout,short_layout,work,plan)==Status::Unsupported);
        check(NativeConversionPlan::make(short_layout,long_layout,work,plan)==Status::Unsupported);
        const auto other_set=make_layout(AggregateExt::Mutable,{first,third});
        prove(mutable_target,other_set);
        check(NativeConversionPlan::make(mutable_target,other_set,work,plan)==Status::Unsupported);
        check(plan.steps()==saved && plan.target().identity()==mutable_target.identity());
        // 잘못된 snapshot은 기존 값이나 bound revision을 변경하지 않는다.
        ConstBoundAccess before;
        check(to.bind_read(mutable_target,before)==Status::Ok);
        NativeData foreign;
        check(NativeData::create(other_set,{},{1,0,0,65536},work,foreign)==Status::Ok);
        check(NativeConversion::execute(plan,to,foreign,work)==Status::InvalidArgument);
        LayoutAddress address{};
        check(mutable_target.resolve_declared(11,address)==Status::Ok);
        check(before.read_slot(1,address,result,work)==Status::Ok &&
            std::get<std::int64_t>(result.scalar)==111);
    }
    // 동일 immutable layout projection만 재사용; 독립 layout은 양쪽 projection 유지.
    {
        auto setup=enough();
        TypeArenaBuilder types({{1,1},100});
        const auto node=types.reserve_node();
        types.define_node(node,PrimitiveSpec{Kind::Int32});
        const TypeRef type(types.freeze(),node);
        ValueLayout one,two;
        check(ValueLayout::compile(type,setup,one)==Status::Ok);
        check(ValueLayout::compile(type,setup,two)==Status::Ok);
        check(one.nodes()!=two.nodes());
        const ValueLayout shared=one;
        auto same_work=enough(),distinct_work=enough();
        NativeConversionPlan same,distinct;
        check(NativeConversionPlan::make(one,shared,same_work,same)==Status::Ok);
        check(NativeConversionPlan::make(one,two,distinct_work,distinct)==Status::Ok);
        check(same_work.remaining().steps>distinct_work.remaining().steps);
        check(same_work.remaining().bytes>distinct_work.remaining().bytes);
        const auto* saved=same.steps();
        OperationBudget denied({0,0,0,0});
        check(NativeConversionPlan::make(one,shared,denied,same)==Status::BudgetExceeded);
        check(same.steps()==saved);
        NativeData source,target;
        check(NativeData::create(one,{},limits,setup,source)==Status::Ok);
        check(NativeData::create(shared,{},limits,setup,target)==Status::Ok);
        check(source.write({}, {Kind::Int32,std::int64_t{321}},setup)==Status::Ok);
        check(NativeConversion::execute(same,target,source,setup)==Status::Ok);
        check(read_int(target,setup)==321 && read_int(source,setup)==321);
    }
    static_assert(!std::is_copy_constructible_v<NativeData>);
    static_assert(std::is_nothrow_move_constructible_v<NativeData>);
    TypeArenaBuilder builder({{4,8},1000});
    for (unsigned i=0;i<4;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,AliasSpec{"Number",0});
    builder.define_node(2,PrimitiveSpec{Kind::Boolean});
    builder.define_node(3,SequenceSpec{0,10});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(1,AnnotationValue{std::int64_t{12}});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    const TypeRef number(arena,1,metadata);
    auto budget=enough();
    ValueLayout layout,other_layout,bool_layout,sequence_layout;
    check(ValueLayout::compile(number,budget,layout)==Status::Ok);
    check(ValueLayout::compile(number,budget,other_layout)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,2),budget,bool_layout)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,3),budget,sequence_layout)==Status::Ok);
    NativeData data;
    check(!data && NativeData::create({}, {},limits,budget,data)==Status::InvalidArgument);
    check(NativeData::create(layout,{},limits,budget,data)==Status::Ok);
    check(data && data.layout().identity()==layout.identity() && read_int(data,budget)==12);
    DataStorageUsage usage{};
    check(data.storage_usage(usage)==Status::Ok && usage.charged_bytes>0 &&
        usage.live_instances==0 && usage.live_loans==0 && usage.lookup_tokens==0);
    const auto actual_bytes=usage.charged_bytes;

    // 접근자와 주소는 동일 권한과 layout/revision에 묶인다.
    ConstBoundAccess access;
    check(data.bind_read(layout,access)==Status::Ok);
    check(data.bind_read(other_layout,access)==Status::InvalidArgument);
    ValueInput result{Kind::Int32,std::int64_t{-1}};
    check(access.read_root_value(result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==12);
    ValueAddress before{};
    check(data.resolve_existing({},before,budget)==Status::Ok &&
        before.kind==AddressKind::Root && before.storage_id!=0 && before.instance_id==0);
    check(data.write({}, {Kind::Int32,std::int64_t{2147483648LL}},budget)==Status::InvalidArgument);
    check(data.write({}, {Kind::Boolean,true},budget)==Status::InvalidArgument);
    check(data.write({}, {Kind::Int32,std::uint64_t{1}},budget)==Status::InvalidArgument);
    OperationBudget empty({0,0,0,0});
    check(data.write({}, {Kind::Int32,std::int64_t{4}},empty)==Status::BudgetExceeded);
    check(read_int(data,budget)==12 && access.read_root_value(result,budget)==Status::Ok);
    check(data.write({}, {Kind::Int32,std::int64_t{45}},budget)==Status::Ok);
    check(access.read_root_value(result,budget)==Status::Precondition &&
        std::get<std::int64_t>(result.scalar)==12);
    ValueAddress after{};
    check(data.resolve_existing({},after,budget)==Status::Ok &&
        after.storage_id==before.storage_id && after.epoch>before.epoch);
    check(data.bind_read(layout,access)==Status::Ok);

    // 이동은 권한 이전, 복제는 독립 값/장부/ID를 만든다.
    NativeData moved(std::move(data));
    check(!data && read_int(moved,budget)==45);
    check(access.read_root_value(result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==45);
    NativeData copied;
    check(moved.clone(budget,copied)==Status::Ok);
    ValueAddress clone_address{};
    check(copied.resolve_existing({},clone_address,budget)==Status::Ok &&
        clone_address.storage_id!=after.storage_id && copied.layout().identity()==layout.identity());
    check(copied.write({}, {Kind::Int32,std::int64_t{77}},budget)==Status::Ok && read_int(moved,budget)==45);

    // 실제 owner 한도 부족 또는 heap 실패는 기존 root와 접근자를 보존한다.
    auto too_small=limits;
    too_small.max_storage_bytes=actual_bytes-1;
    check(NativeData::create(layout,{},too_small,budget,moved)==Status::LimitExceeded);
    check(NativeData::create(sequence_layout,{},limits,budget,moved)==Status::LimitExceeded);
    check(read_int(moved,budget)==45 && access.read_root_value(result,budget)==Status::Ok);
    const auto failures=sweep([&](std::size_t index) {
        auto attempt_budget=enough();
        Status status=Status::Error;
        NativeData replacement;
        {
            FailAllocation guard(index);
            status=NativeData::create(layout,{},limits,attempt_budget,replacement);
        }
        if (status==Status::NoMemory) check(!replacement);
        else check(status==Status::Ok && replacement);
        check(read_int(moved,budget)==45 && access.read_root_value(result,budget)==Status::Ok);
        return status==Status::NoMemory;
    });
    check(failures>0);

    // root 교체/소멸 이후 bound access는 이전 값을 읽지 못한다.
    check(NativeData::create(bool_layout,{{{}, {Kind::Boolean,true}}},limits,budget,moved)==Status::Ok);
    check(access.read_root_value(result,budget)==Status::Precondition);
    check(moved.bind_read(bool_layout,access)==Status::Ok);
    check(access.read_root_value(result,budget)==Status::Ok && std::get<bool>(result.scalar));
    moved=NativeData{};
    check(access.read_root_value(result,budget)==Status::Precondition && std::get<bool>(result.scalar));
    check(read_int(copied,budget)==77);

    // 명시 초기값 우선, 지원되지 않는 selector는 기존 결과 보존.
    check(NativeData::create(layout,{{{}, {Kind::Int32,std::int64_t{9}}}},limits,budget,data)==Status::Ok);
    const InitialValues nested{{ValueSelector{{MemberSelector{1}}},{Kind::Int32,std::int64_t{2}}}};
    check(NativeData::create(layout,nested,limits,budget,data)==Status::Unsupported);
    check(read_int(data,budget)==9);
    // WriteIntent: resolve는 비변경, stale/다른 owner/조작된 의도는 거부.
    WriteIntent intent{};
    check(data.resolve_for_write({},intent,budget)==Status::Ok && intent.kind==WriteIntentKind::Existing);
    auto invalid=intent;invalid.parent_instance_id=9;
    check(data.apply_write(invalid,{Kind::Int32,std::int64_t{20}},budget)==Status::Precondition);
    check(copied.apply_write(intent,{Kind::Int32,std::int64_t{20}},budget)==Status::Precondition);
    check(data.apply_write(intent,{Kind::Boolean,true},budget)==Status::InvalidArgument);
    check(data.apply_write(intent,{Kind::Int32,std::int64_t{20}},budget)==Status::Ok);
    check(data.apply_write(intent,{Kind::Int32,std::int64_t{30}},budget)==Status::Precondition);
    auto seq_limits=limits;seq_limits.max_live_instances=1;
    check(NativeData::create(sequence_layout,{},seq_limits,budget,data)==Status::Ok);
    const ValueSelector index0{{IndexSelector{0}}};
    check(data.resolve_for_write(index0,intent,budget)==Status::Ok && intent.kind==WriteIntentKind::Append);
    std::size_t count=99;
    check(data.item_count({},count,budget)==Status::Ok && count==0);
    StagedWrite stage;
    check(data.begin_write(sequence_layout,stage,budget)==Status::Ok);
    check(stage.apply(intent,{Kind::Int32,std::int64_t{31}},budget)==Status::Ok);
    check(stage.apply(intent,{Kind::Int32,std::int64_t{32}},budget)==Status::Precondition);
    stage.abort();
    check(data.item_count({},count,budget)==Status::Ok && count==0);
    check(data.apply_write(intent,{Kind::Int32,std::int64_t{33}},budget)==Status::Ok);
    check(data.read(index0,result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==33);
    // RFA-003c: 실제 공통 DAT stage의 부분 fill 실패, owner 회계 및 원자적 발행.
    {
        auto sb=enough();
        NativeData sample;
        check(NativeData::create(sequence_layout,{},seq_limits,sb,sample)==Status::Ok);
        check(sample.resize({},4,sb)==Status::Ok);
        check(sample.write(index0,{Kind::Int32,std::int64_t{17}},sb)==Status::Ok);
        DataStorageUsage stable_usage{};
        check(sample.storage_usage(stable_usage)==Status::Ok && stable_usage.charged_bytes>0);
        ConstBoundAccess stable;
        check(sample.bind_read(sequence_layout,stable)==Status::Ok);
        const auto unchanged=[&]{
            DataStorageUsage current{};
            check(sample.storage_usage(current)==Status::Ok &&
                current.charged_bytes==stable_usage.charged_bytes);
            ValueInput old{};
            check(stable.collection_value(1,0,old,sb)==Status::Ok &&
                std::get<std::int64_t>(old.scalar)==17);
        };
        // 실제 allocator 실패 지점을 순회한다. 실패 후보는 남지 않아야 한다.
        const auto stage_failures=sweep([&](std::size_t index){
            auto attempt=enough();
            StagedWrite candidate;
            Status status;
            check(sample.begin_write(sequence_layout,candidate,attempt)==Status::Ok);
            { FailAllocation fail(index);
              status=candidate.write_collection_value(1,0,{Kind::Int32,std::int64_t{23}},attempt); }
            candidate.abort();
            check(status==Status::Ok || status==Status::NoMemory);
            unchanged();
            return status==Status::NoMemory;
        });
        check(stage_failures>0);
        StagedWrite candidate;
        check(sample.begin_write(sequence_layout,candidate,sb)==Status::Ok);
        check(candidate.write_collection_value(1,0,{Kind::Int32,std::int64_t{23}},sb)==Status::Ok);
        DataStorageUsage during{};
        check(sample.storage_usage(during)==Status::Ok &&
            during.charged_bytes>stable_usage.charged_bytes &&
             during.peak_charged_bytes>=during.charged_bytes &&
             during.peak_charged_bytes>=stable_usage.peak_charged_bytes);
        const auto failing_fill=[](void*,void* values,std::size_t fillCount,OperationBudget&) noexcept {
            check(fillCount==4 && values);
            static_cast<std::int32_t*>(values)[0]=23;
            return Status::Malformed;
        };
        check(candidate.fill_collection_block(1,{0,4,Kind::Int32},nullptr,failing_fill,sb)==Status::Malformed);
        check(candidate.commit()==Status::Precondition);
        candidate.abort();
        unchanged();
        // 성공한 후보만 발행하며 기존 revision은 무효화된다.
        check(sample.begin_write(sequence_layout,candidate,sb)==Status::Ok);
        check(candidate.write_collection_value(1,0,{Kind::Int32,std::int64_t{23}},sb)==Status::Ok);
        check(candidate.commit_checked(sb)==Status::Ok);
        ValueInput current{};
        check(stable.collection_value(1,0,current,sb)==Status::Precondition);
        check(sample.read(index0,current,sb)==Status::Ok && std::get<std::int64_t>(current.scalar)==23);
    }
    // handle은 기존 값/부재 예약을 구별하고 revision 변경 시 만료한다.
    DataMemberHandle handle{};
    RuntimeMemberInfo info{};
    ValueSelector resolved;
    check(data.member_by_index(0,MemberLookupMode::ExistingOnly,budget,handle)==Status::Ok);
    check(data.describe_member(handle,budget,info)==Status::Ok && info.present);
    check(data.resolve_member(handle,budget,resolved)==Status::Ok && resolved.path.size()==1);
    // 기존 고정 원소 handle write에는 owning selector allocation이 필요하지 않다.
    {
        FailAllocation fail(0);
        check(data.write_member(handle,{Kind::Int32,std::int64_t{34}},budget)==Status::Ok);
    }
    check(data.describe_member(handle,budget,info)==Status::Precondition);
    check(data.member_by_index(1,MemberLookupMode::AllowInsertReservation,budget,handle)==Status::LimitExceeded);
    seq_limits.max_lookup_tokens=1;
    check(NativeData::create(sequence_layout,{},seq_limits,budget,data)==Status::Ok);
    check(data.member_by_index(0,MemberLookupMode::ExistingOnly,budget,handle)==Status::NotFound);
    check(data.member_by_index(0,MemberLookupMode::AllowInsertReservation,budget,handle)==Status::Ok && handle.serial!=0);
    check(data.describe_member(handle,budget,info)==Status::Ok && !info.present);
    check(data.resolve_member(handle,budget,resolved)==Status::NotFound);
    DataMemberHandle duplicate{};
    check(data.member_by_index(0,MemberLookupMode::AllowInsertReservation,budget,duplicate)==Status::Ok && duplicate.serial==handle.serial);
    check(data.storage_usage(usage)==Status::Ok && usage.lookup_tokens==1);
    check(data.write_member(handle,{Kind::Int32,std::int64_t{40}},budget)==Status::Ok);
    check(data.storage_usage(usage)==Status::Ok && usage.lookup_tokens==0);
    check(data.read(index0,result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==40);
}
