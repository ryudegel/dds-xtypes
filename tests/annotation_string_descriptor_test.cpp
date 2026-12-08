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
    x.set_value("text","");check(x.check()==Check::UnsupportedLiteral);
    x.set_value("unknown","1");check(x.check()==Check::Inconsistent);
    check(x.erase_value("unknown") && !x.erase_value("unknown"));check(x.erase_value("text") && x.check()==Check::Consistent);
    rejects<std::length_error>([&]{x.set_value("number",std::string(257,'1'));});
    rejects<std::invalid_argument>([&]{x.set_value("number",std::string(1,'\0'));});
    check(x.check()==Check::Consistent);rejects<std::length_error>([&]{(void)x.check(0);});
    x.set_type({});check(x.check()==Check::Inconsistent && x.values().size()==3);
    check(y.values().at("number")=="10" && y.values().size()==1);
}
