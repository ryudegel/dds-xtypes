#pragma once
// R2 DESIGN ONLY: Participant-scoped registration and pinning
#include "LOOK.hpp"
#include "VIEW.hpp"
#include "TOBJ_PROJECT.hpp"
namespace dds::xtypes::design_r2 {
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistrationRequest { std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
class TypeRegistry final {
public:
    explicit TypeRegistry(std::uint64_t participant, CanonicalIdentityProfile);
    ~TypeRegistry() noexcept;
    // Verify native projection against expected root and evidence internally; caller cannot assert proof.
    Status register_type(std::string_view, const TypeRef&, const TypeIdentifier& root, const VerifiedTypeEvidence&, OperationBudget&, RegistrationToken&) noexcept;
    Status register_batch(const std::vector<RegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status unregister_batch(const std::vector<RegistrationToken>&, OperationBudget&) noexcept;
    Status find(std::string_view, OperationBudget&, RegistrationRecord&) const noexcept;
    Status find_names(const TypeIdentifier&, OperationBudget&, std::vector<std::string>&) const noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
}
