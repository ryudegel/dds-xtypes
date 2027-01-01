// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include "allocation_failure_fixture.hpp"

using namespace dds::xtypes::detail;
namespace {
constexpr auto type_site=AnnotationSiteKind::Type;
constexpr auto member_site=AnnotationSiteKind::StructMember;
const ArenaLimits limits{{64,512},100000};
using Bool=AnnotationSetting<bool>;
using Policy=AnnotationOmissionPolicy;
template<class E,class F> void rejects(F&& f) {try {f();} catch (const E&) {return;} check(false);}
struct Fixture {
    TypeRef root,scalar;
    std::shared_ptr<const AnnotationDeclaration> tag;
};
BuiltinOccurrenceRef occurrence(std::string name, std::string value) {
    return std::make_shared<const BuiltinOccurrence>(std::move(name),AnnotationLexicalValues{{"value",std::move(value)}});
}
Fixture fixture(AnnotationOrder last=10) {
    TypeArenaBuilder b(limits);
    const auto scalar=b.reserve_node(),tag=b.reserve_node(),record=b.reserve_node(),alias=b.reserve_node();
    b.define_node(scalar,PrimitiveSpec{Kind::Int32});
    b.define_node(tag,AnnotationSpec{"Tag",{{"value",scalar,AnnotationValue{std::int64_t{4}},0}}});
    b.define_node(record,StructSpec{"Record",AggregateExt::Final,{},{{7,"value",scalar}}});
    b.define_node(alias,AliasSpec{"RecordAlias",record});
    auto arena=b.freeze();
    auto decl=std::make_shared<const AnnotationDeclaration>(arena,tag);
    AnnotationAttachmentBuilder custom(arena);
    const AnnotationSite site{record,member_site,0};
    custom.add_custom(site,decl); // historical order is unavailable
    custom.add_custom(site,decl,{{0,std::int64_t{9}}},Policy::XTypes13,last);
    BuiltinSiteBuilder builtins(arena);
    builtins.add_occurrence(site,occurrence("must_understand","false"));
    builtins.add_occurrence(site,std::make_shared<const BuiltinOccurrence>("optional",AnnotationLexicalValues{{"value","false"}},2));
    auto meta=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{custom.freeze(),{},{},{},builtins.freeze()});
    return {TypeRef(arena,alias,meta),TypeRef(arena,scalar,meta),std::move(decl)};
}
void check_order(const std::vector<AnnotationOrder>& custom,const std::vector<AnnotationOrder>& builtin,
        const std::vector<AnnotationOrder>& expected) {
    check(custom.size()+builtin.size()==expected.size());
    for (std::size_t i=0;i<expected.size();++i) {
        const auto result=select_annotation_occurrence(custom.size(),builtin.size(),i,
            [&](auto j){return custom.at(j);},[&](auto j){return builtin.at(j);});
        check(result && result->order==expected[i]);
        if (i==0) check(!result->builtin); // unknown custom before unknown builtin
        if (i==1) check(result->builtin);
    }
}
void check_frozen(const TypeView& view,const std::vector<AnnotationOrder>& expected) {
    const auto m=view.get_member(7).value();
    std::vector<AnnotationOrder> custom,builtin;
    for (std::size_t i=0;i<m.custom_annotations().size();++i) custom.push_back(m.custom_annotation(i)->application_order());
    for (const auto& item:m.builtin_occurrences()) builtin.push_back(item->order);
    check_order(custom,builtin,expected);
}
void check_live(const TypeGraphDraft& g,const TypeGraphDraft::Id& root,std::size_t index,
        const std::vector<AnnotationOrder>& expected) {
    auto owner=g.annotation_owner(root,member_site);
    std::vector<AnnotationOrder> custom,builtin;
    for (const auto& item:g.custom_annotation_handles(owner,member_site,index)) custom.push_back(item.application->order);
    for (const auto& item:g.builtin_occurrences(owner,member_site,index)) builtin.push_back(item->order);
    check_order(custom,builtin,expected);
}
void apply_key(TypeGraphDraft& g,const TypeGraphDraft::Id& root,std::size_t index) {
    auto owner=g.annotation_owner(root,member_site);
    g.apply_builtin_occurrence(root,member_site,index,occurrence("key","true"),[&]{
        StructMemberAnnotations a{};a.key=Bool::bare();g.apply_struct_member_annotations(owner,index,a);
    });
}
}
int main() {
    const auto f=fixture();
    const std::vector<AnnotationOrder> original{{},{},2,10},after_custom{{},{},2,10,11},after_key{{},{},2,10,11,12};
    const TypeView before(f.root);check_frozen(before,original);
    TypeGraphDraft graph(limits);const auto root=graph.import_type(f.root);
    check_live(graph,root,0,original);
    graph.apply_custom(root,member_site,0,f.tag,{{0,std::int64_t{8}}});
    const TypeView custom_snapshot(graph.build(root));
    check_live(graph,root,0,after_custom);check_frozen(custom_snapshot,after_custom);
    apply_key(graph,root,0);
    check_live(graph,root,0,after_key);
    const TypeView keyed(graph.build(root));check_frozen(keyed,after_key);
    check(std::get<StructMember>(keyed.get_member(7)->get_descriptor().definition).key);
    auto owner=graph.annotation_owner(root,member_site);
    // A failed semantic lowering may already have edited the draft. The outer
    // transaction must restore both the semantic value and the occurrence list.
    rejects<std::invalid_argument>([&]{
        graph.apply_builtin_occurrence(root,member_site,0,occurrence("key","false"),[&]{
            StructMemberAnnotations a{};a.key=Bool::explicit_value(false);graph.apply_struct_member_annotations(owner,0,a);
            throw std::invalid_argument("forced rollback after semantic edit");
        });
    });
    check(same_resolved_declaration(keyed.model_type(),graph.build(root)));
    graph.insert_resolved_member(root,0,StructMember{8,"first",0},f.scalar);
    check_live(graph,root,1,after_key);
    const auto shifted=TypeView(graph.build(root));check_frozen(shifted,after_key);
    check(shifted.get_member_by_index(0)->get_id()==8u && shifted.get_member_by_index(1)->get_id()==7u);
    check(shifted.get_member(8)->custom_annotations().empty());
    graph.apply_custom(root,member_site,1,f.tag);
    const std::vector<AnnotationOrder> extended{{},{},2,10,11,12,13};
    check_live(graph,root,1,extended);
    auto final=TypeView(graph.build(root));check_frozen(final,extended);
    // Type-site annotations must not be delegated to the alias's base.
    graph.apply_custom(root,type_site,0,f.tag);
    const TypeView with_type(graph.build(root));check(with_type.custom_annotation(0)->application_order()==0);
    check_frozen(with_type,extended);
    check_frozen(before,original);check_frozen(custom_snapshot,after_custom);check_frozen(keyed,after_key);
    TypeGraphDraft copy(limits);auto copy_root=copy.import_type(with_type.model_type());
    check_frozen(TypeView(copy.build(copy_root)),extended);
    check(same_resolved_declaration(with_type.model_type(),copy.build(copy_root)));
    // Exhaustion must fail at staging, not publish an invalid maximal ordinal.
    auto exhausted=fixture((std::numeric_limits<std::size_t>::max)()-1);
    TypeGraphDraft full(limits);auto full_root=full.import_type(exhausted.root);const auto full_size=full.size();
    rejects<std::length_error>([&]{full.apply_custom(full_root,member_site,0,exhausted.tag);});
    rejects<std::length_error>([&]{apply_key(full,full_root,0);});
    check(full.size()==full_size && same_resolved_declaration(exhausted.root,full.build(full_root)));
    const auto custom_failures=sweep([&](std::size_t n){
        TypeGraphDraft attempt(limits);auto id=attempt.import_type(f.root);auto old=attempt.build(id);auto size=attempt.size();
        const auto failed=fail_at(n,[&]{attempt.apply_custom(id,member_site,0,f.tag);});
        if (failed) {
            check(attempt.size()==size && same_resolved_declaration(old,attempt.build(id)));
            check_live(attempt,id,0,original);attempt.apply_custom(id,member_site,0,f.tag);
        }
        check_frozen(TypeView(attempt.build(id)),after_custom);return failed;
    });
    const auto builtin_failures=sweep([&](std::size_t n){
        TypeGraphDraft attempt(limits);auto id=attempt.import_type(f.root);attempt.apply_custom(id,member_site,0,f.tag);
        auto old=attempt.build(id);auto size=attempt.size();
        const auto failed=fail_at(n,[&]{apply_key(attempt,id,0);});
        if (failed) {
            check(attempt.size()==size && same_resolved_declaration(old,attempt.build(id)));
            check_live(attempt,id,0,after_custom);apply_key(attempt,id,0);
        }
        check_frozen(TypeView(attempt.build(id)),after_key);return failed;
    });
    std::cout<<"annotation order graph failure sites: custom="<<custom_failures<<", builtin="<<builtin_failures<<'\n';
}
