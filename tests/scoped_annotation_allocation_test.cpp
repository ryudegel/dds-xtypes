// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedDeclarationModel.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
}
int main() {
    const std::string name(64,'A'), value(64,'x');
    // Both lexical occurrences and their quotas survive failed allocations.
    const auto first=sweep([&](std::size_t n) {
        ScopeRegistry scope({2,64,128,32});
        std::optional<AnnotationDefinitionSite> site;
        const bool failed=fail_at(n,[&]{site=scope.declare_annotation_definition(0,name);});
        if (failed) {
            check(!site && scope.size()==1 && scope.annotation_count()==0);
            site=scope.declare_annotation_definition(0,name);
        }
        check(site->ordinal==0 && scope.annotation_count()==1);
        check(scope.declare_annotation_definition(0,name).ordinal==1);
        rejects<std::length_error>([&]{scope.declare_annotation_definition(0,name);});
        return failed;
    });
    const auto repeat=sweep([&](std::size_t n) {
        ScopeRegistry scope({2,64,128,32});
        const auto base=scope.declare_annotation_definition(0,name);
        std::optional<AnnotationDefinitionSite> site;
        const bool failed=fail_at(n,[&]{site=scope.declare_annotation_definition(0,name);});
        if (failed) {
            check(!site && scope.annotation_definition_count(base.annotation)==1);
            site=scope.declare_annotation_definition(0,name);
        }
        check(site->annotation==base.annotation && site->ordinal==1);
        rejects<std::length_error>([&]{scope.declare_annotation_definition(0,name);});
        return failed;
    });
    ScopeArenaBuilder source({{2,1},256},{8,256,128,32},2);
    const auto p=source.reserve_node(); source.define_node(p,StringSpec{Kind::String8,0});
    const auto d0=source.declare_annotation_definition(name);
    const auto d1=source.declare_annotation_definition(name);
    const auto source_root=source.reserve_node();
    source.define_annotation_node(d0.annotation(),source_root,AnnotationSpec{name,{{"value",source.local_id(p),AnnotationValue{value}}}},{p});
    const auto m=source.enter_module("M"); source.leave(m);
    const auto types=source.freeze();
    const auto site=ModuleAnnotationSite::create(types,m);
    const auto declaration=std::make_shared<const AnnotationDeclaration>(types->arena_ref(),source.local_id(source_root));
    const auto bind_first=sweep([&](std::size_t n) {
        ScopedAnnotationDeclarationBuilder b(types,1);
        const bool failed=fail_at(n,[&]{b.bind_definition(d0,declaration);});
        if (failed) {
            rejects<std::logic_error>([&]{b.bind_definition(d1,declaration);});
            b.bind_definition(d0,declaration);
        }
        b.bind_definition(d1,declaration);
        check(b.freeze()->at(d0.annotation())==declaration);
        return failed;
    });
    const auto bind_repeat=sweep([&](std::size_t n) {
        ScopedAnnotationDeclarationBuilder b(types,1);
        b.bind_definition(d0,declaration);
        const bool failed=fail_at(n,[&]{b.bind_definition(d1,declaration);});
        if (failed) {
            rejects<std::logic_error>([&]{b.freeze();});
            b.bind_definition(d1,declaration);
        }
        check(b.freeze()->at(d0.annotation())==declaration);
        return failed;
    });
    ScopedAnnotationDeclarationBuilder bindings(types,1);
    bindings.bind_definition(d0,declaration); bindings.bind_definition(d1,declaration);
    const auto catalog=bindings.freeze();
    const auto catalog_freeze=sweep([&](std::size_t n) {
        ScopedAnnotationDeclarations::Ref next;
        const bool failed=fail_at(n,[&]{next=bindings.freeze();});
        if (failed) { check(!next); next=bindings.freeze(); }
        check(next->at(d0.annotation())==declaration && catalog->at(d0.annotation())==declaration);
        return failed;
    });
    const auto module_new=sweep([&](std::size_t n) {
        ScopedModuleAnnotationBuilder b(catalog,{1,1,64});
        const bool failed=fail_at(n,[&]{b.add_custom_bare(site,d0.annotation());});
        if (failed) { check(b.freeze()->at(site).empty()); b.add_custom_bare(site,d0.annotation()); }
        check(b.freeze()->at(site).at(0).values.at(0)==AnnotationValue{value});
        rejects<std::length_error>([&]{b.add_custom_bare(site,d0.annotation());});
        return failed;
    });
    const auto module_existing=sweep([&](std::size_t n) {
        ScopedModuleAnnotationBuilder b(catalog,{2,2,128});
        b.add_custom_bare(site,d0.annotation());
        const auto before=b.freeze();
        const bool failed=fail_at(n,[&]{b.add_custom_bare(site,d0.annotation());});
        if (failed) { check(b.freeze()->at(site).size()==1); b.add_custom_bare(site,d0.annotation()); }
        check(before->at(site).size()==1 && b.freeze()->at(site).size()==2);
        rejects<std::length_error>([&]{b.add_custom_bare(site,d0.annotation());});
        return failed;
    });
    ScopedModuleAnnotationBuilder modules(catalog,{1,1,64});
    modules.add_custom_bare(site,d0.annotation());
    const auto module_freeze=sweep([&](std::size_t n) {
        ScopedModuleAnnotations::Ref next;
        const bool failed=fail_at(n,[&]{next=modules.freeze();});
        if (failed) { check(!next); next=modules.freeze(); }
        check(next->at(site).at(0).values.at(0)==AnnotationValue{value});
        return failed;
    });
    const auto sidecar=modules.freeze();
    const auto composition=sweep([&](std::size_t n) {
        ScopedDeclarationModel::Ref next;
        const bool failed=fail_at(n,[&]{next=ScopedDeclarationModel::create(types,{}, {},100,100,catalog,100,sidecar);});
        if (failed) { check(!next); next=ScopedDeclarationModel::create(types,{}, {},100,100,catalog,100,sidecar); }
        check(next->annotations()==catalog && next->module_annotations()==sidecar);
        return failed;
    });
    std::cout << "scoped allocation failure sites: first=" << first << " repeat=" << repeat
              << " bind_first=" << bind_first << " bind_repeat=" << bind_repeat
              << " catalog_freeze=" << catalog_freeze << " module_new=" << module_new
              << " module_existing=" << module_existing << " module_freeze=" << module_freeze
              << " composition=" << composition << '\n';
    // Allocation failure in the canonical symbol-to-node publication must
    // leave the reserved slot and schema binding available for retry.
    const auto canonical_definition=sweep([&](std::size_t n) {
        ScopeArenaBuilder b({{2,1},256},{8,256,128,32},2);
        const auto scalar=b.reserve_node();b.define_node(scalar,StringSpec{Kind::String8,0});
        const auto ref=b.declare_annotation(name);const auto node=b.reserve_node();
        const AnnotationSpec spec{name,{{"value",b.local_id(scalar),AnnotationValue{value},17}}};
        const std::vector<SourceTypeRef> deps{scalar};
        const bool failed=fail_at(n,[&]{b.define_annotation_node(ref,node,spec,deps);});
        if (failed) {rejects<std::logic_error>([&]{b.freeze();});b.define_annotation_node(ref,node,spec,deps);}
        const auto model=b.freeze();check(model->annotation_node(ref)==model->local_id(node));
        ScopedAnnotationDeclarationBuilder canonical_bindings(model);
        const auto canonical=canonical_bindings.bind_canonical(ref);
        check(canonical->annotation_node()==model->local_id(node));
        check(canonical->apply({})[0]==AnnotationValue{value});
        return failed;
    });
    std::cout << "canonical source definition failure sites: " << canonical_definition << '\n';

}
