#pragma once
// R2 DESIGN ONLY: Verify identity and closure; mint immutable evidence only
#include "TW.hpp"
#include "TOBJ_DTO.hpp"
namespace dds::xtypes::design_r2 {
enum class OrderingEvidence { NotRequired, VerifiedSourceNames, Unproven };
struct EvidenceScope { EquivalenceSelection selection; OrderingEvidence ordering; CanonicalIdentityProfile profile; };
struct IdentityPolicy { CanonicalIdentityProfile profile; bool require_source_order_proof; };
struct OrdinaryRecordExtent { std::uint32_t record; std::size_t canonical_body_size; };
// Internal measured sizes only, not a wire TypeIdentifierWithSize policy decision.
// Record indices belong to the immutable evidence graph. Group id has scc_index=0.
struct SccExtentEvidence {
    TypeIdentifier group;
    std::vector<OrdinaryRecordExtent> resolved_members; // ordered by scc_index 1..N
    std::size_t zero_hash_sequence_size;
    std::size_t resolved_sequence_size;
};
// Only verify_closure may mint a nonempty handle. Incomplete input is never evidence.
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept = default;
    explicit operator bool() const noexcept;
    EvidenceScope scope() const noexcept;
    Status contains_root(const TypeIdentifier&, bool&) const noexcept;
    const ObjectGraph& graph() const &;
    const ObjectGraph& graph() const && = delete;
    // Root-scoped ordinary graph; no SCC size inference, no copied DTO catalog.
    Status ordinary_closure(const TypeIdentifier&, OperationBudget&, std::vector<OrdinaryRecordExtent>&, std::vector<OrdinaryReferenceEdge>&) const noexcept;
    // Whole verified group only; no selection of arbitrary member as the topic root.
    // Until the group measurement proof exists, return Unsupported/InsufficientInformation.
    Status scc_extents(const TypeIdentifier& group, OperationBudget&, SccExtentEvidence&) const noexcept;
private:
    struct State { ObjectGraph graph; EvidenceScope scope; std::vector<IdentifierMapping> verified_mappings; std::vector<std::vector<std::uint32_t>> scc_groups; std::vector<OrdinaryReferenceEdge> verified_ordinary_edges; std::vector<OrdinaryRecordExtent> ordinary_extents; std::vector<SccExtentEvidence> scc_extent_evidence; };
    std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
};
Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
Status finalize_identity(const ObjectGraph&, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&) noexcept;
// One positive proof owns/pins existing evidence; no second type model or byte cache.
class VerifiedOrdinaryMapping final {
public:
    VerifiedOrdinaryMapping() noexcept = default;
    explicit operator bool() const noexcept;
    Status roots(IdentifierMapping&) const noexcept; // legacy design seam
    Status roots(OperationBudget&, IdentifierMapping&) const noexcept;
    Status evidence(VerifiedTypeEvidence& complete, VerifiedTypeEvidence& minimal) const noexcept; // immutable shared handles, not new evidence
    Status find_minimal(const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) const noexcept;
private:
    struct State { VerifiedTypeEvidence complete, minimal; IdentifierMapping roots; std::vector<IdentifierMapping> mappings; };
    std::shared_ptr<const State> state_;
    friend Status verify_ordinary_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, VerifiedOrdinaryMapping&) noexcept;
};
Status verify_ordinary_mapping(const VerifiedTypeEvidence& complete, const VerifiedTypeEvidence& minimal, const IdentifierMapping& roots, OperationBudget&, VerifiedOrdinaryMapping&) noexcept;
struct TypeInformationRequest { TypeIdentifier minimal_root, complete_root; std::size_t max_advertised_dependencies; };
// Paired outgoing ordinary advertisement requires a scoped positive mapping.
Status describe_information(const VerifiedOrdinaryMapping&, const TypeInformationRequest&, OperationBudget&, TypeInformation&) noexcept;
Status describe_information(const VerifiedTypeEvidence&, const TypeInformationRequest&, OperationBudget&, TypeInformation&) noexcept;
Status project_minimal(const ObjectGraph& complete, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&, std::vector<IdentifierMapping>&) noexcept;
Status verify_complete_minimal_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, bool&) noexcept;
Status find_verified_minimal(const VerifiedTypeEvidence&, const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) noexcept;
Status compare_minimal_identity(const VerifiedTypeEvidence&, const TypeIdentifier&, const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, bool&) noexcept;
}
