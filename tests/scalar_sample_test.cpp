#include <dds/xtypes/detail/Int32DiscriminatedUnionSample.hpp>
#include <dds/xtypes/detail/StructureScalarSample.hpp>
#include <dds/xtypes/detail/String8Sample.hpp>
#include <dds/xtypes/detail/String16Sample.hpp>
#include <dds/xtypes/detail/TypedCollectionReadStorage.hpp>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <cstdint>
#include <memory_resource>
#include <limits>
#include <string>
#include <string_view>

using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class Exception,class Call>
void rejects(Call call) {
    try { call(); }
    catch (const Exception&) { return; }
    std::abort();
}
}

int main() {
    // 동일 가지의 값은 유지되며 실패한 select/write_branch는 discriminator와 값을 함께 보존한다.
    TypeArenaBuilder union_builder({{4,8},100});
    const auto scalar=union_builder.reserve_node();
    const auto choice=union_builder.reserve_node();
    union_builder.define_node(scalar,PrimitiveSpec{Kind::Int32});
    union_builder.define_node(choice,UnionSpec{"SampleUnion",AggregateExt::Final,scalar,
        {{5,"known",scalar,{{std::int64_t{1},std::int64_t{2}}}},
         {7,"unknown",scalar,{{std::int64_t{3}}}}}});
    const auto union_arena=union_builder.freeze();
    MemberDefaultBuilder union_defaults(union_arena);
    union_defaults.mark_unknown_member({choice,1});
    DeclarationMetadataParts union_parts;
    union_parts.defaults=union_defaults.freeze();
    const TypeRef union_type(union_arena,choice,std::make_shared<const DeclarationMetadata>(union_arena,union_parts));
    Int32DiscriminatedUnionSample union_sample(union_type,1,ScalarSampleValue{std::int32_t{42}});
    union_sample.select(2);
    const auto check_preserved=[&] {
        const auto branch=union_sample.active_branch();
        check(branch && branch->value==5 && union_sample.discriminator()==2 &&
            union_sample.read_branch()==ScalarSampleValue{std::int32_t{42}});
    };
    check_preserved();
    rejects<std::invalid_argument>([&] {union_sample.select(4,ScalarSampleValue{std::int32_t{9}});});
    check_preserved();
    rejects<std::invalid_argument>([&] {union_sample.write_branch({7},std::int32_t{9});});
    check_preserved();
    rejects<std::domain_error>([&] {union_sample.select(3);});
    check_preserved();

    // String8은 UTF-8 옥텟, String16은 UTF-16 코드 유닛으로 한도를 검사한다.
    TypeArenaBuilder text_builder({{8,16},1000});
    const auto utf8_node=text_builder.reserve_node();
    const auto utf16_node=text_builder.reserve_node();
    const auto unknown_text=text_builder.reserve_node();
    const auto large_default=text_builder.reserve_node();
    text_builder.define_node(utf8_node,StringSpec{Kind::String8,2});
    text_builder.define_node(utf16_node,StringSpec{Kind::String16,256});
    text_builder.define_node(unknown_text,AliasSpec{"M::UnknownText",utf16_node});
    text_builder.define_node(large_default,AliasSpec{"M::LargeDefault",utf16_node});
    const auto text_arena=text_builder.freeze();

    String8Sample utf8(TypeRef(text_arena,utf8_node),std::string_view{"\xc3\xa9",2});
    rejects<std::length_error>([&] { utf8.assign(std::string_view{"\xe2\x82\xac",3}); });
    rejects<std::invalid_argument>([&] { utf8.assign(std::string_view{"\xc3",1}); });
    check(utf8.size()==2 && utf8.read()==std::string("\xc3\xa9",2));
    utf8.clear();
    check(utf8.size()==0);

    const char16_t surrogate_pair[]{char16_t{0xd83d},char16_t{0xde42}};
    String16Sample utf16(TypeRef(text_arena,utf16_node),
        std::u16string_view{surrogate_pair,2},{2,1000,{}});
    rejects<std::length_error>([&] { utf16.assign(u"ABC"); });
    rejects<std::invalid_argument>([&] { utf16.assign(std::u16string_view{surrogate_pair,1}); });
    check(utf16.size()==2 && utf16.read()==std::u16string(surrogate_pair,2));

    // 기본값 부재와 저장 한도 초과로 clear가 실패해도 기존 값을 유지한다.
    MemberDefaultBuilder text_defaults(text_arena);
    text_defaults.mark_unknown_alias(unknown_text);
    const std::u16string large_value(96,u'x');
    text_defaults.add_alias(large_default,AnnotationValue{large_value});
    DeclarationMetadataParts text_parts;
    text_parts.defaults=text_defaults.freeze();
    const auto text_metadata=std::make_shared<const DeclarationMetadata>(text_arena,text_parts);
    String16Sample unknown_default(TypeRef(text_arena,unknown_text,text_metadata),std::u16string_view{u"old"});
    rejects<std::domain_error>([&] { unknown_default.clear(); });
    check(unknown_default.read()==u"old");

    String16Sample quota_limited(TypeRef(text_arena,large_default,text_metadata),
        std::u16string_view{u"old"},{256,1000,64});
    rejects<std::length_error>([&] { quota_limited.assign(std::u16string_view{large_value}); });
    check(quota_limited.read()==u"old");
    rejects<std::length_error>([&] { quota_limited.clear(); });
    check(quota_limited.read()==u"old");

    // 명시적 동일 owner 장부는 State, 기존 값, 후보 요청을 함께 계산한다.
    struct StorageIndex { std::size_t value; };
    using AccountedStorage=TypedCollectionReadStorage<std::int32_t,std::int32_t,StorageIndex>;
    const SampleStorageAllocator<std::int32_t> account(4096);
    const SampleStorageAllocator<std::int32_t> untracked;
    check(!untracked.requested_bytes());
    rejects<std::invalid_argument>([&] {
        AccountedStorage failed(AccountedStorage::AccountedState{},untracked);
        (void)failed;
    });
    const SampleStorageAllocator<std::int32_t> exhausted(0);
    rejects<std::length_error>([&] {
        AccountedStorage failed(AccountedStorage::AccountedState{},exhausted);
        (void)failed;
    });
    check(exhausted.requested_bytes()==0u);
    AccountedStorage::ReadLease pinned;
    std::size_t retained=0;
    {
        AccountedStorage storage(AccountedStorage::AccountedState{},account);
        check(account.requested_bytes().value()>0);
        storage.mutable_values().assign(4,17);
        retained=account.requested_bytes().value();
        {
            auto candidate=prepare_sample_storage(storage.values(),4,[](auto* output) {output[0]=23;});
            check(candidate[0]==23 && storage.values()[0]==17);
            check(account.requested_bytes().value()>retained);
        }
        check(account.requested_bytes()==retained);
        rejects<std::runtime_error>([&] {
            (void)prepare_sample_storage(storage.values(),4,[](auto*) {throw std::runtime_error("candidate");});
        });
        check(account.requested_bytes()==retained && storage.values()[0]==17);
        bool reader_called=false;
        rejects<std::length_error>([&] {
            (void)prepare_sample_storage(storage.values(),4096u/sizeof(std::int32_t)+1,
                [&](auto*) {reader_called=true;});
        });
        check(!reader_called && account.requested_bytes()==retained && storage.values()[0]==17);
        pinned=storage.loan_read({0},1);
        check(bool(pinned));
    }
    check(!pinned && account.requested_bytes()==retained);
    pinned=AccountedStorage::ReadLease{};
    check(account.requested_bytes()==0u);

    TypeArenaBuilder builder({{16,32},10000});
    const auto flag_node=builder.reserve_node();
    const auto number_node=builder.reserve_node();
    const auto alias_node=builder.reserve_node();
    const auto other_node=builder.reserve_node();
    const auto base_node=builder.reserve_node();
    const auto record_node=builder.reserve_node();
    const auto empty_structure=builder.reserve_node();
    builder.define_node(flag_node,PrimitiveSpec{Kind::Boolean});
    builder.define_node(number_node,PrimitiveSpec{Kind::Int32});
    builder.define_node(alias_node,AliasSpec{"M::Number",number_node});
    builder.define_node(other_node,PrimitiveSpec{Kind::Int64});
    builder.define_node(base_node,StructSpec{"M::Base",AggregateExt::Appendable,{},{{8,"number",alias_node},
        {3,"flag",flag_node,false,true}}});
    builder.define_node(record_node,StructSpec{"M::Record",AggregateExt::Appendable,base_node,
        {{9,"last",number_node}}});
    builder.define_node(empty_structure,StructSpec{"M::Empty",AggregateExt::Appendable,{},{}});
    const auto arena=builder.freeze();

    // 빈 구조체에서 zero 바이트 payload-only 한도는 허용되며, 제어 상태를
    // 청구하는 모드는 동일 한도를 넘는다. 명시 회계에는 유한 한도가 필요하다.
    const TypeRef empty_type(arena,empty_structure);
    StructureScalarSample empty_payload(empty_type,{},{3,1000,1000,0});
    check(empty_payload.sample_indices().size()==0);
    rejects<std::out_of_range>([&] {(void)empty_payload.member_at({0});});
    rejects<std::length_error>([&] {
        StructureScalarSample empty_accounted(empty_type,{},{3,1000,1000,0,true});
    });
    rejects<std::invalid_argument>([&] {
        StructureScalarSample no_cap(empty_type,{},{3,1000,1000,{},true});
    });

    ScalarSample flag(TypeRef(arena,flag_node));
    check(flag.read()==ScalarSampleValue{false});
    flag.write(true);
    rejects<std::invalid_argument>([&] { flag.write(std::int32_t{1}); });
    check(flag.read()==ScalarSampleValue{true});
    flag.clear();
    check(flag.read()==ScalarSampleValue{false});

    const TypeRef number_type(arena,number_node);
    ScalarSample number(number_type);
    check(number.model_type().same_snapshot(number_type));
    check(number.read()==ScalarSampleValue{std::int32_t{0}});
    number.write((std::numeric_limits<std::int32_t>::min)());
    check(number.read()==ScalarSampleValue{(std::numeric_limits<std::int32_t>::min)()});
    number.clear();
    check(number.read()==ScalarSampleValue{std::int32_t{0}});
    rejects<std::invalid_argument>([&] { ScalarSample wrong(number_type,true); });
    rejects<std::domain_error>([&] { ScalarSample unsupported(TypeRef(arena,other_node)); });

    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(alias_node,std::int64_t{23});
    defaults.add({base_node,0},std::int64_t{34});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const TypeRef alias_type(arena,alias_node,std::make_shared<const DeclarationMetadata>(arena,parts));
    ScalarSample alias(alias_type,std::int32_t{-1});
    check(alias.read()==ScalarSampleValue{std::int32_t{-1}});
    alias.clear();
    check(alias.read()==ScalarSampleValue{std::int32_t{23}});
    check(alias.model_type().same_snapshot(alias_type));

    const auto record_type=alias_type.related(record_node);

    // Layout용 PMR 요청은 기존 allocator 계정과 정렬 계약을 공유한다.
    const SampleStorageAllocator<StructureSlotLayout> layout_account(65536);
    rejects<std::invalid_argument>([&] {
        SampleStorageMemoryResource invalid_resource(untracked);
        (void)invalid_resource;
    });
    std::weak_ptr<std::pmr::memory_resource> weak_resource;
    std::shared_ptr<const StructureSlotLayout> retained_layout;
    {
        auto resource=std::allocate_shared<SampleStorageMemoryResource>(
            SampleStorageAllocator<SampleStorageMemoryResource>(layout_account),layout_account);
        weak_resource=resource;
        const auto control_bytes=layout_account.requested_bytes().value();
        void* aligned=resource->allocate(128,64);
        check(reinterpret_cast<std::uintptr_t>(aligned)%64u==0u);
        check(layout_account.requested_bytes()==control_bytes+128u);
        resource->deallocate(aligned,128,64);
        rejects<std::length_error>([&] {(void)resource->allocate(65536,alignof(std::max_align_t));});
        check(layout_account.requested_bytes()==control_bytes);

        // 슬롯 초과로 생성 도중 실패해도 chain, 슬롯, ID 테이블, 제어 블록을 반환한다.
        rejects<std::length_error>([&] {
            (void)std::allocate_shared<StructureSlotLayout>(
                layout_account,record_type,1,1000,resource);
        });
        check(layout_account.requested_bytes()==control_bytes);
        retained_layout=std::allocate_shared<StructureSlotLayout>(
            layout_account,record_type,3,1000,resource);
        check(layout_account.requested_bytes().value()>control_bytes);
        check(retained_layout->slot_count()==3);
        check(retained_layout->find_slot(StructureSlotLayout::MemberId{8})->value==0);
        check(retained_layout->find_slot(StructureSlotLayout::MemberId{9})->value==2);
    }
    const auto layout_bytes=layout_account.requested_bytes().value();
    check(!weak_resource.expired() && layout_bytes>0);
    auto shared_layout=retained_layout;
    retained_layout.reset();
    check(layout_account.requested_bytes()==layout_bytes);
    shared_layout.reset();
    check(weak_resource.expired());
    // weak_ptr가 resource 제어 블록을 보유하므로 마지막 weak pin 해제 후 0이다.
    weak_resource.reset();
    check(layout_account.requested_bytes()==0u);

    // 기존 payload-only와 별개인 Layout 한도, clone/원본 수명을 확인한다.
    rejects<std::length_error>([&] {
        StructureScalarSample no_layout(record_type,{},{3,1000,1000,8192,true,0});
    });
    std::optional<StructureScalarSample> layout_clone;
    {
        StructureScalarSample with_layout(record_type,{},{3,1000,1000,8192,true,65536});
        layout_clone.emplace(with_layout.clone());
        with_layout.write({8},std::int32_t{41});
        check(layout_clone->read({8})==ScalarSampleValue{std::int32_t{34}});
    }
    check(layout_clone->model_type().same_snapshot(record_type));
    check(layout_clone->read({8})==ScalarSampleValue{std::int32_t{34}});
    layout_clone->write({8},std::int32_t{52});
    check(layout_clone->read({8})==ScalarSampleValue{std::int32_t{52}});

    // 선택형 회계를 사용하는 clone도 자체 owner와 동일 schema로 교체할 수 있다.
    StructureScalarSample accounted(record_type,{},{3,1000,1000,8192,true});
    auto accounted_clone=accounted.clone();
    accounted_clone.write({8},std::int32_t{51});
    check(accounted.read({8})==ScalarSampleValue{std::int32_t{34}});
    accounted.replace_values_from(accounted_clone);
    check(accounted.read({8})==ScalarSampleValue{std::int32_t{51}});
    StructureScalarSample record(record_type);
    check(record.model_type().same_snapshot(record_type));
    check(record.read({8})==ScalarSampleValue{std::int32_t{34}});
    check(!record.read({3}));
    check(record.read({9})==ScalarSampleValue{std::int32_t{0}});
    const auto old_indices=record.sample_indices();
    check(old_indices.size()==2 && record.member_at({0}).value==8 && record.member_at({1}).value==9);
    record.write({3},true);
    check(record.sample_indices().size()==3 && record.member_at({1}).value==3);
    check(old_indices.size()==2 && old_indices.slot_at({1}).value==2);
    check(!old_indices.find_index({1}) && old_indices.find_index({2})->value==1);
    // 새 스냅샷과 이전 스냅샷은 optional 존재 상태를 각각 보존한다.
    const auto present_indices=record.sample_indices();
    check(present_indices.find_index({1})->value==1);
    record.clear({3});
    check(!record.read({3}) && record.member_at({1}).value==9);
    rejects<std::out_of_range>([&] { (void)record.member_at({2}); });
    rejects<std::out_of_range>([&] {
        (void)record.member_at({(std::numeric_limits<std::uint64_t>::max)()});
    });
    rejects<std::out_of_range>([&] { record.clear({6}); });
    rejects<std::invalid_argument>([&] { record.write({8},true); });
    check(record.read({8})==ScalarSampleValue{std::int32_t{34}});
    record.write({8},std::int32_t{44});
    record.clear({8});
    check(record.read({8})==ScalarSampleValue{std::int32_t{34}});
    rejects<std::invalid_argument>([&] {
        StructureScalarSample duplicate(record_type,{{{8},std::int32_t{1}},{{8},std::int32_t{2}}});
    });
    rejects<std::length_error>([&] { StructureScalarSample excessive(record_type,{},{2,1000,1000}); });
    rejects<std::length_error>([&] { StructureScalarSample excessive(record_type,{},{3,1000,1}); });
    using Loan=StructureScalarSample::Loan;
    static_assert(!std::is_copy_constructible_v<Loan>);
    static_assert(!std::is_copy_constructible_v<StructureScalarSample>);
    check(!record.loan({3}) && !record.loan({999}));
    auto borrowed=record.loan({8});
    check(borrowed && borrowed.model_type().same_snapshot(alias_type));
    check(!record.loan({9}));
    rejects<std::logic_error>([&] { record.write({8},std::int32_t{1}); });
    rejects<std::logic_error>([&] { record.clear({8}); });
    rejects<std::invalid_argument>([&] { borrowed.write(true); });
    borrowed.write(std::int32_t{71});
    check(record.read({8})==ScalarSampleValue{std::int32_t{71}});
    record.write({3},true);
    record.write({9},std::int32_t{99});
    auto cloned=record.clone();
    rejects<std::logic_error>([&] { cloned.return_loan(borrowed); });
    check(cloned.read({8})==borrowed.read());
    auto clone_loan=cloned.loan({8});
    clone_loan.write(std::int32_t{72});
    check(borrowed.read()==ScalarSampleValue{std::int32_t{71}});
    cloned.return_loan(clone_loan);
    auto moved=std::move(record);
    rejects<std::logic_error>([&] { record.return_loan(borrowed); });
    rejects<std::logic_error>([&] { (void)record.read({8}); });
    auto moved_loan=std::move(borrowed);
    check(!borrowed && moved_loan);
    moved.return_loan(moved_loan);
    check(!moved_loan);
    rejects<std::logic_error>([&] { (void)moved_loan.read(); });
    auto second=moved.loan({8});
    rejects<std::logic_error>([&] { moved.return_loan(moved_loan); });
    check(second && !moved.loan({9}));
    moved.return_loan(second);
    { auto scoped=moved.loan({3}); check(bool(scoped)); }
    moved.clear({3});
    check(!moved.loan({3}));
    Loan retained;
    {
        StructureScalarSample temporary(record_type);
        retained=temporary.loan({8});
        check(bool(retained));
    }
    retained.write(std::int32_t{88});
    check(retained.read()==ScalarSampleValue{std::int32_t{88}});
    retained=moved.loan({9});
    check(retained.read()==ScalarSampleValue{std::int32_t{99}});
    moved.return_loan(retained);
    // Overwriting a loan releases the previous owner, never the new owner.
    auto first_owner=moved.loan({8});
    auto second_owner=cloned.loan({9});
    first_owner=std::move(second_owner);
    check(!second_owner && first_owner);
    moved.clear({8});
    check(moved.read({8})==ScalarSampleValue{std::int32_t{34}});
    cloned.return_loan(first_owner);

    // 전체값 교체는 원본의 optional 부재와 대상의 선언 기본값을 보존한다.
    StructureScalarSample source(record_type,{{{8},std::int32_t{52}}});
    StructureScalarSample target(record_type,{{{3},true},{{9},std::int32_t{7}}});
    auto target_loan=target.loan({9});
    auto source_loan=source.loan({8});
    rejects<std::logic_error>([&] { target.replace_values_from(source); });
    check(target_loan.read()==ScalarSampleValue{std::int32_t{7}} && target.read({3})==ScalarSampleValue{true});
    target.return_loan(target_loan);
    rejects<std::invalid_argument>([&] { target.replace_values_from(target); });
    StructureScalarSample different_snapshot(TypeRef(arena,record_node),{{{8},std::int32_t{52}}});
    rejects<std::invalid_argument>([&] { target.replace_values_from(different_snapshot); });
    check(target.read({9})==ScalarSampleValue{std::int32_t{7}} && target.read({3})==ScalarSampleValue{true});
    target.replace_values_from(source);
    check(source_loan.read()==ScalarSampleValue{std::int32_t{52}} && target.read({8})==source_loan.read());
    check(!target.read({3}) && target.read({9})==ScalarSampleValue{std::int32_t{0}});
    source.write({3},false);
    target.replace_values_from(source);
    check(target.read({3})==ScalarSampleValue{false});
    target.clear({3});
    target.clear({8});
    check(!target.read({3}) && target.read({8})==ScalarSampleValue{std::int32_t{34}});
    check(source_loan.read()==ScalarSampleValue{std::int32_t{52}} && source.read({3})==ScalarSampleValue{false});
    source.return_loan(source_loan);
}
