#include <dds/xtypes/detail/BuiltinApplication.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};
    using Site=AnnotationSiteKind;
    auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    TypeBuilderCore b(limits);auto p=b.import_type(primitive);
    b.define_type(StructSpec{"Record",AggregateExt::Appendable,{},{{7,"value",b.local_id(p)}}},{p});
    auto apply=[&](Site site,std::size_t i,std::string_view name,const std::vector<AnnotationArgument>& args={}) {
        apply_builtin_annotation(b,site,i,name,args,limits);
    };
    auto old=b.build();
    apply(Site::Type,0,"mutable");apply(Site::Type,0,"nested");
    apply(Site::StructMember,0,"key");apply(Site::StructMember,0,"try_construct");
    auto m=b.effective_member_by_index(0).value();
    check(std::get<StructMember>(m.definition()).key);
    check(std::get<StructMember>(m.definition()).try_construct==TryConstruct::UseDefault);
    auto before=b.build();
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"optional");});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"key");});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,1,"key");});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"key",{{0,std::uint64_t{1}}});});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"key",{{0,true},{0,false}});});
    rejects<std::logic_error>([&]{apply(Site::StructMember,0,"id",{{0,std::uint64_t{8}}});});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"custom");});
    check(b.same_resolved_type(before));
    apply(Site::StructMember,0,"range",{{1,std::int64_t{20}},{0,std::int64_t{10}}});
    apply(Site::StructMember,0,"min",{{0,std::int64_t{12}}});
    apply(Site::StructMember,0,"default",{{0,std::int64_t{15}}});
    check(std::get<std::int64_t>(*m.declared_range()->min)==12 && std::get<std::int64_t>(*m.declared_range()->max)==20);
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"range",{{0,std::int64_t{1}},{0,std::int64_t{2}}});});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"max",{{0,std::int64_t{11}}});});
    apply(Site::StructMember,0,"unit",{{0,std::string("m")}});
    apply(Site::StructMember,0,"verbatim",{{2,std::string("text")}});
    apply(Site::Type,0,"topic",{{0,std::string("record")}});
    apply(Site::Type,0,"data_representation",{{0,std::uint64_t{5}}});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"data_representation");});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"data_representation",{{0,std::uint64_t{1}<<32}});});
    auto snapshot=b.build();check(snapshot.get_descriptor().usage().representations.effective()==5);
    check(snapshot.get_member(7)->builtin_text()->unit()=="m" && snapshot.get_member(7)->builtin_text()->verbatim().size()==1);
    check(!std::get<StructMember>(old.get_member(7)->get_descriptor().definition).key);
    check(b.custom_annotations().empty() && m.custom_annotations().empty());
    TypeBuilderCore alias(limits);auto ap=alias.import_type(primitive);
    alias.define_type(AliasSpec{"Limited",alias.local_id(ap)},{ap});
    apply_builtin_annotation(alias,Site::Type,0,"range",{{0,std::int64_t{1}},{1,std::int64_t{9}}},limits);
    apply_builtin_annotation(alias,Site::Type,0,"default",{{0,std::int64_t{5}}},limits);
    check(alias.build().get_kind()==Kind::Alias);
    auto map=TypeBuilderFactoryCore::create_map_builder(primitive,primitive,4,limits);
    apply_builtin_annotation(*map,Site::MapKey,0,"try_construct",{},limits);
    apply_builtin_annotation(*map,Site::CollectionElement,0,"external",{},limits);
    auto map_spec=std::get<MapSpec>(*map->descriptor());
    check(map_spec.key_flags.try_construct==TryConstruct::UseDefault && map_spec.element_flags.external);
    TypeBuilderCore enumeration(limits);enumeration.define_type(EnumSpec{"E",32,Extensibility::Final,{{"A",0},{"B",1}}});
    apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"default_literal",{},limits);
    apply_builtin_annotation(enumeration,Site::Type,0,"ignore_literal_names",{},limits);
    apply_builtin_annotation(enumeration,Site::Type,0,"bit_bound",{{0,std::uint64_t{8}}},limits);
    check(std::get<EnumSpec>(*enumeration.descriptor()).bound==8 && enumeration.enum_setting().present());
    check(std::get<EnumLiteral>(enumeration.effective_member_by_index(1)->definition()).is_default);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(enumeration,Site::Type,0,"bit_bound",{{0,std::uint64_t{0}}},limits);});
    check(enumeration.build().get_kind()==Kind::Enum);
    TypeBuilderCore base(limits);auto bp=base.import_type(primitive);
    base.define_type(StructSpec{"Base",AggregateExt::Appendable,{},{{1,"base_value",base.local_id(bp)}}},{bp});
    apply_builtin_annotation(base,Site::StructMember,0,"range",{{0,std::int64_t{1}},{1,std::int64_t{9}}},limits);
    auto base_ref=base.build().model_type();
    TypeBuilderCore child(limits);auto inherited=child.import_type(base_ref);auto cp=child.import_type(primitive);
    child.define_type(StructSpec{"Child",AggregateExt::Appendable,child.local_id(inherited),{{2,"own_value",child.local_id(cp)}}},{inherited,cp});
    apply_builtin_annotation(child,Site::StructMember,0,"min",{{0,std::int64_t{20}}},limits);
    apply_builtin_annotation(child,Site::StructMember,0,"max",{{0,std::int64_t{30}}},limits);
    check(std::get<std::int64_t>(*child.effective_member_by_index(0)->declared_range()->min)==1);
    check(std::get<std::int64_t>(*child.effective_member_by_index(1)->declared_range()->min)==20);
    check(child.build().get_member_count()==2);
    TypeBuilderCore choice(limits);auto dp=choice.import_type(primitive);
    choice.define_type(UnionSpec{"Choice",AggregateExt::Final,choice.local_id(dp),{{3,"one",choice.local_id(dp),{{std::int64_t{1}}}}}},{dp,dp});
    apply_builtin_annotation(choice,Site::UnionBranch,0,"external",{},limits);
    apply_builtin_annotation(choice,Site::Discriminator,0,"key",{},limits);
    apply_builtin_annotation(choice,Site::Discriminator,0,"try_construct",{},limits);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(choice,Site::Discriminator,0,"external",{},limits);});
    auto choice_snapshot=choice.build();
    check(std::get<UnionBranch>(choice_snapshot.get_member(3)->get_descriptor().definition).external);
    check(std::get<DiscriminatorDescriptor>(choice_snapshot.get_discriminator()->get_descriptor().definition).declared_key);
    auto mask=TypeBuilderFactoryCore::create_bitmask_builder("Flags",16,Extensibility::Final,limits);
    mask->add_member(BitFlag{"Ready",7});
    apply_builtin_annotation(*mask,Site::Type,0,"bit_bound",{{0,std::uint64_t{8}}},limits);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*mask,Site::Type,0,"bit_bound",{{0,std::uint64_t{7}}},limits);});
    check(std::get<BitmaskSpec>(*mask->descriptor()).bound==8 && mask->build().get_member_count()==1);
    TypeBuilderCore empty(limits);empty.define_type(StructSpec{"Empty",AggregateExt::Final,{},{}});
    apply_builtin_annotation(empty,Site::Type,0,"autoid",{},limits);
    apply_builtin_annotation(empty,Site::Type,0,"extensibility",{{0,std::int64_t{2}}},limits);
    check(std::get<StructSpec>(*empty.descriptor()).autoid==AutoId::Hash && std::get<StructSpec>(*empty.descriptor()).ext==AggregateExt::Mutable);
    apply_builtin_annotation(empty,Site::Type,0,"appendable",{},limits);
    check(std::get<StructSpec>(*empty.descriptor()).ext==AggregateExt::Appendable);
    apply_builtin_annotation(empty,Site::Type,0,"final",{},limits);
    check(std::get<StructSpec>(*empty.descriptor()).ext==AggregateExt::Final);

}
