#include <dds/xtypes/detail/NumericRanges.hpp>
#include <cstdlib>
#include <iostream>
#include <type_traits>
using namespace dds::xtypes::detail;
static_assert(!std::is_copy_constructible_v<NumericRangeBuilder>);
static_assert(!std::is_copy_assignable_v<NumericRangeBuilder>);
void check(bool ok) {if(!ok){std::cerr<<"numeric ranges check failed\n";std::exit(1);}}
template<class E,class F> void rejects(F f){try{f();}catch(const E&){return;}check(false);}
int main(){
    using V=AnnotationValue;
    using Q=std::array<std::uint8_t,16>;
    const auto s=[](std::int64_t n){return V{n};};
    const auto u=[](std::uint64_t n){return V{n};};
    TypeArenaBuilder b({{8,20},300});for(int i=0;i<8;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int64});b.define_node(1,AliasSpec{"A",0});
    b.define_node(2,AliasSpec{"B",1});b.define_node(3,PrimitiveSpec{Kind::UInt64});
    b.define_node(4,PrimitiveSpec{Kind::Float128});b.define_node(5,PrimitiveSpec{Kind::Float64});
    b.define_node(6,StringSpec{Kind::String8,8});
    b.define_node(7,StructSpec{"S",AggregateExt::Final,{},{{0,"x",2},{1,"y",2,false,true},{2,"u",3},{3,"q",4},{4,"f",5},{5,"text",6}}});
    const auto a=b.freeze();NumericRangeBuilder r(a);
    r.add_alias(1,{s(-10),s(20)});r.add_alias(2,{s(0),{}});
    r.add_member({7,0},{{},s(10)});
    r.add_member({7,2},{u(UINT64_MAX-1),u(UINT64_MAX)});
    Q one{};one[0]=0x3f;one[1]=0xff;Q neg=one;neg[0]=0xbf;
    Q zero{},negative_zero{};negative_zero[0]=0x80;
    Q nan{};nan[0]=0x7f;nan[1]=0xff;nan[2]=1;
    Q inf=nan;inf[2]=0;
    check(compare_range_value(V{zero},V{negative_zero})==0);
    check(compare_range_value(V{neg},V{negative_zero})<0);
    check(compare_range_value(V{one},V{inf})<0);
    r.add_member({7,3},{V{neg},V{one}});
    rejects<std::invalid_argument>([&]{r.add_member({7,4},{V{std::numeric_limits<double>::quiet_NaN()}, {}});});
    rejects<std::invalid_argument>([&]{r.add_member({7,4},{V{2.0},V{1.0}});});
    r.add_member({7,4},{V{-1.0},V{1.0}});
    rejects<std::invalid_argument>([&]{r.add_member({7,5},{V{std::string("a")}, {}});});
    rejects<std::invalid_argument>([&]{r.add_alias(0,{s(0),{}});});
    rejects<std::invalid_argument>([&]{r.add_alias(1,{s(0),{}});});
    auto snap=r.freeze();
    check(snap->contains({7,0},s(0)) && snap->contains({7,0},s(10)) && !snap->contains({7,0},s(11)));
    check(snap->contains({7,1},s(20)) && !snap->contains({7,1},s(-1)));
    check(snap->contains({7,2},u(UINT64_MAX)) && !snap->contains({7,2},u(UINT64_MAX-2)));
    check(snap->contains({7,3},V{negative_zero}) && !snap->contains({7,3},V{inf}));
    rejects<std::invalid_argument>([&]{snap->contains({7,3},V{nan});});
    rejects<std::invalid_argument>([&]{snap->contains({7,2},s(1));});
    rejects<std::invalid_argument>([&]{snap->contains({7,5},V{std::string("a")});});
    rejects<std::length_error>([&]{r.freeze(1);});
    NumericRangeBuilder conflict(a);conflict.add_alias(1,{s(0),s(1)});conflict.add_member({7,0},{s(2),{}});
    rejects<std::invalid_argument>([&]{conflict.freeze();});
    NumericRangeBuilder limited(a,1,2);
    rejects<std::invalid_argument>([&]{limited.add_member({7,2},{s(0),{}});});
    limited.add_member({7,2},{u(0),{}});
    rejects<std::length_error>([&]{limited.add_member({7,4},{V{0.0},{}});});
    check(limited.freeze()->contains({7,2},u(0)));
    std::cout<<"numeric_ranges_test: PASS\n";
}
