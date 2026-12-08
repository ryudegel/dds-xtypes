#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
}
int main() {
    const ArenaLimits limits{{64,128},100000};
    TypeBuilderCore e(limits);
    e.define_type(EnumSpec{"Mode",32,Extensibility::Final,{}});
    check(e.declared_member_count()==0 && !e.declared_member_by_index(0));
    e.add_member(EnumLiteral{"Off",0,true});
    e.add_member(EnumLiteral{"On",1});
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
    TypeBuilderCore s(limits);auto t=s.import_type(p);
    s.define_type(StructSpec{"Sample",AggregateExt::Final,{}, {}});
    s.add_member(StructMember{7,"x",s.local_id(t)},t);
    check(std::get<StructMember>(*s.declared_member_by_index(0)).id==7);
    check(s.declared_member_index_by_id(7)==0 && !s.declared_member_index_by_id(8));
    rejects<std::length_error>([&]{s.declared_member_index_by_id(7,0);});
    rejects<std::invalid_argument>([&]{s.set_bound(1);});
    check(s.build().get_descriptor().bounds().empty());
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
