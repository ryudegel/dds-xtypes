#pragma once
// R2 DESIGN ONLY: Shared maximum size and key-hash branch decision; no DAT or PSM
#include "IR.hpp"
#include "CDR.hpp"
namespace dds::xtypes::design_r2 {
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
// Both operations use bare canonical XCDR2 BE projection, not writer representation.
// Legal threshold witness may establish MD5 without an exact maximum; no guessed bound.
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
// Decision is descriptive; executable key bindings retain the exact immutable projection and proof together.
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
