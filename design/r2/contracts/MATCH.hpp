#pragma once
// R2 DESIGN ONLY: DDS consistency policy and pending revision check
#include "LOOK.hpp"
#include "COMP_EVIDENCE.hpp"
namespace dds::xtypes::design_r2 {
enum class AdvertisementState { Absent, Advertised, Invalid };
struct EndpointAdvertisement { std::uint64_t participant_incarnation, endpoint, revision; std::string type_name; AdvertisementState state; std::optional<TypeInformation> type_information; };
struct WriterRepresentation { std::uint16_t offered; };
struct ReaderRepresentation { std::vector<std::uint16_t> accepted; };
enum class TypeConsistencyKind { DisallowCoercion, AllowCoercion };
struct TypeConsistencyPolicy { AssignabilityPolicy assignability; TypeConsistencyKind kind; bool force_validation; std::uint64_t revision; };
struct ReaderEndpoint { EndpointAdvertisement type; ReaderRepresentation representation; TypeConsistencyPolicy policy; };
struct WriterEndpoint { EndpointAdvertisement type; WriterRepresentation representation; };
enum class MatchReason { Equivalent, Assignable, LegacyName, MissingEvidence, InvalidEvidence, InconsistentType, IncompatibleRepresentation, Stale };
struct PendingMatch { ReaderEndpoint reader; WriterEndpoint writer; std::uint64_t request; std::vector<TypeIdentifier> requested_roots; };
struct MatchDecision { Verdict type_verdict; MatchReason reason; bool representation_compatible; std::optional<std::uint16_t> selected_representation; std::optional<PendingMatch> pending; };
Status match(const ReaderEndpoint&, const WriterEndpoint&, std::uint64_t request, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
Status resolve_pending(const PendingMatch&, const ReaderEndpoint&, const WriterEndpoint&, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
}
