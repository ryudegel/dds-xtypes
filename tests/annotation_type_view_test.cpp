#include <dds/xtypes/detail/AnnotationTypeView.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) {try {f();} catch(const E&) {return;} check(false);}
TypeArena::Ref make_arena() {
    TypeArenaBuilder b({{8,32},1000});for (int i=0;i<4;++i) b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});b.define_node(1,StringSpec{Kind::String8,64});
    b.define_node(2,SequenceSpec{0,0});b.define_node(3,AliasSpec{"Number",0});return b.freeze();
}
}
int main() {
    auto arena=make_arena();AnnotationTypeBuilder b(arena,"Tag");
    check(b.build().get_kind()==Kind::Annotation && b.build().get_member_count()==0);
    b.add_member(arena,{"number",3,{}},100);
    auto old=b.build();auto member=old.get_member_by_index(0).value();
    check(member.get_name()=="number" && member.type_node()==3 && member.arena()==arena);
    check(!member.explicit_default() && std::get<std::int64_t>(member.default_value())==0);
    b.add_member(arena,{"text",1,AnnotationValue{std::string(40,'a')}},0);
    auto current=b.build();check(current.get_member_count()==2 && old.get_member_count()==1);
    check(current.get_member_by_name("number")->get_index()==1 && member.get_index()==0);
    check(!current.get_member_by_name("Number") && !current.get_member_by_index(2));
    rejects<std::length_error>([&]{(void)current.get_member_by_name("number",1);});
    rejects<std::invalid_argument>([&]{b.add_member(arena,{"Number",0,{}},0);});
    rejects<std::invalid_argument>([&]{b.add_member(arena,{"sequence",2,{}},0);});
    rejects<std::out_of_range>([&]{b.add_member(arena,{"bad_node",99,{}},0);});
    rejects<std::invalid_argument>([&]{b.add_member(make_arena(),{"foreign",0,{}},0);});
    rejects<std::invalid_argument>([&]{b.set_member_default(0,AnnotationValue{std::int64_t{1}});});
    rejects<std::out_of_range>([&]{b.set_member_default(2,{});});
    check(b.build().declaration()==current.declaration());
    b.set_member_default(1,AnnotationValue{std::int64_t{9}});
    check(std::get<std::int64_t>(b.build().get_member_by_index(1)->default_value())==9);
    check(!current.get_member_by_index(1)->explicit_default());
    b.set_member_default(1,{});check(!b.build().get_member_by_index(1)->explicit_default());
    AnnotationTypeBuilder copy(current);copy.set_member_default(0,AnnotationValue{std::string("changed")});
    check(std::get<std::string>(current.get_member_by_index(0)->default_value()).size()==40);
    check(std::get<std::string>(copy.build().get_member_by_index(0)->default_value())=="changed");
    rejects<std::invalid_argument>([]{AnnotationTypeView nil({});});
    AnnotationTypeBuilder limited(arena,"Limited",{1,16,100});limited.add_member(arena,{"number",0,{}},0);
    rejects<std::length_error>([&]{limited.add_member(arena,{"another",0,{}},0);});
    check(limited.build().get_member_count()==1);
    rejects<std::length_error>([&]{AnnotationTypeBuilder too_small(current,{1,1000,1000});});
    auto positions=sweep([&](std::size_t n){
        AnnotationTypeBuilder target(current);const auto before=target.build().declaration();
        const AnnotationParameter p{"new_parameter",1,AnnotationValue{std::string(45,'b')}};
        const bool failed=fail_at(n,[&]{target.add_member(arena,p,1);});
        if (failed) {check(target.build().declaration()==before);target.add_member(arena,p,1);}
        check(target.build().get_member_count()==3 && target.build().get_member_by_index(2)->get_name()=="number");return failed;
    });
    std::cout<<"annotation insertion allocation positions: "<<positions<<'\n';
    auto defaults=sweep([&](std::size_t n){
        AnnotationTypeBuilder target(current);const auto before=target.build().declaration();
        const std::optional<AnnotationValue> value=AnnotationValue{std::string(50,'c')};
        const bool failed=fail_at(n,[&]{target.set_member_default(0,value);});
        if (failed) {check(target.build().declaration()==before);target.set_member_default(0,value);}
        check(std::get<std::string>(target.build().get_member_by_index(0)->default_value()).size()==50);return failed;
    });
    std::cout<<"annotation default allocation positions: "<<defaults<<'\n';
    // Import a foreign enum/alias closure without retaining unrelated nodes.
    TypeArenaBuilder foreign_builder({{8,32},1000});for (int i=0;i<5;++i) foreign_builder.reserve_node();
    foreign_builder.define_node(0,EnumSpec{"Color",8,Extensibility::Final,{{"Red",1},{"Blue",2,true}}});
    foreign_builder.define_node(1,AliasSpec{"Shade",0});foreign_builder.define_node(2,AliasSpec{"Tint",1});
    foreign_builder.define_node(3,PrimitiveSpec{Kind::UInt32});foreign_builder.define_node(4,SequenceSpec{3,0});
    auto foreign=foreign_builder.freeze();const ArenaLimits import_limits{{16,64},10000};
    AnnotationTypeBuilder combined(current);
    // Two existing roots share one aliased leaf after a further same-arena edit.
    combined.add_member(arena,{"direct",0,{}},2);
    const auto before_import=combined.build();
    combined.import_member(foreign,{"color",2,AnnotationValue{std::int64_t{1}}},1,import_limits);
    const auto merged=combined.build();const auto merged_arena=merged.declaration()->arena();
    check(merged_arena!=arena && merged_arena!=foreign && merged_arena->size()==6);
    auto color=merged.get_member_by_name("color").value();
    const auto tint=std::get<AliasSpec>(merged_arena->at(color.type_node()));
    const auto shade=std::get<AliasSpec>(merged_arena->at(tint.base));
    check(tint.name=="Tint" && shade.name=="Shade" && std::get<EnumSpec>(merged_arena->at(shade.base)).literals[1].is_default);
    check(std::get<std::int64_t>(color.default_value())==1);
    auto number=merged.get_member_by_name("number").value();auto direct=merged.get_member_by_name("direct").value();
    check(std::get<AliasSpec>(merged_arena->at(number.type_node())).base==direct.type_node());
    check(before_import.get_member_count()==3 && before_import.declaration()->arena()==arena);
    check(merged.get_member_by_name("text")->explicit_default().has_value());
    // No implicit cross-arena matching, and duplicate node IDs do not merge distinct types.
    rejects<std::invalid_argument>([&]{combined.import_member(foreign,{"bad",4,{}},0,import_limits);});
    rejects<std::invalid_argument>([&]{combined.import_member(foreign,{"Color",0,{}},0,import_limits);});
    rejects<std::invalid_argument>([&]{combined.import_member(foreign,{"bad",0,AnnotationValue{std::int64_t{99}}},0,import_limits);});
    rejects<std::out_of_range>([&]{combined.import_member(foreign,{"bad",99,{}},0,import_limits);});
    rejects<std::invalid_argument>([&]{combined.import_member({}, {"bad",0,{}},0,import_limits);});
    rejects<std::length_error>([&]{combined.import_member(foreign,{"new_flag",0,{}},0,ArenaLimits{{2,2},1000});});
    auto tiny=import_limits;tiny.validation_steps=0;
    rejects<std::length_error>([&]{combined.import_member(foreign,{"new_flag",0,{}},0,tiny);});
    tiny=import_limits;tiny.name_bytes=1;
    rejects<std::length_error>([&]{combined.import_member(foreign,{"new_flag",0,{}},0,tiny);});
    check(combined.build().declaration()==merged.declaration());
    combined.import_member(merged_arena,{"same",color.type_node(),{}},999,import_limits);
    auto same=combined.build();check(same.declaration()->arena()->size()==6);
    check(same.get_member_by_name("same")->type_node()==same.get_member_by_name("color")->type_node());
    check(std::get<std::int64_t>(same.get_member_by_name("same")->default_value())==2);
    const auto imports=sweep([&](std::size_t n){
        AnnotationTypeBuilder target(current);const auto before=target.build().declaration();
        const AnnotationParameter p{"foreign_color",2,AnnotationValue{std::int64_t{1}}};
        const bool failed=fail_at(n,[&]{target.import_member(foreign,p,1,import_limits);});
        if (failed) {check(target.build().declaration()==before);target.import_member(foreign,p,1,import_limits);}
        check(target.build().get_member_count()==3 && target.build().declaration()->arena()->size()==6);return failed;
    });
    std::cout<<"annotation foreign import allocation positions: "<<imports<<'\n';
    arena.reset();check(member.arena() && member.get_name()=="number");
}
