#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include <dds/xtypes/detail/TypeView.hpp>
#include <cstdlib>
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
    w::CompleteSequenceType seq{0,7,{},1,{Kind::Int32}};
    seq.element_ann_builtin=st.members[0].ann_builtin;
    seq.element_ann_custom=st.ann_custom;
    const auto sequence=n::CompleteObjectImport::import(seq,deps,limits);
    check_copy(sequence);
    const auto element=n::TypeView(sequence).get_descriptor().collection_numeric_range(n::AnnotationSiteKind::CollectionElement);
    if (element.min!=n::AnnotationValue{std::int64_t{0}} || element.max!=n::AnnotationValue{std::int64_t{10}}) std::abort();
}
