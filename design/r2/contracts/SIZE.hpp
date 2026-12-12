#pragma once
// R2 DESIGN ONLY: Shared maximum size and key-hash branch decision; no DAT or PSM
#include "IR.hpp"
#include "CDR.hpp"
namespace dds::xtypes::design_r2 {
enum class KeyHashMode { Inline16, Md5 };
struct KeySizeDecision { SizeBound maximum; KeyHashMode mode; };
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
Status decide_key_hash(const KeyProjection&, OperationBudget&, KeySizeDecision&) noexcept;
}
