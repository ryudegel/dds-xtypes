// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/DeclarationMetadata.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using S = AnnotationSiteKind;
    using Setting = AnnotationSetting<bool>;
    TypeArenaBuilder b({{5,4},100});
    for (int i=0;i<5;++i) b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"S",AggregateExt::Final,{},{{0,"x",0}}});
    b.define_node(2,EnumSpec{"E",32,Extensibility::Final,{{"A",0}}});
    b.define_node(3,EnumSpec{"F",32,Extensibility::Final,{{"B",0}}});
    b.define_node(4,EnumSpec{"G",32,Extensibility::Final,{{"C",0}}});
    auto arena=b.freeze();
    const AnnotationSite member{1,S::StructMember,0}, type{1,S::Type};
    BuiltinTextBuilder text;
    text.set_unit("m/s");
    text.add_verbatim("abc");
    auto details=text.freeze();
    BuiltinSiteBuilder builder(arena);
    auto initial=builder.freeze();
    check(!initial->text_at(member) && !initial->enum_setting(2).present());
    fails<std::invalid_argument>([&]{builder.add_text({1,S::StructMember,1},details);});
    fails<std::out_of_range>([&]{builder.add_text({5,S::Type},details);});
    fails<std::invalid_argument>([&]{builder.add_text(type,BuiltinTextBuilder{}.freeze());});
    builder.add_text(member,details);
    builder.add_enum_setting(2,Setting{});
    builder.add_enum_setting(2,Setting::bare());
    auto first=builder.freeze();
    builder.add_enum_setting(3,Setting::explicit_value(true));
    builder.add_enum_setting(4,Setting::explicit_value(false));
    text.add_verbatim("later","c++",VerbatimPlacement::EndFile);
    builder.add_text(type,text.freeze());
    auto second=builder.freeze();
    check(first->text_at(member)->unit()=="m/s");
    check(first->text_at(member)->verbatim().size()==1 && !first->text_at(type));
    check(second->text_at(type)->verbatim().size()==2);
    check(second->enum_setting(2).present() && !second->enum_setting(2).argument());
    check(second->enum_setting(3).argument()==true && second->enum_setting(4).argument()==false);
    check(second->enum_policy(2).ignore() && second->enum_policy(3).ignore() && !second->enum_policy(4).ignore());
    check(!first->enum_policy(3).declared);
    const auto& e=std::get<EnumSpec>(arena->at(2)).literals;
    const auto& f=std::get<EnumSpec>(arena->at(3)).literals;
    check(!enum_literal_names_compatible(e,f,first->enum_policy(2),first->enum_policy(3)));
    check(enum_literal_names_compatible(e,f,second->enum_policy(2),second->enum_policy(3)));
    fails<std::invalid_argument>([&]{builder.add_enum_setting(2,Setting::bare());});
    fails<std::invalid_argument>([&]{builder.add_enum_setting(1,Setting::bare());});
    fails<std::invalid_argument>([&]{second->enum_setting(0);});
    fails<std::invalid_argument>([&]{builder.add_text(member,details);});
    BuiltinSiteBuilder limited(arena,{2,3,7});
    fails<std::length_error>([&]{limited.add_text(type,text.freeze());});
    limited.add_text(member,details); // 3 + 3 + 1 UTF-8 bytes
    limited.add_enum_setting(2,Setting::bare());
    fails<std::length_error>([&]{limited.add_enum_setting(3,Setting::bare());});
    check(limited.freeze()->text_at(member)->verbatim().size()==1);
    BuiltinSiteBuilder zero(arena,{0,0,0});
    zero.add_enum_setting(2,{});
    fails<std::length_error>([&]{zero.add_enum_setting(2,Setting::bare());});
    DeclarationMetadataParts parts{}; parts.builtin=second;
    auto model=std::make_shared<const DeclarationMetadata>(arena,parts);
    fails<std::invalid_argument>([&]{DeclarationMetadata foreign(b.freeze(),parts);});
    fails<std::invalid_argument>([]{BuiltinSiteBuilder invalid(nullptr);});
    // The storage boundary rejects bad chronology without consuming its budget.
    const auto occurrence=[](AnnotationOrder order) {
        return std::make_shared<const BuiltinOccurrence>("nested",AnnotationLexicalValues{},order);
    };
    BuiltinSiteBuilder ordered(arena,{2,5,30});
    ordered.add_occurrence(type,occurrence({}));
    ordered.add_occurrence(type,occurrence(2));
    const auto old_ordered=ordered.freeze();
    fails<std::invalid_argument>([&]{ordered.add_occurrence(type,occurrence(2));});
    fails<std::invalid_argument>([&]{ordered.add_occurrence(type,occurrence(1));});
    fails<std::invalid_argument>([&]{ordered.add_occurrence(type,occurrence({}));});
    fails<std::length_error>([&]{ordered.add_occurrence(type,occurrence((std::numeric_limits<std::size_t>::max)()));});
    ordered.add_occurrence(type,occurrence(3));
    ordered.add_occurrence(member,occurrence(0));
    ordered.add_occurrence(member,occurrence(1));
    const auto retained=ordered.freeze();
    check(old_ordered->occurrences_at(type).size()==2);
    check(retained->occurrences_at(type).size()==3 && retained->occurrences_at(type)[2]->order==3);
    check(retained->occurrences_at(member).size()==2 && retained->occurrences_at(member)[0]->order==0);
    fails<std::length_error>([&]{ordered.add_occurrence(member,occurrence(2));});
    // Compose mixed legacy/known occurrences without inventing old chronology.
    auto decl=std::make_shared<const AnnotationDeclaration>(arena,"Tag",std::vector<AnnotationParameter>{{"v",0,AnnotationValue{std::int64_t{7}}}});
    AnnotationAttachmentBuilder custom(arena);custom.add_custom(type,decl);
    auto mixed=DeclarationMetadataParts{custom.freeze(),{},{},{},retained};
    fails<std::length_error>([&]{DeclarationMetadata rejected(arena,mixed,2);});
    const DeclarationMetadata composed(arena,mixed,3);
    check(!composed.parts().custom->at(type)[0].order);
    // The common custom storage is also used by source annotation adapters.
    AnnotationApplicationStorage<AnnotationSite> storage({3,3,48});
    auto apply=[](const AnnotationDeclaration& d){return d.apply({});};
    storage.add(type,decl,apply,{},{});
    storage.add(type,decl,apply,{},2);
    fails<std::invalid_argument>([&]{storage.add(type,decl,apply,{},2);});
    fails<std::invalid_argument>([&]{storage.add(type,decl,apply,{},{});});
    storage.add(type,decl,apply,{},3);
    const auto custom_snapshot=storage.snapshot();
    check(custom_snapshot.at(type).size()==3 && custom_snapshot.at(type)[2].order==3);
    fails<std::length_error>([&]{storage.add(type,decl,apply,{},4);});
    // Native source adapters explicitly provide a shared ordinal; old callers
    // retain the unknown prefix. The composition boundary rejects collisions.
    using P=AnnotationOmissionPolicy;
    AnnotationAttachmentBuilder known(arena);
    known.add_custom(type,decl);
    known.add_custom_bare(type,decl,P::Idl42,0); // explicit default required for a bare IDL annotation
    known.add_custom_named(type,decl,{{"v",std::int64_t{4}}},P::Idl42,2);
    known.add_custom_positional(member,decl,std::int64_t{5},P::Idl42,0);
    BuiltinSiteBuilder known_builtins(arena);
    known_builtins.add_occurrence(type,occurrence(1));
    known_builtins.add_occurrence(type,occurrence(3));
    known_builtins.add_occurrence(member,occurrence(1));
    const auto good=DeclarationMetadataParts{known.freeze(),{},{},{},known_builtins.freeze()};
    const DeclarationMetadata known_model(arena,good);
    const auto& left=known_model.parts().custom->at(type);
    const auto& right=known_model.parts().builtin->occurrences_at(type);
    for (std::size_t i=0;i<5;++i) {
        const auto selection=select_annotation_occurrence(left.size(),right.size(),i,
            [&](auto j){return left[j].order;},[&](auto j){return right[j]->order;});
        check(bool(selection));
        check(i==0?!selection->order:selection->order==i-1);
    }
    known_builtins.add_occurrence(type,occurrence(4));
    known.add_custom(type,decl,{},P::XTypes13,4);
    fails<std::invalid_argument>([&]{DeclarationMetadata collision(arena,
        {known.freeze(),{},{},{},known_builtins.freeze()});});
    check(known_model.parts().custom->at(type).size()==3 && known_model.parts().builtin->occurrences_at(type).size()==2);
    // Allocation failures on first insertion, append and snapshot freeze must
    // preserve the previous list and the ability to reuse the same ordinal.
    const auto first_builtin=sweep([&](std::size_t n) {
        BuiltinSiteBuilder attempt(arena,{1,1,6});
        const auto item=occurrence(0);
        const bool failed=fail_at(n,[&]{attempt.add_occurrence(type,item);});
        if (failed) {check(attempt.freeze()->occurrences_at(type).empty());attempt.add_occurrence(type,item);}
        check(attempt.freeze()->occurrences_at(type).front()->order==0);
        return failed;
    });
    const auto append_builtin=sweep([&](std::size_t n) {
        BuiltinSiteBuilder attempt(arena,{1,2,12});
        attempt.add_occurrence(type,occurrence(0));
        const auto old=attempt.freeze();const auto item=occurrence(1);
        const bool failed=fail_at(n,[&]{attempt.add_occurrence(type,item);});
        if (failed) {check(attempt.freeze()->occurrences_at(type).size()==1);attempt.add_occurrence(type,item);}
        check(old->occurrences_at(type).size()==1 && attempt.freeze()->occurrences_at(type).back()->order==1);
        return failed;
    });
    const auto append_custom=sweep([&](std::size_t n) {
        AnnotationAttachmentBuilder attempt(arena,{2,2,32});
        attempt.add_custom(type,decl,{},P::XTypes13,0);
        const auto old=attempt.freeze();
        const bool failed=fail_at(n,[&]{attempt.add_custom(type,decl,{},P::XTypes13,1);});
        if (failed) {check(attempt.freeze()->at(type).size()==1);attempt.add_custom(type,decl,{},P::XTypes13,1);}
        check(old->at(type).size()==1 && attempt.freeze()->at(type).back().order==1);
        return failed;
    });
    const auto freeze_custom=sweep([&](std::size_t n) {
        AnnotationAttachmentBuilder attempt(arena);
        attempt.add_custom(type,decl,{},P::XTypes13,0);
        AnnotationAttachments::Ref frozen;
        const bool failed=fail_at(n,[&]{frozen=attempt.freeze();});
        if (failed) {check(!frozen);frozen=attempt.freeze();}
        check(frozen->at(type).size()==1 && frozen->at(type).front().order==0);
        return failed;
    });
    std::cout<<"ordered allocation sites: builtin first="<<first_builtin<<", builtin append="<<append_builtin
        <<", custom append="<<append_custom<<", custom freeze="<<freeze_custom<<'\n';
    arena.reset();second.reset();
    check(model->parts().builtin->text_at(member)->unit()=="m/s");
}
