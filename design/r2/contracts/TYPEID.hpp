#pragma once
// R2 DESIGN ONLY: Verify identity and closure; mint immutable evidence only
#include "TW.hpp"
#include "TOBJ_DTO.hpp"
namespace dds::xtypes::design_r2 {
enum class OrderingEvidence { NotRequired, VerifiedSourceNames, Unproven };
struct EvidenceScope { EquivalenceSelection selection; OrderingEvidence ordering; std::uint32_t canonical_profile; };
struct IdentityPolicy { std::uint32_t canonical_profile; bool require_source_order_proof; };
// Only verify_closure may mint a nonempty handle. Incomplete input is never evidence.
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept = default;
    explicit operator bool() const noexcept;
    EvidenceScope scope() const noexcept;
    Status contains_root(const TypeIdentifier&, bool&) const noexcept;
    const ObjectGraph& graph() const &;
    const ObjectGraph& graph() const && = delete;
private:
    struct State; std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
};
Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
Status finalize_identity(const ObjectGraph&, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&) noexcept;
Status describe_information(const VerifiedTypeEvidence&, OperationBudget&, TypeInformation&) noexcept;
Status compare_minimal_identity(const VerifiedTypeEvidence&, const TypeIdentifier&, const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, bool&) noexcept;
}
