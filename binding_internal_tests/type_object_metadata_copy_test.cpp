// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include <dds/xtypes/detail/ValueLayout.hpp>
#include "../tests/allocation_failure_fixture.hpp"
namespace n=dds::xtypes::detail;
namespace w=dds::xtypes::type_object_preview;
using n::Kind;
namespace {
constexpr n::ArenaLimits limits{{256,1024},10000};
void check_copy(const n::TypeRef& source) {
    n::TypeGraphDraft draft(limits);
    const auto copy=draft.build(draft.import_type(source));
    if (!n::same_resolved_declaration(source,copy) || source.arena()==copy.arena()) std::abort();
}
}
int main() {
    // Prior origin/hash/range copy regression moved out of the independent module.
    w::CompleteHash hash{};hash.bytes[0]=1;
    const w::CompleteAnnotationType note{0,{"M::Note"},{{0,{Kind::Int32},"count",Kind::Int32,std::int64_t{3},true}},std::vector<std::size_t>{0}};
    w::CompleteStructType st{4,{"M::S"},{},{{1,1,{Kind::Int32},"value"}}};
    st.ann_custom={{hash,std::vector<w::AppliedAnnotationParameter>{{n::name_hash_bytes("count"),Kind::Int32,std::int64_t{42}}}}};
    st.members[0].ann_custom={{hash,{}}};
    const w::CompleteDependencies deps{{hash.bytes,note}};
    const auto imported=n::CompleteObjectImport::import(st,deps,limits);
    check_copy(imported);
    n::TypeGraphDraft draft(limits);
    const auto root=draft.import_type(imported);
    const auto copied=draft.build(root);
    const auto original_member=n::TypeView(copied).get_member(1).value();
    if (original_member.default_selection().kind!=n::MemberDefaultKind::Unknown) std::abort();
    draft.set_member_default(root,0,std::int64_t{5});
    const auto edited=draft.build(root);
    if (edited.metadata()->parts().defaults->lookup({edited.node(),0}).kind!=n::MemberDefaultKind::Explicit ||
        n::same_resolved_declaration(copied,edited)) std::abort();
    n::TypeGraphDraft shifted(limits);
    const auto shifted_root=shifted.import_type(imported);
    shifted.insert_resolved_member(shifted_root,0,n::StructMember{2,"native",0},original_member.get_type());
    const auto inserted=shifted.build(shifted_root);
    const auto inserted_defaults=inserted.metadata()->parts().defaults;
    if (inserted_defaults->lookup({inserted.node(),0}).kind!=n::MemberDefaultKind::TypeDefault ||
        inserted_defaults->lookup({inserted.node(),1}).kind!=n::MemberDefaultKind::Unknown) std::abort();
    const auto removed=n::TypeGraphDraft::without_aggregate_member(inserted,0,limits);
    if (removed.metadata()->parts().defaults->lookup({removed.node(),0}).kind!=n::MemberDefaultKind::Unknown) std::abort();
    const w::CompleteAliasType alias{{"M::Number"},{Kind::Int32}};
    const auto decoded_alias=n::CompleteObjectImport::import(alias,{},limits);
    n::TypeGraphDraft alias_draft(limits);
    const auto alias_root=alias_draft.import_type(decoded_alias);
    const auto alias_copy=alias_draft.build(alias_root);
    if (!n::same_resolved_declaration(decoded_alias,alias_copy) ||
        alias_copy.metadata()->parts().defaults->lookup_alias(alias_copy.node()).kind!=n::MemberDefaultKind::Unknown) std::abort();
    alias_draft.set_alias_default(alias_root,n::AnnotationValue{std::int64_t{7}});
    const auto known_alias=alias_draft.build(alias_root);
    if (known_alias.metadata()->parts().defaults->lookup_alias(known_alias.node()).kind!=n::MemberDefaultKind::AliasDefault) std::abort();
    alias_draft.set_alias_default(alias_root,{});
    const auto cleared=alias_draft.build(alias_root);
    if (cleared.metadata()->parts().defaults->lookup_alias(cleared.node()).kind!=n::MemberDefaultKind::TypeDefault) std::abort();
    st.members[0].ann_builtin=w::AppliedBuiltinMemberAnnotations{std::string("m"),
        w::BuiltinNumericValue{Kind::Int32,std::int64_t{0}},w::BuiltinNumericValue{Kind::Int32,std::int64_t{10}},std::string("id")};
    const auto ranged=n::CompleteObjectImport::import(st,deps,limits);
    check_copy(ranged);
    n::TypeGraphDraft range_draft(limits);
    const auto ranged_root=range_draft.import_type(ranged);
    const auto check_range=[](const n::TypeRef& ref,n::DefaultRangeStatus status) {
        const auto member=n::TypeView(ref).get_member(1).value();
        const auto bounds=member.effective_numeric_range();
        if (bounds.min!=n::AnnotationValue{std::int64_t{0}} || bounds.max!=n::AnnotationValue{std::int64_t{10}} ||
            member.assess_default_range().status!=status ||
            n::TypeView(ref).key_projection_status()!=n::KeyProjectionStatus::NoKey) std::abort();
    };
    check_range(ranged,n::DefaultRangeStatus::Unknown);
    check_range(range_draft.build(ranged_root),n::DefaultRangeStatus::Unknown);
    range_draft.set_member_default(ranged_root,0,std::int64_t{5});
    check_range(range_draft.build(ranged_root),n::DefaultRangeStatus::WithinRange);
    check_range(ranged,n::DefaultRangeStatus::Unknown);

    // Failed publication must leave the previously published declaration available.
    const w::CompleteTypeObject ranged_object=st;
    const auto import_failures=sweep([&](std::size_t allocation) {
        auto published=imported;
        const auto publish=[&] { published=n::CompleteObjectImport::import(ranged_object,deps,limits); };
        const bool failed=fail_at(allocation,publish);
        if (failed) {
            check(published.same_snapshot(imported));
            publish();
        }
        check(published.arena()!=imported.arena() && n::same_resolved_declaration(published,ranged));
        check_range(published,n::DefaultRangeStatus::Unknown);
        return failed;
    });
    const auto expected_edit=range_draft.build(ranged_root);
    const auto draft_failures=sweep([&](std::size_t allocation) {
        auto published=ranged;
        const auto publish=[&] { published=range_draft.build(ranged_root); };
        const bool failed=fail_at(allocation,publish);
        if (failed) {
            check(published.same_snapshot(ranged));
            check_range(published,n::DefaultRangeStatus::Unknown);
            publish();
        }
        check(published.arena()!=ranged.arena() && n::same_resolved_declaration(published,expected_edit));
        check_range(published,n::DefaultRangeStatus::WithinRange);
        return failed;
    });
    std::cout << "publication allocation failures: Complete " << import_failures
              << ", draft " << draft_failures << '\n';

    const w::CompleteUnionType choice{2,{"M::Choice"},0x21,{Kind::Int16},
        {{7,1,{Kind::Boolean},{-3,8},"selected"},{2,0x41,{Kind::Int32},{},"fallback"}}};
    const auto union_ref=n::CompleteObjectImport::import(choice,{},limits);
    n::TypeGraphDraft union_draft(limits);
    const auto union_copy=union_draft.build(union_draft.import_type(union_ref));
    for (const auto& ref:{union_ref,union_copy}) {
        const auto view=n::TypeView(ref);
        const auto selected=view.select_union_member(std::int64_t{-3});
        const auto fallback=view.select_union_member(std::int64_t{0});
        if (!selected || selected->get_id()!=7u || selected->index()!=0 ||
            selected->default_selection().kind!=n::MemberDefaultKind::Unknown ||
            !fallback || fallback->get_id()!=2u || fallback->index()!=1) std::abort();
    }
    const w::CompleteArrayType array{0,{2,3,4},{},1,{Kind::Int32}};
    const auto array_ref=n::CompleteObjectImport::import(array,{},limits);
    n::TypeGraphDraft array_draft(limits);
    const auto array_copy=array_draft.build(array_draft.import_type(array_ref));
    for (const auto& ref:{array_ref,array_copy}) {
        const n::ArrayIndexLayout layout(ref,24);
        if (layout.extent()!=24 || layout.rank()!=3 ||
            n::TypeView(layout.element_type()).get_kind()!=Kind::Int32 ||
            layout.flatten({1,2,3}).value!=23 ||
            layout.coordinates({17})!=std::vector<std::uint32_t>({1,1,1})) std::abort();
    }
    w::CompleteSequenceType seq{0,7,{},1,{Kind::Int32}};
    seq.element_ann_builtin=st.members[0].ann_builtin;
    seq.element_ann_custom=st.ann_custom;
    w::CompleteStructType sample_schema{4,{"M::SampleView"},{},{{11,1,{Kind::Int32},"number"},
        {12,9,{Kind::Boolean},"optional_flag"}}};
    const auto imported_sample=n::CompleteObjectImport::import(sample_schema,{},limits);
    n::TypeGraphDraft sample_draft(limits);
    const auto copied_sample=sample_draft.build(sample_draft.import_type(imported_sample));
    for (const auto& ref:{imported_sample,copied_sample}) {
        const n::StructureSlotLayout layout(ref);
        const auto number=layout.find_slot(n::StructureSlotLayout::MemberId{11});
        const auto optional_flag=layout.find_slot(n::StructureSlotLayout::MemberId{12});
        if (!number || !optional_flag) std::abort();
        const n::StructureSampleIndexView visible(layout,{*number});
        const auto number_index=visible.find_index(*number);
        if (!number_index || visible.find_index(*optional_flag) ||
            layout.member_at(visible.slot_at(*number_index)).get_id()!=11u) std::abort();
    }
    const auto sequence=n::CompleteObjectImport::import(seq,deps,limits);
    check_copy(sequence);
    n::TypeGraphDraft collection_draft(limits);
    const auto sequence_copy=collection_draft.build(collection_draft.import_type(sequence));
    for (const auto& ref:{sequence,sequence_copy}) {
        const n::VariableCollectionIndexLayout layout(ref,6,8);
        const auto append=layout.append_index();
        if (!append || append->value!=6 || layout.element_limit()!=7 ||
            !layout.contains({5}) || layout.contains({6}) ||
            n::TypeView(layout.descriptor().element_type()).get_kind()!=Kind::Int32 ||
            n::VariableCollectionIndexLayout(ref,7,8).append_index()) std::abort();
    }
    const auto element=n::TypeView(sequence).get_descriptor().collection_numeric_range(n::AnnotationSiteKind::CollectionElement);
    if (element.min!=n::AnnotationValue{std::int64_t{0}} || element.max!=n::AnnotationValue{std::int64_t{10}}) std::abort();
}
