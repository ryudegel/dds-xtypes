// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <array>
#include <memory>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() {return OperationBudget({100000,100000,64,1024*1024});}
constexpr DataAccessLimits limits{1,0,0,65536};
struct Context {
    NativeData* root=nullptr;
    NativeData* independent=nullptr;
    ConstBoundAccess* bound=nullptr;
    const ValueLayout* layout=nullptr;
    std::size_t calls=0;
    bool reject=false;
};
Status unused(void*,const void*,std::size_t,OperationBudget&) noexcept {
    std::abort(); // 재진입이나 잘못된 범위로는 호출하면 안 된다.
}
Status verify(void* opaque,const void* ptr,std::size_t count,OperationBudget& budget) noexcept {
    auto& c=*static_cast<Context*>(opaque);
    ++c.calls;
    check(count==2 && ptr);
    const auto* data=static_cast<const std::int32_t*>(ptr);
    check(data[0]==-5 && data[1]==7);
    std::size_t size=99;
    ValueInput value{};
    DataStorageUsage usage{};
    ValueAddress address{};
    check(c.root->item_count({},size,budget)==Status::Precondition && size==99);
    check(c.root->read({},value,budget)==Status::Precondition);
    check(c.root->write({}, {Kind::Int32,std::int64_t{1}},budget)==Status::Precondition);
    check(c.root->resolve_existing({},address,budget)==Status::Precondition);
    check(c.root->resize({},0,budget)==Status::Precondition);
    check(c.root->storage_usage(usage)==Status::Precondition);
    check(!c.root->layout());
    check(c.root->create(*c.layout,{},limits,budget,*c.root)==Status::Precondition);
    check(c.independent->clone(budget,*c.root)==Status::Precondition);
    check(c.bound->collection_count(1,size,budget)==Status::Precondition);
    check(c.bound->with_collection_block(1,{0,1,Kind::Int32},nullptr,unused,budget)==Status::Precondition);
    ConstBoundAccess other;
    check(c.root->bind_read(*c.layout,other)==Status::Precondition);
    // 독립 authority에는 영향을 주지 않는다.
    check(c.independent->item_count({},size,budget)==Status::Ok && size==3);
    check(data[0]==-5 && data[1]==7);
    const auto status=budget.charge(2,0,0);
    if (status!=Status::Ok) return status;
    return c.reject?Status::Malformed:Status::Ok;
}
Status empty(void* opaque,const void* ptr,std::size_t count,OperationBudget&) noexcept {
    ++*static_cast<unsigned*>(opaque);
    check(!ptr && count==0);
    return Status::Ok;
}
struct RevokeContext { std::unique_ptr<NativeData>* root; ConstBoundAccess* bound; };
Status revoke_during_read(void* opaque,const void* ptr,std::size_t count,OperationBudget& budget) noexcept {
    auto& c=*static_cast<RevokeContext*>(opaque);
    check(count==3 && ptr);
    const auto* data=static_cast<const std::int32_t*>(ptr);
    check(data[0]==1 && data[1]==-5 && data[2]==7);
    // 계약 위반을 방어적으로 재현한다. callback 종료 전에 payload를 해제하면 안 된다.
    c.root->reset();
    std::size_t n=99;
    check(c.bound->collection_count(1,n,budget)==Status::Precondition && n==99);
    check(data[0]==1 && data[1]==-5 && data[2]==7);
    return Status::Ok;
}
}
int main() {
    TypeArenaBuilder builder({{2,2},1000});
    builder.reserve_node();builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,SequenceSpec{0,0});
    const auto arena=builder.freeze();
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,1),budget,layout)==Status::Ok);
    auto root=std::make_unique<NativeData>();
    check(NativeData::create(layout,{},limits,budget,*root)==Status::Ok);
    check(root->resize({},3,budget)==Status::Ok);
    const std::array<std::int32_t,3> values{1,-5,7};
    check(root->write_collection_block({}, {0,3,Kind::Int32},
        {reinterpret_cast<const std::uint8_t*>(values.data()),sizeof(values)},budget)==Status::Ok);
    NativeData independent;
    check(root->clone(budget,independent)==Status::Ok);
    ConstBoundAccess bound;
    check(root->bind_read(layout,bound)==Status::Ok);
    Context context{root.get(),&independent,&bound,&layout};
    check(bound.with_collection_block(2,{0,1,Kind::Int32},nullptr,unused,budget)==Status::NotFound);
    check(bound.with_collection_block(1,{0,1,Kind::Int32},nullptr,nullptr,budget)==Status::InvalidArgument);
    check(bound.with_collection_block(1,{3,1,Kind::Int32},nullptr,unused,budget)==Status::NotFound);
    check(bound.with_collection_block(1,{0,1,Kind::UInt32},nullptr,unused,budget)==Status::InvalidArgument);
    OperationBudget denied({1,0,0,0});
    check(bound.with_collection_block(1,{0,1,Kind::Int32},nullptr,unused,denied)==Status::BudgetExceeded);
    {
        FailAllocation fail(0);
        check(bound.with_collection_block(1,{1,2,Kind::Int32},&context,verify,budget)==Status::Ok);
    }
    check(context.calls==1);
    std::size_t count=0;
    check(bound.collection_count(1,count,budget)==Status::Ok && count==3);
    context.reject=true;
    const auto previous=budget.remaining().steps;
    check(bound.with_collection_block(1,{1,2,Kind::Int32},&context,verify,budget)==Status::Malformed);
    check(context.calls==2 && budget.remaining().steps<previous);
    check(bound.collection_count(1,count,budget)==Status::Ok && count==3);
    unsigned calls=0;
    check(bound.with_collection_block(1,{3,0,Kind::Int32},&calls,empty,budget)==Status::Ok && calls==1);
    RevokeContext revoke{&root,&bound};
    check(bound.with_collection_block(1,{0,3,Kind::Int32},&revoke,revoke_during_read,budget)==Status::Precondition);
    check(!root && bound.collection_count(1,count,budget)==Status::Precondition);
    check(independent.item_count({},count,budget)==Status::Ok && count==3);
}
