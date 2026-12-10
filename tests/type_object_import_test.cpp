#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <cstdlib>

namespace native=dds::xtypes::detail;
namespace wire=dds::xtypes::type_object_preview;
using native::Kind;

namespace {
void check(bool ok) {
    if (!ok) std::abort();
}
template<class Error,class Operation>
void rejects(Operation operation) {
    try { operation(); }
    catch (const Error&) { return; }
    std::abort();
}
constexpr native::ArenaLimits limits{{256,1024},10000};
}

int main() {
    wire::CompleteHash base_id{}, alias_id{};
    base_id.bytes[0]=1;
    alias_id.bytes[0]=2;
    const wire::CompleteStructType base{4,{"M::Base"},{},{{1,0x31,{Kind::Int32},"id"}}};
    const wire::CompleteAliasType alias{{"M::Name"},{wire::StringIdentifier{0x70,16}}};
    const wire::CompleteDependencies deps{{base_id.bytes,base},{alias_id.bytes,alias}};
    const wire::TypeIdentifier::PlainCollection sequence{0x80,0xf2,6,0,{7},{{alias_id}}};
    const wire::TypeIdentifier::PlainCollection array{0x91,0xf3,1,0,{32,256},{{Kind::Int16}}};
    const wire::TypeIdentifier::PlainCollection map{0xa0,0xf3,1,1,{8},{{array},{Kind::UInt32}}};
    const wire::CompleteStructType root{0x1c,{"M::Record"},{base_id},{
        {9,0x0b,{sequence},"names"},{3,0x11,{map},"counts"},{2,1,{alias_id},"description"}}};
    const auto imported=native::CompleteObjectImport::import(root,deps,limits);
    const auto& record=std::get<native::StructSpec>(imported.spec());
    check(record.name=="M::Record" && record.ext==native::AggregateExt::Mutable && record.nested &&
          record.autoid==native::AutoId::Hash && record.members.size()==3);
    const auto inherited=imported.related(*record.base);
    const auto& inherited_spec=std::get<native::StructSpec>(inherited.spec());
    check(inherited_spec.name=="M::Base" && inherited_spec.members.front().key);
    check(record.members[0].id==9 && record.members[0].optional &&
          record.members[0].try_construct==native::TryConstruct::Trim &&
          record.members[1].must_understand);
    const auto seq=imported.related(record.members[0].type);
    const auto& seq_spec=std::get<native::SequenceSpec>(seq.spec());
    check(seq_spec.bound==7 && seq_spec.element_flags.external &&
          seq_spec.element_flags.try_construct==native::TryConstruct::UseDefault);
    check(seq.related(seq_spec.element).same_node(imported.related(record.members[2].type)));
    const auto string=seq.related(seq_spec.element).resolve_alias();
    check(std::get<native::StringSpec>(string.spec()).bound==16);
    const auto mapped=imported.related(record.members[1].type);
    const auto& map_spec=std::get<native::MapSpec>(mapped.spec());
    const auto mapped_array=mapped.related(map_spec.element);
    check(std::get<native::ArraySpec>(mapped_array.spec()).dimensions==
          std::vector<std::uint32_t>({32,256}));
    check(!imported.metadata());
    const wire::CompleteUnionType choice{2,{"M::Choice"},0x21,{Kind::Int16},
        {{7,1,{Kind::Boolean},{-3,8},"selected"},{2,0x41,{Kind::Int32},{},"fallback"}}};
    const auto union_ref=native::CompleteObjectImport::import(choice,{},limits);
    const auto& choice_spec=std::get<native::UnionSpec>(union_ref.spec());
    check(choice_spec.discriminator_key && choice_spec.branches[0].id==7 &&
          std::get<std::int64_t>(choice_spec.branches[0].cases.labels[0])==-3 &&
          choice_spec.branches[1].cases.is_default);
    auto invalid_union=choice;
    invalid_union.discriminator={Kind::UInt32};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_union,{},limits); });
    invalid_union=choice;
    invalid_union.members[0].labels={8,-3};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_union,{},limits); });
    invalid_union=choice;
    invalid_union.members[1].labels={8};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_union,{},limits); });


    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(root,{},limits); });
    auto invalid=root;
    invalid.members[0].type={Kind::Int8};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;
    invalid.flags=3;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;
    invalid.members[0].has_annotations=true;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;
    invalid.members[0].name="M::names";
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;
    invalid.detail.type_name="M::3Record";
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;
    invalid.members[0].id=1;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;
    auto invalid_sequence=sequence;
    invalid_sequence.equivalence_kind=0xf3;
    invalid.members[0].type={invalid_sequence};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid_sequence.equivalence_kind=0xf2;
    invalid_sequence.bounds={256};
    invalid.members[0].type={invalid_sequence};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    const wire::CompleteAliasType cycle{{"Cycle"},{alias_id}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import(cycle,{{alias_id.bytes,cycle}},limits);
    });
    rejects<std::length_error>([&] {
        (void)native::CompleteObjectImport::import(root,deps,{{256,1024},3});
    });
    check(bool(native::CompleteObjectImport::import(root,deps,limits)));
}
