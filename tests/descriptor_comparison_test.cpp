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
    bool budget=false;try {(void)DescriptorComparison(0).types(a,b);}catch(const std::length_error&){budget=true;}check(budget);
}
