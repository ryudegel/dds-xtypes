// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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
    {
        using R=CollectionIdentityRequirement;
        TypeArenaBuilder builder({{4,8},1000});
        const auto scalar=builder.reserve_node(),seq=builder.reserve_node();
        const auto arr=builder.reserve_node(),map=builder.reserve_node();
        builder.define_node(scalar,PrimitiveSpec{Kind::Int32});
        builder.define_node(seq,SequenceSpec{scalar,4});
        builder.define_node(arr,ArraySpec{scalar,{4}});
        builder.define_node(map,MapSpec{scalar,scalar,4});
        const auto arena=builder.freeze();
        OperationBudget work({1000,1000,8,4096});
        const std::vector<CollectionIdentityEntry> valid{
            {seq,std::string("M::Numbers"),R::RequireTypeObject},
            {arr,std::nullopt,R::RequireTypeObject},
            {map,std::nullopt,R::InferFromSemantics}};
        check(validate_collection_identities(*arena,valid,work)==Status::Ok);
        check(validate_collection_identities(*arena,{valid[0],valid[0]},work)==Status::InvalidArgument);
        check(validate_collection_identities(*arena,{{scalar,std::nullopt,R::RequireTypeObject}},work)==Status::InvalidArgument);
        check(validate_collection_identities(*arena,{{99,std::nullopt,R::RequireTypeObject}},work)==Status::InvalidArgument);
        check(validate_collection_identities(*arena,{{seq,std::string("M::Numbers"),R::InferFromSemantics}},work)==Status::InvalidArgument);
        check(validate_collection_identities(*arena,{{seq,std::string{},R::RequireTypeObject}},work)==Status::InvalidArgument);
        check(validate_collection_identities(*arena,{{seq,std::nullopt,static_cast<R>(99)}},work)==Status::InvalidArgument);
        OperationBudget denied({1000,0,8,4096});
        check(validate_collection_identities(*arena,valid,denied)==Status::BudgetExceeded);
        bool rejected=false;
        try { CollectionDeclarationIdentity legacy(arena,{{arr,""}},3,256); }
        catch (const std::invalid_argument&) { rejected=true; }
        check(rejected);
        auto retained=std::make_shared<const CollectionDeclarationIdentity>(arena,
            CollectionDeclarationIdentity::Names{{seq,"M::Numbers"},{arr,""}},3,256,
            CollectionDeclarationIdentity::RetainedFormsTag{});
        std::size_t named_count=0,record_count=0;
        retained->visit([&](NodeId,const std::string&){++named_count;});
        retained->visit_records([&](NodeId,const std::string&){++record_count;});
        check(named_count==1 && record_count==2);
        const auto metadata=std::make_shared<const DeclarationMetadata>(arena,
            DeclarationMetadataParts{{},{},{},{},{},retained});
        const TypeRef named(arena,seq,metadata),anonymous(arena,arr,metadata),infer(arena,map,metadata);
        check(named.collection_name()=="M::Numbers" && anonymous.collection_name().empty());
        check(anonymous.collection_identity_record().has_value() && !infer.collection_identity_record());
        std::optional<CollectionIdentityEntry> entry;
        check(collection_identity(anonymous,work,entry)==Status::Ok && entry && !entry->declared_name);
        check(collection_identity(infer,work,entry)==Status::Ok && !entry);
        check(collection_identity(TypeRef(arena,scalar),work,entry)==Status::Ok && !entry);
    }
}
