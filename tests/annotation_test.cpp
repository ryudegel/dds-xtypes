// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/Annotation.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "annotation check failed\n"; std::exit(1); } }
template<class E,class F> void rejects(F f) { try { f(); } catch(const E&) { return; } check(false); }
int main() {
    static_assert(!std::is_copy_constructible_v<AnnotationDeclaration>);
    static_assert(!std::is_move_constructible_v<AnnotationDeclaration>);
    TypeArenaBuilder b({{25,32},300});
    for(int i=0;i<25;++i)b.reserve_node();
    for(unsigned i=1;i<=13;++i)b.define_node(i-1,PrimitiveSpec{static_cast<Kind>(i)});
    b.define_node(13,PrimitiveSpec{Kind::Char8});
    b.define_node(14,PrimitiveSpec{Kind::Char16});
    b.define_node(15,StringSpec{Kind::String8,4});
    b.define_node(16,StringSpec{Kind::String16,4});
    b.define_node(17,EnumSpec{"E",32,Extensibility::Final,{{"A",-9},{"B",2,true}}});
    b.define_node(18,AliasSpec{"AliasE",17});
    b.define_node(19,SequenceSpec{0,0});
    b.define_node(20,BitmaskSpec{"Mask",8,Extensibility::Final,{{"X",0}}});
    b.define_node(21,StructSpec{"S",AggregateExt::Final,{}, {}});
    b.define_node(22,EnumSpec{"F",32,Extensibility::Final,{{"A",-9},{"B",2}}});
    b.define_node(23,AliasSpec{"AliasAliasE",18});
    b.define_node(24,StringSpec{Kind::String8,0});
    auto a=b.freeze();
    std::vector<AnnotationParameter> all;
    for(NodeId i=0;i<=18;++i)all.push_back({"p"+std::to_string(i),i,{}});
    AnnotationDeclaration types(a,"All",all);
    auto d=types.apply({});
    check(d.size()==19 && d[0]==AnnotationValue{false} && d[1]==AnnotationValue{std::uint64_t{0}});
    check(d[2]==AnnotationValue{std::int64_t{0}} && d[8]==AnnotationValue{0.0f} && d[9]==AnnotationValue{0.0});
    check(d[10]==AnnotationValue{std::array<std::uint8_t,16>{}});
    check(d[15]==AnnotationValue{std::string{}} && d[16]==AnnotationValue{std::u16string{}});
    check(d[17]==AnnotationValue{std::int64_t{2}} && d[18]==d[17]);
    auto full=types.apply({{4,std::int64_t{INT64_MIN}},{7,std::uint64_t{UINT64_MAX}},{18,std::int64_t{-9}},{15,std::string("abcd")}});
    check(full[4]==AnnotationValue{std::int64_t{INT64_MIN}} && full[7]==AnnotationValue{std::uint64_t{UINT64_MAX}});
    check(full[18]==AnnotationValue{std::int64_t{-9}} && types.apply({})==d);
    for(const auto& args:std::vector<std::vector<AnnotationArgument>>{
        {{0,std::uint64_t{1}}},{{11,std::int64_t{128}}},{{12,std::uint64_t{256}}},
        {{13,std::uint64_t{256}}},{{14,std::uint64_t{65536}}},{{7,std::int64_t{-1}}},
        {{8,1.0}},{{10,1.0}},{{15,std::string("abcde")}},{{15,std::string("a\0b",3)}},
        {{15,std::string("\xc0\x80")}},{{16,std::u16string(u"abcde")}},{{17,std::int64_t{0}}},
        {{0,true},{0,false}},{{19,true}}})
        rejects<std::invalid_argument>([&]{types.apply(args);});
    for (std::uint64_t v : {0u,0xd7ffu,0xe000u,0xffffu})
        check(types.apply({{14,v}})[14]==AnnotationValue{v});
    for (std::uint64_t v : {0xd800u,0xdbffu,0xdc00u,0xdfffu}) {
        rejects<std::invalid_argument>([&]{types.apply({{14,v}});});
        rejects<std::invalid_argument>([&]{AnnotationDeclaration x(a,"BadChar",{{"p",14,AnnotationValue{v}}});});
    }
    check(types.apply({})==d);
    // Wide constants use the same scalar validation for explicit defaults
    // and supplied annotation arguments; preserve code-unit bounds.
    const std::u16string supplementary=u"\U00010000";
    check(types.apply({{16,supplementary}})[16]==AnnotationValue{supplementary});
    const std::u16string invalid_wide[]={std::u16string{char16_t{0xd800}},
        std::u16string{char16_t{0xdc00}},std::u16string{char16_t{0xd800},u'A'},
        std::u16string{char16_t{0xd800},char16_t{0xd800}}};
    for (const auto& invalid:invalid_wide) {
        rejects<std::invalid_argument>([&]{types.apply({{16,invalid}});});
        rejects<std::invalid_argument>([&]{AnnotationDeclaration x(a,"BadWide",{{"p",16,AnnotationValue{invalid}}});});
    }
    rejects<std::invalid_argument>([&]{types.apply({{16,supplementary+supplementary+u"A"}});});
    AnnotationDeclaration explicit_defaults(a,"RFE",{{"name",15,AnnotationValue{std::string("test")}},{"e",23,AnnotationValue{std::int64_t{-9}}},{"f",22,{}}});
    check(explicit_defaults.apply({})==std::vector<AnnotationValue>({std::string("test"),std::int64_t{-9},std::int64_t{-9}}));
    // XTypes 1.3 allows implicit type defaults; IDL 4.2 requires every
    // parameter without an explicitly declared default to be supplied.
    using P=AnnotationOmissionPolicy;
    check(explicit_defaults.apply({},P::XTypes13)==explicit_defaults.apply({}));
    rejects<std::invalid_argument>([&]{explicit_defaults.apply({},P::Idl42);});
    check(explicit_defaults.apply({{2,std::int64_t{2}}},P::Idl42)==
          std::vector<AnnotationValue>({std::string("test"),std::int64_t{-9},std::int64_t{2}}));
    check(explicit_defaults.apply({{2,std::int64_t{-9}},{0,std::string("ok")}},P::Idl42)==
          std::vector<AnnotationValue>({std::string("ok"),std::int64_t{-9},std::int64_t{-9}}));
    rejects<std::invalid_argument>([&]{explicit_defaults.apply({{2,true}},P::Idl42);});
    rejects<std::invalid_argument>([&]{explicit_defaults.apply({{2,std::int64_t{2}},{2,std::int64_t{-9}}},P::Idl42);});
    rejects<std::invalid_argument>([&]{explicit_defaults.apply({},static_cast<P>(99));});
    AnnotationDeclaration defaults_only(a,"DefaultsOnly",{{"v",0,AnnotationValue{false}}});
    check(defaults_only.apply({},P::Idl42)==std::vector<AnnotationValue>{AnnotationValue{false}});
    check(AnnotationDeclaration(a,"Marker",{}).apply({},P::Idl42).empty());
    // Failure must not alter stored defaults or the next application.
    check(explicit_defaults.apply({})==std::vector<AnnotationValue>({std::string("test"),std::int64_t{-9},std::int64_t{-9}}));
    for(NodeId i:{19u,20u,21u})rejects<std::invalid_argument>([&]{AnnotationDeclaration x(a,"Bad",{{"p",i,{}}});});
    rejects<std::invalid_argument>([&]{AnnotationDeclaration x(a,"Bad",{{"p",0,AnnotationValue{std::int64_t{1}}}});});
    rejects<std::invalid_argument>([&]{AnnotationDeclaration x(a,"Bad",{{"p",0,{}},{"p",1,{}}});});
    rejects<std::invalid_argument>([&]{AnnotationDeclaration x(a,"Bad",{{"value",0,{}},{"Value",1,{}}});});
    rejects<std::out_of_range>([&]{AnnotationDeclaration x(a,"Bad",{{"p",25,{}}});});
    rejects<std::length_error>([&]{AnnotationDeclaration x(a,"Bad",all,{1,1000,1000});});
    rejects<std::length_error>([&]{AnnotationDeclaration x(a,"Bad",{{"p",0,{}}},{1,15,1000});});
    rejects<std::length_error>([&]{AnnotationDeclaration x(a,"Bad",{{"p",23,{}}},{1,100,2});});
    AnnotationDeclaration limited(a,"Limited",{{"p",24,{}}},{1,8,100});
    rejects<std::length_error>([&]{limited.apply({{0,std::string(9,'x')}});});
    check(limited.apply({{0,std::string(8,'x')}})[0]==AnnotationValue{std::string(8,'x')});
    check(AnnotationDeclaration(a,"Empty",{}).apply({}).empty());
    a.reset();
    check(types.apply({})==d); // declaration owns the frozen arena lifetime
}
