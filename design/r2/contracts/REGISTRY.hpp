#pragma once
// R2 DESIGN ONLY: Participant-scoped registration and pinning
#include "LOOK.hpp"
#include "TYPEID.hpp" // directly used verified evidence and mapping
#include "VIEW.hpp"
#include "TOBJ_PROJECT.hpp"
#include "SUP_COMMON.hpp" // local execution ownership, not public PSM
namespace dds::xtypes::design_r2 {
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistryLimits { std::size_t names, tokens, name_bytes, max_retained_bytes; };
class ParticipantRegistration;
struct RegistrationRequest { std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; std::optional<VerifiedOrdinaryMapping> paired; }; // metadata snapshot, not execution authority
struct PairedRegistrationRequest { std::string name; TypeRef native; VerifiedOrdinaryMapping mapping; };
// Internal registration request constructed only by trusted composition after typed/native correspondence.
struct SupportRegistrationRequest { PairedRegistrationRequest metadata; std::shared_ptr<const TypeSupport> execution; };
class EndpointSupportLease final {
public:
    EndpointSupportLease() noexcept = default;
    EndpointSupportLease(EndpointSupportLease&&) noexcept;
    EndpointSupportLease& operator=(EndpointSupportLease&&) noexcept;
    ~EndpointSupportLease() noexcept;
    explicit operator bool() const noexcept;
    std::shared_ptr<const TypeSupport> execution() const noexcept;
private:
    friend class TypeRegistry;
    LookupAdvertisementLease evidence_;
    std::shared_ptr<const TypeSupport> execution_;
};
class TypeRegistry final {
public:
    // Inject the existing participant evidence store, never create a second hidden store.
    // Standalone uses a test participant seam; actual product integration is outside this completion scope.
    // Metadata-only registration never grants execution. It conflicts with an execution-bound name.
    // Same participant/name/same binding identity and verified correspondence is idempotent; conflict rejects atomically.
    static Status create(std::uint64_t participant, std::uint64_t generation, CanonicalIdentityProfile, RegistryLimits, std::shared_ptr<TypeLookupStore>, OperationBudget&, std::shared_ptr<TypeRegistry>&) noexcept;
    TypeRegistry(const TypeRegistry&) = delete;
    TypeRegistry& operator=(const TypeRegistry&) = delete;
    ~TypeRegistry() noexcept;
    // Verify native projection against expected root and evidence internally; caller cannot assert proof.
    Status register_type(std::string_view, const TypeRef&, const TypeIdentifier& root, const VerifiedTypeEvidence&, OperationBudget&, RegistrationToken&) noexcept;
    Status register_batch(const std::vector<RegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    // Both domains and their dependencies pinned before name publication.
    Status register_paired_batch(const std::vector<PairedRegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status unregister_batch(const std::vector<RegistrationToken>&, OperationBudget&) noexcept;
    Status find(std::string_view, OperationBudget&, RegistrationRecord&) const noexcept;
    Status find_names(const TypeIdentifier&, OperationBudget&, std::vector<std::string>&) const noexcept;
    // An endpoint obtains a distinct advertisement pin before use; unregistering a name does not revoke it.
    Status pin_endpoint(RegistrationToken, OperationBudget&, LookupAdvertisementLease&) noexcept;
    // Paired advertisement requires verified mapping and a pin for BOTH root closures.
    Status pin_paired_endpoint(RegistrationToken, const VerifiedOrdinaryMapping&, OperationBudget&, LookupAdvertisementLease&) noexcept;
    // Endpoint execution plus both verified root closures; independent of name lifetime.
    Status pin_support_endpoint(RegistrationToken, OperationBudget&, EndpointSupportLease&) noexcept;
private:
    friend class ParticipantRegistration;
    // Only trusted composition may submit an immutable execution copy and its verified metadata.
    // Retain binding identity and execution in the existing name record; no second registry.
    Status register_support_batch(const std::vector<SupportRegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    TypeRegistry() noexcept;
    struct State; std::unique_ptr<State> state_;
};
}
