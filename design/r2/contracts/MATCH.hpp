#pragma once
// R2 DESIGN ONLY: DDS consistency policy and pending revision check
#include "LOOK.hpp"
#include "COMP_EVIDENCE.hpp"
namespace dds::xtypes::design_r2 {
struct EndpointTypeInfo { std::uint64_t endpoint, revision; TypeIdentifier id; std::uint32_t representations; };
struct TypeConsistencyPolicy { AssignabilityPolicy assignability; bool allow_coercion, force_validation; };
struct PendingMatch { EndpointTypeInfo reader, writer; std::uint64_t request; };
struct MatchDecision { Verdict verdict; std::optional<Encoding> encoding; std::optional<PendingMatch> pending; };
Status match(const EndpointTypeInfo&, const EndpointTypeInfo&, const TypeConsistencyPolicy&, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
Status resolve_pending(const PendingMatch&, const EndpointTypeInfo&, const EndpointTypeInfo&, const VerifiedTypeEvidence&, const TypeConsistencyPolicy&, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
}
