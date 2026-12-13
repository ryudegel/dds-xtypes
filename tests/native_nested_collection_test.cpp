#include <dds/xtypes/detail/NativeData.hpp>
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
        limits,init_budget,root)==Status::NotFound);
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
    {FailAllocation fail(0);check(root.resize(member(9),3,cb)==Status::NoMemory);}
    check(root.item_count(member(9),count,cb)==Status::Ok && count==2);
}
