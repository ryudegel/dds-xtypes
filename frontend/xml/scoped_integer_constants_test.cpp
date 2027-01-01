// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "ScopedIntegerConstants.hpp"
#include <iostream>
#include <stdexcept>

namespace x=dds::xtypes::frontend::xml_detail;
namespace m=dds::xtypes::detail;
void check(bool value) {if(!value)throw std::runtime_error("scoped integer constant check");}
template<class E,class F> void rejects(F&& f) {bool caught=false;try{f();}catch(const E&){caught=true;}check(caught);}
int main() {
    m::ScopeRegistry scope({128,8192,4096,4096});
    x::ScopedIntegerConstants constants(scope);
    using K=m::Kind;using E=m::IntegerExpression;
    constants.declare(0,"BaseSize",K::UInt32,"2+3*4");
    const auto module=scope.declare_module(0,"M");
    constants.declare(module,"Size",K::Int32,"BaseSize+2");
    constants.declare(module,"FullMask",K::UInt64,"~0");
    constants.declare(module,"Negative",K::Int64,"-9223372036854775808");
    check(E::narrow<std::uint32_t>(constants.evaluate(0,"::M::Size"))==16);
    check(E::narrow<std::uint32_t>(constants.evaluate(module,"Size*2"))==32);
    check(E::narrow<std::uint64_t>(constants.evaluate(module,"FullMask"))==(std::numeric_limits<std::uint64_t>::max)());
    check(E::narrow<std::int64_t>(constants.evaluate(module,"Negative"))==(std::numeric_limits<std::int64_t>::min)());
    const auto child=scope.declare_module(module,"Nested");
    constants.declare(child,"LocalValue",K::UInt8,"Size+1");
    check(E::narrow<std::uint32_t>(constants.evaluate(child,"LocalValue+::BaseSize"))==31);
    auto rejected=[&](auto&& f){const auto count=scope.size();bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught&&scope.size()==count);};
    rejected([&]{constants.declare(module,"Size",K::Int32,"1");});
    rejected([&]{constants.declare(module,"Overflow",K::Int8,"128");});
    rejected([&]{constants.declare(module,"Underflow",K::UInt32,"-1");});
    rejected([&]{constants.declare(module,"Wide",K::UInt32,"1<<32");});
    rejected([&]{constants.declare(module,"Cycle",K::Int32,"Cycle+1");});
    rejected([&]{constants.declare(module,"Float",K::Float32,"1");});
    rejected([&]{constants.declare(module,"Undefined",K::Int32,"Later");});
    constants.declare(module,"Overflow",K::Int8,"127");
    check(E::narrow<std::int8_t>(constants.evaluate(module,"Overflow"))==127);
    rejected([&]{(void)constants.evaluate(module,"M");});
    rejected([&]{(void)constants.evaluate(0,"Size");});
    const auto aggregate=scope.declare(module,"Record",m::ScopeSymbolKind::Structure,1);
    constants.declare(aggregate,"MemberLimit",K::UInt16,"Size*4");
    check(E::narrow<std::uint16_t>(constants.evaluate(aggregate,"MemberLimit"))==64);
    scope.finish(aggregate);
    check(E::narrow<std::uint16_t>(constants.evaluate(module,"Record::MemberLimit"))==64);
    m::ScopeRegistry bounded({16,1024,1024,1024});x::ScopedIntegerConstants limited(bounded,3);
    rejects<std::length_error>([&]{limited.declare(0,"TooMuch",K::Int32,"1+2");});
    check(bounded.size()==1);
    std::cout<<"scoped integer constants passed\n";
}
