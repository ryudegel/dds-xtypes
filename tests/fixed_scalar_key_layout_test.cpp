// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/FixedScalarKeyLayout.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } std::abort(); }
NodeId add(TypeArenaBuilder& b,TypeSpec spec) { const auto id=b.reserve_node(); b.define_node(id,std::move(spec)); return id; }
}
int main() {
    TypeArenaBuilder b({{16,32},10000});
    const auto p=add(b,PrimitiveSpec{Kind::Int32});
    const auto f=add(b,PrimitiveSpec{Kind::Boolean});
    const auto a=add(b,AliasSpec{"Number",p});
    const auto base=add(b,StructSpec{"Base",AggregateExt::Final,{},{{40,"n",a,true,false,true},{10,"flag",f,true,false,true},{1,"nonkey",p}}});
    const auto root=add(b,StructSpec{"Root",AggregateExt::Final,base,{{8,"other",p}}});
    const auto keyless=add(b,StructSpec{"Keyless",AggregateExt::Final,{},{{1,"v",p}}});
    const auto text=add(b,StringSpec{Kind::String8,12});
    const auto unsupported=add(b,StructSpec{"Unsupported",AggregateExt::Final,{},{{1,"v",text,true,false,true}}});
    const auto arena=b.freeze(); const TypeRef type(arena,root);
    FixedScalarKeyLayout layout(type);
    check(layout.matches(type) && !layout.matches(type.related(base)));
    const auto& entries=layout.entries();
    check(entries.size()==2 && entries[0].id.value==10 && entries[0].slot.value==1 && entries[0].kind==Kind::Boolean);
    check(entries[1].id.value==40 && entries[1].slot.value==0 && entries[1].kind==Kind::Int32);
    rejects<std::invalid_argument>([&]{FixedScalarKeyLayout x(type.related(keyless));});
    rejects<std::invalid_argument>([&]{FixedScalarKeyLayout x(type.related(p));});
    rejects<std::domain_error>([&]{FixedScalarKeyLayout x(type.related(unsupported));});
    rejects<std::length_error>([&]{FixedScalarKeyLayout x(type,3);});
    rejects<std::length_error>([&]{FixedScalarKeyLayout x(type,4,1);});
}
