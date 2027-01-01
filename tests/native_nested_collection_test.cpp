// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/NativeConversion.hpp>
#include "allocation_failure_fixture.hpp"
#include <array>
#include <cstring>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({1000000,1000000,64,16*1024*1024});}
constexpr DataAccessLimits limits{4,0,0,1024*1024};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueSelector nested(MemberId a,MemberId b){return ValueSelector{{MemberSelector{a},MemberSelector{b}}};}
ValueSelector element(ValueSelector path,std::uint64_t index){path.path.emplace_back(IndexSelector{index});return path;}
Status verify(void* context,const void* data,std::size_t count,OperationBudget& budget) noexcept {
    auto& root=*static_cast<NativeData*>(context);
    check(count==2 && data);
    const auto* values=static_cast<const std::int32_t*>(data);
    check(values[0]==-7 && values[1]==42);
    std::size_t n=0;
    // root 전체 authority가 nested scoped block 접근 동안 잠긴다.
    check(root.item_count({},n,budget)==Status::Precondition);
    return Status::Ok;
}
}
int main(){
    TypeArenaBuilder builder({{7,12},10000});
    for(unsigned i=0;i<7;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,AliasSpec{"Number",0});
    builder.define_node(2,ArraySpec{1,{2,2}});
    builder.define_node(3,SequenceSpec{1,0});
    builder.define_node(4,StructSpec{"Child",AggregateExt::Mutable,{},{{4,"seq",3}}});
    builder.define_node(5,StructSpec{"Root",AggregateExt::Mutable,{},{
        {1,"array",2},{2,"child",4},{3,"optional",3,false,true,false}}});
    builder.define_node(6,PrimitiveSpec{Kind::Boolean});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(1,AnnotationValue{std::int64_t{17}});
    DeclarationMetadataParts parts;parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,5,metadata),budget,layout)==Status::Ok);
    NativeData root;
    check(NativeData::create(layout,{},limits,budget,root)==Status::Ok);
    const auto array=member(1),seq=nested(2,4);
    DataStorageUsage usage{};
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==4);
    std::size_t count=0;
    check(root.item_count(array,count,budget)==Status::Ok && count==4);
    check(root.item_count(seq,count,budget)==Status::Ok && count==0);
    check(root.item_count(member(3),count,budget)==Status::NotFound);
    ValueInput value{};
    check(root.read(element(array,3),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(root.resize(array,5,budget)==Status::Unsupported);
    check(root.resize(seq,20000,budget)==Status::Ok);
    check(root.read(element(seq,19999),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(root.write(element(seq,19999),{Kind::Int32,std::int64_t{99}},budget)==Status::Ok);
    const std::array<std::int32_t,2> input{-7,42};
    check(root.write_collection_block(seq,{0,2,Kind::Int32},
        {reinterpret_cast<const std::uint8_t*>(input.data()),sizeof(input)},budget)==Status::Ok);
    ValueAddress addr{};
    check(root.resolve_existing(element(seq,19999),addr,budget)==Status::Ok &&
        addr.instance_id==4 && addr.kind==AddressKind::CollectionIndex && addr.selector==19999);
    check(root.measure_bulk(seq,{0,2,Kind::Int32},count,budget)==Status::Ok && count==2);
    std::array<std::int32_t,2> output{};
    BulkResult result{};
    const MutableByteView bytes{reinterpret_cast<std::uint8_t*>(output.data()),sizeof(output)};
    check(root.read_collection_block(seq,{0,2,Kind::Int32},bytes,result,budget)==Status::Ok && output==input);
    ConstBoundAccess bound;
    check(root.bind_read(layout,bound)==Status::Ok);
    LayoutAddress array_addr{},child_addr{},optional_addr{};
    check(layout.resolve_declared(1,array_addr)==Status::Ok);
    check(layout.resolve_declared(2,child_addr)==Status::Ok);
    check(layout.resolve_declared(3,optional_addr)==Status::Ok);
    std::optional<std::uint64_t> child;
    check(bound.resolve_child(1,array_addr,child,budget)==Status::Ok && child==2);
    check(bound.resolve_child(1,optional_addr,child,budget)==Status::Ok && !child);
    check(bound.resolve_child(1,child_addr,child,budget)==Status::Ok && child==3);
    const auto& nodes=*layout.nodes();
    const LayoutAddress seq_addr{layout.identity(),nodes[child_addr.node].slots[child_addr.slot].child,0};
    check(bound.resolve_child(3,seq_addr,child,budget)==Status::Ok && child==4);
    check(bound.collection_count(4,count,budget)==Status::Ok && count==20000);
    check(bound.collection_value(4,19999,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==99);
    check(bound.read_collection_block(4,{0,2,Kind::Int32},bytes,result,budget)==Status::Ok && output==input);
    check(bound.with_collection_block(4,{0,2,Kind::Int32},&root,verify,budget)==Status::Ok);
    NativeData copy;
    check(root.clone(budget,copy)==Status::Ok);
    check(copy.resize(seq,2,budget)==Status::Ok);
    std::vector<ValueInput> values;
    check(copy.read_collection_as(seq,Kind::Int32,budget,values)==Status::Ok && values.size()==2);
    check(copy.replace_collection(seq,{{Kind::Int32,std::int64_t{12}}},budget)==Status::Ok);
    check(copy.item_count(seq,count,budget)==Status::Ok && count==1);
    check(bound.collection_count(4,count,budget)==Status::Ok && count==20000);
    const auto selector=seq;
    {
        FailAllocation fail(0);
        check(root.resize(selector,200000,budget)==Status::NoMemory);
    }
    check(bound.collection_value(4,19999,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==99);
    auto small=limits;small.max_live_instances=3;
    check(NativeData::create(layout,{},small,budget,root)==Status::LimitExceeded);
    check(bound.collection_count(4,count,budget)==Status::Ok && count==20000);
    check(root.resize(seq,2,budget)==Status::Ok);
    check(bound.collection_count(4,count,budget)==Status::Precondition);
    // 서로 다른 child block에 섞인 indexed 초기값을 한 번에 적용한다.
    auto init_budget=enough();
    const InitialValues initial{
        {element(seq,19999),{Kind::Int32,std::int64_t{91}}},
        {element(array,3),{Kind::Int32,std::int64_t{-3}}},
        {element(seq,0),{Kind::Int32,std::int64_t{10}}}};
    check(NativeData::create(layout,initial,limits,init_budget,root)==Status::Ok);
    check(root.item_count(seq,count,init_budget)==Status::Ok && count==20000);
    check(root.read(element(seq,19998),value,init_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(root.read(element(seq,19999),value,init_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==91);
    check(root.read(element(array,3),value,init_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==-3);
    check(root.bind_read(layout,bound)==Status::Ok);
    auto duplicate=initial;duplicate.push_back(initial.front());
    check(NativeData::create(layout,duplicate,limits,init_budget,root)==Status::InvalidArgument);
    check(NativeData::create(layout,{{element(member(3),0),{Kind::Int32,std::int64_t{1}}}},
        limits,init_budget,root)==Status::LimitExceeded);
    auto optional_limits=limits;optional_limits.max_live_instances=5;
    check(NativeData::create(layout,{{element(member(3),0),{Kind::Int32,std::int64_t{1}}}},
        optional_limits,init_budget,copy)==Status::Ok);
    check(copy.read(element(member(3),0),value,init_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==1);
    auto small_owner=limits;small_owner.max_storage_bytes=4096;
    check(NativeData::create(layout,initial,small_owner,init_budget,root)==Status::LimitExceeded);
    check(bound.collection_count(4,count,init_budget)==Status::Ok && count==20000);
    {
        FailAllocation fail(0);
        check(NativeData::create(layout,initial,limits,init_budget,root)==Status::NoMemory);
    }
    check(bound.collection_count(4,count,init_budget)==Status::Ok && count==20000);
    // 복합 원소: 단일 Arena/layout 및 registry ID, root sequence/array.
    TypeArenaBuilder compound_builder({{5,10},10000});
    for(unsigned i=0;i<5;++i) compound_builder.reserve_node();
    compound_builder.define_node(0,PrimitiveSpec{Kind::Int32});
    compound_builder.define_node(1,StructSpec{"Track",AggregateExt::Final,{},{{7,"id",0}}});
    compound_builder.define_node(2,SequenceSpec{1,4});
    compound_builder.define_node(3,ArraySpec{1,{2}});
    compound_builder.define_node(4,StructSpec{"Envelope",AggregateExt::Final,{},{{9,"tracks",2}}});
    const auto compound_arena=compound_builder.freeze();
    auto cb=enough();
    ValueLayout sl,al,el;
    check(ValueLayout::compile(TypeRef(compound_arena,2),cb,sl)==Status::Ok);
    check(ValueLayout::compile(TypeRef(compound_arena,3),cb,al)==Status::Ok);
    check(ValueLayout::compile(TypeRef(compound_arena,4),cb,el)==Status::Ok);
    DataAccessLimits composite_limits{16,4,4,1024*1024};
    const auto first=ValueSelector{{IndexSelector{0}}};
    const auto number=ValueSelector{{IndexSelector{0},MemberSelector{7}}};
    check(NativeData::create(sl,{},composite_limits,cb,root)==Status::Ok);
    check(root.item_count({},count,cb)==Status::Ok && count==0);
    check(root.resize({},3,cb)==Status::Ok);
    check(root.write(number,{Kind::Int32,std::int64_t{42}},cb)==Status::Ok);
    check(root.read(number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==4);
    check(root.bind_read(sl,bound)==Status::Ok);
    std::uint64_t first_id=0;
    check(bound.collection_child(1,0,first_id,cb)==Status::Ok && first_id==2);
    check(root.resize({},5,cb)==Status::LimitExceeded);
    check(bound.collection_count(1,count,cb)==Status::Ok && count==3);
    LoanLease lease;
    check(root.loan(first,LoanMode::ReadWrite,lease,cb)==Status::Ok);
    check(lease.write(member(7),{Kind::Int32,std::int64_t{77}},cb)==Status::Ok);
    check(root.return_loan(lease)==Status::Ok);
    check(root.resize({},1,cb)==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==2);
    check(root.resize({},2,cb)==Status::Ok);
    check(root.bind_read(sl,bound)==Status::Ok);
    std::uint64_t second_id=0;
    check(bound.collection_child(1,1,second_id,cb)==Status::Ok && second_id>4);
    check(root.read(number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);
    check(root.clone(cb,copy)==Status::Ok);
    check(copy.write(number,{Kind::Int32,std::int64_t{5}},cb)==Status::Ok);
    check(root.read(number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);
    check(NativeData::create(al,{{number,{Kind::Int32,std::int64_t{11}}}},composite_limits,cb,root)==Status::Ok);
    check(root.item_count({},count,cb)==Status::Ok && count==2);
    check(root.read(number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==11);
    check(root.resize({},1,cb)==Status::Unsupported);
    check(NativeData::create(el,{},composite_limits,cb,root)==Status::Ok);
    check(root.loan(member(9),LoanMode::ReadWrite,lease,cb)==Status::Ok);
    check(lease.resize({},2,cb)==Status::Ok);
    LoanLease element_lease;
    check(lease.loan(first,element_lease,cb)==Status::Ok);
    check(element_lease.write(member(7),{Kind::Int32,std::int64_t{19}},cb)==Status::Ok);
    check(lease.return_loan(element_lease)==Status::Ok);
    check(root.return_loan(lease)==Status::Ok);
    const ValueSelector nested_number{{MemberSelector{9},IndexSelector{0},MemberSelector{7}}};
    check(root.read(nested_number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==19);
    check(root.bind_read(el,bound)==Status::Ok);
    const auto tracks_selector=member(9);
    {FailAllocation fail(0);check(root.resize(tracks_selector,3,cb)==Status::NoMemory);}
    check(root.item_count(member(9),count,cb)==Status::Ok && count==2);
    // 순서가 다른 복합 sequence 초기값 경로는 최대 extent를 먼저 구성한다.
    const ValueSelector third_number{{MemberSelector{9},IndexSelector{2},MemberSelector{7}}};
    const InitialValues sparse_compound{{nested_number,{Kind::Int32,std::int64_t{21}}},
                                        {third_number,{Kind::Int32,std::int64_t{23}}}};
    check(NativeData::create(el,sparse_compound,composite_limits,cb,root)==Status::Ok);
    check(root.item_count(member(9),count,cb)==Status::Ok && count==3);
    check(root.read(third_number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==23);
    const ValueSelector gap{{MemberSelector{9},IndexSelector{1},MemberSelector{7}}};
    check(root.read(gap,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
    check(root.bind_read(el,bound)==Status::Ok);
    auto dup=sparse_compound;dup.push_back(sparse_compound.front());
    check(NativeData::create(el,dup,composite_limits,cb,root)==Status::InvalidArgument);
    const ValueSelector invalid_index{{MemberSelector{9},IndexSelector{4},MemberSelector{7}}};
    check(NativeData::create(el,{{invalid_index,{Kind::Int32,std::int64_t{1}}}},
        composite_limits,cb,root)==Status::LimitExceeded);
    auto fewer=composite_limits;fewer.max_live_instances=4;
    check(NativeData::create(el,sparse_compound,fewer,cb,root)==Status::LimitExceeded);
    check(bound.collection_count(2,count,cb)==Status::Ok && count==3);
    // stage에서 삭제된 원소 ID를 재사용하지 않고, abort 시 이전 root를 보존.
    StagedWrite stage;
    check(root.begin_write(el,stage,cb)==Status::Ok);
    std::uint64_t old_child=0,child_id=0;
    check(stage.collection_child(2,2,old_child,cb)==Status::Ok);
    check(stage.prepare_collection(2,1,cb)==Status::Ok);
    child_id=99;
    check(stage.collection_child(2,2,child_id,cb)==Status::NotFound && child_id==99);
    check(stage.prepare_collection(2,3,cb)==Status::Ok);
    check(stage.collection_child(2,2,child_id,cb)==Status::Ok && child_id>old_child);
    stage.abort();
    check(stage.collection_child(2,0,child_id,cb)==Status::Precondition);
    check(bound.collection_count(2,count,cb)==Status::Ok && count==3);
    check(root.begin_write(el,stage,cb)==Status::Ok);
    check(stage.prepare_collection(2,2,cb)==Status::Ok);
    check(stage.collection_child(2,1,child_id,cb)==Status::Ok);
    const auto& layout_nodes=*el.nodes();
    LayoutAddress tracks{};
    check(el.resolve_declared(9,tracks)==Status::Ok);
    const auto seq_node=layout_nodes[tracks.node].slots[tracks.slot].child;
    const LayoutAddress id_slot{el.identity(),*layout_nodes[seq_node].element,0};
    check(stage.write_slot(child_id,id_slot,{Kind::Int32,std::int64_t{44}},cb)==Status::Ok);
    check(stage.commit()==Status::Ok);
    check(root.read(gap,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==44);
    check(root.begin_write(el,stage,cb)==Status::Ok);
    check(stage.prepare_collection(2,5,cb)==Status::LimitExceeded);
    check(stage.commit()==Status::Precondition);
    stage.abort();
    check(root.item_count(member(9),count,cb)==Status::Ok && count==2);
    // Unknown required default: 명시된 모든 leaf를 먼저 채우고, 누락 시 실패한다.
    MemberDefaultBuilder compound_defaults(compound_arena);
    compound_defaults.mark_unknown_member({1,0});
    DeclarationMetadataParts compound_parts;compound_parts.defaults=compound_defaults.freeze();
    const auto compound_metadata=std::make_shared<const DeclarationMetadata>(compound_arena,compound_parts);
    ValueLayout unknown_layout;
    check(ValueLayout::compile(TypeRef(compound_arena,2,compound_metadata),cb,unknown_layout)==Status::Ok);
    const ValueSelector second_number{{IndexSelector{1},MemberSelector{7}}};
    check(NativeData::create(unknown_layout,{{second_number,{Kind::Int32,std::int64_t{2}}},
        {number,{Kind::Int32,std::int64_t{1}}}},composite_limits,cb,root)==Status::Ok);
    check(root.item_count({},count,cb)==Status::Ok && count==2);
    check(NativeData::create(unknown_layout,{{second_number,{Kind::Int32,std::int64_t{2}}}},
        composite_limits,cb,root)==Status::InsufficientInformation);
    check(root.read(number,value,cb)==Status::Ok && std::get<std::int64_t>(value.scalar)==1);
    // 문자열 원소는 UTF validation, bound 및 owner quota를 공통 사용한다.
    TypeArenaBuilder text_builder({{5,8},10000});
    for(unsigned i=0;i<5;++i) text_builder.reserve_node();
    text_builder.define_node(0,StringSpec{Kind::String8,64});
    text_builder.define_node(1,StringSpec{Kind::String16,64});
    text_builder.define_node(2,AliasSpec{"Label",0});
    text_builder.define_node(3,SequenceSpec{2,4});
    text_builder.define_node(4,ArraySpec{1,{2}});
    const auto text_arena=text_builder.freeze();
    MemberDefaultBuilder text_defaults(text_arena);
    text_defaults.add_alias(2,AnnotationValue{std::string("default")});
    DeclarationMetadataParts text_parts;text_parts.defaults=text_defaults.freeze();
    const auto text_metadata=std::make_shared<const DeclarationMetadata>(text_arena,text_parts);
    auto tb=enough();
    ValueLayout text_seq,text_array;
    check(ValueLayout::compile(TypeRef(text_arena,3,text_metadata),tb,text_seq)==Status::Ok);
    check(ValueLayout::compile(TypeRef(text_arena,4,text_metadata),tb,text_array)==Status::Ok);
    const ValueSelector text0{{IndexSelector{0}}},text2{{IndexSelector{2}}};
    check(NativeData::create(text_seq,{{text2,{Kind::String8,std::string("last")}}},
        composite_limits,tb,root)==Status::Ok);
    check(root.item_count({},count,tb)==Status::Ok && count==3);
    check(root.read(text0,value,tb)==Status::Ok && std::get<std::string>(value.scalar)=="default");
    check(root.resize({},4,tb)==Status::Ok);
    check(root.write(text0,{Kind::String8,std::string("changed")},tb)==Status::Ok);
    check(root.bind_read(text_seq,bound)==Status::Ok);
    check(root.write(text0,{Kind::String8,std::string(65,'x')},tb)==Status::LimitExceeded);
    check(root.write(text0,{Kind::String8,std::string(1,static_cast<char>(0xff))},tb)==Status::InvalidArgument);
    check(bound.collection_value(1,0,value,tb)==Status::Ok && std::get<std::string>(value.scalar)=="changed");
    check(root.clone(tb,copy)==Status::Ok);
    check(copy.replace_collection({},{{Kind::String8,std::string("new")}},tb)==Status::Ok);
    check(root.item_count({},count,tb)==Status::Ok && count==4);
    std::vector<ValueInput> strings;
    check(copy.read_collection_as({},Kind::String8,tb,strings)==Status::Ok && strings.size()==1);
    check(root.begin_write(text_seq,stage,tb)==Status::Ok);
    check(stage.prepare_collection(1,1,tb)==Status::Ok);
    check(stage.write_collection_value(1,0,{Kind::String8,std::string("staged")},tb)==Status::Ok);
    stage.abort();
    check(bound.collection_count(1,count,tb)==Status::Ok && count==4);
    check(NativeData::create(text_array,{},composite_limits,tb,root)==Status::Ok);
    check(root.item_count({},count,tb)==Status::Ok && count==2);
    check(root.write(text0,{Kind::String16,std::u16string(u"한글")},tb)==Status::Ok);
    check(root.read(text0,value,tb)==Status::Ok && std::get<std::u16string>(value.scalar)==u"한글");
    check(root.resize({},1,tb)==Status::Unsupported);
    check(root.replace_collection({},{{Kind::String16,std::u16string(u"x")}},tb)==Status::LimitExceeded);
    // scalar map: 키 조회는 삽입하지 않으며, 명시 삽입 및 stage 후보만 새 entry 생성.
    TypeArenaBuilder map_builder({{8,12},10000});
    for(unsigned i=0;i<8;++i) map_builder.reserve_node();
    map_builder.define_node(0,PrimitiveSpec{Kind::Int32});
    map_builder.define_node(1,StringSpec{Kind::String8,32});
    map_builder.define_node(2,MapSpec{0,1,2});
    map_builder.define_node(3,MapSpec{1,0,4});
    map_builder.define_node(4,StructSpec{"Maps",AggregateExt::Final,{},{{1,"numbers",2},{2,"names",3}}});
    map_builder.define_node(5,StructSpec{"MapTrack",AggregateExt::Final,{},{{7,"id",0},{8,"texts",2,false,true,false}}});
    map_builder.define_node(6,MapSpec{1,5,4});
    map_builder.define_node(7,MapSpec{0,0,2});
    const auto ma=map_builder.freeze();
    auto mb=enough();
    ValueLayout map_layout,maps_layout;
    check(ValueLayout::compile(TypeRef(ma,2),mb,map_layout)==Status::Ok);
    check(ValueLayout::compile(TypeRef(ma,4),mb,maps_layout)==Status::Ok);
    const MapKey key1{Kind::Int32,std::int64_t{1}},key2{Kind::Int32,std::int64_t{2}};
    const ValueSelector keypath{{key1}},keypath2{{key2}};
    // 전용 Int32 map 없이 공통 key/value 경로로 삽입·조회·변경·삭제·한도를 검증한다.
    // 삭제된 값은 NotFound이며 다른 표본에 대한 key 자체는 authority handle이 아니다.
    ValueLayout int_map;
    check(ValueLayout::compile(TypeRef(ma,7),mb,int_map)==Status::Ok);
    NativeData numbers;
    check(NativeData::create(int_map,{},composite_limits,mb,numbers)==Status::Ok);
    check(numbers.read(keypath,value,mb)==Status::NotFound);
    check(numbers.insert_map({},key1,{Kind::Int32,std::int64_t{42}},mb)==Status::Ok);
    check(numbers.insert_map({},key1,{Kind::Int32,std::int64_t{99}},mb)==Status::InvalidArgument);
    check(numbers.write(keypath,{Kind::Int32,std::int64_t{-7}},mb)==Status::Ok);
    check(numbers.insert_map({},key2,{Kind::Int32,std::int64_t{8}},mb)==Status::Ok);
    check(numbers.insert_map({},MapKey{Kind::Int32,std::int64_t{3}},{Kind::Int32,std::int64_t{9}},mb)==Status::LimitExceeded);
    check(numbers.read(keypath,value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==-7);
    check(numbers.erase(keypath,mb)==Status::Ok);
    check(numbers.read(keypath,value,mb)==Status::NotFound);
    check(numbers.read(keypath2,value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==8);
    check(numbers.insert_map({},key1,{Kind::Int32,std::int64_t{11}},mb)==Status::Ok);
    check(numbers.read(keypath,value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==11);
    check(numbers.item_count({},count,mb)==Status::Ok && count==2);
    check(NativeData::create(map_layout,{},composite_limits,mb,root)==Status::Ok);
    check(root.read(keypath,value,mb)==Status::NotFound);
    check(root.write(keypath,{Kind::String8,std::string("a")},mb)==Status::NotFound);
    check(root.insert_map({},key1,{Kind::String8,std::string("a")},mb)==Status::Ok);
    check(root.insert_map({},key1,{Kind::String8,std::string("duplicate")},mb)==Status::InvalidArgument);
    check(root.insert_map({},key2,{Kind::String8,std::string("b")},mb)==Status::Ok);
    check(root.insert_map({},MapKey{Kind::Int32,std::int64_t{3}},{Kind::String8,std::string("c")},mb)==Status::LimitExceeded);
    check(root.item_count({},count,mb)==Status::Ok && count==2);
    check(root.read(keypath,value,mb)==Status::Ok && std::get<std::string>(value.scalar)=="a");
    check(root.bind_read(map_layout,bound)==Status::Ok);
    MapKey exported{};
    check(bound.map_scalar_entry(1,0,exported,value,mb)==Status::Ok &&
        std::get<std::int64_t>(exported.value)==1 && std::get<std::string>(value.scalar)=="a");
    check(root.clone(mb,copy)==Status::Ok);
    check(copy.erase(keypath,mb)==Status::Ok);
    check(copy.read(keypath,value,mb)==Status::NotFound);
    check(copy.read(keypath2,value,mb)==Status::Ok && std::get<std::string>(value.scalar)=="b");
    check(root.begin_write(map_layout,stage,mb)==Status::Ok);
    check(stage.write_map_scalar(1,key1,{Kind::String8,std::string("staged")},mb)==Status::Ok);
    stage.abort();
    check(root.read(keypath,value,mb)==Status::Ok && std::get<std::string>(value.scalar)=="a");
    const MapKey name{Kind::String8,std::string("alpha")};
    const ValueSelector namepath{{MemberSelector{2},name}};
    check(NativeData::create(maps_layout,{{namepath,{Kind::Int32,std::int64_t{17}}}},
        composite_limits,mb,root)==Status::Ok);
    check(root.read(namepath,value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(root.loan(member(2),LoanMode::ReadWrite,lease,mb)==Status::Ok);
    check(lease.write(ValueSelector{{name}},{Kind::Int32,std::int64_t{18}},mb)==Status::Ok);
    const MapKey name2{Kind::String8,std::string("beta")};
    check(lease.insert_map({},name2,{Kind::Int32,std::int64_t{19}},mb)==Status::Ok);
    check(lease.erase(ValueSelector{{name2}},mb)==Status::Ok);
    check(root.return_loan(lease)==Status::Ok);
    check(root.read(namepath,value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==18);
    check(root.insert_map(member(2),MapKey{Kind::String8,std::string(1,static_cast<char>(0xff))},
        {Kind::Int32,std::int64_t{1}},mb)==Status::InvalidArgument);
    // compound Map value: 명시 하위 경로의 optional/map entry 생성 및 stage 접근.
    ValueLayout compound_map;
    check(ValueLayout::compile(TypeRef(ma,6),mb,compound_map)==Status::Ok);
    const ValueSelector map_number{{name,MemberSelector{7}}};
    const ValueSelector nested_map_value{{name,MemberSelector{8},key1}};
    check(NativeData::create(compound_map,{{nested_map_value,{Kind::String8,std::string("nested")}},
        {map_number,{Kind::Int32,std::int64_t{31}}}},composite_limits,mb,root)==Status::Ok);
    check(root.item_count({},count,mb)==Status::Ok && count==1);
    check(root.read(map_number,value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==31);
    check(root.read(nested_map_value,value,mb)==Status::Ok && std::get<std::string>(value.scalar)=="nested");
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==3);
    check(root.bind_read(compound_map,bound)==Status::Ok);
    std::uint64_t map_child=0;
    check(bound.map_entry(1,0,exported,map_child,mb)==Status::Ok && map_child==2);
    check(root.loan(ValueSelector{{name}},LoanMode::ReadWrite,lease,mb)==Status::Ok);
    check(lease.write(member(7),{Kind::Int32,std::int64_t{32}},mb)==Status::Ok);
    check(root.return_loan(lease)==Status::Ok);
    check(root.insert_map_child({},name2,mb)==Status::Ok);
    check(root.insert_map_child({},name2,mb)==Status::InvalidArgument);
    check(root.begin_write(compound_map,stage,mb)==Status::Ok);
    std::uint64_t stage_child=0;
    check(stage.prepare_map_entry(1,name2,stage_child,mb)==Status::Ok);
    check(stage_child>map_child);
    const auto& map_nodes=*compound_map.nodes();
    const LayoutAddress map_id{compound_map.identity(),*map_nodes[compound_map.root()].element,0};
    check(stage.write_slot(stage_child,map_id,{Kind::Int32,std::int64_t{44}},mb)==Status::Ok);
    check(stage.commit()==Status::Ok);
    check(root.read(ValueSelector{{name2,MemberSelector{7}}},value,mb)==Status::Ok && std::get<std::int64_t>(value.scalar)==44);
    check(root.erase(ValueSelector{{name}},mb)==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==2);
    check(root.read(map_number,value,mb)==Status::NotFound);
    check(root.insert_map_child({},name,mb)==Status::Ok);
    check(root.bind_read(compound_map,bound)==Status::Ok);
    std::uint64_t reinserted=0;
    check(bound.map_entry(1,1,exported,reinserted,mb)==Status::Ok && reinserted>stage_child);
    auto map_limit=composite_limits;map_limit.max_live_instances=2;
    check(NativeData::create(compound_map,{{nested_map_value,{Kind::String8,std::string("nested")}}},
        map_limit,mb,root)==Status::LimitExceeded);
    check(bound.collection_count(1,count,mb)==Status::Ok && count==2);
    // RFA-003i2: 긴 문자열 key는 lookup에서 domain을 한 번 검사하고
    // 신규 owner slot에 한 번만 복사. scalar/compound value 모두 같은 key 경로.
    for(auto key_kind:{Kind::String8,Kind::String16}) {
        TypeArenaBuilder kb({{5,6},1000});for(unsigned i=0;i<5;++i)kb.reserve_node();
        kb.define_node(0,StringSpec{key_kind,70000});
        kb.define_node(1,PrimitiveSpec{Kind::Int32});
        kb.define_node(2,StructSpec{"KeyValue",AggregateExt::Final,{},{{1,"number",1}}});
        kb.define_node(3,MapSpec{0,1,2});kb.define_node(4,MapSpec{0,2,2});
        const auto ka=kb.freeze();
        const auto make_key=[&](std::size_t n,char c)->MapKey {
            if(key_kind==Kind::String8)return {key_kind,std::string(n,c)};
            return {key_kind,std::u16string(n,static_cast<char16_t>(c))};
        };
        const auto key=make_key(70000,'k');
        const ValueSelector path{{key}};
        const ValueInput integer{Kind::Int32,std::int64_t{17}};
        for(NodeId node:{3u,4u}) {
            auto work=enough();ValueLayout kl;
            check(ValueLayout::compile(TypeRef(ka,node),work,kl)==Status::Ok);
            NativeData data;
            check(NativeData::create(kl,{},composite_limits,work,data)==Status::Ok);
            OperationBudget tight({150000,150000,64,150000});
            const auto inserted=node==3?data.insert_map({},key,integer,tight):
                data.insert_map_child({},key,tight);
            check(inserted==Status::Ok);
            if(node==4) {
                auto field=path;field.path.emplace_back(MemberSelector{1});
                check(data.write(field,integer,work)==Status::Ok);
            }
            ConstBoundAccess unchanged;check(data.bind_read(kl,unchanged)==Status::Ok);
            auto invalid=make_key(1,'x');
            if(key_kind==Kind::String8)std::get<std::string>(invalid.value)[0]='\0';
            else std::get<std::u16string>(invalid.value)[0]=0xd800;
            for(const auto& bad:{invalid,make_key(70001,'z'),key}){
                const auto status=node==3?data.insert_map({},bad,integer,work):
                    data.insert_map_child({},bad,work);
                check(status==Status::InvalidArgument || status==Status::LimitExceeded);
                check(unchanged.collection_count(1,count,work)==Status::Ok && count==1);
            }
            auto field=path;if(node==4)field.path.emplace_back(MemberSelector{1});
            check(data.read(field,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
        }
    }
    // Union의 discriminator/active branch는 같은 후보로 변경한다.
    TypeArenaBuilder union_builder({{5,12},10000});
    for(unsigned i=0;i<5;++i) union_builder.reserve_node();
    union_builder.define_node(0,PrimitiveSpec{Kind::Int32});
    union_builder.define_node(1,StringSpec{Kind::String8,32});
    union_builder.define_node(2,StructSpec{"BranchData",AggregateExt::Final,{},{{7,"number",0}}});
    union_builder.define_node(3,UnionSpec{"Choice",AggregateExt::Mutable,0,{
        {1,"a",0,{{std::int64_t{0},std::int64_t{1}}}},
        {2,"b",1,{{std::int64_t{2}}}},
        {3,"c",2,{{std::int64_t{3}}}},
        {4,"d",2,{{std::int64_t{4}}}}}});
    union_builder.define_node(4,StructSpec{"UnionRoot",AggregateExt::Final,{},{{9,"choice",3}}});
    const auto ua=union_builder.freeze();
    auto ub=enough();
    ValueLayout ul,ur;
    check(ValueLayout::compile(TypeRef(ua,3),ub,ul)==Status::Ok);
    check(ValueLayout::compile(TypeRef(ua,4),ub,ur)==Status::Ok);
    {
        auto tight=composite_limits;tight.max_live_instances=2;
        NativeData switching;
        check(NativeData::create(ul,{},tight,ub,switching)==Status::Ok);
        for(std::int64_t i=0;i<12;++i){
            const auto label=3+i%2;
            check(switching.select_union({},{Kind::Int32,label},ub)==Status::Ok);
            check(switching.storage_usage(usage)==Status::Ok && usage.live_instances==2);
            check(switching.read(nested(static_cast<MemberId>(label),7),value,ub)==Status::Ok &&
                  std::get<std::int64_t>(value.scalar)==0);
        }
    }
    const ValueSelector disc{{DiscriminatorSelector{}}};
    check(NativeData::create(ul,{},composite_limits,ub,root)==Status::Ok);
    check(root.item_count({},count,ub)==Status::Ok && count==2);
    check(root.read(disc,value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
    check(root.write(member(1),{Kind::Int32,std::int64_t{21}},ub)==Status::Ok);
    check(root.select_union({}, {Kind::Int32,std::int64_t{1}},ub)==Status::Ok);
    check(root.read(member(1),value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==21);
    check(root.write(disc,{Kind::Int32,std::int64_t{2}},ub)==Status::Ok);
    check(root.read(member(1),value,ub)==Status::NotFound);
    check(root.write(member(1),{Kind::Int32,std::int64_t{9}},ub)==Status::NotFound);
    check(root.write(member(2),{Kind::String8,std::string("selected")},ub)==Status::Ok);
    check(root.bind_read(ul,bound)==Status::Ok);
    check(root.select_union({}, {Kind::Boolean,true},ub)==Status::InvalidArgument);
    check(bound.union_discriminator(1,value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==2);
    LayoutAddress branch2{};
    check(ul.resolve_declared(2,branch2)==Status::Ok);
    check(bound.read_union_scalar(1,branch2,value,ub)==Status::Ok && std::get<std::string>(value.scalar)=="selected");
    check(root.select_union({}, {Kind::Int32,std::int64_t{3}},ub)==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==2);
    check(root.loan(member(3),LoanMode::ReadWrite,lease,ub)==Status::Ok);
    check(lease.write(member(7),{Kind::Int32,std::int64_t{99}},ub)==Status::Ok);
    check(root.return_loan(lease)==Status::Ok);
    check(root.clone(ub,copy)==Status::Ok);
    check(root.select_union({}, {Kind::Int32,std::int64_t{8}},ub)==Status::Ok);
    check(root.item_count({},count,ub)==Status::Ok && count==1);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
    check(root.read(member(3),value,ub)==Status::NotFound);
    check(copy.read(nested(3,7),value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==99);
    check(root.begin_write(ul,stage,ub)==Status::Ok);
    check(stage.select_union(1,{Kind::Int32,std::int64_t{2}},ub)==Status::Ok);
    check(stage.write_union_scalar(1,branch2,{Kind::String8,std::string("commit")},ub)==Status::Ok);
    check(stage.commit()==Status::Ok);
    check(root.read(member(2),value,ub)==Status::Ok && std::get<std::string>(value.scalar)=="commit");
    // 입력 순서와 무관하게 discriminator를 먼저 선택하고 활성 leaf 초기값을 채운다.
    const ValueSelector nested_disc{{MemberSelector{9},DiscriminatorSelector{}}};
    const ValueSelector nested_branch{{MemberSelector{9},MemberSelector{3},MemberSelector{7}}};
    check(NativeData::create(ur,{{nested_branch,{Kind::Int32,std::int64_t{77}}},
        {nested_disc,{Kind::Int32,std::int64_t{3}}}},composite_limits,ub,root)==Status::Ok);
    check(root.read(nested_branch,value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);
    check(root.read(nested_disc,value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==3);
    check(NativeData::create(ul,{{disc,{Kind::Int32,std::int64_t{2}}},
        {disc,{Kind::Int32,std::int64_t{2}}}},composite_limits,ub,root)==Status::InvalidArgument);
    check(NativeData::create(ul,{{disc,{Kind::Int32,std::int64_t{2}}},
        {member(1),{Kind::Int32,std::int64_t{7}}}},composite_limits,ub,root)==Status::NotFound);
    check(root.read(nested_branch,value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==77);

    // B08/B09: sequence -> mutable union -> sequence, 별도 layout, branch 전환 및 원자적 발행.
    {
        auto work=enough();
        TypeArenaBuilder b({{11,12},10000});
        for(unsigned i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,SequenceSpec{0,4});
        b.define_node(2,UnionSpec{"Payload",AggregateExt::Mutable,0,{
            {1,"number",0,{{std::int64_t{0}}}},
            {2,"values",1,{{std::int64_t{1}}}}}});
        b.define_node(3,SequenceSpec{2,4});
        const auto unionArena=b.freeze();
        ValueLayout writer,reader;
        check(ValueLayout::compile(TypeRef(unionArena,3),work,writer)==Status::Ok);
        check(ValueLayout::compile(TypeRef(unionArena,3),work,reader)==Status::Ok);
        NativeData from,to;
        check(NativeData::create(writer,{},composite_limits,work,from)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,to)==Status::Ok);
        const ValueSelector u0{{IndexSelector{0}}},u1{{IndexSelector{1}}};
        const ValueSelector branchValues{{IndexSelector{0},MemberSelector{2}}};
        const ValueSelector first_value{{IndexSelector{0},MemberSelector{2},IndexSelector{0}}};
        check(from.resize({},2,work)==Status::Ok);
        check(from.select_union(u0,{Kind::Int32,std::int64_t{1}},work)==Status::Ok);
        check(from.resize(branchValues,2,work)==Status::Ok);
        check(from.write(first_value,{Kind::Int32,std::int64_t{42}},work)==Status::Ok);
        check(from.select_union(u1,{Kind::Int32,std::int64_t{8}},work)==Status::Ok);
        check(to.resize({},1,work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan)==Status::Ok);
        check(NativeConversion::execute(plan,to,from,work)==Status::Ok);
        check(to.item_count({},count,work)==Status::Ok && count==2);
        check(to.item_count(branchValues,count,work)==Status::Ok && count==2);
        check(to.read(first_value,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
        check(to.item_count(u1,count,work)==Status::Ok && count==1);
        ConstBoundAccess prior;
        check(to.bind_read(reader,prior)==Status::Ok);
        check(from.write(first_value,{Kind::Int32,std::int64_t{88}},work)==Status::Ok);
        auto trial=enough();
        {FailAllocation fail(0);check(NativeConversion::execute(plan,to,from,trial)==Status::NoMemory);}
        check(prior.collection_count(1,count,work)==Status::Ok && count==2);
        check(to.read(first_value,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
    }

    // DCR-598: repeated native pairs are finite plans, optional absence terminates execution.
    {
        auto work=enough();
        TypeArenaBuilder b({{41,42},10000});
        b.reserve_node();b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"Node",AggregateExt::Mutable,{},{
            {1,"value",0},{2,"next",1,false,true,false,true}}});
        const auto mapArena=b.freeze();
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(mapArena,1),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(mapArena,1),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        check(src.ensure_optional(member(2),work)==Status::Ok);
        check(src.write(nested(2,1),{Kind::Int32,std::int64_t{71}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(dst.read(nested(2,1),value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==71);
        check(src.erase(member(2),work)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(dst.read(nested(2,1),value,work)==Status::NotFound);
    }
    {
        auto work=enough();
        TypeArenaBuilder rb({{45,46},10000}),wb({{45,47},10000});
        for(auto* b:{&rb,&wb}){
            b->reserve_node();b->reserve_node();
            b->define_node(0,PrimitiveSpec{Kind::Int32});
        }
        rb.define_node(1,UnionSpec{"Choice",AggregateExt::Mutable,0,{
            {1,"common",0,{{std::int64_t{0}}}},{2,"split",0,{{std::int64_t{1}}}}}});
        wb.define_node(1,UnionSpec{"Choice",AggregateExt::Mutable,0,{
            {1,"common",0,{{std::int64_t{0},std::int64_t{1}}}}}});
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),1),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),1),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        check(src.select_union({},{Kind::Int32,std::int64_t{1}},work)==Status::Ok);
        check(src.write(member(1),{Kind::Int32,std::int64_t{87}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(dst.read(member(2),value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==87);
        check(dst.read(member(1),value,work)==Status::NotFound);
    }
    // A nested holder must preserve its declared key even if MUTABLE fields move.
    {
        auto work=enough();
        TypeArenaBuilder rb({{51,52},10000}),wb({{51,53},10000});
        for(auto* b:{&rb,&wb}){
            for(unsigned i=0;i<3;++i)b->reserve_node();
            b->define_node(0,PrimitiveSpec{Kind::Int32});
            b->define_node(2,StructSpec{"Envelope",AggregateExt::Final,{},{{1,"nested",1,true,false,true}}});
        }
        rb.define_node(1,StructSpec{"Item",AggregateExt::Mutable,{},{{7,"id",0,true,false,true},{8,"data",0}}});
        wb.define_node(1,StructSpec{"Item",AggregateExt::Mutable,{},{{8,"data",0},{7,"id",0,true,false,true}}});
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),2),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),2),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        check(src.write(nested(1,7),{Kind::Int32,std::int64_t{31}},work)==Status::Ok);
        check(src.write(nested(1,8),{Kind::Int32,std::int64_t{33}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(dst.read(nested(1,7),value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==31);
        check(dst.read(nested(1,8),value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==33);
    }
    // The writer-only enum literal maps to the reader default. Its structure
    // must be proved independently of the common scalar case.
    {
        auto work=enough();
        TypeArenaBuilder rb({{48,49},10000}),wb({{48,50},10000});
        for(auto* b:{&rb,&wb}){
            for(unsigned i=0;i<4;++i)b->reserve_node();
            b->define_node(0,PrimitiveSpec{Kind::Int32});
            b->define_node(2,StructSpec{"Payload",AggregateExt::Appendable,{},{{7,"number",0}}});
        }
        rb.define_node(1,EnumSpec{"Mode",8,Extensibility::Appendable,{{"A",1},{"B",2,true}}});
        wb.define_node(1,EnumSpec{"Mode",8,Extensibility::Appendable,{{"A",1},{"B",2,true},{"C",3}}});
        UnionSpec r{"Choice",AggregateExt::Mutable,1,{
            {1,"common",0,{{std::int64_t{1}}}},{2,"fallback",2,{{std::int64_t{2}}}}}};
        r.discriminator_try_construct=TryConstruct::UseDefault;
        rb.define_node(3,std::move(r));
        wb.define_node(3,UnionSpec{"Choice",AggregateExt::Mutable,1,{
            {1,"common",0,{{std::int64_t{1}}}},{3,"extra",2,{{std::int64_t{3}}}}}});
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),3),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),3),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        check(src.select_union({},{Kind::Enum,std::int64_t{3}},work)==Status::Ok);
        check(src.write(nested(3,7),{Kind::Int32,std::int64_t{87}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(dst.read(nested(2,7),value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==87);
    }
    // DCR-600: Map TRIM keeps writer order. Failed element construction resets
    // the enclosing sequence without losing successfully converted siblings.
    {
        auto work=enough();
        TypeArenaBuilder rb({{51,52},10000}),wb({{51,53},10000});
        for(auto* b:{&rb,&wb}){
            for(unsigned i=0;i<5;++i)b->reserve_node();
            b->define_node(0,PrimitiveSpec{Kind::Int32});
            b->define_node(1,StringSpec{Kind::String8,b==&rb?2u:8u});
            b->define_node(2,SequenceSpec{1,4});
            b->define_node(3,MapSpec{0,0,b==&rb?1u:3u});
            b->define_node(4,StructSpec{"Envelope",AggregateExt::Mutable,{},{
                {1,"labels",2,false,false,false,false,TryConstruct::UseDefault},
                {2,"lookup",3,false,false,false,false,TryConstruct::Trim}}});
        }
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),4),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),4),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        check(dst.resize(member(1),4,work)==Status::Ok);
        check(dst.insert_map(member(2),key1,{Kind::Int32,std::int64_t{9}},work)==Status::Ok);
        check(src.resize(member(1),2,work)==Status::Ok);
        check(src.write(element(member(1),1),{Kind::String8,std::string("long")},work)==Status::Ok);
        check(src.insert_map(member(2),key2,{Kind::Int32,std::int64_t{72}},work)==Status::Ok);
        check(src.insert_map(member(2),key1,{Kind::Int32,std::int64_t{71}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(dst.item_count(member(1),count,work)==Status::Ok && count==0);
        check(dst.item_count(member(2),count,work)==Status::Ok && count==1);
        check(dst.read(ValueSelector{{MemberSelector{2},key1}},value,work)==Status::NotFound);
        check(dst.read(ValueSelector{{MemberSelector{2},key2}},value,work)==Status::Ok &&
              std::get<std::int64_t>(value.scalar)==72);
    }
    // DCR-616: a key mismatch fails the map, never an individual key.
    for(const auto policy:{TryConstruct::UseDefault,TryConstruct::Discard,TryConstruct::Trim}){
        auto work=enough();
        TypeArenaBuilder rb({{65,66},10000}),wb({{65,67},10000});
        for(auto* b:{&rb,&wb}){
            for(unsigned i=0;i<4;++i)b->reserve_node();
            b->define_node(0,PrimitiveSpec{Kind::Int32});
            b->define_node(1,StringSpec{Kind::String8,b==&rb?2u:8u});
            b->define_node(2,MapSpec{1,0,b==&rb && policy==TryConstruct::Trim?1u:4u});
            b->define_node(3,StructSpec{"Dictionary",AggregateExt::Mutable,{},{
                {1,"entries",2,false,false,false,false,policy}}});
        }
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),3),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),3),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        const MapKey good{Kind::String8,std::string("ab")},bad{Kind::String8,std::string("abc")};
        check(src.insert_map(member(1),good,{Kind::Int32,std::int64_t{7}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        check(src.insert_map(member(1),bad,{Kind::Int32,std::int64_t{8}},work)==Status::Ok);
        const auto conversionStatus=NativeConversion::execute(plan,dst,src,work);
        if(policy==TryConstruct::UseDefault){
            check(conversionStatus==Status::Ok && dst.item_count(member(1),count,work)==Status::Ok && count==0);
        }else{
            check(conversionStatus==Status::LimitExceeded);
            check(dst.read(ValueSelector{{MemberSelector{1},good}},value,work)==Status::Ok &&
                  std::get<std::int64_t>(value.scalar)==7);
        }
    }
    // DCR-595: USE_DEFAULT는 collection extent/key를 유지하고 reader 선언의 기본값을 사용한다.
    {
        auto work=enough();
        TypeArenaBuilder rb({{21,22},10000}),wb({{21,23},10000});
        const CollectionFlags use_default{TryConstruct::UseDefault,false};
        for(auto* b:{&rb,&wb})for(unsigned i=0;i<7;++i)b->reserve_node();
        rb.define_node(0,EnumSpec{"State",8,Extensibility::Appendable,{{"A",1},{"B",2,true}}});
        wb.define_node(0,EnumSpec{"State",8,Extensibility::Appendable,{{"A",1},{"B",2,true},{"C",3}}});
        for(auto* b:{&rb,&wb}){
            b->define_node(1,PrimitiveSpec{Kind::Int32});
            b->define_node(2,SequenceSpec{0,4,use_default});
            b->define_node(3,MapSpec{1,0,4,{},use_default});
        }
        rb.define_node(4,StringSpec{Kind::String8,2});
        wb.define_node(4,StringSpec{Kind::String8,8});
        for(auto* b:{&rb,&wb}){
            b->define_node(5,AliasSpec{"Label",4});
            b->define_node(6,MapSpec{1,5,4,{},use_default});
        }
        const auto ra=rb.freeze(),wa=wb.freeze();
        MemberDefaultBuilder readerDefaults(ra);
        readerDefaults.add_alias(5,AnnotationValue{std::string("ok")});
        DeclarationMetadataParts readerParts;readerParts.defaults=readerDefaults.freeze();
        const auto readerMetadata=std::make_shared<const DeclarationMetadata>(ra,readerParts);
        const MapKey key{Kind::Int32,std::int64_t{7}};
        const ValueSelector map_value{{key}},at0{{IndexSelector{0}}};
        for(NodeId node:{2u,3u,6u}){
            ValueLayout reader,writer;
            check(ValueLayout::compile(TypeRef(ra,node,readerMetadata),work,reader)==Status::Ok);
            check(ValueLayout::compile(TypeRef(wa,node),work,writer)==Status::Ok);
            NativeData src,dst;
            check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
            check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
            const ValueInput invalid_for_reader=node==6?ValueInput{Kind::String8,std::string("writer")}:
                ValueInput{Kind::Enum,std::int64_t{3}};
            if(node==2){
                check(src.resize({},1,work)==Status::Ok);
                check(src.write(at0,invalid_for_reader,work)==Status::Ok);
            }else check(src.insert_map({},key,invalid_for_reader,work)==Status::Ok);
            NativeConversionPlan plan;
            check(NativeConversionPlan::make(reader,writer,work,plan)==Status::Ok);
            check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
            check(dst.item_count({},count,work)==Status::Ok && count==1);
            check(dst.read(node==2?at0:map_value,value,work)==Status::Ok);
            if(node==6)check(std::get<std::string>(value.scalar)=="ok");
            else check(std::get<std::int64_t>(value.scalar)==2);
        }
    }

    // Unknown optional MU requires a sample check even for an external value.
    for(auto ext:{AggregateExt::Appendable,AggregateExt::Mutable}){
        auto work=enough();
        TypeArenaBuilder rb({{32,43},10000}),wb({{32,44},10000});
        for(auto* b:{&rb,&wb}){
            b->reserve_node();b->reserve_node();
            b->define_node(0,PrimitiveSpec{Kind::Int32});
        }
        rb.define_node(1,StructSpec{"Envelope",ext,{},{{1,"n",0}}});
        wb.define_node(1,StructSpec{"Envelope",ext,{},{{1,"n",0,false,false,false,true},
            {2,"extra",0,false,true,true,true}}});
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),1),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),1),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        NativeConversionPlan forward,reverse;
        check(NativeConversionPlan::make(reader,writer,work,forward,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversionPlan::make(writer,reader,work,reverse,RepresentationId::Xcdr2)==Status::Ok);
        check(src.write(member(1),{Kind::Int32,std::int64_t{7}},work)==Status::Ok);
        check(NativeConversion::execute(forward,dst,src,work)==Status::Ok);
        check(src.ensure_optional(member(2),work)==Status::Ok);
        check(src.write(member(1),{Kind::Int32,std::int64_t{8}},work)==Status::Ok);
        check(NativeConversion::execute(forward,dst,src,work)==Status::Unsupported);
        check(dst.read(member(1),value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==7);
        check(NativeConversion::execute(reverse,src,dst,work)==Status::Ok);
        check(src.read(member(2),value,work)==Status::NotFound);
    }

    // DCR-596: reader-only compound 복원은 내부 enum과 고정 배열에까지 선언 default를 전파한다.
    {
        auto work=enough();
        TypeArenaBuilder rb({{31,32},10000}),wb({{31,33},10000});
        for(unsigned i=0;i<5;++i)rb.reserve_node();
        rb.define_node(0,PrimitiveSpec{Kind::Int32});
        rb.define_node(1,EnumSpec{"Mode",8,Extensibility::Final,{{"A",3},{"B",5,true}}});
        rb.define_node(2,ArraySpec{1,{2}});
        rb.define_node(3,StructSpec{"Extra",AggregateExt::Final,{},{{1,"mode",1},{2,"modes",2}}});
        rb.define_node(4,StructSpec{"Root",AggregateExt::Mutable,{},{{1,"number",0},{2,"extra",3}}});
        wb.reserve_node();wb.reserve_node();
        wb.define_node(0,PrimitiveSpec{Kind::Int32});
        wb.define_node(1,StructSpec{"Root",AggregateExt::Mutable,{},{{1,"number",0}}});
        ValueLayout reader,writer;
        check(ValueLayout::compile(TypeRef(rb.freeze(),4),work,reader)==Status::Ok);
        check(ValueLayout::compile(TypeRef(wb.freeze(),1),work,writer)==Status::Ok);
        NativeData src,dst;
        check(NativeData::create(writer,{},composite_limits,work,src)==Status::Ok);
        check(NativeData::create(reader,{},composite_limits,work,dst)==Status::Ok);
        const ValueSelector mode{{MemberSelector{2},MemberSelector{1}}};
        const ValueSelector modes0{{MemberSelector{2},MemberSelector{2},IndexSelector{0}}};
        const ValueSelector modes1{{MemberSelector{2},MemberSelector{2},IndexSelector{1}}};
        check(dst.write(mode,{Kind::Enum,std::int64_t{3}},work)==Status::Ok);
        check(dst.write(modes0,{Kind::Enum,std::int64_t{3}},work)==Status::Ok);
        check(dst.write(modes1,{Kind::Enum,std::int64_t{3}},work)==Status::Ok);
        NativeConversionPlan plan;
        check(NativeConversionPlan::make(reader,writer,work,plan,RepresentationId::Xcdr2)==Status::Ok);
        check(NativeConversion::execute(plan,dst,src,work)==Status::Ok);
        for(const auto* p:{&mode,&modes0,&modes1})
            check(dst.read(*p,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==5);
        check(dst.clear(ClearMode::Value,member(2),work)==Status::Ok);
        for(const auto* p:{&mode,&modes0,&modes1})
            check(dst.read(*p,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==3);
    }

    // Bitset native 위치 접근: 상속 gap, signed width, 64-bit 경계와 원자성.
    TypeArenaBuilder bit_builder({{4,8},10000});
    for(unsigned i=0;i<4;++i) bit_builder.reserve_node();
    bit_builder.define_node(0,BitsetSpec{"BaseBits",8,{{"flag",0,1,Kind::Boolean},{"signed3",2,3,Kind::Int8}}});
    bit_builder.define_node(1,BitsetSpec{"MoreBits",64,{{"wide",0,64,Kind::UInt64}},0});
    bit_builder.define_node(2,StructSpec{"BitsRoot",AggregateExt::Final,{},{{1,"bits",1}}});
    bit_builder.define_node(3,SequenceSpec{1,2});
    const auto ba=bit_builder.freeze();
    auto bb=enough();
    ValueLayout bl,br,bs;
    check(ValueLayout::compile(TypeRef(ba,1),bb,bl)==Status::Ok);
    check(ValueLayout::compile(TypeRef(ba,2),bb,br)==Status::Ok);
    check(ValueLayout::compile(TypeRef(ba,3),bb,bs)==Status::Ok);
    check(NativeData::create(bl,{},composite_limits,bb,root)==Status::Ok);
    check(root.item_count({},count,bb)==Status::Ok && count==3);
    check(root.read_bitfield({},0,value,bb)==Status::Ok && !std::get<bool>(value.scalar));
    check(root.write_bitfield({},0,{Kind::Boolean,true},bb)==Status::Ok);
    check(root.write_bitfield({},2,{Kind::Int8,std::int64_t{-4}},bb)==Status::Ok);
    check(root.write_bitfield({},2,{Kind::Int8,std::int64_t{-5}},bb)==Status::InvalidArgument);
    check(root.read_bitfield({},2,value,bb)==Status::Ok && std::get<std::int64_t>(value.scalar)==-4);
    check(root.read_bitfield({},1,value,bb)==Status::NotFound);
    check(root.write_bitfield({},8,{Kind::UInt64,(std::numeric_limits<std::uint64_t>::max)()},bb)==Status::Ok);
    check(root.clone(bb,copy)==Status::Ok);
    check(copy.read_bitfield({},8,value,bb)==Status::Ok && std::get<std::uint64_t>(value.scalar)==(std::numeric_limits<std::uint64_t>::max)());
    check(root.begin_write(bl,stage,bb)==Status::Ok);
    check(stage.write_bitfield(1,0,{Kind::Boolean,false},bb)==Status::Ok);
    stage.abort();
    check(root.read_bitfield({},0,value,bb)==Status::Ok && std::get<bool>(value.scalar));
    check(NativeData::create(br,{},composite_limits,bb,root)==Status::Ok);
    check(root.loan(member(1),LoanMode::ReadWrite,lease,bb)==Status::Ok);
    check(lease.write_bitfield({},2,{Kind::Int8,std::int64_t{3}},bb)==Status::Ok);
    check(root.return_loan(lease)==Status::Ok);
    check(root.read_bitfield(member(1),2,value,bb)==Status::Ok && std::get<std::int64_t>(value.scalar)==3);
    check(NativeData::create(bs,{},composite_limits,bb,root)==Status::Ok);
    check(root.resize({},1,bb)==Status::Ok);
    const ValueSelector bit_index{{IndexSelector{0}}};
    check(root.write_bitfield(bit_index,0,{Kind::Boolean,true},bb)==Status::Ok);
    check(root.read_bitfield(bit_index,0,value,bb)==Status::Ok && std::get<bool>(value.scalar));
    // canonical key 문자열, alias 해소 및 정렬 인덱스와 삽입 순서 분리.
    MapKey parsed{};
    std::string formatted;
    check(parse_map_key(TypeRef(ma,0),"-17",mb,parsed)==Status::Ok);
    check(format_map_key(TypeRef(ma,0),parsed,mb,formatted)==Status::Ok && formatted=="-17");
    check(parse_map_key(TypeRef(ma,0),"017",mb,parsed)==Status::InvalidArgument);
    check(parse_map_key(TypeRef(ma,0),"-0",mb,parsed)==Status::InvalidArgument);
    check(parse_map_key(TypeRef(ma,0),"2147483648",mb,parsed)==Status::InvalidArgument);
    check(parse_map_key(TypeRef(text_arena,1),u8"한글\U0001f600",mb,parsed)==Status::Ok);
    check(format_map_key(TypeRef(text_arena,1),parsed,mb,formatted)==Status::Ok && formatted==u8"한글\U0001f600");
    check(NativeData::create(map_layout,{},composite_limits,mb,root)==Status::Ok);
    check(root.insert_map({},key2,{Kind::String8,std::string("two")},mb)==Status::Ok);
    check(root.insert_map({},key1,{Kind::String8,std::string("one")},mb)==Status::Ok);
    check(root.bind_read(map_layout,bound)==Status::Ok);
    check(bound.map_scalar_entry(1,0,exported,value,mb)==Status::Ok && std::get<std::int64_t>(exported.value)==2);
    check(root.read(keypath,value,mb)==Status::Ok && std::get<std::string>(value.scalar)=="one");
    check(root.erase(keypath2,mb)==Status::Ok);
    check(root.read(keypath,value,mb)==Status::Ok && std::get<std::string>(value.scalar)=="one");
    // branch+discriminator 명시 원자 쓰기, 불일치와 잘못된 값은 기존 root 보존.
    check(NativeData::create(ul,{},composite_limits,ub,root)==Status::Ok);
    std::optional<MemberId> active_branch;
    check(root.union_active_member({},active_branch,ub)==Status::Ok && active_branch==1u);
    check(root.write_union_branch({},2,{Kind::Int32,std::int64_t{1}},
        {Kind::String8,std::string("wrong")},ub)==Status::InvalidArgument);
    check(root.write_union_branch({},2,{Kind::Int32,std::int64_t{2}},
        {Kind::String8,std::string(33,'x')},ub)==Status::LimitExceeded);
    check(root.union_active_member({},active_branch,ub)==Status::Ok && active_branch==1u);
    check(root.write_union_branch({},2,{Kind::Int32,std::int64_t{2}},
        {Kind::String8,std::string("explicit")},ub)==Status::Ok);
    check(root.union_active_member({},active_branch,ub)==Status::Ok && active_branch==2u);
    check(root.read(member(2),value,ub)==Status::Ok && std::get<std::string>(value.scalar)=="explicit");
    check(root.begin_write(ul,stage,ub)==Status::Ok);
    check(stage.write_union_branch(1,1,{Kind::Int32,std::int64_t{1}},
        {Kind::Int32,std::int64_t{8}},ub)==Status::Ok);
    check(stage.commit()==Status::Ok);
    check(root.read(member(1),value,ub)==Status::Ok && std::get<std::int64_t>(value.scalar)==8);
    // Bitfield initial values: 명시 위치의 중복/폭 오류는 원본을 보존한다.
    const BitfieldInitialValues bit_initial{{{},0,{Kind::Boolean,true}},
        {{},2,{Kind::Int8,std::int64_t{-2}}}};
    check(NativeData::create_with_bitfields(bl,{},bit_initial,composite_limits,bb,root)==Status::Ok);
    check(root.read_bitfield({},2,value,bb)==Status::Ok && std::get<std::int64_t>(value.scalar)==-2);
    auto duplicate_bits=bit_initial;duplicate_bits.push_back(bit_initial[0]);
    check(NativeData::create_with_bitfields(bl,{},duplicate_bits,composite_limits,bb,root)==Status::InvalidArgument);
    check(root.read_bitfield({},0,value,bb)==Status::Ok && std::get<bool>(value.scalar));
    TypeArenaBuilder mask_builder({{2,2},1000});
    mask_builder.reserve_node();mask_builder.reserve_node();
    mask_builder.define_node(0,BitmaskSpec{"Mask",64,Extensibility::Final,{{"first",0},{"last",63}}});
    mask_builder.define_node(1,StructSpec{"MaskRoot",AggregateExt::Final,{},{{1,"mask",0}}});
    const auto mask_arena=mask_builder.freeze();
    ValueLayout ml,mrl;
    check(ValueLayout::compile(TypeRef(mask_arena,0),bb,ml)==Status::Ok);
    check(ValueLayout::compile(TypeRef(mask_arena,1),bb,mrl)==Status::Ok);
    check(NativeData::create(ml,{},composite_limits,bb,root)==Status::Ok);
    bool flag=false;std::uint32_t position=0;
    check(root.bitmask_flag_by_name({},"last",position,bb)==Status::Ok && position==63);
    check(root.write_bitmask_flag({},63,true,bb)==Status::Ok);
    check(root.write_bitmask_flag({},17,true,bb)==Status::Ok);
    check(root.read_bitmask_flag({},17,flag,bb)==Status::Ok && flag);
    check(root.item_count({},count,bb)==Status::Ok && count==1);
    check(root.write_bitmask_flag({},64,true,bb)==Status::NotFound);
    check(root.write_bitmask_flag({},0,true,bb)==Status::Ok);
    check(root.item_count({},count,bb)==Status::Ok && count==2);
    check(NativeData::create(mrl,{},composite_limits,bb,root)==Status::Ok);
    check(root.write_bitmask_flag(member(1),63,true,bb)==Status::Ok);
    check(root.read_bitmask_flag(member(1),63,flag,bb)==Status::Ok && flag);
    check(root.bitmask_item_count(member(1),count,bb)==Status::Ok && count==1);
    // Optional의 부재 조회/명시 생성/삭제 및 stage abort는 일관된 상태를 유지한다.
    auto option_limits=limits;option_limits.max_live_instances=5;
    check(NativeData::create(layout,{},option_limits,budget,root)==Status::Ok);
    bool present=true;
    check(root.optional_present(member(3),present,budget)==Status::Ok && !present);
    check(root.ensure_optional(member(3),budget)==Status::Ok);
    check(root.optional_present(member(3),present,budget)==Status::Ok && present);
    check(root.item_count(member(3),count,budget)==Status::Ok && count==0);
    check(root.ensure_optional(member(3),budget)==Status::Ok);
    check(root.erase(member(3),budget)==Status::Ok);
    check(root.optional_present(member(3),present,budget)==Status::Ok && !present);
    optional_addr={};
    check(layout.resolve_declared(3,optional_addr)==Status::Ok);
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.ensure_optional(1,optional_addr,budget)==Status::Ok);
    stage.abort();
    check(root.optional_present(member(3),present,budget)==Status::Ok && !present);
    check(NativeData::create(layout,{},limits,budget,root)==Status::Ok);
    check(root.ensure_optional(member(3),budget)==Status::LimitExceeded);
    check(root.optional_present(member(3),present,budget)==Status::Ok && !present);
    // Clear 전체/개별/NonKey: 배열 extent 및 alias 기본값, optional absence.
    check(NativeData::create(layout,{},option_limits,budget,root)==Status::Ok);
    check(root.write(element(array,0),{Kind::Int32,std::int64_t{3}},budget)==Status::Ok);
    check(root.clear(ClearMode::Value,element(array,0),budget)==Status::Ok);
    check(root.read(element(array,0),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(root.resize(seq,2,budget)==Status::Ok);
    check(root.ensure_optional(member(3),budget)==Status::Ok);
    check(root.clear(ClearMode::All,{},budget)==Status::Ok);
    check(root.item_count(array,count,budget)==Status::Ok && count==4);
    check(root.item_count(seq,count,budget)==Status::Ok && count==0);
    check(root.optional_present(member(3),present,budget)==Status::Ok && !present);
    TypeArenaBuilder clear_builder({{3,4},1000});
    for(unsigned i=0;i<3;++i) clear_builder.reserve_node();
    clear_builder.define_node(0,PrimitiveSpec{Kind::Int32});
    clear_builder.define_node(1,EnumSpec{"ClearEnum",8,Extensibility::Final,{{"First",3},{"Other",5}}});
    clear_builder.define_node(2,StructSpec{"ClearRoot",AggregateExt::Final,{},{{1,"key",0,true,false,true},{2,"value",1}}});
    const auto ca=clear_builder.freeze();
    ValueLayout cl;
    check(ValueLayout::compile(TypeRef(ca,2),budget,cl)==Status::Ok);
    check(NativeData::create(cl,{{member(1),{Kind::Int32,std::int64_t{44}}},
        {member(2),{Kind::Enum,std::int64_t{5}}}},composite_limits,budget,root)==Status::Ok);
    check(root.clear(ClearMode::NonKey,{},budget)==Status::Ok);
    check(root.read(member(1),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==44);
    check(root.read(member(2),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==3);
    // subtree copy는 독립 layout/owner로 읽고 동일 선언 target에 재매핑한다.
    auto copy_budget=enough();
    auto copy_limits=option_limits;
    copy_limits.max_live_loans=1;
    check(NativeData::create(layout,{},copy_limits,copy_budget,root)==Status::Ok);
    check(root.resize(seq,2,copy_budget)==Status::Ok);
    check(root.write(element(seq,0),{Kind::Int32,std::int64_t{81}},copy_budget)==Status::Ok);
    NativeData independent;
    check(root.read_complex_copy(seq,copy_budget,independent)==Status::Ok);
    check(independent.item_count({},count,copy_budget)==Status::Ok && count==2);
    check(independent.write(ValueSelector{{IndexSelector{0}}},{Kind::Int32,std::int64_t{82}},copy_budget)==Status::Ok);
    check(root.read(element(seq,0),value,copy_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==81);
    check(root.write_complex_copy(member(3),independent,copy_budget)==Status::Ok);
    check(root.optional_present(member(3),present,copy_budget)==Status::Ok && present);
    check(root.read(element(member(3),0),value,copy_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==82);
    check(root.read_complex_copy(member(2),copy_budget,independent)==Status::Ok);
    check(root.write_complex_copy(member(2),independent,copy_budget)==Status::Ok);
    check(root.read(element(seq,0),value,copy_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==81);
    check(root.write_complex_copy(member(3),independent,copy_budget)==Status::InvalidArgument);
    check(root.loan(member(2),LoanMode::ReadOnly,lease,copy_budget)==Status::Ok);
    check(lease.clone(copy_budget,independent)==Status::Ok);
    check(lease.write_complex_copy({},independent,copy_budget)==Status::Precondition);
    check(root.return_loan(lease)==Status::Ok);
    check(independent.read(element(member(4),0),value,copy_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==81);
    // 독립 registry/선언 snapshot의 값 비교, 차이 및 실패 시 out 보존.
    {
        auto eq_budget=enough();
        NativeData leftSample,second;
        check(NativeData::create(layout,{},option_limits,eq_budget,leftSample)==Status::Ok);
        check(leftSample.resize(seq,2,eq_budget)==Status::Ok);
        check(leftSample.clone(eq_budget,second)==Status::Ok);
        bool equal_result=false;
        DataStorageUsage before_compare{},after_compare{};
        check(leftSample.storage_usage(before_compare)==Status::Ok);
        check(leftSample.equals(second,equal_result,eq_budget)==Status::Ok && equal_result);
        check(leftSample.storage_usage(after_compare)==Status::Ok &&
              after_compare.charged_bytes==before_compare.charged_bytes &&
              after_compare.peak_charged_bytes==before_compare.peak_charged_bytes);
        OperationBudget no_queue({1000,1000,64,0});
        check(leftSample.equals(second,equal_result,no_queue)==Status::BudgetExceeded && equal_result);
        {FailAllocation fail(0);
            check(leftSample.equals(second,equal_result,eq_budget)==Status::NoMemory && equal_result);
        }
        check(second.write(element(seq,1),{Kind::Int32,std::int64_t{91}},eq_budget)==Status::Ok);
        check(leftSample.equals(second,equal_result,eq_budget)==Status::Ok && !equal_result);
        check(leftSample.write_complex_copy(member(2),independent,eq_budget)==Status::Ok);
        check(leftSample.clone(eq_budget,second)==Status::Ok);
        check(leftSample.equals(second,equal_result,eq_budget)==Status::Ok && equal_result);
        check(second.ensure_optional(member(3),eq_budget)==Status::Ok);
        check(leftSample.equals(second,equal_result,eq_budget)==Status::Ok && !equal_result);
    }
    // Loan phase 및 ancestor 회수: 다른 root/권한의 반환 금지, 이동 후 phase.
    {
        auto lb=enough();
        NativeData owner,foreign;
        check(NativeData::create(layout,{},composite_limits,lb,owner)==Status::Ok);
        check(NativeData::create(layout,{},composite_limits,lb,foreign)==Status::Ok);
        LoanLease parent,leaf;
        check(parent.phase()==LoanPhase::Returned);
        check(owner.loan(member(2),LoanMode::ReadOnly,parent,lb)==Status::Ok);
        check(parent.phase()==LoanPhase::Active);
        check(parent.loan(member(4),LoanMode::ReadWrite,leaf,lb)==Status::Precondition);
        check(parent.loan(member(4),leaf,lb)==Status::Ok);
        check(parent.phase()==LoanPhase::Suspended && leaf.phase()==LoanPhase::Active);
        check(foreign.return_loan(leaf)==Status::Precondition);
        check(parent.return_loan(leaf)==Status::Ok);
        check(leaf.phase()==LoanPhase::Returned && parent.phase()==LoanPhase::Active);
        check(parent.loan(member(4),leaf,lb)==Status::Ok);
        parent=LoanLease{};
        check(leaf.phase()==LoanPhase::Revoked);
        check(owner.item_count(seq,count,lb)==Status::Ok);
        leaf=LoanLease{};
        check(owner.loan(member(2),parent,lb)==Status::Ok);
        LoanLease moved=std::move(parent);
        check(parent.phase()==LoanPhase::Returned && moved.phase()==LoanPhase::Active);
        check(owner.return_loan(moved)==Status::Ok);
    }
    // 국소 journal: 증가 중 allocation 실패 후 기존 값, ID, epoch 및
    // live count가 유지된다. 성공한 축소는 새로운 allocation을 하지 않는다.
    {
        auto jb=enough();
        NativeData data;
        check(NativeData::create(sl,{},composite_limits,jb,data)==Status::Ok);
        check(data.resize({},1,jb)==Status::Ok);
        check(data.write(number,{Kind::Int32,std::int64_t{101}},jb)==Status::Ok);
        ConstBoundAccess old;
        check(data.bind_read(sl,old)==Status::Ok);
        std::uint64_t old_id=0;
        check(old.collection_child(1,0,old_id,jb)==Status::Ok);
        for(std::size_t allocation=0;allocation<4;++allocation) {
            auto trial=enough();
            Status status=Status::Error;
            {FailAllocation fail(allocation);status=data.resize({},4,trial);}
            if(status==Status::Ok) {
                check(data.resize({},1,trial)==Status::Ok);
                check(data.bind_read(sl,old)==Status::Ok);
            } else {
                check(status==Status::NoMemory);
                check(old.collection_count(1,count,trial)==Status::Ok && count==1);
            }
            std::uint64_t current_id=0;
            check(old.collection_child(1,0,current_id,trial)==Status::Ok && current_id==old_id);
            check(data.read(number,value,trial)==Status::Ok && std::get<std::int64_t>(value.scalar)==101);
            check(data.storage_usage(usage)==Status::Ok && usage.live_instances==2);
        }
        check(data.resize({},3,jb)==Status::Ok);
        {FailAllocation fail(0);check(data.resize({},1,jb)==Status::Ok);}
        check(data.read(number,value,jb)==Status::Ok && std::get<std::int64_t>(value.scalar)==101);
        check(data.storage_usage(usage)==Status::Ok && usage.live_instances==2);
    }
}
