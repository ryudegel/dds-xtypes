#pragma once
// R2 DESIGN ONLY: Participant-scoped registration and pinning
#include "LOOK.hpp"
#include "TYPEID.hpp" // directly used verified evidence and mapping
#include "VIEW.hpp"
#include "TOBJ_PROJECT.hpp"
namespace dds::xtypes::design_r2 {
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistryLimits { std::size_t names, tokens, name_bytes, max_retained_bytes; };
struct RegistrationRequest { std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; std::optional<VerifiedOrdinaryMapping> paired; };
struct PairedRegistrationRequest { std::string name; TypeRef native; VerifiedOrdinaryMapping mapping; };
class TypeRegistry final {
public:
    // Inject the existing participant evidence store, never create a second hidden store.
    // Standalone uses a test participant seam; actual product integration is outside this completion scope.
    // Same participant/name/same support is idempotent only with verified correspondence; conflict rejects atomically.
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
private:
    TypeRegistry() noexcept;
    struct State; std::unique_ptr<State> state_;
};
}
