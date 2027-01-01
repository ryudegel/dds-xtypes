// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BuiltinDetails.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if(!ok) {std::cerr<<"builtin details check failed\n";std::exit(1);} }
template<class E,class F> void rejects(F f) {try{f();}catch(const E&){return;}check(false);}
int main() {
    using P=VerbatimPlacement;
    BuiltinTextBuilder b;
    const auto empty=b.freeze();
    check(!empty.unit() && empty.verbatim().empty());
    b.set_unit("m/s");
    b.add_verbatim("// documentation\n");
    b.add_verbatim("// C++ only","c++",P::BeginDeclaration);
    const auto first=b.freeze();
    for(auto p:{P::BeginFile,P::BeforeDeclaration,P::BeginDeclaration,P::EndDeclaration,P::AfterDeclaration,P::EndFile})
        b.add_verbatim("same text","custom",p);
    const auto second=b.freeze();
    check(first.unit()=="m/s" && first.verbatim().size()==2 && second.verbatim().size()==8);
    check(first.verbatim()[0].placement==P::BeforeDeclaration && first.verbatim()[0].language=="*");
    check(first.verbatim()[0].text=="// documentation\n" && first.verbatim()[0].applies_to("idl"));
    check(first.verbatim()[1].applies_to("c++") && first.verbatim()[1].applies_to("C++"));
    check(second.verbatim().back().applies_to("custom") && second.verbatim().back().placement==P::EndFile);
    rejects<std::invalid_argument>([&]{b.set_unit("s");});
    rejects<std::invalid_argument>([&]{b.add_verbatim("x","c++",static_cast<P>(99));});
    rejects<std::invalid_argument>([&]{b.add_verbatim(std::string_view("x\0y",3));});
    rejects<std::invalid_argument>([&]{b.add_verbatim("ok",std::string_view("\xc0\xaf",2));});
    check(b.freeze().verbatim().size()==8);
    { BuiltinTextBuilder limited({2,4});
      rejects<std::length_error>([&]{limited.add_verbatim("abcd");});
      rejects<std::invalid_argument>([&]{limited.set_unit(std::string_view("\xff",1));});
      limited.set_unit(""); limited.add_verbatim("abc");
      rejects<std::length_error>([&]{limited.add_verbatim("");});
      check(limited.freeze().unit().has_value() && limited.freeze().unit()->empty()); }
    { BuiltinTextBuilder limited({2,2});
      limited.set_unit("m");
      rejects<std::length_error>([&]{limited.add_verbatim("a");});
      limited.add_verbatim(""); check(limited.freeze().verbatim().size()==1); }
    { BuiltinTextBuilder unicode;
      unicode.set_unit("\xc2\xb5" "s"); unicode.add_verbatim("\xed\x95\x9c\xea\xb8\x80");
      check(unicode.freeze().unit()->size()==3 && unicode.freeze().verbatim()[0].text.size()==6); }
    const std::vector<EnumLiteral> a{{"A",0},{"B",1}}, renamed{{"X",0},{"B",1}},
        renumbered{{"A",5},{"B",1}}, extended{{"A",0},{"B",1},{"C",2}}, reordered{{"B",1},{"A",0}};
    for(const auto* v:{&a,&renamed,&renumbered,&extended,&reordered})
        validate_enum("E",32,Extensibility::Appendable,*v);
    for(const auto x:{EnumLiteralNamePolicy{},EnumLiteralNamePolicy{false},EnumLiteralNamePolicy{true}})
        for(const auto y:{EnumLiteralNamePolicy{},EnumLiteralNamePolicy{false},EnumLiteralNamePolicy{true}}) {
            const bool ignore=x.ignore() && y.ignore();
            check(enum_literal_names_compatible(a,renamed,x,y)==ignore);
            check(enum_literal_names_compatible(renamed,a,y,x)==ignore);
            check(enum_literal_names_compatible(a,renumbered,x,y)==ignore);
            check(enum_literal_names_compatible(a,extended,x,y));
            check(enum_literal_names_compatible(a,reordered,x,y));
        }
    check(!EnumLiteralNamePolicy{}.declared && EnumLiteralNamePolicy{false}.declared.has_value());
    rejects<std::length_error>([&]{enum_literal_names_compatible(a,renamed,{true},{true},3);});
    check(enum_literal_names_compatible(a,renamed,{true},{true},4));
    std::cout<<"builtin_details_test: PASS\n";
}
