// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BuiltinResolver.hpp>
#include <dds/xtypes/detail/BuiltinCatalog.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if(!ok) {std::cerr<<"builtin resolver check failed\n";std::exit(1);} }
template<class E,class F> void rejects(F f) {try{f();}catch(const E&){return;}check(false);}
int main() {
    const ArenaLimits catalog_limits{{8,16},10000};
    std::size_t recognized=0,materialized=0;
    for (const auto& entry:builtin_catalog) {
        ++recognized;check(find_builtin_annotation(entry.name)==&entry);
        auto decl=make_builtin_declaration(entry.name,catalog_limits);
        check(bool(decl)==builtin_declaration_supported(entry.form));
        if (decl) {
            ++materialized;check(decl->name()==entry.name && decl->annotation_node());
            const auto& spec=std::get<AnnotationSpec>(decl->arena()->at(*decl->annotation_node()));
            check(&spec.parameters==&decl->parameters());
            for (std::size_t i=0;i<spec.parameters.size();++i) check(spec.parameters[i].member_id==i);
        }
    }
    check(recognized==28 && materialized==23);
    check(!find_builtin_annotation("KEY") && !find_builtin_annotation("vendor"));
    auto representation=make_builtin_declaration("data_representation",catalog_limits);
    check(representation && representation->parameters().size()==1 && representation->is_representation_mask(0));
    const auto& rp=representation->parameters().front();
    const auto& mask=std::get<BitmaskSpec>(representation->arena()->at(rp.type));
    check(rp.name=="allowed_kinds" && !rp.default_value && mask.name=="DataRepresentationMask" && mask.bound==32);
    check(mask.flags.size()==3 && mask.flags[0].name=="XCDR1" && mask.flags[0].position==0 && mask.flags[2].position==2);
    check(std::get<std::uint64_t>(representation->apply_positional(std::uint64_t{0xffffffffu})[0])==0xffffffffu);
    rejects<std::invalid_argument>([&]{representation->apply_positional(std::uint64_t{0x100000000ull});});
    rejects<std::invalid_argument>([&]{representation->apply_positional(std::int64_t{1});});
    rejects<std::invalid_argument>([&]{representation->apply_bare(AnnotationOmissionPolicy::Idl42);});
    // Ordinary user-defined annotations must not acquire a general bitmask domain.
    rejects<std::invalid_argument>([&]{AnnotationDeclaration invalid(representation->arena(),"UserMask",{{"value",rp.type}});});
    const auto invalid_schema=[&](std::string name,BitmaskSpec bitmask,std::string parameter){
        TypeArenaBuilder builder(catalog_limits);const auto b=builder.reserve_node(),a=builder.reserve_node();
        builder.define_node(b,std::move(bitmask));builder.define_node(a,AnnotationSpec{std::move(name),{{std::move(parameter),b}}});
        (void)builder.freeze();
    };
    rejects<std::invalid_argument>([&]{invalid_schema("UserMask",mask,"allowed_kinds");});
    rejects<std::invalid_argument>([&]{invalid_schema("data_representation",mask,"value");});
    auto bad_mask=mask;bad_mask.flags[2].position=3;
    rejects<std::invalid_argument>([&]{invalid_schema("data_representation",bad_mask,"allowed_kinds");});
    auto key=make_builtin_declaration("key",catalog_limits);
    check(std::get<bool>(key->apply_bare()[0]));
    auto id=make_builtin_declaration("id",catalog_limits);
    rejects<std::invalid_argument>([&]{id->apply_bare(AnnotationOmissionPolicy::Idl42);});
    check(std::get<std::uint64_t>(id->apply_positional(std::uint64_t{123})[0])==123);
    auto hash=make_builtin_declaration("hashid",catalog_limits);
    check(std::get<std::string>(hash->apply_bare()[0]).empty());
    auto action=make_builtin_declaration("try_construct",catalog_limits);
    check(std::get<std::int64_t>(action->apply_bare()[0])==1);
    rejects<std::invalid_argument>([&]{action->apply_positional(std::int64_t{3});});
    auto topic=make_builtin_declaration("topic",catalog_limits);
    check(std::get<std::string>(topic->apply({})[1])=="*");
    auto verbatim=make_builtin_declaration("verbatim",catalog_limits);
    auto values=verbatim->apply({{2,std::string("text")}},AnnotationOmissionPolicy::Idl42);
    check(std::get<std::string>(values[0])=="*" && std::get<std::int64_t>(values[1])==1 && std::get<std::string>(values[2])=="text");
    rejects<std::invalid_argument>([&]{verbatim->apply({},AnnotationOmissionPolicy::Idl42);});
    check(make_builtin_declaration("default_literal",catalog_limits)->parameters().empty());
    using B=AnnotationSetting<bool>;
    using A=AnnotationSetting<AutoId>;
    using T=AnnotationSetting<TryConstruct>;
    using H=AnnotationSetting<std::string>;
    const auto bare=B::bare();
    const auto no=B::explicit_value(false);
    const auto yes=B::explicit_value(true);
    check(!B{}.present() && !B{}.argument() && bare.present() && !bare.argument());
    check(no.present() && no.argument()==false && yes.present() && yes.argument()==true);
    // The inherited value and the bare annotation default are independent.
    for(bool absent:{false,true}) for(bool bare_value:{false,true}) {
        B setting=yes;
        check(setting.resolve(absent,bare_value));
        setting=bare;
        check(!setting.argument() && setting.resolve(absent,bare_value)==bare_value);
        setting=no;
        check(!setting.resolve(absent,bare_value));
        setting=B{};
        check(!setting.present() && setting.resolve(absent,bare_value)==absent);
    }
    const auto root=resolve_module_defaults({});
    check(root.autoid==AutoId::Sequential && !root.nested);
    const auto scope=resolve_module_defaults(root,A::bare(),bare);
    check(scope.autoid==AutoId::Hash && scope.nested);
    const auto inherited=resolve_module_defaults(scope);
    check(inherited.autoid==AutoId::Hash && inherited.nested);
    const auto override_scope=resolve_module_defaults(scope,A::explicit_value(AutoId::Sequential),no);
    check(override_scope.autoid==AutoId::Sequential && !override_scope.nested);
    auto defaults=resolve_aggregate_annotations({});
    check(defaults.ext==AggregateExt::Appendable && !defaults.nested && defaults.autoid==AutoId::Sequential);
    const auto override_type=resolve_aggregate_annotations({AggregateExt::Mutable,A::explicit_value(AutoId::Sequential),no},scope);
    check(override_type.ext==AggregateExt::Mutable && !override_type.nested && override_type.autoid==AutoId::Sequential);
    rejects<std::invalid_argument>([]{resolve_aggregate_annotations({static_cast<AggregateExt>(99),{}, {}});});
    rejects<std::invalid_argument>([]{resolve_module_defaults({},A::explicit_value(static_cast<AutoId>(99)));});
    check(resolve_collection_flags().try_construct==TryConstruct::Discard && !resolve_collection_flags().external);
    check(resolve_collection_flags(T::bare(),bare).try_construct==TryConstruct::UseDefault);
    check(resolve_collection_flags(T::explicit_value(TryConstruct::Trim),no).try_construct==TryConstruct::Trim);
    check(resolve_collection_flags({},bare).external);
    rejects<std::invalid_argument>([]{resolve_collection_flags(T::explicit_value(static_cast<TryConstruct>(99)));});
    StructMemberDeclaration m{}; m.name="id"; m.type=0;
    auto n=m; n.name="payload"; n.id=7;
    auto p=m; p.name="next";
    auto spec=resolve_struct("S",{}, {},{m,n,p});
    check(spec.members[0].id==0 && spec.members[1].id==7 && spec.members[2].id==8);
    check(!spec.members[0].key && !spec.members[0].optional && !spec.members[0].must_understand && !spec.members[0].external && !spec.members[0].non_serialized);
    m.key=bare; n.optional=bare; n.external=bare; n.try_construct=T::bare(); p.non_serialized=bare;
    spec=resolve_struct("S",{}, {},{m,n,p});
    check(spec.members[0].key && spec.members[0].must_understand && !spec.members[0].optional);
    check(spec.members[1].optional && spec.members[1].external && spec.members[1].try_construct==TryConstruct::UseDefault);
    check(spec.members[2].non_serialized);
    TypeArenaBuilder b({{3,8},100}); for(int i=0;i<3;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32}); b.define_node(1,spec);
    auto d=p; d.name="derived";
    auto derived=resolve_struct("D",1,{0,7,8},{d});
    check(derived.members[0].id==9);
    b.define_node(2,derived);
    check(b.freeze()->size()==3);
    for(int mode=0;mode<4;++mode) {
        auto bad=m;
        if(mode==0) bad.optional=bare;
        if(mode==1) bad.non_serialized=bare;
        if(mode==2) bad.must_understand=no;
        if(mode==3) {rejects<std::invalid_argument>([&]{resolve_struct("D",1,{0},{bad});});continue;}
        rejects<std::invalid_argument>([&]{resolve_struct("S",{}, {},{bad});});
    }
    auto renamed=p; renamed.name="renamed"; renamed.hashid=H::explicit_value("color");
    check(resolve_struct("S",{}, {},{renamed}).members[0].id==hash_member_id("color"));
    // 명시 ID와 @hashid가 같은 ID를 만들면 소스 하향 변환에서 거부한다.
    auto explicit_hash_collision=p;explicit_hash_collision.name="explicit";
    explicit_hash_collision.id=hash_member_id("color");
    rejects<std::invalid_argument>([&]{resolve_struct("S",{}, {},{explicit_hash_collision,renamed});});
    renamed.hashid=H::bare();
    check(resolve_struct("S",{}, {},{renamed}).members[0].id==hash_member_id("renamed"));
    renamed.id=1;
    rejects<std::invalid_argument>([&]{resolve_struct("S",{}, {},{renamed});});
    p.name="color";
    check(resolve_struct("S",{}, {},{p},{},scope).members[0].id==hash_member_id("color"));
    p.name="m63227";
    rejects<std::invalid_argument>([&]{resolve_struct("S",{}, {},{p},{},scope);});
    check(resolve_struct("S",{}, {},{p},{},scope,MemberIdRange::Full28Bit).members[0].id==hash_member_id(p.name));
    rejects<std::invalid_argument>([&]{resolve_struct("S",{}, {1},{p});});
}
