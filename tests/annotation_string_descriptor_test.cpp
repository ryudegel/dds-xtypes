#include <dds/xtypes/detail/AnnotationStringDescriptor.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{16,32},10000};TypeArenaBuilder builder(limits);
    auto i=builder.reserve_node(),u=builder.reserve_node(),b=builder.reserve_node(),a=builder.reserve_node(),w=builder.reserve_node();
    builder.define_node(i,PrimitiveSpec{Kind::Int64});builder.define_node(u,PrimitiveSpec{Kind::UInt16});
    builder.define_node(b,PrimitiveSpec{Kind::Boolean});builder.define_node(a,AliasSpec{"Alias",i});
    builder.define_node(w,StringSpec{Kind::String8,0});const auto arena=builder.freeze();
    const std::vector<AnnotationParameter> params={{"number",a,AnnotationValue{std::int64_t{10}}},
        {"small",u,{}},{"enabled",b,AnnotationValue{true}},{"text",w,{}}};
    auto decl=std::make_shared<const AnnotationDeclaration>(arena,"Settings",params);
    using Check=AnnotationStringCheck;using Compare=AnnotationStringComparison;
    AnnotationStringDescriptor empty;check(empty.check()==Check::Inconsistent && empty.compare(nullptr)==Compare::NotEqual);
    AnnotationStringDescriptor x(decl),y(decl);check(x.check()==Check::Consistent && x.resolve_arguments().empty());
    y.set_value("number","10");check(y.check()==Check::Consistent && x.compare(&y)==Compare::NotEqual);
    x.set_value("number","0xA");check(x.compare(&y)==Compare::NotEqual);
    check(std::get<std::int64_t>(x.resolve_arguments()[0].value)==10);
    x.copy_from(y);check(x.compare(&y)==Compare::Equal);x.copy_from(x);
    x.set_type(std::make_shared<const AnnotationDeclaration>(arena,"Settings",params));
    check(x.compare(&y)==Compare::TypeComparisonRequired);x.set_type(decl);
    x.set_value("number","-9223372036854775808");
    check(std::get<std::int64_t>(x.resolve_arguments()[0].value)==(std::numeric_limits<std::int64_t>::min)());
    x.set_value("number","9223372036854775808");check(x.check()==Check::Inconsistent);
    x.set_value("number","2+3");check(x.check()==Check::Inconsistent);
    x.set_value("number","-0x8000000000000000");check(x.check()==Check::Consistent);
    x.set_value("small","0177777");check(x.check()==Check::Consistent);
    for (const auto* bad:{"65536","-1","09","0x"}) {x.set_value("small",bad);check(x.check()==Check::Inconsistent);}
    x.set_value("small","+42");check(x.check()==Check::Consistent);
    x.set_value("enabled","FALSE");check(x.check()==Check::Consistent);
    x.set_value("enabled","false");check(x.check()==Check::Inconsistent);
    x.set_value("enabled","TRUE");check(x.check()==Check::Consistent);
    x.set_value("text","");check(x.check()==Check::Consistent);
    x.set_value("unknown","1");check(x.check()==Check::Inconsistent);
    check(x.erase_value("unknown") && !x.erase_value("unknown"));check(x.erase_value("text") && x.check()==Check::Consistent);
    rejects<std::length_error>([&]{x.set_value("number",std::string(257,'1'));});
    rejects<std::invalid_argument>([&]{x.set_value("number",std::string(1,'\0'));});
    check(x.check()==Check::Consistent);rejects<std::length_error>([&]{(void)x.check(0);});
    x.set_type({});check(x.check()==Check::Inconsistent && x.values().size()==3);
    check(y.values().at("number")=="10" && y.values().size()==1);
    TypeArenaBuilder literals(limits);
    auto c8=literals.reserve_node(),c16=literals.reserve_node(),s8=literals.reserve_node(),s16=literals.reserve_node();
    auto f32=literals.reserve_node(),f64=literals.reserve_node(),f128=literals.reserve_node(),e=literals.reserve_node();
    literals.define_node(c8,PrimitiveSpec{Kind::Char8});literals.define_node(c16,PrimitiveSpec{Kind::Char16});
    literals.define_node(s8,StringSpec{Kind::String8,4});literals.define_node(s16,StringSpec{Kind::String16,3});
    literals.define_node(f32,PrimitiveSpec{Kind::Float32});literals.define_node(f64,PrimitiveSpec{Kind::Float64});
    literals.define_node(f128,PrimitiveSpec{Kind::Float128});
    literals.define_node(e,EnumSpec{"M::Color",32,Extensibility::Final,{{"Red",0},{"Blue",4}}});
    const auto literal_arena=literals.freeze();
    const auto parse=[&](NodeId type,std::string_view text) {
        std::size_t steps=1000,bytes=1000;auto v=AnnotationLiteral::parse(*literal_arena,type,text,steps);
        AnnotationDeclaration::validate_constant(*literal_arena,type,v,bytes,steps);return v;
    };
    check(std::get<std::uint64_t>(parse(c8,"A"))==65);
    check(std::get<std::uint64_t>(parse(c8,R"(\n)"))==10);
    check(std::get<std::uint64_t>(parse(c8,R"(\0)"))==0);
    check(std::get<std::uint64_t>(parse(c8,R"(\377)"))==255);
    check(std::get<std::uint64_t>(parse(c8,R"(\xFF)"))==255);
    check(std::get<std::uint64_t>(parse(c8,R"(\')"))==39);
    check(std::get<std::uint64_t>(parse(c16,R"(\uD7FF)"))==0xd7ff);
    check(std::get<std::uint64_t>(parse(c16,"\xed\x95\x9c"))==0xd55c);
    for (const auto* bad:{"", "AB", "'A'", R"(\q)", R"(\x)", R"(\400)", R"(\u0041)"})
        rejects<std::invalid_argument>([&]{parse(c8,bad);});
    rejects<std::invalid_argument>([&]{parse(c16,R"(\uD800)");});
    rejects<std::invalid_argument>([&]{parse(c16,"\xf0\x9f\x98\x80");});
    check(std::get<std::string>(parse(s8,"" )).empty());
    check(std::get<std::string>(parse(s8,R"(a\"b)"))=="a\"b");
    check(std::get<std::string>(parse(s8,R"(\xFF)"))=="\xc3\xbf");
    check(std::get<std::string>(parse(s8,"\xed\x95\x9c"))=="\xed\x95\x9c");
    check(std::get<std::u16string>(parse(s16,"\xf0\x9f\x98\x80" R"(\u0041)"))==u"\U0001f600A");
    for (const auto* bad:{"abcde", "\"abc\"", R"(\0)", R"(\u0041)", R"(\q)"})
        rejects<std::invalid_argument>([&]{parse(s8,bad);});
    rejects<std::invalid_argument>([&]{parse(s16,"\xf0\x9f\x98\x80\xf0\x9f\x98\x80");});
    rejects<std::invalid_argument>([&]{parse(s16,R"(\uD800)");});
    rejects<std::invalid_argument>([&]{parse(s8,"\xc0\x80");});
    check(std::get<float>(parse(f32,"+.5"))==0.5f);
    check(std::get<double>(parse(f64,"1.e2"))==100.0);
    check(std::signbit(std::get<double>(parse(f64,"-0.0"))));
    check(std::get<float>(parse(f32,"1.40129846e-45"))==(std::numeric_limits<float>::denorm_min)());
    for (const auto* bad:{"nan", "inf", "1", "0x1p1", "1e", "1.2f", "1.0+2.0", " 1.0", "1e100", "1e-100"})
        rejects<std::invalid_argument>([&]{parse(f32,bad);});
    rejects<UnsupportedAnnotationLiteral>([&]{parse(f128,"1.0");});
    check(std::get<std::int64_t>(parse(e,"Blue"))==4);
    check(std::get<std::int64_t>(parse(e,"M::Blue"))==4);
    check(std::get<std::int64_t>(parse(e,"::M::Blue"))==4);
    rejects<std::invalid_argument>([&]{parse(e,"4");});
    rejects<std::invalid_argument>([&]{parse(e,"M::Absent");});
    rejects<UnsupportedAnnotationLiteral>([&]{parse(e,"Other::Blue");});
    auto all=std::make_shared<const AnnotationDeclaration>(literal_arena,"Literals",std::vector<AnnotationParameter>{
        {"c",c16,{}},{"s",s8,{}},{"w",s16,{}},{"f",f32,{}},{"d",f64,{}},{"e",e,{}},{"q",f128,{}}});
    AnnotationStringDescriptor desc(all);
    desc.set_value("c",R"(\uD55C)");desc.set_value("s","abc");desc.set_value("w",R"(\u0041)");
    desc.set_value("f",".25");desc.set_value("d","2e-3");desc.set_value("e","M::Blue");
    check(desc.check()==Check::Consistent && desc.resolve_arguments().size()==6);
    desc.set_value("q","1.0");check(desc.check()==Check::UnsupportedLiteral);
    desc.set_value("f","2e999");check(desc.check()==Check::Inconsistent);
    desc.set_value("f","1.0");desc.erase_value("q");check(desc.check()==Check::Consistent);
    std::size_t budget=2;rejects<std::length_error>([&]{AnnotationLiteral::parse(*literal_arena,s8,"abc",budget);});

}
