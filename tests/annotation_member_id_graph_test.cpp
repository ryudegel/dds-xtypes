// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
const ArenaLimits limits{{8,16},1000};
TypeRef source_type() {
    TypeArenaBuilder builder(limits);
    const auto scalar=builder.reserve_node(), root=builder.reserve_node();
    builder.define_node(scalar,PrimitiveSpec{Kind::Int32});
    builder.define_node(root,StructSpec{"Record",AggregateExt::Final,{},{{7,"value",scalar}}});
    return TypeRef(builder.freeze(),root);
}
std::shared_ptr<const AnnotationDeclaration> tag(std::optional<std::uint32_t> id) {
    TypeArenaBuilder builder(limits);
    const auto text=builder.reserve_node();
    builder.define_node(text,StringSpec{Kind::String8,128});
    return std::make_shared<const AnnotationDeclaration>(builder.freeze(),"Tag",
        std::vector<AnnotationParameter>{{"text",text,AnnotationValue{std::string(40,'x')},id}});
}
void verify(const TypeRef& result, AnnotationSiteKind site, std::optional<std::uint32_t> id) {
    const auto& applications=result.custom_annotations({result.node(),site,0});
    check(applications.size()==1);
    const auto& application=applications.front();
    check(application.declaration->parameters().size()==1);
    check(application.declaration->parameters().front().member_id==id);
    check(std::get<std::string>(application.values.front())==std::string(48,'y'));
}
void round_trip(AnnotationSiteKind site, std::optional<std::uint32_t> id) {
    TypeGraphDraft pending(limits);
    const auto root=pending.import_type(source_type());
    pending.apply_custom(root,site,0,tag(id),{{0,std::string(48,'y')}});
    const auto first=pending.build(root);
    verify(first,site,id);
    TypeGraphDraft imported(limits);
    const auto copy=imported.import_type(first);
    const auto second=imported.build(copy);
    verify(second,site,id);
    check(!first.same_snapshot(second));
    check(same_resolved_declaration(first,second));
}
}
int main() {
    for (auto site:{AnnotationSiteKind::Type,AnnotationSiteKind::StructMember}) {
        round_trip(site,17u);
        round_trip(site,0u);
        round_trip(site,{});
    }
    const auto source=source_type();
    const auto declaration=tag(17u);
    const std::vector<AnnotationArgument> args{{0,std::string(48,'y')}};
    const auto applies=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);
        const auto root=graph.import_type(source);
        const bool failed=fail_at(n,[&]{graph.apply_custom(root,AnnotationSiteKind::StructMember,0,declaration,args);});
        if (failed) {
            check(graph.size()==2);
            const auto unchanged=graph.build(root);
            check(unchanged.custom_annotations({unchanged.node(),AnnotationSiteKind::StructMember,0}).empty());
            graph.apply_custom(root,AnnotationSiteKind::StructMember,0,declaration,args);
        }
        verify(graph.build(root),AnnotationSiteKind::StructMember,17u);
        return failed;
    });
    TypeGraphDraft staged(limits);
    const auto root=staged.import_type(source);
    staged.apply_custom(root,AnnotationSiteKind::Type,0,declaration,args);
    const auto attached=staged.build(root);
    const auto builds=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);
        const auto imported=graph.import_type(attached);
        TypeRef result;
        const bool failed=fail_at(n,[&]{result=graph.build(imported);});
        if (failed) {
            check(!result);
            result=graph.build(imported);
        }
        verify(result,AnnotationSiteKind::Type,17u);
        check(same_resolved_declaration(attached,result));
        return failed;
    });
    std::cout<<"annotation member ID apply positions: "<<applies<<"; imported build positions: "<<builds<<'\n';
}
