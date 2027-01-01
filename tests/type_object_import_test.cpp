// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <dds/xtypes/detail/TypeEquality.hpp>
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
    // Raw digest prefix only; these are not claimed to be TypeObject wire fixtures.
    check(wire::equivalence_hash_bytes("abc")==wire::EquivalenceHash({0x90,0x01,0x50,0x98,0x3c,0xd2,0x4f,0xb0,0xd6,0x96,0x3f,0x7d,0x28,0xe1}));
    const std::string octets("a\0b\xff",4);
    check(wire::equivalence_hash_bytes(octets)==wire::EquivalenceHash({0x0d,0xd4,0xdf,0x5b,0x5b,0xe5,0x3b,0x95,0x66,0xc5,0x33,0x87,0xec,0x9a}));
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
    using K=native::MemberDefaultKind;
    check(imported.metadata() && imported.metadata()->parts().defaults);
    const auto defaults=imported.metadata()->parts().defaults;
    check(defaults->lookup({inherited.node(),0}).kind==K::Unknown);
    check(defaults->lookup({imported.node(),0}).kind==K::Absent);
    check(defaults->lookup({imported.node(),1}).kind==K::Unknown);
    check(defaults->lookup_alias(seq_spec.element).kind==K::Unknown);
    check(!native::same_resolved_declaration(imported,native::TypeRef(imported.arena(),imported.node())));
    const wire::CompleteUnionType choice{2,{"M::Choice"},0x21,{Kind::Int16},
        {{7,1,{Kind::Boolean},{-3,8},"selected"},{2,0x41,{Kind::Int32},{},"fallback"}}};
    const auto union_ref=native::CompleteObjectImport::import(choice,{},limits);
    check(union_ref.metadata()->parts().defaults->lookup({union_ref.node(),0}).kind==K::Unknown);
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
    const auto child_form=children_ref.collection_identity_record();
    check(child_form && child_form->empty() && !tree_ref.collection_identity_record());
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

    // 원본 선언 순서/extent/default를 추측하지 않고 Annex B 값과 검증한다.
    const wire::EnumeratedProjection reversed{native::Extensibility::Appendable,{1,0}};
    const wire::CompleteEnumeratedType enumeration{0,8,{"M::Enum"},{{-3,0,"Negative"},{8,0,"First"}},reversed};
    const auto enumeration_ref=native::CompleteObjectImport::import(enumeration,{},limits);
    const auto& enumeration_spec=std::get<native::EnumSpec>(enumeration_ref.spec());
    check(enumeration_spec.literals[0].value==8 && enumeration_spec.ext==native::Extensibility::Appendable &&
          native::default_literal_index(enumeration_spec.literals)==0);
    auto default_enum=enumeration;
    default_enum.literals[0].flags=0x40;
    const auto default_ref=native::CompleteObjectImport::import(default_enum,{},limits);
    check(native::default_literal_index(std::get<native::EnumSpec>(default_ref.spec()).literals)==1);
    auto invalid_enum=enumeration;
    invalid_enum.projection.reset();
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_enum,{},limits); });
    invalid_enum=enumeration;invalid_enum.projection->declaration_order={0,0};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_enum,{},limits); });
    invalid_enum=enumeration;std::swap(invalid_enum.literals[0],invalid_enum.literals[1]);
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_enum,{},limits); });
    invalid_enum=enumeration;invalid_enum.literals[0].flags=1;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_enum,{},limits); });
    wire::CompleteHash enum_hash{};enum_hash.bytes[0]=0x39;
    auto enum_choice=choice;enum_choice.discriminator={enum_hash};
    const wire::CompleteDependencies enum_deps{{enum_hash.bytes,enumeration}};
    check(bool(native::CompleteObjectImport::import(enum_choice,enum_deps,limits)));
    enum_choice.members[0].labels={-4};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(enum_choice,enum_deps,limits); });
    const wire::CompleteBitmaskType mask{0,64,{"M::Mask"},{{1,0,"Low"},{63,0,"High"}},reversed};
    const auto mask_ref=native::CompleteObjectImport::import(mask,{},limits);
    check(std::get<native::BitmaskSpec>(mask_ref.spec()).flags[0].position==63);
    auto invalid_mask=mask;invalid_mask.bits[1].position=64;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_mask,{},limits); });
    invalid_mask=mask;invalid_mask.projection.reset();
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_mask,{},limits); });
    const wire::CompleteBitsetType bitset{0,{"M::Bits"},{{2,0,4,Kind::UInt8,"Small"},
        {16,0,8,Kind::UInt16,"Large"}},32};
    const auto bitset_ref=native::CompleteObjectImport::import(bitset,{},limits);
    const auto& bitset_spec=std::get<native::BitsetSpec>(bitset_ref.spec());
    check(bitset_spec.local_extent==32 && !bitset_spec.base && bitset_spec.fields[1].position==16);
    auto invalid_bitset=bitset;invalid_bitset.unbased_extent.reset();
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_bitset,{},limits); });
    invalid_bitset=bitset;invalid_bitset.fields[1].position=4;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_bitset,{},limits); });
    const wire::CompleteAnnotationType annotation{0,{"M::Note"},{{0,{Kind::Int32},"count",Kind::Int32,
        std::int64_t{3},true},{0,{enum_hash},"mode",Kind::Enum,std::int64_t{8},false}},
        std::vector<std::size_t>{1,0}};
    const auto annotation_ref=native::CompleteObjectImport::import(annotation,enum_deps,limits);
    const auto& annotation_spec=std::get<native::AnnotationSpec>(annotation_ref.spec());
    check(annotation_spec.parameters[0].name=="mode" && !annotation_spec.parameters[0].default_value &&
          !annotation_spec.parameters[0].member_id &&
          std::get<std::int64_t>(*annotation_spec.parameters[1].default_value)==3);
    auto invalid_annotation=annotation;invalid_annotation.parameters[0].value_kind=Kind::Int16;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_annotation,enum_deps,limits); });
    invalid_annotation=annotation;invalid_annotation.parameters[1].default_value=std::int64_t{-3};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_annotation,enum_deps,limits); });
    invalid_annotation=annotation;invalid_annotation.parameters[1].explicit_default.reset();
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_annotation,enum_deps,limits); });
    invalid_annotation=annotation;invalid_annotation.parameters[0].type={wire::StringIdentifier{0x70,0}};
    invalid_annotation.parameters[0].value_kind=Kind::String8;
    invalid_annotation.parameters[0].default_value=std::string(129,'a');
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_annotation,enum_deps,limits); });

    // ASCII code unit 1개와 surrogate pair 1개는 총 3 unit, 논리 6바이트다.
    const std::u16string supplementary{char16_t{0xd83d},char16_t{0xde00}};
    const wire::CompleteAnnotationType wide_defaults{0,{"M::Wide"},
        {{0,{wire::StringIdentifier{0x72,0}},"a",Kind::String16,std::u16string(u"A"),true},
         {0,{wire::StringIdentifier{0x72,0}},"b",Kind::String16,supplementary,true}},
        std::vector<std::size_t>{0,1}};
    auto retained_limit=limits;
    retained_limit.name_bytes=wide_defaults.detail.type_name.size()+2+6;
    const auto wide_ref=native::CompleteObjectImport::import(wide_defaults,{},retained_limit);
    const auto& wide_spec=std::get<native::AnnotationSpec>(wide_ref.spec());
    check(std::get<std::u16string>(*wide_spec.parameters[1].default_value)==supplementary);
    --retained_limit.name_bytes;
    rejects<std::length_error>([&] {
        (void)native::CompleteObjectImport::import(wide_defaults,{},retained_limit);
    });
    // 완성된 암시 기본값은 확인에만 쓰고 retained bytes에 넣지 않는다.
    auto implicit_wide=wide_defaults;
    implicit_wide.parameters[1].default_value=std::u16string{};
    implicit_wide.parameters[1].explicit_default=false;
    retained_limit.name_bytes=implicit_wide.detail.type_name.size()+2+2;
    const auto implicit_wide_ref=native::CompleteObjectImport::import(implicit_wide,{},retained_limit);
    check(!std::get<native::AnnotationSpec>(implicit_wide_ref.spec()).parameters[1].default_value);

    // Annex B custom applications resolve NameHash against the imported declaration.
    wire::CompleteHash note_hash{};note_hash.bytes[0]=0x41;
    const wire::CompleteDependencies note_deps{{note_hash.bytes,annotation},{enum_hash.bytes,enumeration}};
    const wire::AppliedAnnotation note{note_hash,std::vector<wire::AppliedAnnotationParameter>{
        {native::name_hash_bytes("count"),Kind::Int32,std::int64_t{42}}}};
    auto annotated=base;
    annotated.ann_custom={note};
    annotated.members[0].ann_custom={{note_hash,{}}};
    const auto annotated_ref=native::CompleteObjectImport::import(annotated,note_deps,limits);
    const auto& type_notes=annotated_ref.custom_annotations({annotated_ref.node(),native::AnnotationSiteKind::Type});
    const auto& member_notes=annotated_ref.custom_annotations({annotated_ref.node(),native::AnnotationSiteKind::StructMember});
    check(type_notes.size()==1 && member_notes.size()==1 && !type_notes[0].lexical && !type_notes[0].order);
    check(type_notes[0].declaration==member_notes[0].declaration &&
          type_notes[0].declaration->arena()==annotated_ref.arena());
    check(std::get<std::int64_t>(type_notes[0].values[0])==8 &&
          std::get<std::int64_t>(type_notes[0].values[1])==42 &&
          std::get<std::int64_t>(member_notes[0].values[1])==3);
    check(type_notes[0].decoded_origin && type_notes[0].decoded_origin->type_hash==note_hash.bytes);
    check(type_notes[0].decoded_origin->parameter_indices==std::optional<std::vector<std::size_t>>{{1}});
    check(member_notes[0].decoded_origin && !member_notes[0].decoded_origin->parameter_indices);
    auto empty_params=annotated;
    empty_params.members[0].ann_custom[0].param_seq.emplace();
    const auto empty_params_ref=native::CompleteObjectImport::import(empty_params,note_deps,limits);
    const auto& empty_notes=empty_params_ref.custom_annotations({empty_params_ref.node(),native::AnnotationSiteKind::StructMember});
    check(empty_notes[0].decoded_origin->parameter_indices && empty_notes[0].decoded_origin->parameter_indices->empty());
    check(!native::same_resolved_declaration(annotated_ref,empty_params_ref));
    auto explicit_default=annotated;
    explicit_default.members[0].ann_custom[0].param_seq=std::vector<wire::AppliedAnnotationParameter>{
        {native::name_hash_bytes("count"),Kind::Int32,std::int64_t{3}}};
    const auto explicit_ref=native::CompleteObjectImport::import(explicit_default,note_deps,limits);
    check(!native::same_resolved_declaration(annotated_ref,explicit_ref));
    auto other_hash=annotated;
    auto other_id=note_hash;other_id.bytes[1]=0x22;
    auto other_deps=note_deps;other_deps.emplace(other_id.bytes,annotation);
    other_hash.ann_custom[0].annotation_typeid=other_id;
    const auto other_ref=native::CompleteObjectImport::import(other_hash,other_deps,limits);
    check(!native::same_resolved_declaration(annotated_ref,other_ref));
    auto annotated_union=choice;
    annotated_union.discriminator_ann_custom={note};
    annotated_union.members[1].ann_custom={note};
    const auto union_notes=native::CompleteObjectImport::import(annotated_union,note_deps,limits);
    check(union_notes.custom_annotations({union_notes.node(),native::AnnotationSiteKind::Discriminator}).size()==1);
    check(union_notes.custom_annotations({union_notes.node(),native::AnnotationSiteKind::UnionBranch,1}).size()==1);
    auto invalid_note=annotated;
    invalid_note.ann_custom[0].param_seq->front().paramname_hash={};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_note,note_deps,limits); });
    invalid_note=annotated;invalid_note.ann_custom[0].param_seq->front().value_kind=Kind::Int16;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_note,note_deps,limits); });
    invalid_note=annotated;invalid_note.ann_custom[0].annotation_typeid=enum_hash;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_note,note_deps,limits); });
    invalid_note=annotated;invalid_note.ann_custom[0].param_seq->push_back(note.param_seq->front());
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(invalid_note,note_deps,limits); });
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(annotated,{},limits); });
    auto low_annotation_budget=limits;low_annotation_budget.validation_steps=20;
    rejects<std::length_error>([&] { (void)native::CompleteObjectImport::import(annotated,note_deps,low_annotation_budget); });

    // Remaining Annex B custom sites; enum/bitmask attachment indices must
    // follow the projected declaration order, not the wire sorted order.
    using Site=native::AnnotationSiteKind;
    const wire::CompleteAnnotationType simple_note{0,{"M::SimpleNote"},
        {{0,{Kind::Int32},"count",Kind::Int32,std::int64_t{3},true}},std::vector<std::size_t>{0}};
    const wire::CompleteDependencies simple_deps{{note_hash.bytes,simple_note}};
    const auto check_site=[](const native::TypeRef& ref,Site site,std::size_t index=0) {
        const auto& notes=ref.custom_annotations({ref.node(),site,index});
        check(notes.size()==1 && notes[0].declaration->arena()==ref.arena() &&
              std::get<std::int64_t>(notes[0].values[0])==42 && !notes[0].lexical && !notes[0].order);
    };
    auto annotated_alias=alias;
    annotated_alias.ann_custom={note};annotated_alias.related_ann_custom={note};
    const auto alias_notes=native::CompleteObjectImport::import(annotated_alias,simple_deps,limits);
    check_site(alias_notes,Site::Type);check_site(alias_notes,Site::AliasBase);
    wire::CompleteSequenceType annotated_sequence{0,7,{},1,{Kind::Int32}};
    annotated_sequence.element_ann_custom={note};
    const auto sequence_notes=native::CompleteObjectImport::import(annotated_sequence,simple_deps,limits);
    check_site(sequence_notes,Site::CollectionElement);
    wire::CompleteMapType annotated_map{0,7,{},1,{Kind::UInt32},1,{Kind::Int32}};
    annotated_map.key_ann_custom={note};annotated_map.element_ann_custom={note};
    const auto map_notes=native::CompleteObjectImport::import(annotated_map,simple_deps,limits);
    check_site(map_notes,Site::MapKey);check_site(map_notes,Site::CollectionElement);
    auto sidecar_limit=limits;sidecar_limit.metadata_items=1;
    rejects<std::length_error>([&]{(void)native::CompleteObjectImport::import(annotated_map,simple_deps,sidecar_limit);});
    auto one_application=annotated_map;one_application.key_ann_custom.clear();
    check_site(native::CompleteObjectImport::import(one_application,simple_deps,sidecar_limit),Site::CollectionElement);
    sidecar_limit.metadata_items=2;
    const auto retried_map=native::CompleteObjectImport::import(annotated_map,simple_deps,sidecar_limit);
    check_site(retried_map,Site::MapKey);check_site(retried_map,Site::CollectionElement);
    auto two_builtin=annotated_map;
    two_builtin.key_ann_custom.clear();two_builtin.element_ann_custom.clear();
    two_builtin.key_ann_builtin=wire::AppliedBuiltinMemberAnnotations{std::string("m"),{},{},{}};
    two_builtin.element_ann_builtin=two_builtin.key_ann_builtin;
    sidecar_limit.metadata_items=1;
    rejects<std::length_error>([&]{(void)native::CompleteObjectImport::import(two_builtin,{},sidecar_limit);});
    two_builtin.key_ann_builtin.reset();
    check(bool(native::CompleteObjectImport::import(two_builtin,{},sidecar_limit)));
    // Range-only sites consume their own sidecar cap, without text or custom entries.
    auto two_ranges=annotated_map;
    two_ranges.key_ann_custom.clear();two_ranges.element_ann_custom.clear();
    two_ranges.key_ann_builtin=wire::AppliedBuiltinMemberAnnotations{{},
        wire::BuiltinNumericValue{Kind::UInt32,std::uint64_t{1}},
        wire::BuiltinNumericValue{Kind::UInt32,std::uint64_t{5}}, {}};
    two_ranges.element_ann_builtin=wire::AppliedBuiltinMemberAnnotations{{},
        wire::BuiltinNumericValue{Kind::Int32,std::int64_t{-3}},
        wire::BuiltinNumericValue{Kind::Int32,std::int64_t{9}}, {}};
    sidecar_limit.metadata_items=1;
    rejects<std::length_error>([&]{(void)native::CompleteObjectImport::import(two_ranges,{},sidecar_limit);});
    sidecar_limit.metadata_items=2;
    const auto bounded_ranges=native::CompleteObjectImport::import(two_ranges,{},sidecar_limit);
    const auto bounded_parts=bounded_ranges.metadata()->parts();
    check(!bounded_parts.custom && !bounded_parts.builtin && bounded_parts.ranges);
    check(bounded_parts.ranges->effective_collection({bounded_ranges.node(),Site::MapKey}).min==native::AnnotationValue{std::uint64_t{1}});
    check(bounded_parts.ranges->effective_collection({bounded_ranges.node(),Site::CollectionElement}).max==native::AnnotationValue{std::int64_t{9}});
    wire::CompleteArrayType annotated_array{0,{2,3},{},1,{Kind::Int32}};
    annotated_array.ann_custom={note};annotated_array.element_ann_custom={note};
    const auto array_notes=native::CompleteObjectImport::import(annotated_array,simple_deps,limits);
    check_site(array_notes,Site::Type);check_site(array_notes,Site::CollectionElement);
    auto annotated_enum=enumeration;
    annotated_enum.ann_custom={note};annotated_enum.literals[0].ann_custom={note};
    const auto enum_notes=native::CompleteObjectImport::import(annotated_enum,simple_deps,limits);
    check_site(enum_notes,Site::Type);check_site(enum_notes,Site::EnumLiteral,1);
    check(enum_notes.custom_annotations({enum_notes.node(),Site::EnumLiteral,0}).empty());
    auto annotated_mask=mask;
    annotated_mask.ann_custom={note};annotated_mask.bits[0].ann_custom={note};
    const auto mask_notes=native::CompleteObjectImport::import(annotated_mask,simple_deps,limits);
    check_site(mask_notes,Site::Type);check_site(mask_notes,Site::BitFlag,1);
    check(mask_notes.custom_annotations({mask_notes.node(),Site::BitFlag,0}).empty());
    auto annotated_bitset=bitset;
    annotated_bitset.ann_custom={note};annotated_bitset.fields[1].ann_custom={note};
    const auto bitset_notes=native::CompleteObjectImport::import(annotated_bitset,simple_deps,limits);
    check_site(bitset_notes,Site::Type);check_site(bitset_notes,Site::Bitfield,1);
    annotated_map.key_ann_custom[0].param_seq->front().paramname_hash={};
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(annotated_map,simple_deps,limits); });
    annotated_enum.literals[0].has_annotations=true;
    rejects<std::invalid_argument>([&] { (void)native::CompleteObjectImport::import(annotated_enum,simple_deps,limits); });

    // Builtin semantic metadata: no IDL occurrence or spelling is fabricated.
    auto builtin=annotated;
    builtin.detail.ann_builtin=wire::AppliedBuiltinTypeAnnotations{
        wire::AppliedVerbatimAnnotation{"BEFORE_DECLARATION","cpp","text"}};
    builtin.members[0].ann_builtin=wire::AppliedBuiltinMemberAnnotations{
        std::string("m"),wire::BuiltinNumericValue{Kind::Int32,std::int64_t{-2}},
        wire::BuiltinNumericValue{Kind::Int32,std::int64_t{5}}};
    const auto builtin_ref=native::CompleteObjectImport::import(builtin,note_deps,limits);
    const auto& parts=builtin_ref.metadata()->parts();
    const auto type_site=native::AnnotationSite{builtin_ref.node(),Site::Type};
    const auto member_site=native::AnnotationSite{builtin_ref.node(),Site::StructMember};
    check(parts.builtin->text_at(type_site)->verbatim()[0].text=="text");
    check(parts.builtin->text_at(member_site)->unit()==std::optional<std::string>{"m"});
    check(parts.ranges->contains({builtin_ref.node(),0},std::int64_t{5}));
    check(!parts.ranges->contains({builtin_ref.node(),0},std::int64_t{6}));
    check(builtin_ref.builtin_occurrences(type_site).empty() && builtin_ref.custom_annotations(type_site).size()==1);
    auto invalid_builtin=builtin;
    invalid_builtin.members[0].ann_builtin->min->value_kind=Kind::Int16;
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_builtin,note_deps,limits);});
    invalid_builtin=builtin;invalid_builtin.members[0].ann_builtin->min->value=std::int64_t{6};
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_builtin,note_deps,limits);});
    auto hashed_builtin=builtin;hashed_builtin.members[0].ann_builtin->hash_id="id";
    const auto hashed_ref=native::CompleteObjectImport::import(hashed_builtin,note_deps,limits);
    const auto hashed_site=native::AnnotationSite{hashed_ref.node(),Site::StructMember};
    check(hashed_ref.metadata()->parts().builtin->text_at(hashed_site)->decoded_hash_id()==std::optional<std::string>{"id"});
    check(std::get<native::StructSpec>(hashed_ref.spec()).members[0].id==1);
    check(hashed_ref.builtin_occurrences(hashed_site).empty());
    check(!native::same_resolved_declaration(hashed_ref,builtin_ref));
    hashed_builtin.members[0].ann_builtin->hash_id="";
    const auto empty_hash=native::CompleteObjectImport::import(hashed_builtin,note_deps,limits);
    check(empty_hash.metadata()->parts().builtin->text_at({empty_hash.node(),Site::StructMember})->decoded_hash_id()==std::optional<std::string>{""});
    check(!native::same_resolved_declaration(empty_hash,builtin_ref));
    invalid_builtin=builtin;invalid_builtin.members[0].ann_builtin->hash_id=std::string(1,'\0');
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_builtin,note_deps,limits);});
    invalid_builtin=builtin;invalid_builtin.detail.ann_builtin->verbatim->placement="unknown";
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_builtin,note_deps,limits);});
    invalid_builtin=builtin;invalid_builtin.detail.ann_builtin->verbatim->language=std::string(33,'a');
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_builtin,note_deps,limits);});
    invalid_builtin=builtin;invalid_builtin.detail.ann_builtin->verbatim->text=std::string(10001,'a');
    rejects<std::length_error>([&]{(void)native::CompleteObjectImport::import(invalid_builtin,note_deps,limits);});
    wire::CompleteAliasType builtin_alias{{"M::Measure"},{Kind::Int32}};
    builtin_alias.detail.ann_builtin=builtin.detail.ann_builtin;
    builtin_alias.related_ann_builtin=builtin.members[0].ann_builtin;
    const auto measure=native::CompleteObjectImport::import(builtin_alias,{},limits);
    const auto* measure_text=measure.metadata()->parts().builtin->text_at({measure.node(),Site::Type});
    check(measure_text->unit()==std::optional<std::string>{"m"} && measure_text->verbatim().size()==1);
    check(measure.metadata()->parts().ranges->declared_alias(measure.node())!=nullptr);
    auto builtin_union=choice;
    builtin_union.discriminator_ann_builtin=builtin.detail.ann_builtin;
    builtin_union.members[0].ann_builtin=wire::AppliedBuiltinMemberAnnotations{std::string("s")};
    const auto builtin_choice=native::CompleteObjectImport::import(builtin_union,{},limits);
    check(builtin_choice.metadata()->parts().builtin->text_at({builtin_choice.node(),Site::Discriminator})->verbatim().size()==1);
    check(builtin_choice.metadata()->parts().builtin->text_at({builtin_choice.node(),Site::UnionBranch})->unit()==std::optional<std::string>{"s"});

    // Builtin units follow the same projected site indices as custom annotations.
    const wire::AppliedBuiltinMemberAnnotations unit_only{std::string("m")};
    const auto check_unit=[](const native::TypeRef& ref,Site site,std::size_t index=0) {
        const auto* text=ref.metadata()->parts().builtin->text_at({ref.node(),site,index});
        check(text && text->unit()==std::optional<std::string>{"m"});
    };
    annotated_sequence.element_ann_builtin=unit_only;
    check_unit(native::CompleteObjectImport::import(annotated_sequence,simple_deps,limits),Site::CollectionElement);
    annotated_map.key_ann_custom={note};
    annotated_map.key_ann_builtin=unit_only;annotated_map.element_ann_builtin=unit_only;
    const auto unit_map=native::CompleteObjectImport::import(annotated_map,simple_deps,limits);
    check_unit(unit_map,Site::MapKey);check_unit(unit_map,Site::CollectionElement);
    annotated_array.element_ann_builtin=unit_only;
    check_unit(native::CompleteObjectImport::import(annotated_array,simple_deps,limits),Site::CollectionElement);
    annotated_enum.literals[0].has_annotations=false;
    annotated_enum.literals[0].ann_builtin=unit_only;
    const auto unit_enum=native::CompleteObjectImport::import(annotated_enum,simple_deps,limits);
    check_unit(unit_enum,Site::EnumLiteral,1);
    check(!unit_enum.metadata()->parts().builtin->text_at({unit_enum.node(),Site::EnumLiteral,0}));
    annotated_mask.bits[0].ann_builtin=unit_only;
    check_unit(native::CompleteObjectImport::import(annotated_mask,simple_deps,limits),Site::BitFlag,1);
    annotated_bitset.fields[1].ann_builtin=unit_only;
    check_unit(native::CompleteObjectImport::import(annotated_bitset,simple_deps,limits),Site::Bitfield,1);
    annotated_sequence.element_ann_builtin->min=wire::BuiltinNumericValue{Kind::Int32,std::int64_t{0}};
    annotated_sequence.element_ann_builtin->max=wire::BuiltinNumericValue{Kind::Int32,std::int64_t{10}};
    const auto range_seq=native::CompleteObjectImport::import(annotated_sequence,simple_deps,limits);
    const native::AnnotationSite sequence_site{range_seq.node(),Site::CollectionElement};
    const auto& seq_ranges=range_seq.metadata()->parts().ranges;
    check(seq_ranges->contains_collection(sequence_site,std::int64_t{0}));
    check(seq_ranges->contains_collection(sequence_site,std::int64_t{10}));
    check(!seq_ranges->contains_collection(sequence_site,std::int64_t{11}));
    auto plain_sequence=annotated_sequence;plain_sequence.element_ann_builtin=unit_only;
    check(!native::same_resolved_declaration(range_seq,native::CompleteObjectImport::import(plain_sequence,simple_deps,limits)));
    annotated_array.element_ann_builtin=annotated_sequence.element_ann_builtin;
    const auto range_array=native::CompleteObjectImport::import(annotated_array,simple_deps,limits);
    check(range_array.metadata()->parts().ranges->contains_collection({range_array.node(),Site::CollectionElement},std::int64_t{5}));
    annotated_map.key_ann_builtin->min=wire::BuiltinNumericValue{Kind::UInt32,std::uint64_t{2}};
    annotated_map.element_ann_builtin=annotated_sequence.element_ann_builtin;
    const auto range_map=native::CompleteObjectImport::import(annotated_map,simple_deps,limits);
    check(!range_map.metadata()->parts().ranges->contains_collection({range_map.node(),Site::MapKey},std::uint64_t{1}));
    check(range_map.metadata()->parts().ranges->contains_collection({range_map.node(),Site::CollectionElement},std::int64_t{5}));
    auto invalid_range=annotated_sequence;invalid_range.element_ann_builtin->min->value_kind=Kind::Int16;
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_range,simple_deps,limits);});
    invalid_range=annotated_sequence;invalid_range.element_ann_builtin->min->value=std::int64_t{11};
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_range,simple_deps,limits);});
    invalid_range=annotated_sequence;invalid_range.element={Kind::Boolean};
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(invalid_range,simple_deps,limits);});
    auto unsupported_range=annotated_enum;unsupported_range.literals[0].ann_builtin->min=wire::BuiltinNumericValue{Kind::Int32,std::int64_t{0}};
    rejects<std::invalid_argument>([&]{(void)native::CompleteObjectImport::import(unsupported_range,simple_deps,limits);});
    annotated_mask.bits[0].ann_builtin->hash_id="retained";
    const auto hash_mask=native::CompleteObjectImport::import(annotated_mask,simple_deps,limits);
    check(hash_mask.metadata()->parts().builtin->text_at({hash_mask.node(),Site::BitFlag,1})->decoded_hash_id()==std::optional<std::string>{"retained"});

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
