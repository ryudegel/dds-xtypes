#pragma once
// R2 DESIGN ONLY: Shared maximum size and key-hash branch decision; no DAT or PSM
#include "IR.hpp"
#include "CDR.hpp"
namespace dds::xtypes::design_r2 {
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
Status decide_key_hash(const KeyProjection&, OperationBudget&, KeySizeDecision&) noexcept;
// Exact maximum and threshold proof are separate. Overflow is not Unbounded.
class SizeProof final {
public:
    SizeProof() noexcept = default;
    explicit operator bool() const noexcept;
    SerializationIR ir() const noexcept;
    ValidatedProfile profile() const noexcept;
    SizeBound maximum() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeBound maximum; };
    std::shared_ptr<const State> state_;
    friend Status prove_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeProof&) noexcept;
};
Status prove_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeProof&) noexcept;
}
