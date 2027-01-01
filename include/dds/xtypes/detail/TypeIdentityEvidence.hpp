// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeObjectDto.hpp"
#include "OperationBudget.hpp"
#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

namespace dds::xtypes::type_object_preview { class ClosedSccPairEvidence; }
namespace dds::xtypes::detail {

// R2 TYPEID candidate. The decoded record variants remain the existing
// Annex B DTOs. No native model or CDR dependency in this evidence contract.
using type_object_preview::TypeIdentifier;
using TypeObject=std::variant<type_object_preview::MinimalTypeObject,type_object_preview::CompleteTypeObject>;
// TypeLookupDto already owns ObjectRecord for lookup reply bodies. Keep
// the identity-graph record distinct, rather than redefining that DTO.
struct TypeObjectRecord {TypeIdentifier id;TypeObject object;std::vector<std::uint8_t> canonical;};
struct ObjectGraph {std::vector<TypeObjectRecord> records;std::vector<TypeIdentifier> roots;};
struct OrdinaryReferenceEdge {std::uint32_t from_record,to_record;};
struct ParsedTypeObjectSet {
    ObjectGraph graph;
    std::vector<std::vector<std::uint32_t>> scc_groups;
    std::vector<OrdinaryReferenceEdge> ordinary_edges;
};
enum class EquivalenceSelection {Minimal,Complete,Both};
enum class MinimalMemberOrder {RequireAgreement,DeclarationIndex,ByMemberId};
enum class MinimalMemberFlags {RequireAgreement,NumericMask,NamedBits};
enum class TypeObjectIdlEdition {RequireAgreement,PdfAnnexB13,MachineIdl20190301};
enum class SccSingletonPolicy {RejectAmbiguousSelfCycle,ExplicitSelfCycleComponent};
struct CanonicalIdentityProfile {
    MinimalMemberOrder member_order=MinimalMemberOrder::RequireAgreement;
    MinimalMemberFlags member_flags=MinimalMemberFlags::RequireAgreement;
    TypeObjectIdlEdition idl_edition=TypeObjectIdlEdition::RequireAgreement;
    SccSingletonPolicy singleton=SccSingletonPolicy::RejectAmbiguousSelfCycle;
};
struct IdentityPolicy {CanonicalIdentityProfile profile;bool require_source_order_proof=true;};
enum class OrderingEvidence {NotRequired,VerifiedSourceNames,Unproven};
struct EvidenceScope {
    EquivalenceSelection selection=EquivalenceSelection::Complete;
    OrderingEvidence ordering=OrderingEvidence::Unproven;
    CanonicalIdentityProfile profile;
};
struct OrdinaryRecordExtent {std::uint32_t record;std::size_t canonical_body_size;};
struct SccExtentEvidence {
    TypeIdentifier group;
    std::vector<OrdinaryRecordExtent> resolved_members;
    std::size_t zero_hash_sequence_size=0,resolved_sequence_size=0;
};

// verify_closure admits ordinary graphs. Paired closed groups can also
// be imported from ClosedSccPairEvidence after both sequences were received.
// one or more distinct ordinary roots in one equivalence domain, exact union of reachable
// records and canonical received bodies, explicit PDF Annex B 1.3 profile.
// ordinary_closure returns only records reachable from its selected root.
// Paired SCC evidence is issued by the component verifier.
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept=default;
    explicit operator bool() const noexcept {return bool(state_);}
    EvidenceScope scope() const noexcept;
    Status contains_root(const TypeIdentifier&,bool&) const noexcept;
    const ObjectGraph* graph() const & noexcept {return state_?&state_->graph:nullptr;}
    const ObjectGraph* graph() const && = delete;
    Status ordinary_closure(const TypeIdentifier&,OperationBudget&,
        std::vector<OrdinaryRecordExtent>&,std::vector<OrdinaryReferenceEdge>&) const noexcept;
    Status scc_extents(const TypeIdentifier&,OperationBudget&,SccExtentEvidence&) const noexcept;
private:
    static Status verify_minimal(const ParsedTypeObjectSet&,const IdentityPolicy&,
        OperationBudget&,VerifiedTypeEvidence&) noexcept;
    friend class type_object_preview::ClosedSccPairEvidence;
    struct State {
        ObjectGraph graph;
        EvidenceScope scope;
        std::vector<OrdinaryReferenceEdge> edges;
        std::vector<OrdinaryRecordExtent> extents;
        std::vector<SccExtentEvidence> components;
    };
    std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&,const IdentityPolicy&,
        OperationBudget&,VerifiedTypeEvidence&) noexcept;
};
Status verify_closure(const ParsedTypeObjectSet&,const IdentityPolicy&,
                      OperationBudget&,VerifiedTypeEvidence&) noexcept;
// Homogeneous Complete or Minimal graph with planned IDs and ordinary edges. Only canonical bodies
// are filled. Failed verification restores the original graph and evidence.
Status finalize_identity(ParsedTypeObjectSet&,const IdentityPolicy&,std::size_t record_bytes,
                         std::size_t record_steps,OperationBudget&,VerifiedTypeEvidence&) noexcept;

// Role tags prevent accidental direction reversal. These are call-local views.
template<bool Target> struct EvidenceRole final {
    const VerifiedTypeEvidence& evidence;
    const TypeIdentifier& root;
    explicit EvidenceRole(const VerifiedTypeEvidence& value,const TypeIdentifier& id) noexcept
        :evidence(value),root(id){}
    EvidenceRole(const VerifiedTypeEvidence&&,const TypeIdentifier&)=delete;
    EvidenceRole(const VerifiedTypeEvidence&,const TypeIdentifier&&)=delete;
    Status require_root() const noexcept {
        bool found=false;
        const auto st=evidence.contains_root(root,found);
        return st!=Status::Ok?st:(found?Status::Ok:Status::NotFound);
    }
};
using TargetEvidence=EvidenceRole<true>;
using SourceEvidence=EvidenceRole<false>;
} // namespace dds::xtypes::detail
