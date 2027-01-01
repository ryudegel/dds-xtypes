// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <cstdint>
#include <cstdlib>

using namespace dds::xtypes::detail;

Status native_data_peer_create(const ValueLayout&,OperationBudget&,NativeData&) noexcept;
Status native_data_peer_address(const NativeData&,ValueAddress&,OperationBudget&) noexcept;
Status native_data_peer_write(NativeData&,std::int64_t,OperationBudget&) noexcept;
Status native_data_peer_commit(StagedWrite&,std::int64_t,OperationBudget&) noexcept;

namespace {
void check(bool ok) { if(!ok) std::abort(); }
}
int main() {
    // Separate translation units use one implementation and one storage-ID issuer.
    OperationBudget budget({100000,100000,64,1024*1024});
    TypeArenaBuilder builder({{2,8},100});
    const auto node=builder.reserve_node();
    builder.define_node(node,PrimitiveSpec{Kind::Int32});
    const auto arena=builder.freeze();
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,node),budget,layout)==Status::Ok);
    NativeData local,peer;
    check(NativeData::create(layout,{},DataAccessLimits{0,0,0,65536},budget,local)==Status::Ok);
    check(native_data_peer_create(layout,budget,peer)==Status::Ok);
    ValueAddress a{},b{};
    check(local.resolve_existing({},a,budget)==Status::Ok);
    check(native_data_peer_address(peer,b,budget)==Status::Ok);
    check(a.storage_id!=b.storage_id && a.kind==AddressKind::Root && b.kind==AddressKind::Root);
    ConstBoundAccess old;
    check(peer.bind_read(layout,old)==Status::Ok);
    check(native_data_peer_write(peer,42,budget)==Status::Ok);
    ValueInput read{};
    check(old.read_root_value(read,budget)==Status::Precondition);
    check(peer.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==42);
    StagedWrite stage;
    check(peer.begin_write(layout,stage,budget)==Status::Ok);
    check(native_data_peer_commit(stage,73,budget)==Status::Ok);
    check(peer.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==73);
    check(local.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==0);
}
