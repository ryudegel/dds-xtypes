#include <dds/xtypes/detail/BindingMapping.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace m=bc::modern;
namespace t=bc::traditional;
namespace {
template<class E,class F> void rejects(F&& f) {try {f();}catch (const E&) {return;}check(false);}
}
int main() {
    using S=bc::Status;using C=DescriptorComparisonResult;
    static_assert(t::return_code(S::Ok)==0 && t::return_code(S::Error)==1 && t::return_code(S::Unsupported)==2 && t::return_code(S::BadParameter)==3);
    static_assert(t::return_code(S::Precondition)==4 && t::return_code(S::OutOfResources)==5 && t::return_code(S::NoData)==11);
    static_assert(t::member_lookup_code(S::NoData)==3);
    check(t::invoke([]()->S{throw std::bad_alloc();})==5);
    const ArenaLimits limits{{64,256},1000000};
    auto primitive=m::ReferenceFactory::get_primitive_type(Kind::Int32,limits);
    m::TypeDescriptorValue td;td.properties.kind=Kind::Structure;td.properties.name="Mapped";
    check(td.check_subset());auto b=m::ReferenceFactory::create_type(td,limits);auto alias=b;check(alias.same_reference(b));
    m::MemberDescriptorValue md;md.properties.name="field";md.properties.id=7;md.properties.type.type=primitive.native()->model_type();
    check(md.check_subset(Kind::Structure,true));b.add_member(md);
    auto live=alias.member(7);check(live.name()=="field" && live.id()==7 && live.descriptor().compare(md)==C::EqualSubset);
    auto before=b.build();check(before.member_count()==1 && before.all_members().at(7).name()=="field" && before.all_members_by_name().at("field").id()==7);
    AnnotationStringDescriptor nested(make_builtin_declaration("nested",limits));b.apply_annotation(nested);
    AnnotationStringDescriptor id(make_builtin_declaration("id",limits));id.set_value("value","10");b.apply_annotation_to_member(7,id);
    check(b.annotation_count()==1 && alias.annotation(0).type()->name()=="nested");
    auto after=alias.build();const auto applied=after.member(10).annotation(0);check(applied.values().at("value")=="10" && before.member(7).annotation_count()==0);
    check(after.descriptor().options.nested && !before.descriptor().options.nested);
    check(after.descriptor().compare(before.descriptor())==C::NotEqual);
    check(!after.same_reference(before));auto copy=m::ReferenceFactory::create_type_copy(after,limits).build();check(copy.native()->same_resolved_type(*after.native()));
    rejects<m::InvalidArgumentError>([&]{(void)after.member(7);});
    rejects<m::InvalidArgumentError>([&]{(void)after.member_by_name("unknown");});
    rejects<m::InvalidArgumentError>([&]{(void)after.member_by_index(9);});
    rejects<m::InvalidArgumentError>([&]{(void)after.annotation(9);});
    rejects<m::PreconditionNotMetError>([]{(void)m::TypeReference{}.name();});
    rejects<m::PreconditionNotMetError>([]{(void)m::BuilderReference{}.build();});
    rejects<m::UnsupportedError>([]{m::require(S::Unsupported);});
    rejects<m::OutOfResourcesError>([]{(void)m::value<int>([]()->int{throw std::bad_alloc();});});
    rejects<m::InvalidArgumentError>([&]{(void)m::ReferenceFactory::create_sequence_type({},5,limits);});
    auto seq=m::ReferenceFactory::create_sequence_type(primitive,12,limits).build();check(seq.descriptor().properties.bound.at(0)==12);
    check(m::ReferenceFactory::create_array_type(primitive,{2,3},limits).build().descriptor().properties.bound.size()==2);
    check(m::ReferenceFactory::create_map_type(primitive,seq,7,limits).build().descriptor().properties.bound.at(0)==7);
    check(m::ReferenceFactory::create_string_type(20,limits).build().kind()==Kind::String8);
    check(m::ReferenceFactory::create_wstring_type(20,limits).build().kind()==Kind::String16);
    bc::BuilderHandle traditional;check(t::return_code(t::DynamicTypeBuilderFactory::create_type(&td.properties,&traditional,limits,td.options))==0);
    check(t::return_code(traditional->add_member(&md.properties,md.options))==0);
    check(t::return_code(traditional->apply_annotation(&nested))==0 && t::return_code(traditional->apply_annotation_to_member(7,&id))==0);
    bc::TypeHandle frozen;check(t::return_code(traditional->build(&frozen))==0 && frozen->same_resolved_type(*after.native()));
    bc::MemberRef missing;check(t::member_lookup_code(frozen->get_member(&missing,7))==3 && !missing);
    // Source language metadata is retained even though Annex C projects only placement/text.
    auto native=TypeBuilderFactoryCore::create_type_copy(after.native()->model_type(),limits);
    BuiltinTextBuilder texts;texts.add_verbatim("// record","c++",VerbatimPlacement::BeginFile);
    native->set_builtin_text(AnnotationSiteKind::Type,0,texts.freeze());
    BuiltinTextBuilder member_text;member_text.add_verbatim("// field","*",VerbatimPlacement::AfterDeclaration);
    native->set_builtin_text(AnnotationSiteKind::StructMember,0,member_text.freeze());
    const m::TypeReference text_type(std::make_shared<const bc::DynamicType>(native->build().model_type()));
    check(text_type.verbatim_text_count()==1 && text_type.verbatim_text(0).placement=="begin-declaration-file");
    check(text_type.member(10).verbatim_text_count()==1 && text_type.member(10).verbatim_text(0).text=="// field");
    bc::VerbatimDescriptorValue text;check(text_type.native()->get_verbatim_text(&text,0)==S::Ok);
    check(text.equals(text_type.verbatim_text(0)));
    check(text_type.native()->get_verbatim_text(&text,1)==S::BadParameter && text.text=="// record");
    rejects<m::InvalidArgumentError>([&]{(void)text_type.member(10).verbatim_text(1);});
    b.reset();check(live.name()=="field");alias.reset();rejects<m::PreconditionNotMetError>([&]{(void)live.name();});
    check(before.member(7).name()=="field" && after.member(10).name()=="field");
    auto flags_builder=m::ReferenceFactory::create_type(td,limits);
    check(flags_builder.equals_builder(flags_builder));
    auto invalid_flags=md;invalid_flags.options.key=true;invalid_flags.options.optional=true;
    check(!invalid_flags.check_subset(Kind::Structure,true));
    rejects<m::InvalidArgumentError>([&]{flags_builder.add_member(invalid_flags);});
    invalid_flags=md;invalid_flags.options.try_construct=static_cast<TryConstruct>(99);
    check(!invalid_flags.check_subset(Kind::Structure,true));
    rejects<m::InvalidArgumentError>([&]{flags_builder.add_member(invalid_flags);});
    auto invalid_type=td;invalid_type.options.extensibility=static_cast<AggregateExt>(99);check(!invalid_type.check_subset());
    rejects<m::InvalidArgumentError>([&]{(void)m::ReferenceFactory::create_type(invalid_type,limits);});
    auto unsupported_type=primitive.descriptor();unsupported_type.options.nested=true;
    rejects<m::UnsupportedError>([&]{(void)unsupported_type.check_subset();});
    rejects<m::UnsupportedError>([&]{(void)m::ReferenceFactory::create_type(unsupported_type,limits);});
    flags_builder.add_member(md);check(flags_builder.equals(before));
    auto flags_copy=m::ReferenceFactory::create_type_copy(before,limits);check(flags_builder.equals_builder(flags_copy));
    check(!flags_builder.equals_builder({}));
    // Descriptor copies through the Traditional common boundary do not alter
    // the output on null or allocation failure.
    TypeDescriptorProperties dest;DescriptorConstructionOptions dest_flags;
    check(bc::copy_descriptor_value(&dest,&dest_flags,&td.properties,&td.options)==S::Ok);
    check(dest.name==td.properties.name);
    check(bc::copy_descriptor_value(&dest,&dest_flags,static_cast<const TypeDescriptorProperties*>(nullptr),&td.options)==S::BadParameter);
    check(dest.name==td.properties.name);

    // Deep equality cannot be inferred from member-local fields, reference
    // identity, or an unsupported descriptor projection.
    auto p2=m::ReferenceFactory::get_primitive_type(Kind::Int32,limits);
    check(primitive.equals(p2) && !primitive.equals({}));
    check(before.equals(before) && before.member(7).equals(before.member_by_name("field")));
    check(!before.member(7).equals(after.member(10)) && !before.member(7).equals({}));
    auto other_td=td;other_td.properties.name="Different";
    auto other_builder=m::ReferenceFactory::create_type(other_td,limits);other_builder.add_member(md);
    const auto other_type=other_builder.build();
    check(before.member(7).compare_properties(other_type.member(7))==C::EqualSubset);
    check(!before.member(7).equals(other_type.member(7)));
    auto plain_copy=m::ReferenceFactory::create_type_copy(before,limits).build();
    check(before.equals(plain_copy) && before.member(7).equals(plain_copy.member(7)));
    rejects<m::UnsupportedError>([&]{(void)after.equals(copy);});
    check(other_builder.member(7).equals(other_builder.member_by_name("field")));
    bool equal=true;check(after.native()->equal_to(copy.native().get(),equal)==S::Unsupported && equal);
    check(before.native()->equal_to(nullptr,&equal)==S::Ok && !equal);
    check(before.native()->equal_to(before.native().get(),&equal,0)==S::OutOfResources && !equal);
    check(before.native()->equal_to(before.native().get(),static_cast<bool*>(nullptr))==S::BadParameter);
    check(t::return_code(frozen->get_member(&missing,7))==3 && !missing);
    auto kept=frozen->get_member_count();check(kept==1);
    bc::MemberRef existing;check(frozen->get_member(&existing,10)==S::Ok);auto saved=existing;
    check(frozen->get_member_by_name(&existing,"missing")==S::BadParameter && existing==saved);
    check(traditional->get_member(&existing,7)==S::BadParameter && existing==saved);
    m::TypeDescriptorValue td_copy;td_copy.copy_from(td);check(td_copy.equals(td));td_copy.properties.name="changed";check(!td_copy.equals(td));
    m::MemberDescriptorValue md_copy;md_copy.copy_from(md);check(md_copy.equals(md));md_copy.options.optional=true;check(!md_copy.equals(md));
    AnnotationStringDescriptor nested_copy(make_builtin_declaration("nested",limits));
    check(bc::equal_annotation_descriptors(nested,&nested_copy,equal)==S::Ok && equal);
    nested_copy.set_value("value","TRUE");check(bc::equal_annotation_descriptors(nested,&nested_copy,equal)==S::Ok && !equal);
    check(bc::equal_annotation_descriptors(nested,nullptr,equal)==S::Ok && !equal);
    // Missing IDs on aggregated annotation types cannot silently shrink an ID map.
    TypeArenaBuilder arena(limits);const auto annotation=arena.reserve_node(),scalar=arena.reserve_node();
    arena.define_node(scalar,PrimitiveSpec{Kind::Int32});arena.define_node(annotation,AnnotationSpec{"UnresolvedId",{{"value",scalar,{},{}}}});
    auto unresolved=std::make_shared<const bc::DynamicType>(TypeRef(arena.freeze(),annotation));
    bc::MembersById map;map.emplace(10,saved);check(unresolved->get_all_members(map)==S::Unsupported && map.at(10)==saved);
    bc::MembersByName names;check(unresolved->get_all_members_by_name(names)==S::Ok && names.size()==1);
    // Table 51/55 exclude bitset fields from the standard dynamic member
    // surface. Native TypeView keeps them for the IDL/type model.
    TypeArenaBuilder bitset_arena(limits);auto bitset=bitset_arena.reserve_node(),alias_node=bitset_arena.reserve_node();
    bitset_arena.define_node(bitset,BitsetSpec{"Bits",8,{{"flag",0,1,Kind::Boolean}}});
    bitset_arena.define_node(alias_node,AliasSpec{"BitAlias",bitset});const auto bitset_snapshot=bitset_arena.freeze();
    for (const auto node:{bitset,alias_node}) {
        TypeRef raw(bitset_snapshot,node);check(TypeView(raw).get_member_count()==1);
        m::TypeReference bits(std::make_shared<const bc::DynamicType>(raw));
        check(bits.member_count()==0 && bits.all_members().empty() && bits.all_members_by_name().empty());
        rejects<m::InvalidArgumentError>([&]{(void)bits.member_by_index(0);});
        rejects<m::InvalidArgumentError>([&]{(void)bits.member_by_name("flag");});
        auto builder=m::ReferenceFactory::create_type_copy(bits,limits);
        check(builder.member_count()==0 && builder.all_members_by_name().empty());
        rejects<m::InvalidArgumentError>([&]{(void)builder.member_by_index(0);});
        rejects<m::PreconditionNotMetError>([&]{builder.add_member(md);});
    }
    auto scalar_builder=m::ReferenceFactory::create_type(primitive.descriptor(),limits);
    rejects<m::PreconditionNotMetError>([&]{scalar_builder.add_member(md);});
    check(t::return_code(scalar_builder.native()->add_member(&md.properties))==4);
    // Alias delegation uses the same common engine on both call paths,
    // even when the base is a union or a resolved enumerated declaration.
    m::TypeDescriptorValue union_desc;union_desc.properties.kind=Kind::Union;union_desc.properties.name="Choice";
    union_desc.properties.discriminator_type.type=primitive.native()->model_type();
    auto union_builder=m::ReferenceFactory::create_type(union_desc,limits);
    const auto draft_union=union_builder.descriptor();check(draft_union.properties.kind==Kind::Union && union_builder.member_count()==0);
    auto query_allocations=sweep([&](std::size_t index){
        auto output=td;S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=union_builder.native()->get_descriptor(&output.properties,&output.options);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(output.equals(td));output=union_builder.descriptor();}
        else check(status==S::Ok);
        check(output.properties.kind==Kind::Union && output.properties.name=="Choice" && output.properties.discriminator_type.kind()==Kind::Int32);
        check(union_builder.member_count()==0);return failed;
    });
    std::cout<<"incomplete descriptor query allocation sites="<<query_allocations<<"\n";
    auto branch=md;branch.properties.name="A";branch.properties.label={1};union_builder.add_member(branch);
    const auto union_source=union_builder.build();
    const auto make_alias=[&](std::string name,const m::TypeReference& base_type) {
        m::TypeDescriptorValue d;d.properties.kind=Kind::Alias;d.properties.name=std::move(name);
        d.properties.base_type.type=base_type.native()->model_type();return m::ReferenceFactory::create_type(d,limits);
    };
    auto alias_union=make_alias("ChoiceAlias",union_source);branch.properties.name="B";branch.properties.id=8;branch.properties.label={2};
    check(alias_union.native()->add_member(&branch.properties,branch.options)==S::Ok);
    const auto alias_union_type=alias_union.build();check(alias_union_type.kind()==Kind::Alias && alias_union_type.member_count()==2 && union_source.member_count()==1);
    check(alias_union_type.member(8).descriptor().properties.label==std::vector<std::int64_t>{2});
    m::TypeDescriptorValue enum_desc;enum_desc.properties.kind=Kind::Enum;enum_desc.properties.name="Colors";
    auto enum_builder=m::ReferenceFactory::create_type(enum_desc,limits);enum_builder.add_enum_literal(EnumLiteral{"Red",4},0);
    const auto enum_source=enum_builder.build();auto enum_alias=make_alias("ColorAlias",enum_source);
    m::MemberDescriptorValue enum_member;enum_member.properties.name="Blue";enum_member.properties.type.type=enum_source.native()->model_type();enum_member.properties.index=10;
    enum_alias.add_member(enum_member);const auto enum_result=enum_alias.build();
    check(enum_result.kind()==Kind::Alias && enum_result.member_by_name("Blue").enum_literal().value==5 && enum_source.member_count()==1);
    m::TypeDescriptorValue bit_desc;bit_desc.properties.kind=Kind::Bitmask;bit_desc.properties.name="Flags";bit_desc.properties.bound={8};bit_desc.properties.element_type.implicit=Kind::Boolean;
    auto bit_builder=m::ReferenceFactory::create_type(bit_desc,limits);bit_builder.add_bit_flag(BitFlag{"Existing",3},0);
    const auto bit_source=bit_builder.build();auto bit_alias=make_alias("FlagsAlias",bit_source);
    m::MemberDescriptorValue bit_member;bit_member.properties.name="Added";bit_member.properties.type.implicit=Kind::Boolean;bit_member.properties.index=10;
    bit_alias.add_member(bit_member);const auto bit_result=bit_alias.build();
    check(bit_result.kind()==Kind::Alias && bit_result.member_by_name("Added").bit_flag().position==4 && bit_source.member_count()==1);
    auto primitive_alias=make_alias("ScalarAlias",primitive);rejects<m::PreconditionNotMetError>([&]{primitive_alias.add_member(md);});
    // Resolve annotation sites through aliases, not by confusing the alias
    // root with its members. Type and AliasBase annotations stay on the alias.
    auto first_alias=make_alias("FirstAlias",before);
    const auto first_alias_source=first_alias.build();
    auto chained=make_alias("SecondAlias",first_alias_source);
    auto chained_before=chained.build();
    auto live_alias=chained.member(7);
    auto tag_decl=std::make_shared<const AnnotationDeclaration>(primitive.native()->model_type().arena(),"AliasTag",
        std::vector<AnnotationParameter>{{"value",primitive.native()->model_type().node(),{}}});
    AnnotationStringDescriptor tag(tag_decl);tag.set_value("value","0xA");
    AnnotationStringDescriptor unit(make_builtin_declaration("unit",limits));unit.set_value("value","m");
    check(chained.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
    chained.apply_annotation_to_member(7,unit);
    check(live_alias.annotation_count()==2 && live_alias.annotation(0).type()->name()=="AliasTag");
    const auto alias_unit=live_alias.annotation(1);check(alias_unit.values().at("value")=="m");
    auto default_decl=make_contextual_builtin_declaration("default",primitive.native()->model_type(),limits);
    AnnotationStringDescriptor def(default_decl);def.set_value("value","15");
    chained.apply_annotation_to_member(7,def);
    const auto alias_default=live_alias.annotation(2);check(alias_default.values().at("value")=="15");
    check(chained.native()->apply_annotation_to_member(7,&id)==S::Ok);
    check(live_alias.id()==10 && live_alias.annotation_count()==4);
    check(chained.native()->apply_annotation_to_member(7,&tag)==S::BadParameter);
    chained.apply_annotation(tag);
    const auto chained_after=chained.build();
    check(chained_after.annotation_count()==1 && chained_after.annotation(0).type()->name()=="AliasTag");
    check(chained_after.member(10).annotation_count()==4 && chained_before.member(7).annotation_count()==0);
    check(first_alias_source.member(7).annotation_count()==0 && before.member(7).annotation_count()==0);
    auto native_alias=TypeBuilderFactoryCore::create_type_copy(chained_after.native()->model_type(),limits);
    apply_builtin_lexical_annotation(*native_alias,AnnotationSiteKind::StructMember,0,"min",{{"value","-5"}},limits);
    apply_builtin_lexical_annotation(*native_alias,AnnotationSiteKind::StructMember,0,"max",{{"value","20"}},limits);
    native_alias->apply_annotation_to_member(AnnotationSiteKind::AliasBase,0,tag_decl,{{0,std::int64_t(11)}});
    auto native_alias_type=native_alias->build();
    check(native_alias->effective_member_by_id(10)->declared_range()->min==AnnotationValue(std::int64_t(-5)));
    const auto native_alias_member=native_alias_type.get_member(10);check(native_alias_member->builtin_occurrences().size()==5);
    const auto native_alias_ref=native_alias_type.model_type();
    check(native_alias_ref.custom_annotations({native_alias_ref.node(),AnnotationSiteKind::AliasBase,0}).size()==1);
    // Validation failure after staging (duplicate ID) rolls back the edit and occurrence.
    auto second=md;second.properties.name="second";second.properties.id=11;second.properties.index=1;
    chained.add_member(second);const auto two_members=chained.build();
    auto collision=id;collision.set_value("value","11");
    check(chained.native()->apply_annotation_to_member(10,&collision)==S::BadParameter);
    const auto after_collision=chained.build();check(after_collision.native()->same_resolved_type(*two_members.native()));
    check(chained.member(10).annotation_count()==4);
    // Same path for aliases of unions and native index-addressed enum/bitmask extensions.
    alias_union.apply_annotation_to_member(8,tag);
    check(alias_union.build().member(8).annotation_count()==1 && alias_union_type.member(8).annotation_count()==0);
    AnnotationStringDescriptor default_literal(make_builtin_declaration("default_literal",limits));
    enum_alias.apply_annotation_to_enumerated_member(1,default_literal);
    check(enum_alias.build().member_by_name("Blue").annotation_count()==1);
    AnnotationStringDescriptor position(make_builtin_declaration("position",limits));position.set_value("value","6");
    bit_alias.apply_annotation_to_enumerated_member(1,position);
    const auto bit_updated=bit_alias.build();check(bit_updated.member_by_name("Added").bit_flag().position==6);
    check(bit_updated.member_by_name("Added").annotation_count()==1 && bit_result.member_by_name("Added").bit_flag().position==4);
    auto alias_annotation_allocations=sweep([&](std::size_t index){
        auto attempt=m::ReferenceFactory::create_type_copy(chained_before,limits);
        S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=attempt.native()->apply_annotation_to_member(7,&id);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {
            const auto after_failure=attempt.build();check(after_failure.native()->same_resolved_type(*chained_before.native()));
            check(attempt.native()->apply_annotation_to_member(7,&id)==S::Ok);
        } else check(status==S::Ok);
        check(attempt.build().member(10).annotation_count()==1);return failed;
    });
    std::cout<<"alias annotation allocation sites="<<alias_annotation_allocations<<"\n";
    auto alias_custom_allocations=sweep([&](std::size_t index){
        auto attempt=m::ReferenceFactory::create_type_copy(chained_before,limits);
        S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=attempt.native()->apply_custom_annotation_to_member(7,&tag);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {
            const auto after_failure=attempt.build();check(after_failure.native()->same_resolved_type(*chained_before.native()));
            check(attempt.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
        } else check(status==S::Ok);
        const auto applied_custom=attempt.build().member(7).annotation(0);
        check(applied_custom.values().at("value")=="0xA" && applied_custom.type()->name()=="AliasTag");
        return failed;
    });
    std::cout<<"alias custom annotation allocation sites="<<alias_custom_allocations<<"\n";

    m::TypeDescriptorValue large=td;large.properties.name=std::string(128,'x');
    auto allocations=sweep([&](std::size_t index){
        m::TypeDescriptorValue target=td;S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=bc::copy_descriptor_value(&target.properties,&target.options,&large.properties,&large.options);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(target.equals(td));target.copy_from(large);}
        check(target.properties.name==large.properties.name);return failed;
    });
    std::cout<<"descriptor copy allocation sites="<<allocations<<"\n";


}
