// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedDeclarationModel.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch(const E&) { return; } std::abort(); }
}
int main() {
    using K=ScopeSymbolKind;
    using P=AnnotationOmissionPolicy;
    ScopeArenaBuilder b({{8,8},200},{32,1024,256,64},4);
    const auto p=b.reserve_node(); b.define_node(p,StringSpec{Kind::String8,0});
    const auto tag=b.declare_annotation("Tag");
    const auto root=b.reserve_node();
    b.define_annotation_node(tag,root,AnnotationSpec{"Tag",{{"value",b.local_id(p),AnnotationValue{std::string("default")}}}},{p});
    const auto m=b.enter_module("M");
    const auto n=b.enter_module("N"); b.leave(n);
    const auto c=b.declare_other("C",K::Constant); b.leave(m);
    const auto types=b.freeze();
    const auto other=b.freeze();
    const auto decl=std::make_shared<const AnnotationDeclaration>(types->arena_ref(),b.local_id(root));
    ScopedAnnotationDeclarationBuilder bindings(types); bindings.bind(tag,decl);
    const auto catalog=bindings.freeze();
    ScopedModuleAnnotationBuilder builder(catalog,{4,4,64});
    const auto module=ModuleAnnotationSite::create(types,m), nested=ModuleAnnotationSite::create(types,n);
    const auto foreign=ModuleAnnotationSite::create(other,m);
    rejects<std::invalid_argument>([&]{ModuleAnnotationSite::create(types,0);});
    rejects<std::invalid_argument>([&]{ModuleAnnotationSite::create(types,c);});
    rejects<std::out_of_range>([&]{ModuleAnnotationSite::create(types,999);});
    rejects<std::invalid_argument>([&]{ModuleAnnotationSite::create({},m);});
    rejects<std::invalid_argument>([&]{ScopedModuleAnnotationBuilder bad(ScopedAnnotationDeclarations::Ref{});});
    rejects<std::invalid_argument>([&]{builder.add_custom_bare(foreign,tag);});
    rejects<std::invalid_argument>([&]{builder.add_custom_named(module,tag,{{"VALUE",std::string("x")}},P::Idl42);});
    check(builder.freeze()->at(module).empty());
    builder.add_custom_bare(module,tag,P::Idl42);
    const auto before=builder.freeze();
    const AnnotationValue large=std::string(70,'x');
    rejects<std::length_error>([&]{builder.add_custom_positional(module,tag,large);});
    builder.add_custom_named(module,tag,{{"VALUE",std::string("named")}});
    builder.add_custom_positional(nested,tag,std::string("positional"));
    builder.add_custom(nested,tag,{{0,std::string("indexed")}});
    const auto after=builder.freeze();
    check(before->at(module).size()==1 && before->at(nested).empty());
    check(after->at(module).size()==2 && after->at(nested).size()==2);
    check(after->at(module)[0].declaration==decl);
    check(std::get<std::string>(after->at(module)[1].values[0])=="named");
    check(std::get<std::string>(after->at(nested)[1].values[0])=="indexed");
    rejects<std::length_error>([&]{builder.add_custom_bare(module,tag);});
    rejects<std::invalid_argument>([&]{after->at(foreign);});
    rejects<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,{}, {},100,100,{},100,after);});
    rejects<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,{}, {},100,100,bindings.freeze(),100,after);});
    const auto model=ScopedDeclarationModel::create(types,{}, {},100,100,catalog,100,after);
    check(model->module_annotations()==after && model->types().arena().size()==2);
    check(!model->metadata().parts().custom);
}
