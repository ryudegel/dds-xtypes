// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "RelatedKeyView.hpp"
#include "TypeView.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace dds::xtypes::detail {
// 제한된 T4 의미 lowering: 최상위 keyed struct의 Boolean/Int32 key만.
// 정적 생성기는 이 불변 layout을 생성 시점에 소비할 수 있다. CDR 및
// DynamicData에는 의존하지 않는다. 중첩/collection/union은 아직 거부한다.
class FixedScalarKeyLayout final {
public:
    struct Entry {
        StructureSlotLayout::MemberId id;
        StructureSlotLayout::SlotIndex slot;
        Kind kind;
    };
    explicit FixedScalarKeyLayout(TypeRef type,std::size_t max_slots=100000,std::size_t steps=1000000)
        : type_(std::move(type)) {
        // steps는 각 독립 순회 및 선택된 alias 해석 단계의 상한이다.
        // 실제 구조 슬롯 수와 결과 entry 수는 max_slots로 제한한다.
        const StructureSlotLayout slots(type_,max_slots,steps);
        const auto arena=type_.arena();
        const RelatedKeyView holder(arena,type_.node(),RelatedKeyKind::Holder,steps);
        if (!holder.original_has_key()) throw std::invalid_argument("root has no key");
        entries_.reserve(holder.struct_member_count());
        for (std::size_t i=0;i<holder.struct_member_count();++i) {
            if (!steps) throw std::length_error("key layout budget");
            --steps;
            const auto& m=holder.struct_member_at(i);
            if (m.optional || m.non_serialized) throw std::domain_error("unsupported key flags");
            const auto id=resolve_alias_node(m.type,[&](NodeId node)->const TypeSpec&{return arena->at(node);},steps);
            const auto kind=binding_kind(arena->at(id));
            if (kind!=Kind::Boolean && kind!=Kind::Int32) throw std::domain_error("unsupported key kind");
            const auto slot=slots.find_slot(StructureSlotLayout::MemberId{m.id});
            if (!slot) throw std::logic_error("key member missing from structure slots");
            entries_.push_back({{m.id},*slot,kind});
        }
        // §7.6.8: KeyHolder의 MemberId 순서. 선언/슬롯 순서와 분리한다.
        std::sort(entries_.begin(),entries_.end(),[](const Entry& a,const Entry& b){return a.id.value<b.id.value;});
    }
    const TypeRef& model_type() const & noexcept { return type_; }
    const TypeRef& model_type() const && = delete;
    bool matches(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    const std::vector<Entry>& entries() const & noexcept { return entries_; }
    const std::vector<Entry>& entries() const && = delete;
private:
    TypeRef type_;
    std::vector<Entry> entries_;
};
} // namespace dds::xtypes::detail
