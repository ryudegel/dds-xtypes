// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <string>
#include <utility>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() { return OperationBudget({2000000,2000000,64,16*1024*1024}); }
constexpr DataAccessLimits cap{0,0,0,1024*1024};
template<class Text>
Text read_text(const NativeData& data,Kind kind,OperationBudget& budget) {
    ValueInput result{};
    check(data.read({},result,budget)==Status::Ok && result.kind==kind);
    return std::get<Text>(std::move(result.scalar));
}
}

int main() {
    TypeArenaBuilder builder({{9,12},10000});
    for (unsigned i=0;i<9;++i) builder.reserve_node();
    builder.define_node(0,StringSpec{Kind::String8,0});
    builder.define_node(1,StringSpec{Kind::String16,0});
    builder.define_node(2,StringSpec{Kind::String8,3});
    builder.define_node(3,StringSpec{Kind::String16,2});
    builder.define_node(4,AliasSpec{"TextDefault",0});
    builder.define_node(5,AliasSpec{"TextUnknown",1});
    builder.define_node(6,PrimitiveSpec{Kind::Int32});
    builder.define_node(7,StringSpec{Kind::String8,2});
    builder.define_node(8,AliasSpec{"TextLargeDefault",1});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(4,AnnotationValue{std::string{"default"}});
    defaults.mark_unknown_alias(5);
    const std::u16string large_default(96,u'x');
    defaults.add_alias(8,AnnotationValue{large_default});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    ValueLayout layouts[9];
    for (NodeId i=0;i<9;++i)
        check(ValueLayout::compile(TypeRef(arena,i,metadata),budget,layouts[i])==Status::Ok);

    NativeData data;
    check(NativeData::create(layouts[2],{},cap,budget,data)==Status::Ok);
    check(read_text<std::string>(data,Kind::String8,budget).empty());
    const std::string korean="\xed\x95\x9c";
    check(data.write({}, {Kind::String8,korean},budget)==Status::Ok);
    ConstBoundAccess bound;
    check(data.bind_read(layouts[2],bound)==Status::Ok);
    check(data.write({}, {Kind::String8,korean+"a"},budget)==Status::LimitExceeded);
    check(data.write({}, {Kind::String8,std::string("\xc0\x80",2)},budget)==Status::InvalidArgument);
    check(data.write({}, {Kind::String8,std::string("a\0b",3)},budget)==Status::InvalidArgument);
    ValueInput result{};
    check(bound.read_root_value(result,budget)==Status::Ok && std::get<std::string>(result.scalar)==korean);
    OperationBudget empty({0,0,0,0});
    check(data.write({}, {Kind::String8,std::string("a")},empty)==Status::BudgetExceeded);
    check(data.read({},result,empty)==Status::BudgetExceeded && std::get<std::string>(result.scalar)==korean);
    check(data.write({}, {Kind::String8,std::string("a")},budget)==Status::Ok);
    check(bound.read_root_value(result,budget)==Status::Precondition);

    // 기존 전용 문자열 시험 이관: 2옥텟 bound, 잘린 UTF-8, 기본값 clear.
    check(NativeData::create(layouts[7],{{{}, {Kind::String8,std::string("\xc3\xa9",2)}}},cap,budget,data)==Status::Ok);
    check(data.write({}, {Kind::String8,std::string("\xe2\x82\xac",3)},budget)==Status::LimitExceeded);
    check(data.write({}, {Kind::String8,std::string("\xc3",1)},budget)==Status::InvalidArgument);
    check(read_text<std::string>(data,Kind::String8,budget)==std::string("\xc3\xa9",2));
    check(data.bind_read(layouts[7],bound)==Status::Ok);
    check(data.clear(ClearMode::All,{},budget)==Status::Ok);
    check(read_text<std::string>(data,Kind::String8,budget).empty());
    check(bound.read_root_value(result,budget)==Status::Precondition);

    // UTF-16 bound는 code unit 수이며 정상 surrogate pair는 두 단위다.
    check(NativeData::create(layouts[3],{},cap,budget,data)==Status::Ok);
    const std::u16string pair{char16_t{0xd83d},char16_t{0xde00}};
    check(data.write({}, {Kind::String16,pair},budget)==Status::Ok);
    check(data.write({}, {Kind::String16,pair+u"x"},budget)==Status::LimitExceeded);
    check(data.write({}, {Kind::String16,std::u16string{char16_t{0xd800}}},budget)==Status::InvalidArgument);
    check(data.write({}, {Kind::String16,std::u16string{char16_t{0}}},budget)==Status::InvalidArgument);
    check(read_text<std::u16string>(data,Kind::String16,budget)==pair);

    // alias 기본값과 Unknown은 기존 metadata를 사용한다.
    check(NativeData::create(layouts[4],{},cap,budget,data)==Status::Ok);
    check(read_text<std::string>(data,Kind::String8,budget)=="default");
    check(NativeData::create(layouts[5],{},cap,budget,data)==Status::InsufficientInformation);
    check(read_text<std::string>(data,Kind::String8,budget)=="default");
    check(NativeData::create(layouts[5],{{{}, {Kind::String16,pair}}},cap,budget,data)==Status::Ok);
    check(read_text<std::u16string>(data,Kind::String16,budget)==pair);
    // Unknown alias는 clear에서도 합성하지 않으며 기존 bound/revision을 유지한다.
    check(data.bind_read(layouts[5],bound)==Status::Ok);
    check(data.clear(ClearMode::All,{},budget)==Status::InsufficientInformation);
    check(bound.read_root_value(result,budget)==Status::Ok && std::get<std::u16string>(result.scalar)==pair);

    // 기존 전용 UTF-16 문자열의 owner 한도 fixture를 공통 저장소로 이관한다.
    // 실제 control/표본의 초기 요청량에 64바이트만 여유를 주고 큰 기본값 복원을 거절한다.
    const InitialValues small_text{{{}, {Kind::String16,std::u16string(u"old")}}};
    NativeData measured_text;
    check(NativeData::create(layouts[8],small_text,cap,budget,measured_text)==Status::Ok);
    DataStorageUsage small_usage{};
    check(measured_text.storage_usage(small_usage)==Status::Ok);
    const DataAccessLimits text_cap{0,0,0,small_usage.charged_bytes+64};
    NativeData limited_text;
    check(NativeData::create(layouts[8],small_text,text_cap,budget,limited_text)==Status::Ok);
    check(limited_text.bind_read(layouts[8],bound)==Status::Ok);
    check(limited_text.write({}, {Kind::String16,large_default},budget)==Status::LimitExceeded);
    check(limited_text.clear(ClearMode::All,{},budget)==Status::LimitExceeded);
    check(bound.read_root_value(result,budget)==Status::Ok && std::get<std::u16string>(result.scalar)==u"old");
    check(read_text<std::u16string>(limited_text,Kind::String16,budget)==u"old");
    // 동일 기본값의 정상 복원 및 revision 변경.
    check(measured_text.bind_read(layouts[8],bound)==Status::Ok);
    check(measured_text.clear(ClearMode::All,{},budget)==Status::Ok);
    check(read_text<std::u16string>(measured_text,Kind::String16,budget)==large_default);
    check(bound.read_root_value(result,budget)==Status::Precondition);

    // 64KiB 초과 문자열 및 동일 owner의 old+candidate peak 제한.
    const std::string large(70000,'a'),replacement(70000,'b');
    const InitialValues initial{{{}, {Kind::String8,large}}};
    auto large_budget=enough();
    check(NativeData::create(layouts[0],initial,cap,large_budget,data)==Status::Ok);
    DataStorageUsage usage{};
    check(data.storage_usage(usage)==Status::Ok && usage.charged_bytes>large.size());
    const DataAccessLimits exact{0,0,0,usage.charged_bytes};
    NativeData tight;
    check(NativeData::create(layouts[0],initial,exact,large_budget,tight)==Status::Ok);
    check(tight.bind_read(layouts[0],bound)==Status::Ok);
    const ValueInput changed{Kind::String8,replacement};
    check(tight.write({},changed,large_budget)==Status::LimitExceeded);
    check(bound.read_root_value(result,large_budget)==Status::Ok && std::get<std::string>(result.scalar)==large);
    NativeData clone;
    check(tight.clone(large_budget,clone)==Status::Ok);
    check(read_text<std::string>(clone,Kind::String8,large_budget)==large);
    check(clone.write({}, {Kind::String8,std::string("x")},large_budget)==Status::Ok);
    check(read_text<std::string>(tight,Kind::String8,large_budget)==large);

    // 실제 일반 new 실패를 주입하여 output/owner 값 및 revision 보존을 확인한다.
    ValueInput read_out{Kind::Int32,std::int64_t{17}};
    {
        FailAllocation fail(0);
        check(data.read({},read_out,large_budget)==Status::NoMemory);
    }
    check(read_out.kind==Kind::Int32 && std::get<std::int64_t>(read_out.scalar)==17);
    check(data.bind_read(layouts[0],bound)==Status::Ok);
    {
        FailAllocation fail(0);
        check(data.write({},changed,large_budget)==Status::NoMemory);
    }
    check(bound.read_root_value(result,large_budget)==Status::Ok && std::get<std::string>(result.scalar)==large);
    const auto failures=sweep([&](std::size_t i) {
        auto attempt=enough();
        Status status=Status::Error;
        NativeData next;
        {
            FailAllocation fail(i);
            status=data.clone(attempt,next);
        }
        if (status==Status::NoMemory) check(!next);
        else check(status==Status::Ok && next);
        return status==Status::NoMemory;
    });
    check(failures>0);
    check(data.clone(large_budget,data)==Status::Ok);
    check(bound.read_root_value(result,large_budget)==Status::Precondition);
    check(read_text<std::string>(data,Kind::String8,large_budget)==large);
    // RFA-003i3: 동일 immutable layout의 native text copy는 owning export와
    // 재검증 없이 실제 owner 복사 한 pass만 청구한다. 공개 view 입력은 검증 유지.
    for(NodeId id:{0u,1u}) {
        const auto kind=id==0?Kind::String8:Kind::String16;
        const std::size_t units=70000,bytes=units*(id==0?1:sizeof(char16_t));
        const ValueInput input=id==0?ValueInput{kind,std::string(units,'k')}:
            ValueInput{kind,std::u16string(units,u'\uD55C')};
        auto work=enough();NativeData src,dst,next;
        check(NativeData::create(layouts[id],{{{},input}},cap,work,src)==Status::Ok);
        check(NativeData::create(layouts[id],{},cap,work,dst)==Status::Ok);
        ConstBoundAccess stable;check(dst.bind_read(layouts[id],stable)==Status::Ok);
        OperationBudget copy_budget({1+units,units,64,bytes});
        check(dst.copy_same_layout(src,copy_budget)==Status::Ok);
        check(copy_budget.remaining().bytes==0 && copy_budget.remaining().steps==0);
        ValueInput v{};check(stable.read_root_value(v,work)==Status::Precondition);
        const auto same=[&](const ValueInput& value){
            return value.kind==kind && (id==0?
                std::get<std::string>(value.scalar)==std::get<std::string>(input.scalar):
                std::get<std::u16string>(value.scalar)==std::get<std::u16string>(input.scalar));
        };
        check(dst.read({},v,work)==Status::Ok && same(v));
        OperationBudget clone_budget({units+8192,units+8192,64,bytes+8192});
        check(src.clone(clone_budget,next)==Status::Ok);
        check(next.read({},v,work)==Status::Ok && same(v));
        check(dst.bind_read(layouts[id],stable)==Status::Ok);
        DataStorageUsage before{},after{};check(dst.storage_usage(before)==Status::Ok);
        OperationBudget insufficient({1+units,units,64,bytes-1});
        check(dst.copy_same_layout(src,insufficient)==Status::BudgetExceeded);
        {FailAllocation fail(0);check(dst.copy_same_layout(src,work)==Status::NoMemory);}
        check(dst.storage_usage(after)==Status::Ok && after.charged_bytes==before.charged_bytes);
        check(stable.read_root_value(v,work)==Status::Ok && same(v));
        const auto invalid=id==0?ValueInput{kind,std::string(1,'\0')}:
            ValueInput{kind,std::u16string(1,0xd800)};
        check(dst.write({},invalid,work)==Status::InvalidArgument);
        check(stable.read_root_value(v,work)==Status::Ok && same(v));
    }
    // 기존 fixed scalar 경로 회귀 및 원본 파기 시 접근 회수.
    check(NativeData::create(layouts[6],{{{}, {Kind::Int32,std::int64_t{9}}}},cap,large_budget,data)==Status::Ok);
    check(data.read({},result,large_budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==9);
}
