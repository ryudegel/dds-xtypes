// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <string>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({2000000,2000000,64,16*1024*1024});}
constexpr DataAccessLimits cap{1,0,0,1024*1024};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
template<class T>
T read(const NativeData& root,MemberId id,OperationBudget& budget){
    ValueInput value{};
    check(root.read(member(id),value,budget)==Status::Ok);
    return std::get<T>(std::move(value.scalar));
}
}
int main(){
    TypeArenaBuilder builder({{8,16},10000});
    for(unsigned i=0;i<8;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,StringSpec{Kind::String8,0});
    builder.define_node(2,StringSpec{Kind::String16,2});
    builder.define_node(3,AliasSpec{"Text",1});
    builder.define_node(4,AliasSpec{"Number",0});
    builder.define_node(5,StructSpec{"Base",AggregateExt::Mutable,{},{
        {8,"id",4,true,false,true},{9,"label",3}}});
    builder.define_node(6,StructSpec{"Derived",AggregateExt::Mutable,5,{
        {3,"note",1,false,true,false},{4,"wide",2},{5,"number",4},{6,"unknown",0}}});
    builder.define_node(7,AliasSpec{"Root",6});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(3,AnnotationValue{std::string{"alias"}});
    defaults.add_alias(4,AnnotationValue{std::int64_t{42}});
    defaults.add({5,0},AnnotationValue{std::int64_t{17}});
    defaults.add({5,1},AnnotationValue{std::string{"member"}});
    defaults.add({6,1},AnnotationValue{std::u16string{u"ab"}});
    defaults.mark_unknown_member({6,3});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,7,metadata),budget,layout)==Status::Ok);
    NativeData root;
    check(NativeData::create(layout,{},cap,budget,root)==Status::InsufficientInformation && !root);
    const InitialValues initial{{member(6),{Kind::Int32,std::int64_t{7}}}};
    check(NativeData::create(layout,initial,cap,budget,root)==Status::Ok);
    // 상속 멤버의 실제 선언 위치, 직접 기본값 우선, alias fallback.
    check(read<std::int64_t>(root,8,budget)==17);
    check(read<std::string>(root,9,budget)=="member");
    check(read<std::u16string>(root,4,budget)==u"ab");
    check(read<std::int64_t>(root,5,budget)==42);
    check(read<std::int64_t>(root,6,budget)==7);
    LayoutAddress note{};
    check(layout.resolve_declared(3,note)==Status::Ok);
    ConstBoundAccess bound;
    check(root.bind_read(layout,bound)==Status::Ok);
    bool present=true;
    check(bound.slot_present(1,note,present,budget)==Status::Ok && !present);
    const ValueInput invalid{Kind::String8,std::string("\xc0\x80",2)};
    check(root.write(member(3),invalid,budget)==Status::InvalidArgument);
    check(bound.slot_present(1,note,present,budget)==Status::Ok && !present);
    check(root.write(member(4),{Kind::String16,std::u16string(u"abc")},budget)==Status::LimitExceeded);
    const std::u16string pair{char16_t{0xd83d},char16_t{0xde00}};
    check(root.write(member(4),{Kind::String16,pair},budget)==Status::Ok);
    check(read<std::u16string>(root,4,budget)==pair);

    // 70KB optional 텍스트의 신규 생성 실패는 presence와 revision을 유지한다.
    const std::string large(70000,'a'),replacement(70000,'b');
    const ValueInput incoming{Kind::String8,large},changed{Kind::String8,replacement};
    const auto selector=member(3);
    check(root.bind_read(layout,bound)==Status::Ok);
    {
        FailAllocation fail(0);
        check(root.write(selector,incoming,budget)==Status::NoMemory);
    }
    check(bound.slot_present(1,note,present,budget)==Status::Ok && !present);
    check(root.write(selector,incoming,budget)==Status::Ok);
    DataStorageUsage usage{};
    check(root.storage_usage(usage)==Status::Ok && usage.charged_bytes>large.size());
    const auto before=usage.charged_bytes;
    NativeData copy;
    check(root.clone(budget,copy)==Status::Ok);
    // clone 문자열이 원본 장부를 공유하지 않는지 실제 요청량으로 검사한다.
    check(root.storage_usage(usage)==Status::Ok && usage.charged_bytes==before);
    check(copy.storage_usage(usage)==Status::Ok && usage.charged_bytes>large.size());
    check(copy.write(selector,changed,budget)==Status::Ok);
    check(read<std::string>(root,3,budget)==large);
    check(root.bind_read(layout,bound)==Status::Ok);
    ValueInput output{Kind::Int32,std::int64_t{99}};
    {
        FailAllocation fail(0);
        check(bound.read_slot(1,note,output,budget)==Status::NoMemory);
    }
    check(output.kind==Kind::Int32 && std::get<std::int64_t>(output.scalar)==99);
    {
        FailAllocation fail(0);
        check(root.write(selector,changed,budget)==Status::NoMemory);
    }
    check(bound.read_slot(1,note,output,budget)==Status::Ok && std::get<std::string>(output.scalar)==large);

    // old+candidate peak가 cap에 걸리면 기존 문자열 및 접근자를 유지한다.
    auto tight_cap=cap;tight_cap.max_storage_bytes=before;
    auto full_initial=initial;
    full_initial.push_back({selector,incoming});
    full_initial.push_back({member(4),{Kind::String16,pair}});
    NativeData tight;
    check(NativeData::create(layout,full_initial,tight_cap,budget,tight)==Status::Ok);
    check(tight.bind_read(layout,bound)==Status::Ok);
    check(tight.write(selector,changed,budget)==Status::LimitExceeded);
    check(bound.read_slot(1,note,output,budget)==Status::Ok && std::get<std::string>(output.scalar)==large);
    check(root.erase(selector,budget)==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.charged_bytes<before);
    check(read<std::string>(copy,3,budget)==replacement);
    check(root.bind_read(layout,bound)==Status::Ok);
    check(bound.slot_present(1,note,present,budget)==Status::Ok && !present);
}
