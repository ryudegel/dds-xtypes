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
    TypeArenaBuilder builder({{7,8},10000});
    for (unsigned i=0;i<7;++i) builder.reserve_node();
    builder.define_node(0,StringSpec{Kind::String8,0});
    builder.define_node(1,StringSpec{Kind::String16,0});
    builder.define_node(2,StringSpec{Kind::String8,3});
    builder.define_node(3,StringSpec{Kind::String16,2});
    builder.define_node(4,AliasSpec{"TextDefault",0});
    builder.define_node(5,AliasSpec{"TextUnknown",1});
    builder.define_node(6,PrimitiveSpec{Kind::Int32});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(4,AnnotationValue{std::string{"default"}});
    defaults.mark_unknown_alias(5);
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    ValueLayout layouts[7];
    for (NodeId i=0;i<7;++i)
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
    // 기존 fixed scalar 경로 회귀 및 원본 파기 시 접근 회수.
    check(NativeData::create(layouts[6],{{{}, {Kind::Int32,std::int64_t{9}}}},cap,large_budget,data)==Status::Ok);
    check(data.read({},result,large_budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==9);
}
