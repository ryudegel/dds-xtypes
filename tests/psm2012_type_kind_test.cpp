// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/Psm2012TypeKind.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <stdexcept>
using dds::xtypes::detail::Kind;
using namespace dds::xtypes::detail::psm2012;
using C=TypeKindCode;
static void check(bool ok) {if (!ok) throw std::runtime_error("PSM kind projection");}
int main() {
    static_assert(static_cast<std::uint16_t>(C::Int32)==0x4005);
    static_assert(static_cast<std::uint8_t>(Kind::Int32)==0x04);
    static_assert(project_kind(Kind::Int32)==C::Int32);
    static_assert(resolve_kind(C::Int32)==Kind::Int32);
    // Enumerate every native octet and every legacy 16-bit code, including
    // unknown values and category masks, to check conservative round trips.
    unsigned native_mapped=0,old_concrete=0,old_mapped=0;
    for (unsigned i=0;i<256;++i) {
        const auto k=static_cast<Kind>(i);const auto p=project_kind(k);
        if (!p) continue;
        ++native_mapped;
        check(resolve_kind(*p,k==Kind::String8?std::optional<Kind>(Kind::Char8):std::nullopt)==k);
        check(k==Kind::None || is_concrete(*p));
    }
    for (unsigned i=0;i<65536;++i) {
        const auto code=static_cast<C>(i);const auto k=resolve_kind(code);
        if (is_concrete(code)) {
            ++old_concrete;check(has_category(code,C::Primitive)!=has_category(code,C::Constructed));
            check(!has_category(code,C::Annotation));
            if (has_category(code,C::Collection) || has_category(code,C::Aggregation)) check(has_category(code,C::Constructed));
        } else check(!has_category(code,C::Primitive) && !has_category(code,C::Constructed));
        if (k) {++old_mapped;check(project_kind(*k)==code);}
    }
    check(native_mapped==20 && old_concrete==24 && old_mapped==19);
    for (auto k:{Kind::Byte,Kind::UInt8,Kind::Int8,Kind::Char16,Kind::String16,Kind::Annotation,Kind::Bitmask,Kind::Bitset}) check(!project_kind(k));
    for (auto c:{C::UInt8,C::Char32,C::Bitset,C::String,C::Annotation,C::UnionForward,C::StructureForward}) check(!resolve_kind(c));
    check(resolve_kind(C::String,Kind::Char8)==Kind::String8 && !resolve_kind(C::String,Kind::Char16));
    check(!resolve_kind(C::Int32,Kind::Char8));
    check(!has_category(C::Primitive,C::Primitive) && !has_category(C::Int32,C::Int32));
    check(has_category(C::String,C::Collection) && has_category(C::Union,C::Aggregation));
    using namespace dds::xtypes::detail;
    const ArenaLimits limits{{32,64},100000};
    const auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    check(project_type(primitive)==C::Int32 && project_type(TypeRef{})==C::NoType);
    TypeBuilderCore alias(limits);const auto base=alias.import_type(primitive);
    alias.define_type(AliasSpec{"Alias",alias.local_id(base)},{base});
    check(project_type(alias.build().model_type())==C::Alias);
    const auto seq=TypeBuilderFactoryCore::create_sequence_type(primitive,0,limits);
    check(project_type(seq)==C::Sequence);
    check(project_bound(std::get<SequenceSpec>(seq.spec()).bound)==unbounded);
    check(project_bound(0)==unbounded && resolve_bound(unbounded)==0u);
    check(!project_bound(unbounded) && !resolve_bound(0));
    for (auto n:{1u,17u,unbounded-1u}) check(project_bound(n)==n && resolve_bound(n)==n);
}
