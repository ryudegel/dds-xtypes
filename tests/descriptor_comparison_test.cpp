#include <dds/xtypes/detail/DescriptorComparison.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {void check(bool ok){if(!ok) std::abort();}}
int main() {
    const ArenaLimits limits{{32,128},10000};using C=DescriptorComparisonResult;
    const auto i=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits),j=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    const auto f=TypeBuilderFactoryCore::get_primitive_type(Kind::Float32,limits);
    check(DescriptorComparison().types(i,j)==C::EqualSubset);
    check(DescriptorComparison().types(i,f)==C::NotEqual);
    const auto a=TypeBuilderFactoryCore::create_sequence_type(i,3,limits),b=TypeBuilderFactoryCore::create_sequence_type(j,3,limits);
    check(DescriptorComparison().types(a,b)==C::EqualSubset);
    check(DescriptorComparison().types(a,TypeBuilderFactoryCore::create_sequence_type(j,4,limits))==C::NotEqual);
    auto x=TypeDescriptorProperties::from(TypeView(a).get_descriptor()),y=TypeDescriptorProperties::from(TypeView(b).get_descriptor());
    check(DescriptorComparison().descriptors(x,y)==C::EqualSubset);
    MemberDescriptorProperties m,n;m.name=n.name="field";m.type.type=i;n.type.implicit=Kind::Int32;
    check(DescriptorComparison().members(m,n)==C::EqualSubset);n.type.implicit=Kind::Float32;
    check(DescriptorComparison().members(m,n)==C::NotEqual);
    auto recursive=[&](std::string member){TypeArenaBuilder arena(limits);auto root=arena.reserve_node(),seq=arena.reserve_node();
        arena.define_node(root,StructSpec{"Node",AggregateExt::Final,{},{{1,std::move(member),seq}}});
        arena.define_node(seq,SequenceSpec{root,0});return TypeRef(arena.freeze(),root);};
    check(DescriptorComparison().types(recursive("next"),recursive("next"))==C::EqualSubset);
    check(DescriptorComparison().types(recursive("next"),recursive("other"))==C::NotEqual);
    TypeBuilderCore t(limits);t.define_type(PrimitiveSpec{Kind::Int32});
    auto decl=std::make_shared<const AnnotationDeclaration>(i.arena(),"Tag",std::vector<AnnotationParameter>{{"value",i.node(),AnnotationValue{std::int64_t{10}}}});
    t.apply_annotation(decl);auto v=t.build().model_type();
    auto copied=TypeBuilderFactoryCore::create_type_copy(v,limits)->build().model_type();
    check(DescriptorComparison().types(v,v)==C::EqualSubset);
    check(DescriptorComparison().types(v,copied)==C::Unavailable);
    check(DescriptorComparison().types(v,i)==C::NotEqual);
    using E=EqualityDecision;
    check(DescriptorComparison().type_equality(i,j)==E::Equal);
    check(DescriptorComparison().type_equality(i,f)==E::NotEqual);
    check(DescriptorComparison().type_equality(a,b)==E::Unavailable); // anonymous collection names
    check(DescriptorComparison().type_equality(v,copied)==E::Unavailable);
    check(DescriptorComparison().type_equality(v,v)==E::Equal);
    auto structure=[&](const char* name,const char* sibling){
        TypeArenaBuilder arena(limits);auto root=arena.reserve_node(),field=arena.reserve_node();
        arena.define_node(field,PrimitiveSpec{Kind::Int32});
        arena.define_node(root,StructSpec{name,AggregateExt::Final,{},{{1,"field",field},{2,sibling,field}}});
        return TypeView(TypeRef(arena.freeze(),root));
    };
    const auto s1=structure("Owner","second"),s2=structure("Other","second"),s3=structure("Owner","changed"),s4=structure("Owner","second");
    const auto m1=*s1.get_member(1),m2=*s2.get_member(1),m3=*s3.get_member(1),m4=*s4.get_member(1);
    check(DescriptorComparison().member_views(m1,m2)==C::EqualSubset);
    check(DescriptorComparison().member_equality(m1,m2)==E::NotEqual);
    check(DescriptorComparison().member_equality(m1,m3)==E::NotEqual);
    check(DescriptorComparison().member_equality(m1,m4)==E::Equal);
    check(DescriptorComparison().member_equality(m1,*s1.get_member(2))==E::NotEqual);
    check(DescriptorComparison().type_equality(s1.model_type(),s4.model_type())==E::Equal);
    check(DescriptorComparison().type_equality(recursive("next"),recursive("next"))==E::Unavailable);
    auto enum_type=[&](std::int32_t value,std::uint32_t bound,bool default_second) {
        TypeBuilderCore builder(limits);builder.define_type(EnumSpec{"E",bound,Extensibility::Final,{{"A",0},{"B",value,default_second}}});return builder.build();
    };
    const auto e1=enum_type(1,32,false),e2=enum_type(2,32,false),e3=enum_type(1,8,false),e4=enum_type(1,32,true),e5=enum_type(1,32,false);
    check(DescriptorComparison().type_equality(e1.model_type(),e2.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(e1.model_type(),e3.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(e1.model_type(),e4.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(e1.model_type(),e5.model_type())==E::Unavailable);
    check(DescriptorComparison().member_equality(*e1.get_member_by_index(1),*e2.get_member_by_index(1))==E::NotEqual);
    auto mask_type=[&](std::uint32_t position) {TypeBuilderCore builder(limits);builder.define_type(BitmaskSpec{"Mask",8,Extensibility::Final,{{"A",position}}});return builder.build();};
    const auto bm1=mask_type(0),bm2=mask_type(1),bm3=mask_type(0);
    check(DescriptorComparison().type_equality(bm1.model_type(),bm2.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(bm1.model_type(),bm3.model_type())==E::Unavailable);
    check(DescriptorComparison().member_equality(*bm1.get_member_by_index(0),*bm2.get_member_by_index(0))==E::NotEqual);
    bool budget=false;try {(void)DescriptorComparison(0).types(a,b);}catch(const std::length_error&){budget=true;}check(budget);
}
