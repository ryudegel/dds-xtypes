#pragma once
// R2 DESIGN ONLY: Minimal static support; registration adapter separate
#include "STAT.hpp"
namespace dds::xtypes::design_r2 {
template<class T> struct StaticTypeSupport {
    static std::string_view type_name() noexcept;
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status serialize(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status deserialize(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
};
}
