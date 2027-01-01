// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedDeclarationModel.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
int main() {
    auto retained=[] {
        ScopeArenaBuilder builder({{16,24},200},{32,1024,256,64},4);
        auto p=builder.reserve_node(), t=builder.reserve_node();
        builder.define_node(p,PrimitiveSpec{Kind::Int32});
        auto scope=builder.begin_aggregate("Sample",ScopeSymbolKind::Structure,t);
        builder.define_node(t,StructSpec{"Sample",AggregateExt::Final,{},{{1,"v",builder.local_id(p)}}},{p});
        builder.leave(scope);
        auto types=builder.freeze();
        MemberDefaultBuilder defaults(types->arena_ref());
        defaults.add({types->local_id(t),0},std::int64_t{42});
        DeclarationMetadataParts parts{}; parts.defaults=defaults.freeze();
        auto model=ScopedDeclarationModel::create(types,parts);
        auto ref=model->type_ref(t);
        if (ref.metadata()!=model->metadata_ref() || ref.arena()!=types->arena_ref()) std::abort();
        ScopeArenaBuilder foreign({{16,24},200},{32,1024,256,64},4);
        auto other=foreign.reserve_node();
        try { (void)model->type_ref(other); std::abort(); } catch (const std::invalid_argument&) {}
        auto later=builder.reserve_node();
        try { (void)model->type_ref(later); std::abort(); } catch (const std::invalid_argument&) {}
        return ref;
    }();
    auto metadata=retained.metadata();
    if (binding_kind(retained.spec())!=Kind::Structure ||
        std::get<std::int64_t>(*metadata->parts().defaults->lookup({retained.node(),0}).value)!=42) std::abort();
}
