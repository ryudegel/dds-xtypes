#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <array>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({200000,200000,64,4*1024*1024});}
constexpr DataAccessLimits limits{2,0,0,1024*1024};
Status fill(void*,void* ptr,std::size_t count,OperationBudget&) noexcept {
    auto* data=static_cast<std::uint8_t*>(ptr);
    check(count==2 && data);data[0]=1;data[1]=0;return Status::Ok;
}
Status invalid(void*,void* ptr,std::size_t count,OperationBudget&) noexcept {
    auto* data=static_cast<std::uint8_t*>(ptr);
    check(count==2 && data);data[0]=1;data[1]=2;return Status::Ok;
}
}
int main(){
    TypeArenaBuilder builder({{3,3},1000});
    for(unsigned i=0;i<3;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Boolean});
    builder.define_node(1,SequenceSpec{0,0});
    builder.define_node(2,PrimitiveSpec{Kind::Int32});
    const auto arena=builder.freeze();
    auto budget=enough();
    ValueLayout layout,scalar;
    check(ValueLayout::compile(TypeRef(arena,1),budget,layout)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,2),budget,scalar)==Status::Ok);
    NativeData root;
    check(NativeData::create(layout,{},limits,budget,root)==Status::Ok);
    check(root.resize({},2,budget)==Status::Ok);
    ConstBoundAccess bound;check(root.bind_read(layout,bound)==Status::Ok);
    DataStorageUsage before{};check(root.storage_usage(before)==Status::Ok);
    StagedWrite stage;
    check(root.begin_write(scalar,stage,budget)==Status::InvalidArgument);
    {FailAllocation fail(0);check(root.begin_write(layout,stage,budget)==Status::NoMemory);}
    std::size_t count=0;check(bound.collection_count(1,count,budget)==Status::Ok && count==2);
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    DataStorageUsage during{};check(root.storage_usage(during)==Status::Ok && during.charged_bytes>before.charged_bytes);
    check(root.resize({},3,budget)==Status::Precondition);
    check(bound.collection_count(1,count,budget)==Status::Precondition);
    check(stage.fill_collection_block(1,{0,2,Kind::Boolean},nullptr,invalid,budget)==Status::InvalidArgument);
    check(stage.commit()==Status::Precondition);
    stage.abort();
    ValueInput value{};
    check(bound.collection_value(1,0,value,budget)==Status::Ok && !std::get<bool>(value.scalar));
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.fill_collection_block(1,{0,2,Kind::Boolean},nullptr,fill,budget)==Status::Ok);
    StagedWrite moved(std::move(stage));
    check(stage.commit()==Status::Precondition);
    {FailAllocation fail(0);check(moved.commit()==Status::Ok);}
    check(bound.collection_count(1,count,budget)==Status::Precondition);
    check(root.bind_read(layout,bound)==Status::Ok);
    check(bound.collection_value(1,0,value,budget)==Status::Ok && std::get<bool>(value.scalar));
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    root=NativeData{};
    check(stage.commit()==Status::Precondition);
    stage.abort();
    check(NativeData::create(scalar,{},limits,budget,root)==Status::Ok);
    check(root.begin_write(scalar,stage,budget)==Status::Ok);
    check(stage.write_root_value({Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
    check(stage.commit()==Status::Ok);
    check(root.read({},value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    // 명시 verify는 후보를 동결하고 이후 mutation을 차단한다.
    check(root.begin_write(scalar,stage,budget)==Status::Ok);
    check(stage.write_root_value({Kind::Int32,std::int64_t{21}},budget)==Status::Ok);
    check(stage.verify(budget)==Status::Ok);
    check(stage.write_root_value({Kind::Int32,std::int64_t{22}},budget)==Status::Precondition);
    {FailAllocation fail(0);check(stage.commit()==Status::Ok);}
    check(root.read({},value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==21);
    check(root.begin_write(scalar,stage,budget)==Status::Ok);
    check(stage.write_root_value({Kind::Int32,std::int64_t{23}},budget)==Status::Ok);
    OperationBudget exhausted({0,0,0,0});
    check(stage.verify(exhausted)==Status::BudgetExceeded);
    check(stage.commit()==Status::Precondition);
    stage.abort();
    check(root.read({},value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==21);
}
