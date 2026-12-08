#include <dds/xtypes/detail/TypeRef.hpp>
#include <dds/xtypes/detail/TypeEquality.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
// Independent frozen arenas exercise recursive comparison rather than the
// identical-snapshot shortcut. Only annotation identity varies.
TypeRef annotated(std::optional<std::uint32_t> id, bool member_site) {
    TypeArenaBuilder builder({{2,4},1000});
    auto scalar=builder.reserve_node(), root=builder.reserve_node();
    builder.define_node(scalar,PrimitiveSpec{Kind::Int32});
    builder.define_node(root,StructSpec{"Record",AggregateExt::Final,{},{{7,"value",scalar}}});
    auto arena=builder.freeze();
    auto declaration=std::make_shared<const AnnotationDeclaration>(arena,"Tag",
        std::vector<AnnotationParameter>{{"value",scalar,AnnotationValue{std::int64_t{10}},id}});
    AnnotationAttachmentBuilder attachments(arena);
    attachments.add_custom({root,member_site?AnnotationSiteKind::StructMember:AnnotationSiteKind::Type,0},declaration);
    auto metadata=std::make_shared<const DeclarationMetadata>(arena,
        DeclarationMetadataParts{attachments.freeze(),{},{},{},{}});
    return TypeRef(arena,root,metadata);
}
TypeRef ordered_builtin(AnnotationOrder order,bool member_site) {
    TypeArenaBuilder builder({{2,4},1000});
    const auto scalar=builder.reserve_node(), root=builder.reserve_node();
    builder.define_node(scalar,PrimitiveSpec{Kind::Int32});
    builder.define_node(root,StructSpec{"Record",AggregateExt::Final,{},{{7,"value",scalar}}});
    auto arena=builder.freeze();
    BuiltinSiteBuilder builtin(arena);
    builtin.add_occurrence({root,member_site?AnnotationSiteKind::StructMember:AnnotationSiteKind::Type,0},
        std::make_shared<const BuiltinOccurrence>("verbatim",AnnotationLexicalValues{},order));
    return TypeRef(arena,root,std::make_shared<const DeclarationMetadata>(arena,
        DeclarationMetadataParts{{},{},{},{},builtin.freeze()}));
}
void check_order_identity(bool member_site) {
    const auto a=ordered_builtin(0,member_site),same=ordered_builtin(0,member_site);
    const auto different=ordered_builtin(1,member_site),unknown=ordered_builtin({},member_site);
    check(same_resolved_declaration(a,same));
    check(!same_resolved_declaration(a,different) && !same_resolved_declaration(different,a));
    check(!same_resolved_declaration(a,unknown) && !same_resolved_declaration(unknown,a));
}
void check_annotation_identity(bool member_site) {
    const auto a=annotated(17,member_site), b=annotated(17,member_site);
    const auto other=annotated(18,member_site), absent=annotated({},member_site);
    const auto zero=annotated(0,member_site), zero_copy=annotated(0,member_site);
    check(!a.same_snapshot(b));
    check(same_resolved_declaration(a,b) && same_resolved_declaration(b,a));
    check(!same_resolved_declaration(a,other) && !same_resolved_declaration(other,a));
    check(!same_resolved_declaration(a,absent) && !same_resolved_declaration(absent,a));
    check(same_resolved_declaration(absent,annotated({},member_site)));
    check(same_resolved_declaration(zero,zero_copy) && !same_resolved_declaration(zero,absent));
    bool exhausted=false;
    try { (void)same_resolved_declaration(a,b,1); }
    catch (const std::length_error&) { exhausted=true; }
    check(exhausted);
}
}
int main() {
    auto ref=[] {
        TypeArenaBuilder builder({{2,1},100});
        auto p=builder.reserve_node(), a=builder.reserve_node();
        builder.define_node(p,PrimitiveSpec{Kind::Int32});
        builder.define_node(a,AliasSpec{"AliasType",p});
        return TypeRef(builder.freeze(),a);
    }();
    if (binding_kind(ref.spec())!=Kind::Alias || binding_name(ref.spec())!="AliasType" ||
        ref.resolve_alias().node()!=0) std::abort();
    auto primitive=ref.resolve_alias();
    if (!primitive.same_node(ref.related(0)) || primitive.same_node(ref)) std::abort();
    static_assert(!is_primitive(Kind::Structure) && !is_primitive(Kind::Annotation));
    check_annotation_identity(false);
    check_annotation_identity(true);
    check_order_identity(false);
    check_order_identity(true);
}
