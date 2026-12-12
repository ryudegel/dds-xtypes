#include <dds/xtypes/detail/StructureScalarSample.hpp>
#include <cstdlib>
#include <limits>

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
    TypeArenaBuilder builder({{16,32},10000});
    const auto flag_node=builder.reserve_node();
    const auto number_node=builder.reserve_node();
    const auto alias_node=builder.reserve_node();
    const auto other_node=builder.reserve_node();
    const auto base_node=builder.reserve_node();
    const auto record_node=builder.reserve_node();
    builder.define_node(flag_node,PrimitiveSpec{Kind::Boolean});
    builder.define_node(number_node,PrimitiveSpec{Kind::Int32});
    builder.define_node(alias_node,AliasSpec{"M::Number",number_node});
    builder.define_node(other_node,PrimitiveSpec{Kind::Int64});
    builder.define_node(base_node,StructSpec{"M::Base",AggregateExt::Appendable,{},{{8,"number",alias_node},
        {3,"flag",flag_node,false,true}}});
    builder.define_node(record_node,StructSpec{"M::Record",AggregateExt::Appendable,base_node,
        {{9,"last",number_node}}});
    const auto arena=builder.freeze();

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
    record.clear({3});
    check(!record.read({3}) && record.member_at({1}).value==9);
    rejects<std::out_of_range>([&] { (void)record.member_at({2}); });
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
}
