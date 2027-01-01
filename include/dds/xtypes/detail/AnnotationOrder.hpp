// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "OperationBudget.hpp"
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>

namespace dds::xtypes::detail {
// Native occurrence provenance, not a TypeObject field or standard API.
// An absent ordinal means source chronology was not retained.
using AnnotationOrder = std::optional<std::size_t>;
class AnnotationOrderCounter final {
public:
    void observe(AnnotationOrder order) {
        constexpr auto maximum=(std::numeric_limits<std::size_t>::max)();
        if (count_==maximum || (order && *order==maximum))
            throw std::length_error("annotation order overflow");
        ++count_;
        if (order && *order>=next_) next_=*order+1;
    }
    std::size_t next() const {
        const auto result=next_<count_?count_:next_;
        if (result==(std::numeric_limits<std::size_t>::max)())
            throw std::length_error("annotation order exhausted");
        return result;
    }
private:
    std::size_t count_=0,next_=0;
};
// Each category is append-only at a declaration site. Unknown historical
// occurrences are allowed only before the first known ordinal.
inline void validate_annotation_order_append(AnnotationOrder previous,AnnotationOrder next) {
    if (next && *next==(std::numeric_limits<std::size_t>::max)())
        throw std::length_error("annotation order exhausted");
    if (previous && (!next || *next<=*previous))
        throw std::invalid_argument("annotation order must increase");
}
// Inputs are individually validated by their owning stores. Cross-category
// collisions are rejected once at immutable metadata composition, not after
// exposing a malformed snapshot. Share the caller's work budget.
template<class CustomOrder,class BuiltinOrder>
void validate_annotation_order_disjoint(std::size_t custom_count,std::size_t builtin_count,
        CustomOrder custom_order,BuiltinOrder builtin_order,std::size_t& steps) {
    std::size_t c=0,b=0;
    while (c<custom_count && b<builtin_count) {
        debit_validation_steps(steps,1,"annotation order consistency work budget");
        const auto co=custom_order(c),bo=builtin_order(b);
        if (!co) ++c;
        else if (!bo) ++b;
        else if (*co==*bo) throw std::invalid_argument("duplicate annotation order");
        else if (*co<*bo) ++c;
        else ++b;
    }
}
struct AnnotationOrderIndex {
    bool builtin;
    std::size_t index;
    AnnotationOrder order;
};
// Both lists retain their own order. Unknown legacy occurrences form a
// prefix; custom-before-builtin is only a deterministic fallback for that
// prefix, not a claim about historical application order. New ordinals
// are shared across the two categories. No allocation or value copying.
template<class CustomOrder,class BuiltinOrder>
std::optional<AnnotationOrderIndex> select_annotation_occurrence(
        std::size_t custom_count,std::size_t builtin_count,std::size_t index,
        CustomOrder custom_order,BuiltinOrder builtin_order,std::size_t steps=1000000) {
    if (index>=custom_count && index-custom_count>=builtin_count) return {};
    if (!custom_count) return AnnotationOrderIndex{true,index,builtin_order(index)};
    if (!builtin_count) return AnnotationOrderIndex{false,index,custom_order(index)};
    std::size_t c=0,b=0;
    bool previous_known=false;
    std::size_t previous=0;
    for (;;) {
        if (!steps) throw std::length_error("annotation order work budget");
        --steps;
        const auto co=c<custom_count?custom_order(c):AnnotationOrder{};
        const auto bo=b<builtin_count?builtin_order(b):AnnotationOrder{};
        if (c<custom_count && b<builtin_count && co && bo && *co==*bo)
            throw std::logic_error("duplicate annotation order");
        const bool use_builtin=c==custom_count || (b<builtin_count && co && (!bo || *bo<*co));
        const bool known=use_builtin?bo.has_value():co.has_value();
        const auto order=use_builtin?bo.value_or(0):co.value_or(0);
        if (previous_known && (!known || order<=previous))
            throw std::logic_error("invalid annotation order");
        if (known) {previous_known=true;previous=order;}
        if (!index) {
            AnnotationOrderIndex result{use_builtin,use_builtin?b:c,{}};
            if (known) result.order.emplace(order);
            return result;
        }
        --index;
        if (use_builtin) ++b;else ++c;
    }
}
} // namespace dds::xtypes::detail
