#pragma once
// R2 DESIGN ONLY: Optional verified Complete receive and dual PSM extension composition
#include "API_INTEROP.hpp"
#include "TOBJ_IMPORT.hpp"
#include "TW.hpp"
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
class VerifiedCompleteType final {
public:
    VerifiedCompleteType() noexcept = default;
    static Status receive(const ParsedTypeObjectSet&, const TypeIdentifier&, const IdentityPolicy&, OperationBudget&, VerifiedCompleteType&) noexcept;
    TypeRef model_type() const noexcept;
    explicit operator bool() const noexcept;
private:
    struct State { TypeRef native; VerifiedTypeEvidence evidence; TypeIdentifier root; };
    std::shared_ptr<const State> state_;
};
// Existing dual PSM projection extension is implemented by API_INTEROP, using model_type().
// Receive validates requested Complete root/scope and semantic import before publication.
// Neither PSM nor this extension authenticates peer identity or missing source witnesses.
}
