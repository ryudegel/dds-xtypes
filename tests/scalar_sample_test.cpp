#include <dds/xtypes/detail/ScalarSample.hpp>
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
    builder.define_node(flag_node,PrimitiveSpec{Kind::Boolean});
    builder.define_node(number_node,PrimitiveSpec{Kind::Int32});
    builder.define_node(alias_node,AliasSpec{"M::Number",number_node});
    builder.define_node(other_node,PrimitiveSpec{Kind::Int64});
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
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const TypeRef alias_type(arena,alias_node,std::make_shared<const DeclarationMetadata>(arena,parts));
    ScalarSample alias(alias_type,std::int32_t{-1});
    check(alias.read()==ScalarSampleValue{std::int32_t{-1}});
    alias.clear();
    check(alias.read()==ScalarSampleValue{std::int32_t{23}});
    check(alias.model_type().same_snapshot(alias_type));
}
