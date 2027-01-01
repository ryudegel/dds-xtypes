// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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
    {FailAllocation fail(0);
        check(root.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.write_collection_value(1,0,{Kind::Boolean,true},budget)==Status::NoMemory);
        stage.abort();
    }
    std::size_t count=0;check(bound.collection_count(1,count,budget)==Status::Ok && count==2);
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    DataStorageUsage during{};check(root.storage_usage(during)==Status::Ok && during.charged_bytes==before.charged_bytes);
    check(stage.write_collection_value(1,0,{Kind::Boolean,true},budget)==Status::Ok);
    check(root.storage_usage(during)==Status::Ok && during.charged_bytes>before.charged_bytes);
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
    // A structural edit must not duplicate a large untouched sibling.
    {
        TypeArenaBuilder graph({{3,5},10000});
        for(int i=0;i<3;++i)graph.reserve_node();
        graph.define_node(0,PrimitiveSpec{Kind::Int32});
        graph.define_node(1,SequenceSpec{0,0});
        graph.define_node(2,StructSpec{"Pair",AggregateExt::Final,{},{{1,"large",1},{2,"small",1}}});
        auto work=enough();
        ValueLayout pair;NativeData data;
        check(ValueLayout::compile(TypeRef(graph.freeze(),2),work,pair)==Status::Ok);
        check(NativeData::create(pair,{},DataAccessLimits{3,0,0,1024*1024},work,data)==Status::Ok);
        const ValueSelector large_path{{MemberSelector{1}}},small_path{{MemberSelector{2}}};
        const ValueSelector first{{MemberSelector{1},IndexSelector{0}}};
        check(data.resize(large_path,16384,work)==Status::Ok);
        check(data.write(first,{Kind::Int32,std::int64_t{17}},work)==Status::Ok);
        LayoutAddress address{};check(pair.resolve_declared(2,address)==Status::Ok);
        for(bool publish:{false,true}){
            OperationBudget edit({10000,10000,64,32768});
            check(data.begin_write(pair,stage,edit)==Status::Ok);
            std::uint64_t child=0;
            check(stage.prepare_child(1,address,child,edit)==Status::Ok);
            check(stage.prepare_collection(child,2,edit)==Status::Ok);
            check(stage.write_collection_value(child,1,{Kind::Int32,std::int64_t{5}},edit)==Status::Ok);
            check(stage.verify(edit)==Status::Ok);
            if(publish){FailAllocation fail(0);check(stage.commit()==Status::Ok);}
            else stage.abort();
            check(data.item_count(small_path,count,work)==Status::Ok && count==(publish?2u:0u));
            check(data.read(first,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
        }
    }
    // 65개 compound incoming edge / map ordinal은 각각 9 bytes로 검증한다.
    TypeArenaBuilder large({{4,8},10000});
    for(NodeId i=0;i<4;++i) large.reserve_node();
    large.define_node(0,PrimitiveSpec{Kind::Int32});
    large.define_node(1,StructSpec{"Item",AggregateExt::Final,{},{{7,"value",0},{8,"maybe",0,false,true}}});
    large.define_node(2,SequenceSpec{1,65});
    large.define_node(3,MapSpec{0,0,65});
    const auto large_arena=large.freeze();
    auto work=enough();
    {
        ValueLayout item;
        check(ValueLayout::compile(TypeRef(large_arena,1),work,item)==Status::Ok);
        NativeData sample;
        check(NativeData::create(item,{},limits,work,sample)==Status::Ok);
        LayoutAddress slot{};
        check(item.resolve_declared(7,slot)==Status::Ok);
        const ValueSelector path{{MemberSelector{7}}};
        {FailAllocation fail(0);check(sample.begin_write(item,stage,work)==Status::Ok);}
        check(stage.write_slot(1,slot,{Kind::Int32,std::int64_t{4}},work)==Status::Ok);
        {FailAllocation fail(0);check(stage.write_slot(1,slot,{Kind::Int32,std::int64_t{8}},work)==Status::Ok);}
        stage.abort();
        check(sample.read(path,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
        WriteIntent intent{};
        check(sample.resolve_for_write(path,intent,work)==Status::Ok);
        check(sample.begin_write(item,stage,work)==Status::Ok);
        check(stage.apply(intent,{Kind::Int32,std::int64_t{7}},work)==Status::Ok);
        {FailAllocation fail(0);check(stage.apply(intent,{Kind::Int32,std::int64_t{9}},work)==Status::Ok);}
        {FailAllocation fail(0);check(stage.commit_checked(work)==Status::Ok);}
        check(sample.read(path,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==9);
        check(sample.begin_write(item,stage,work)==Status::Ok);
        LayoutAddress maybe{};
        check(item.resolve_declared(8,maybe)==Status::Ok);
        const ValueSelector optional_path{{MemberSelector{8}}};
        check(stage.write_slot(1,maybe,{Kind::Int32,std::int64_t{11}},work)==Status::Ok);
        {FailAllocation fail(0);
            check(stage.clear_optional(1,maybe,work)==Status::Ok);
            check(stage.ensure_optional(1,maybe,work)==Status::Ok);
            check(stage.commit_checked(work)==Status::Ok);
        }
        check(sample.read(optional_path,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
        check(sample.resolve_for_write(optional_path,intent,work)==Status::Ok);
        check(sample.begin_write(item,stage,work)==Status::Ok);
        check(stage.clear_optional(1,maybe,work)==Status::Ok);
        check(stage.apply(intent,{Kind::Int32,std::int64_t{12}},work)==Status::Precondition);
        check(stage.commit_checked(work)==Status::Ok);
        check(sample.read(optional_path,value,work)==Status::NotFound);
        check(sample.begin_write(item,stage,work)==Status::Ok);
        check(stage.write_slot(1,slot,{Kind::Int32,std::int64_t{5}},work)==Status::Ok);
        check(stage.clear(ClearMode::All,{},work)==Status::Ok);
        check(stage.commit_checked(work)==Status::Ok);
        check(sample.read(path,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
    }
    ValueLayout sequence,map;
    check(ValueLayout::compile(TypeRef(large_arena,2),work,sequence)==Status::Ok);
    check(ValueLayout::compile(TypeRef(large_arena,3),work,map)==Status::Ok);
    const DataAccessLimits large_limits{66,0,0,1024*1024};
    check(NativeData::create(sequence,{},large_limits,work,root)==Status::Ok);
    check(root.resize({},65,work)==Status::Ok);
    check(root.begin_write(sequence,stage,work)==Status::Ok);
    check(stage.prepare_collection(1,65,work)==Status::Ok);
    OperationBudget short_bitmap({10000,10000,64,8});
    check(stage.verify(short_bitmap)==Status::BudgetExceeded);
    check(stage.commit()==Status::Precondition);
    stage.abort();
    check(root.begin_write(sequence,stage,work)==Status::Ok);
    check(stage.prepare_collection(1,65,work)==Status::Ok);
    OperationBudget exact_bitmap({10000,10000,64,9});
    check(stage.commit_checked(exact_bitmap)==Status::Ok);
    check(root.item_count({},count,work)==Status::Ok && count==65);
    check(NativeData::create(map,{},large_limits,work,root)==Status::Ok);
    for(std::int64_t i=65;i>0;--i)
        check(root.insert_map({},MapKey{Kind::Int32,i},{Kind::Int32,i},work)==Status::Ok);
    check(root.begin_write(map,stage,work)==Status::Ok);
    check(stage.write_map_scalar(1,MapKey{Kind::Int32,std::int64_t{1}},{Kind::Int32,std::int64_t{1}},work)==Status::Ok);
    OperationBudget map_bitmap({10000,10000,64,9});
    check(stage.commit_checked(map_bitmap)==Status::Ok);
    check(root.item_count({},count,work)==Status::Ok && count==65);
}
