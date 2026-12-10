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
    // DEF-03: signed and unsigned 8-bit kinds from the 1.3 PDF.
    for (const auto kind:{Kind::Int8,Kind::UInt8}) {
        invalid.members[0].type={kind};
        const auto eight=native::CompleteObjectImport::import(invalid,deps,limits);
        const auto& member=std::get<native::StructSpec>(eight.spec()).members[0];
        const auto member_type=eight.related(member.type);
        check(std::get<native::PrimitiveSpec>(member_type.spec()).kind==kind);
    }
    invalid=root;invalid.detail.type_name="M::_Record";
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid,deps,limits); });
    invalid=root;invalid.members[0].name="_field";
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

    // 7.3.4.9.2: the anonymous sequence has its own one-based SCC slot.
    wire::CompleteHash component_hash{};
    component_hash.bytes[0]=0xaa;
    const wire::CompleteComponentMemberId tree_id{component_hash,2,1};
    const wire::CompleteComponentMemberId seq_id{component_hash,2,2};
    const wire::CompleteComponentMemberId relative_tree{{},2,1};
    const wire::CompleteStructType tree{2,{"M::Tree"},{},
        {{4,1,{seq_id},"children"},{8,1,{Kind::Int32},"value"}}};
    const wire::CompleteSequenceType children_spec{0,12,{},1,{relative_tree}};
    const wire::CompleteComponents group{{component_hash.bytes,{tree,children_spec}}};
    const auto tree_ref=native::CompleteObjectImport::import_component(tree_id,group,{},limits);
    const auto& tree_type=std::get<native::StructSpec>(tree_ref.spec());
    const auto children_ref=tree_ref.related(tree_type.members[0].type);
    const auto& sequence_type=std::get<native::SequenceSpec>(children_ref.spec());
    check(sequence_type.bound==12 && children_ref.related(sequence_type.element).same_node(tree_ref));
    const auto seq_root=native::CompleteObjectImport::import_component(seq_id,group,{},limits);
    check(std::get<native::SequenceSpec>(seq_root.spec()).bound==12);

    // DEF-06: direct anonymous collection labels are owner.member, not
    // an empty name. Keep graph edges correct while reversing slot order.
    auto reversed_tree=tree;
    reversed_tree.members[0].type={relative_tree};
    auto reversed_children=children_spec;
    reversed_children.element={wire::CompleteComponentMemberId{{},2,2}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            seq_id,{{component_hash.bytes,{reversed_children,reversed_tree}}},{},limits);
    });
    // The equivalent direct union member rule is independent of the root slot.
    const wire::CompleteUnionType union_owner{2,{"M::RecursiveChoice"},1,{Kind::Int32},
        {{1,1,{seq_id},{1},"items"}}};
    check(bool(native::CompleteObjectImport::import_component(
        tree_id,{{component_hash.bytes,{union_owner,children_spec}}},{},limits)));
    auto reversed_union=union_owner;
    reversed_union.members[0].type={relative_tree};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            seq_id,{{component_hash.bytes,{reversed_children,reversed_union}}},{},limits);
    });
    // 1.3 does not give an unambiguous sorting label for typedef-owned
    // anonymous collections. Preserve the existing decoded preview boundary.
    const wire::CompleteAliasType alias_owner{{"M::Alias"},{wire::CompleteComponentMemberId{{},3,2}}};
    const wire::CompleteSequenceType alias_children{0,7,{},1,{wire::CompleteComponentMemberId{{},3,3}}};
    const wire::CompleteStructType alias_tree{2,{"M::Tree"},{},
        {{1,1,{wire::CompleteComponentMemberId{{},3,1}},"items"}}};
    check(bool(native::CompleteObjectImport::import_component({component_hash,3,3},
        {{component_hash.bytes,{alias_owner,alias_children,alias_tree}}},{},limits)));

    const wire::CompleteAliasType outside{{"M::Forest"},{tree_id}};
    const auto alias_ref=native::CompleteObjectImport::import(outside,{},limits,group);
    const auto target=alias_ref.resolve_alias();
    const auto sub=target.related(std::get<native::StructSpec>(target.spec()).members[0].type);
    check(sub.related(std::get<native::SequenceSpec>(sub.spec()).element).same_node(target));

    for (const auto bad_id: {wire::CompleteComponentMemberId{component_hash,2,0},
                             wire::CompleteComponentMemberId{component_hash,2,3},
                             wire::CompleteComponentMemberId{component_hash,3,1},
                             relative_tree}) {
        rejects<std::invalid_argument>([&] {
            (void)native::CompleteObjectImport::import_component(bad_id,group,{},limits);
        });
    }
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(tree_id,{}, {},limits);
    });
    auto invalid_children=children_spec;
    invalid_children.element={Kind::UInt32};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            tree_id,{{component_hash.bytes,{tree,invalid_children}}},{},limits);
    });
    auto inconsistent_length=children_spec;
    inconsistent_length.element={wire::CompleteComponentMemberId{{},3,1}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            tree_id,{{component_hash.bytes,{tree,inconsistent_length}}},{},limits);
    });
    // An inline-only cycle is rejected by the same shared semantic graph.
    const wire::CompleteStructType inline_loop{2,{"M::Second"},{},{{1,1,{tree_id},"first"}}};
    auto inline_tree=tree;
    inline_tree.detail.type_name="M::First";
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            tree_id,{{component_hash.bytes,{inline_tree,inline_loop}}},{},limits);
    });
    const wire::CompleteStructType later_name{2,{"M::ZFirst"},{},{{1,9,{seq_id},"second"}}};
    const wire::CompleteStructType earlier_name{2,{"M::ASecond"},{},{{1,9,{tree_id},"first"}}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            tree_id,{{component_hash.bytes,{later_name,earlier_name}}},{},limits);
    });
    // A zero hash inside a separate direct dependency must never borrow its caller's SCC.
    auto scoped_tree=tree;
    scoped_tree.members.push_back({10,1,{alias_id},"unscoped"});
    const wire::CompleteAliasType unscoped{{"M::Unscoped"},{relative_tree}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            tree_id,{{component_hash.bytes,{scoped_tree,children_spec}}},{{alias_id.bytes,unscoped}},limits);
    });

    rejects<std::length_error>([&] {
        (void)native::CompleteObjectImport::import_component(tree_id,group,{},{{256,1024},2});
    });
    check(bool(native::CompleteObjectImport::import_component(tree_id,group,{},limits)));

    // DEF-04: 명시된 단계의 참조 형식을 검증하고 기존 preview는 유지한다.
    using Form=wire::SccReferenceForm;
    const wire::ImportPolicy hash_input{Form::HashInput,true,true};
    const wire::ImportPolicy resolved_input{Form::Resolved,true,true};
    auto hash_tree=tree;
    hash_tree.members[0].type={wire::CompleteComponentMemberId{{},2,2}};
    auto resolved_children=children_spec;
    resolved_children.element={tree_id};
    const wire::CompleteComponents hash_group{{component_hash.bytes,{hash_tree,children_spec}}};
    const wire::CompleteComponents resolved_group{{component_hash.bytes,{tree,resolved_children}}};
    for (const auto& entry:{std::make_pair(hash_group,hash_input),
                            std::make_pair(resolved_group,resolved_input)}) {
        const auto ref=native::CompleteObjectImport::import_component(tree_id,entry.first,{},limits,entry.second);
        const auto child=ref.related(std::get<native::StructSpec>(ref.spec()).members[0].type);
        check(child.related(std::get<native::SequenceSpec>(child.spec()).element).same_node(ref));
        check(bool(native::CompleteObjectImport::import(outside,{},limits,entry.first,entry.second)));
        rejects<std::invalid_argument>([&] {
            (void)native::CompleteObjectImport::import_component(tree_id,group,{},limits,entry.second);
        });
    }
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component({component_hash,1,1},
            {{component_hash.bytes,{tree}}},{},limits,hash_input);
    });
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component({component_hash,3,3},
            {{component_hash.bytes,{alias_owner,alias_children,alias_tree}}},{},limits,hash_input);
    });
    // DEF-05: 수신 preview와 정규 문자열 생성 검증의 경계를 구분한다.
    for (const auto discriminator:{std::uint8_t{0x71},std::uint8_t{0x73}}) {
        for (const auto bound:{0u,1u,255u,256u}) {
            const wire::CompleteAliasType large{{"Large"},{wire::StringIdentifier{discriminator,bound}}};
            const auto ref=native::CompleteObjectImport::import(large,{},limits).resolve_alias();
            check(std::get<native::StringSpec>(ref.spec()).bound==bound);
            if (bound<=255) rejects<std::invalid_argument>([&] {
                (void)native::CompleteObjectImport::import(large,{},limits,{},hash_input);
            });
            else check(bool(native::CompleteObjectImport::import(large,{},limits,{},hash_input)));
            if (bound<=255) {
                const wire::CompleteAliasType small{{"Small"},{wire::StringIdentifier{
                    static_cast<std::uint8_t>(discriminator-1),bound}}};
                check(bool(native::CompleteObjectImport::import(small,{},limits,{},hash_input)));
            }
        }
    }

    // Complete map has a separate key and value descriptor, including flags.
    const wire::CompleteMapType complete_map{0,17,{},1,{Kind::UInt32},6,{alias_id}};
    const auto complete_map_ref=native::CompleteObjectImport::import(complete_map,deps,limits);
    const auto& complete_map_spec=std::get<native::MapSpec>(complete_map_ref.spec());
    check(complete_map_spec.bound==17 && !complete_map_spec.key_flags.external &&
          complete_map_spec.element_flags.external &&
          complete_map_spec.element_flags.try_construct==native::TryConstruct::UseDefault);
    check(std::get<native::PrimitiveSpec>(complete_map_ref.arena()->at(complete_map_spec.key)).kind==Kind::UInt32);
    check(std::get<native::AliasSpec>(complete_map_ref.arena()->at(complete_map_spec.element)).name=="M::Name");
    auto bad_map=complete_map;
    bad_map.key_flags=0;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    bad_map=complete_map;bad_map.element_flags=0x81;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    bad_map=complete_map;bad_map.has_key_annotations=true;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    bad_map=complete_map;bad_map.has_element_annotations=true;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    bad_map=complete_map;bad_map.detail=wire::CompleteTypeDetail{"M::NamedMap"};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    bad_map=complete_map;bad_map.flags=1;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    bad_map=complete_map;bad_map.key={Kind::Float32};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_map,deps,limits); });
    auto bad_alias=alias;bad_alias.flags=1;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_alias,deps,limits); });
    bad_alias=alias;bad_alias.related_flags=1;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(bad_alias,deps,limits); });

    // Recursive map values are represented by the same component slots.
    const wire::CompleteMapType recursive_map{0,0,{},1,{Kind::UInt32},1,{relative_tree}};
    const auto map_tree=native::CompleteObjectImport::import_component(
        tree_id,{{component_hash.bytes,{tree,recursive_map}}},{},limits);
    const auto map_child=map_tree.related(std::get<native::StructSpec>(map_tree.spec()).members[0].type);
    const auto& map_child_spec=std::get<native::MapSpec>(map_child.spec());
    check(map_child_spec.bound==0 && map_child.related(map_child_spec.element).same_node(map_tree));
    auto reversed_map=recursive_map;
    reversed_map.element={wire::CompleteComponentMemberId{{},2,2}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            seq_id,{{component_hash.bytes,{reversed_map,reversed_tree}}},{},limits);
    });
    // Multiple direct references do not identify a unique containing member.
    // The importer must not silently select a guessed sorting label.
    auto ambiguous_tree=reversed_tree;
    ambiguous_tree.members.push_back({10,1,{relative_tree},"otherChildren"});
    check(bool(native::CompleteObjectImport::import_component(
        seq_id,{{component_hash.bytes,{reversed_children,ambiguous_tree}}},{},limits)));
    check(bool(native::CompleteObjectImport::import(complete_map,deps,limits)));
    // Complete array uses a mandatory empty type detail for the anonymous subset.
    const wire::CompleteArrayType complete_array{0,{32,256},{},6,{alias_id}};
    const auto array_ref=native::CompleteObjectImport::import(complete_array,deps,limits);
    const auto& array_spec=std::get<native::ArraySpec>(array_ref.spec());
    check(array_spec.dimensions==std::vector<std::uint32_t>{32,256} &&
          array_spec.element_flags.external && array_spec.element_flags.try_construct==native::TryConstruct::UseDefault);
    const auto array_element=array_ref.related(array_spec.element);
    check(std::get<native::AliasSpec>(array_element.spec()).name=="M::Name");
    const auto reject_array=[&](const wire::CompleteArrayType& invalid_array) {
        rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_array,deps,limits); });
    };
    auto bad_array=complete_array;bad_array.dimensions={};reject_array(bad_array);
    bad_array=complete_array;bad_array.dimensions={1,0};reject_array(bad_array);
    bad_array=complete_array;bad_array.dimensions.assign(33,1);reject_array(bad_array);
    bad_array=complete_array;bad_array.flags=1;reject_array(bad_array);
    bad_array=complete_array;bad_array.element_flags=0;reject_array(bad_array);
    bad_array=complete_array;bad_array.element_flags=0x81;reject_array(bad_array);
    bad_array=complete_array;bad_array.detail.type_name="M::NamedArray";reject_array(bad_array);
    bad_array=complete_array;bad_array.detail.has_annotations=true;reject_array(bad_array);
    bad_array=complete_array;bad_array.has_element_annotations=true;reject_array(bad_array);
    rejects<std::length_error>([&] { (void)native::CompleteObjectImport::import(complete_array,deps,{{256,1024},2}); });
    const wire::CompleteArrayType recursive_array{0,{4},{},5,{relative_tree}};
    const auto array_tree=native::CompleteObjectImport::import_component(
        tree_id,{{component_hash.bytes,{tree,recursive_array}}},{},limits);
    const auto array_child=array_tree.related(std::get<native::StructSpec>(array_tree.spec()).members[0].type);
    check(array_child.related(std::get<native::ArraySpec>(array_child.spec()).element).same_node(array_tree));
    auto reversed_array=recursive_array;reversed_array.element={wire::CompleteComponentMemberId{{},2,2}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component(
            seq_id,{{component_hash.bytes,{reversed_array,reversed_tree}}},{},limits);
    });
    // DEF-07: malformed SCC input must not leak a programmer-error exception.
    wire::CompleteHash forward_hash{};forward_hash.bytes[0]=0x9c;
    const wire::CompleteUnionType forward{1,{"A::U"},1,{wire::CompleteComponentMemberId{{},2,2}},{}};
    const wire::CompleteAliasType later{{"B::Alias"},{Kind::Int32}};
    rejects<std::invalid_argument>([&] {
        (void)native::CompleteObjectImport::import_component({forward_hash,2,1},
            {{forward_hash.bytes,{forward,later}}},{},limits);
    });

}
