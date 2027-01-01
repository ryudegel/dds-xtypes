// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
}
int main() {
    const ArenaLimits limits{{64,128},100000};
    TypeBuilderCore e(limits);
    e.define_type(EnumSpec{"Mode",32,Extensibility::Final,{}});
    check(e.declared_member_count()==0 && !e.declared_member_by_index(0));
    e.add_member(EnumLiteral{"Off",0,true});
    e.add_member(EnumLiteral{"On",1});
    {
        TypeBuilderCore flags(limits);
        flags.define_type(BitmaskSpec{"Options",8,Extensibility::Final,{}});
        flags.insert_enumerated_member(0,BitFlag{"Ready",1});
        const auto first=flags.effective_member_by_index(0);
        rejects<std::invalid_argument>([&]{flags.insert_enumerated_member(1,BitFlag{"Clash",1});});
        check(first && first->valid() && flags.build().get_member_count()==1);
        flags.insert_enumerated_member(1,BitFlag{"Other",2});
        check(first->valid() && flags.build().get_member_count()==2);
    }
    auto before=e.build();
    check(e.declared_member_index_by_name("On")==1);
    check(!e.declared_member_index_by_name("on") && !e.declared_member_index_by_id(0));
    rejects<std::length_error>([&]{e.declared_member_index_by_name("On",1);});
    check(std::get<EnumLiteral>(*e.declared_member_by_index(1)).value==1);
    e.add_member(EnumLiteral{"Off",2});
    rejects<std::invalid_argument>([&]{e.build();});
    e.remove_last_member();
    check(e.build().get_member_count()==2);
    e.set_bound(8);
    check(e.build().get_descriptor().bounds()==std::vector<std::uint32_t>{8});
    check(before.get_descriptor().bounds()==std::vector<std::uint32_t>{32});
    auto copy=TypeBuilderFactoryCore::create_type_copy(before.model_type(),limits);
    copy->add_member(EnumLiteral{"Idle",2});
    check(copy->build().get_member_count()==3);
    copy->remove_last_member();
    rejects<std::logic_error>([&]{copy->remove_last_member();});
    TypeBuilderCore b(limits);
    b.define_type(BitmaskSpec{"Flags",8,Extensibility::Final,{}});
    b.add_member(BitFlag{"Ready",7});
    auto flag=b.build();
    b.set_bound(4);
    rejects<std::invalid_argument>([&]{b.build();});
    b.set_bound(8);
    check(b.build().get_member_count()==1 && flag.get_member_count()==1);
    b.add_member(BitFlag{"Other",7});
    rejects<std::invalid_argument>([&]{b.build();});
    b.remove_last_member();
    rejects<std::invalid_argument>([&]{b.add_member(EnumLiteral{"Wrong",0});});
    auto p=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    {
        TypeBuilderCore draft({{4,3},100000,3,7});
        auto primitive=draft.import_type(p);
        draft.define_type(StructSpec{"Root",AggregateExt::Final,{},{}});
        const auto append=[&](unsigned i,const char* name){
            draft.add_member(StructMember{i,name,draft.local_id(primitive)},primitive);
        };
        check(fail_at(0,[&]{append(1,"a");}));
        check(draft.declared_member_count()==0);
        append(1,"a");
        auto snapshot=draft.descriptor();
        check(fail_at(0,[&]{append(2,"b");}));
        check(draft.descriptor()==snapshot);
        append(2,"b");
        check(std::get<StructSpec>(*snapshot).members.size()==1);
        check(draft.declared_member_index_by_id(2)==1);
        rejects<std::length_error>([&]{append(3,"cc");});
        append(3,"c");
        rejects<std::length_error>([&]{append(4,"d");});
        check(draft.build().get_member_count()==3);
    }
    TypeBuilderCore s(limits);auto t=s.import_type(p);
    s.define_type(StructSpec{"Sample",AggregateExt::Final,{}, {}});
    s.add_member(StructMember{7,"x",s.local_id(t)},t);
    check(std::get<StructMember>(*s.declared_member_by_index(0)).id==7u);
    check(s.declared_member_index_by_id(7)==0 && !s.declared_member_index_by_id(8));
    rejects<std::length_error>([&]{s.declared_member_index_by_id(7,0);});
    rejects<std::invalid_argument>([&]{s.set_bound(1);});
    check(s.build().get_descriptor().bounds().empty());
    {
        auto transaction=TypeBuilderFactoryCore::create_type_copy(s.build().model_type(),limits);
        const auto old=transaction->effective_member_by_index(0);
        const auto other=TypeBuilderFactoryCore::get_primitive_type(Kind::UInt64,limits);
        rejects<std::invalid_argument>([&]{
            transaction->insert_aggregate_member(0,StructMember{7,"duplicate",0},other);
        });
        check(old && old->valid() && transaction->build().get_member_count()==1);
        transaction->insert_aggregate_member(0,StructMember{8,"first",0},other);
        check(!old->valid() && transaction->effective_member_by_index(1)->id()==7u);
    }
    {
        const auto snapshot=s.build().model_type();
        const auto other=TypeBuilderFactoryCore::get_primitive_type(Kind::UInt64,limits);
        sweep([&](std::size_t allocation){
            auto draft=TypeBuilderFactoryCore::create_type_copy(snapshot,limits);
            draft->set_member_default(0,AnnotationValue{std::int64_t{9}});
            const auto old=draft->effective_member_by_index(0);
            const auto insert=[&]{
                draft->insert_aggregate_member(0,StructMember{8,"first",0},other,
                                               AnnotationValue{std::uint64_t{11}});
            };
            const bool failed=fail_at(allocation,insert);
            if(failed){
                check(old && old->valid() && draft->build().get_member_count()==1);
                check(std::get<std::int64_t>(*old->explicit_default())==9);
                insert();
            }
            check(old && !old->valid() && draft->build().get_member_count()==2);
            check(std::get<std::uint64_t>(*draft->effective_member_by_index(0)->explicit_default())==11);
            check(std::get<std::int64_t>(*draft->effective_member_by_index(1)->explicit_default())==9);
            return failed;
        });
    }
    // Adjacent overrides must survive a failed front insertion and shift together on retry.
    {
        auto adjacent=TypeBuilderFactoryCore::create_type_copy(s.build().model_type(),limits);
        adjacent->insert_aggregate_member(1,StructMember{8,"second",0},p);
        adjacent->set_member_default(0,AnnotationValue{std::int64_t{11}});
        adjacent->set_member_default(1,AnnotationValue{std::int64_t{22}});
        const auto verify_defaults=[&](std::size_t offset) {
            check(std::get<std::int64_t>(*adjacent->effective_member_by_index(offset)->explicit_default())==11);
            check(std::get<std::int64_t>(*adjacent->effective_member_by_index(offset+1)->explicit_default())==22);
        };
        rejects<std::invalid_argument>([&]{
            adjacent->insert_aggregate_member(0,StructMember{7,"duplicate",0},p);
        });
        verify_defaults(0);
        adjacent->insert_aggregate_member(0,StructMember{9,"prefix",0},p);
        verify_defaults(1);
    }
    TypeBuilderCore derived(limits);
    TypeBuilderCore base_alias(limits);
    auto direct=base_alias.import_type(s.build().model_type());
    base_alias.define_type(AliasSpec{"BaseAlias",base_alias.local_id(direct)},{direct});
    auto base=derived.import_type(base_alias.build().model_type());
    derived.define_type(StructSpec{"Derived",AggregateExt::Final,derived.local_id(base),{}},{base});
    auto inherited=derived.effective_member_by_name("x");
    check(inherited && inherited->id()==7u && inherited->index()==0);
    check(derived.effective_member_count()==1 && derived.declared_member_count()==0);
    check(inherited->same_location(*derived.effective_member_by_id(7)));
    auto dp=derived.import_type(p);
    derived.add_member(StructMember{8,"y",derived.local_id(dp)},dp);
    std::vector<std::uint32_t> draft_ids;
    derived.visit_structure_members(1000,[&](const StructMember& m){draft_ids.push_back(m.id);});
    check((draft_ids==std::vector<std::uint32_t>{7,8}));
    rejects<std::length_error>([&]{derived.visit_structure_members(1,[](const StructMember&){});});
    auto live=derived.effective_member_by_index(1);
    check(live && live->name()=="y" && live->local_index()==0);
    StructMemberAnnotations optional;
    optional.optional=AnnotationSetting<bool>::explicit_value(true);
    auto frozen=derived.build();
    derived.apply_struct_member_annotations(0,optional);
    check(!std::get<StructMember>(frozen.get_member_by_index(1)->get_descriptor().definition).optional);
    auto updated=derived.build();
    check(updated.get_member_count()==derived.effective_member_count());
    check(std::get<StructMember>(updated.get_member(8)->get_descriptor().definition).optional);
    check(std::get<StructMember>(live->definition()).optional);
    check(inherited->valid() && inherited->same_location(*derived.effective_member_by_index(0)));
    rejects<std::length_error>([&]{derived.effective_member_count(1);});
    check(!derived.effective_member_by_name("missing"));
    derived.remove_last_member();
    check(!live->valid() && !inherited->valid());
    rejects<std::logic_error>([&]{live->definition();});
    derived.add_member(StructMember{8,"y",derived.local_id(dp)},dp);
    check(!live->same_location(*derived.effective_member_by_index(1)));
    auto copy_s=TypeBuilderFactoryCore::create_type_copy(s.build().model_type(),limits);
    auto retained=copy_s->effective_member_by_index(0);
    rejects<std::logic_error>([&]{copy_s->remove_last_member();});
    check(retained->valid() && retained->name()=="x");
    copy_s.reset();
    check(!retained->valid());
    rejects<std::logic_error>([&]{retained->name();});
    TypeBuilderCore alias(limits);
    auto ab=alias.import_type(s.build().model_type());
    alias.define_type(AliasSpec{"Alias",alias.local_id(ab)},{ab});
    check(alias.effective_member_by_id(7)->name()=="x");
    check(alias.effective_member_count()==1 && !alias.effective_member_by_index(1));
    auto old_alias=alias.effective_member_by_index(0);
    auto ap=alias.import_type(p);
    alias.replace_type(AliasSpec{"Alias",alias.local_id(ap)},{ap});
    check(!old_alias->valid() && alias.effective_member_count()==0);
    TypeGraphDraft invalid(limits);
    auto cyc=invalid.reserve_type();
    invalid.define_type(cyc,StructSpec{"Cycle",AggregateExt::Final,invalid.local_id(cyc),{}},{cyc});
    std::size_t budget=100;
    rejects<std::invalid_argument>([&]{invalid.member_owners(cyc,budget);});
    auto ac=invalid.reserve_type();
    invalid.define_type(ac,AliasSpec{"AliasCycle",invalid.local_id(ac)},{ac});
    budget=10;
    rejects<std::length_error>([&]{invalid.member_owners(ac,budget);});
    auto wrong=invalid.reserve_type();auto ip=invalid.import_type(p);
    invalid.define_type(wrong,StructSpec{"WrongBase",AggregateExt::Final,invalid.local_id(ip),{}},{ip});
    budget=100;
    rejects<std::invalid_argument>([&]{invalid.member_owners(wrong,budget);});
    check(e.effective_member_by_index(1)->name()=="On" && !e.effective_member_by_id(1));
    check(b.effective_member_by_name("Ready")->name()=="Ready" && !b.effective_member_by_id(7));
    TypeArenaBuilder ub(limits);
    auto up=ub.reserve_node(),u0=ub.reserve_node(),u1=ub.reserve_node();
    ub.define_node(up,PrimitiveSpec{Kind::Int32});
    ub.define_node(u0,UnionSpec{"BaseUnion",AggregateExt::Appendable,up,{{2,"a",up,{{std::int64_t{1}}}}}});
    ub.define_node(u1,UnionSpec{"ChildUnion",AggregateExt::Appendable,up,{{4,"b",up,{{std::int64_t{2}}}}},false,false,AutoId::Sequential,TryConstruct::Discard,u0});
    TypeBuilderCore union_copy(limits,TypeRef(ub.freeze(),u1));
    check(union_copy.effective_member_count()==2 && union_copy.effective_member_by_index(0)->id()==2u);
    check(union_copy.effective_member_by_id(4)->name()=="b");
    auto annotation=std::make_shared<const AnnotationDeclaration>(p.arena(),"Tag",
        std::vector<AnnotationParameter>{{"value",p.node(),AnnotationValue{std::int64_t{1}}}});
    e.add_member(EnumLiteral{"Annotated",2});
    e.apply_annotation_to_member(AnnotationSiteKind::EnumLiteral,2,annotation);
    rejects<std::invalid_argument>([&]{e.remove_last_member();});
    auto annotated=e.build();
    check(annotated.get_member_by_index(2)->custom_annotations().size()==1);
    auto annotated_copy=TypeBuilderFactoryCore::create_type_copy(annotated.model_type(),limits);
    annotated_copy->set_bound(16);
    check(annotated_copy->build().get_member_by_index(2)->custom_annotations().size()==1);
    auto str=TypeBuilderFactoryCore::create_string_type(Kind::String8,12,limits);
    auto str_copy=TypeBuilderFactoryCore::create_type_copy(str,limits);
    str_copy->set_bound(24);
    check(str_copy->build().get_descriptor().bounds()==std::vector<std::uint32_t>{24});
    auto a=TypeBuilderFactoryCore::create_array_type(p,{2,3},limits);
    check(TypeDescriptorView(a).bounds()==(std::vector<std::uint32_t>{2,3}));
}
