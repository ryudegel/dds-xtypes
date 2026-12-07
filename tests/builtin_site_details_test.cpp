#include <dds/xtypes/detail/DeclarationMetadata.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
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
    arena.reset();second.reset();
    check(model->parts().builtin->text_at(member)->unit()=="m/s");
}
