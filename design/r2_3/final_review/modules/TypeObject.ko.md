# TypeObject — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## TOBJ_DTO

Direct includes: COMMON

```cpp
// One decoded DTO authority: reuse existing production records (validated by TW, never native proof).
// This header must not include TypeArena, TypeRef, builder or CDR. Extract leaf dependencies only if needed.
using type_object_preview::EquivalenceHash;
using type_object_preview::CompleteHash;
using type_object_preview::MinimalHash;
using type_object_preview::CompleteComponentMemberId;
using type_object_preview::MinimalComponentMemberId;
using type_object_preview::StringIdentifier;
using type_object_preview::TypeIdentifier;
using type_object_preview::AppliedAnnotationParameter;
using type_object_preview::AppliedAnnotation;
using type_object_preview::AppliedAnnotationSeq;
using type_object_preview::AppliedVerbatimAnnotation;
using type_object_preview::AppliedBuiltinTypeAnnotations;
using type_object_preview::BuiltinNumericValue;
using type_object_preview::AppliedBuiltinMemberAnnotations;
using type_object_preview::CompleteTypeDetail;
using type_object_preview::CompleteAliasType;
using type_object_preview::MinimalAliasType;
using type_object_preview::CompleteStructMember;
using type_object_preview::MinimalStructMember;
using type_object_preview::CompleteStructType;
using type_object_preview::MinimalStructType;
using type_object_preview::CompleteUnionMember;
using type_object_preview::MinimalUnionMember;
using type_object_preview::CompleteUnionType;
using type_object_preview::MinimalUnionType;
using type_object_preview::CompleteAnnotationParameter;
using type_object_preview::MinimalAnnotationParameter;
using type_object_preview::CompleteAnnotationType;
using type_object_preview::MinimalAnnotationType;
using type_object_preview::CompleteSequenceType;
using type_object_preview::MinimalSequenceType;
using type_object_preview::CompleteArrayType;
using type_object_preview::MinimalArrayType;
using type_object_preview::CompleteMapType;
using type_object_preview::MinimalMapType;
using type_object_preview::CompleteEnumeratedLiteral;
using type_object_preview::MinimalEnumeratedLiteral;
using type_object_preview::CompleteEnumeratedType;
using type_object_preview::MinimalEnumeratedType;
using type_object_preview::CompleteBitflag;
using type_object_preview::MinimalBitflag;
using type_object_preview::CompleteBitmaskType;
using type_object_preview::MinimalBitmaskType;
using type_object_preview::CompleteBitfield;
using type_object_preview::MinimalBitfield;
using type_object_preview::CompleteBitsetType;
using type_object_preview::MinimalBitsetType;
using type_object_preview::CompleteTypeObject;
using type_object_preview::MinimalTypeObject;
using detail::NameHash;
// Existing Kind/value_kind is a tag, not proof; validate exact discriminator and edition before use.
// PlainCollection.children is element/value first, then map key; bounds and count validated.
using TypeObject = std::variant<MinimalTypeObject,CompleteTypeObject>;
// Exactly one catalog record per domain/id, with owned canonical bytes when supplied.
// Source witnesses remain non-wire fields in the reused DTOs; never hash witness metadata.
struct ObjectRecord { TypeIdentifier id; TypeObject object; Bytes canonical; };
struct ObjectGraph { std::vector<ObjectRecord> records; std::vector<TypeIdentifier> roots; };
struct TypeIdentifierWithSize { TypeIdentifier id; std::uint32_t serialized_size; };
struct TypeIdentifierWithDependencies { TypeIdentifierWithSize root; std::int32_t dependent_count; std::vector<TypeIdentifierWithSize> dependencies; };
struct TypeInformation { TypeIdentifierWithDependencies minimal, complete; };
// Captured references are untrusted parsed data until TYPEID validates them
// against the canonical writer traversal. Plain IDs without TypeObjects are not records.
struct OrdinaryReferenceEdge { std::uint32_t from_record, to_record; };
struct ParsedTypeObjectSet { ObjectGraph graph; std::vector<std::vector<std::uint32_t>> scc_groups; std::vector<OrdinaryReferenceEdge> ordinary_edges; };
enum class EquivalenceSelection { Minimal, Complete, Both };
enum class MinimalMemberOrder { RequireAgreement, DeclarationIndex, MemberId };
enum class MinimalMemberFlags { RequireAgreement, NumericMask, NamedBits };
enum class TypeObjectIdlEdition { RequireAgreement, PdfAnnexB13, MachineIdl20190301 };
enum class SccSingletonPolicy { RejectAmbiguousSelfCycle, ExplicitSelfCycleComponent };
struct CanonicalIdentityProfile {
    MinimalMemberOrder member_order;
    MinimalMemberFlags member_flags;
    TypeObjectIdlEdition idl_edition;
    SccSingletonPolicy singleton;
};
struct IdentityPolicy { CanonicalIdentityProfile profile; bool require_source_order_proof; };
struct IdentifierMapping { TypeIdentifier complete, minimal; };
// Source witnesses are not wire fields and must not affect canonical byte serialization.
struct IdentityName { std::uint32_t record; std::string canonical_name; };
struct IdentityPlan { std::vector<std::vector<std::uint32_t>> groups; std::vector<IdentityName> source_names; EquivalenceSelection selection; };
```

~~~mermaid
classDiagram
namespace TOBJ_DTO {
 class TOBJ_DTO_ObjectRecord
 class TOBJ_DTO_ObjectGraph
 class TOBJ_DTO_TypeIdentifierWithSize
 class TOBJ_DTO_TypeIdentifierWithDependencies
 class TOBJ_DTO_TypeInformation
 class TOBJ_DTO_OrdinaryReferenceEdge
 class TOBJ_DTO_ParsedTypeObjectSet
 class TOBJ_DTO_EquivalenceSelection
 class TOBJ_DTO_MinimalMemberOrder
 class TOBJ_DTO_MinimalMemberFlags
 class TOBJ_DTO_TypeObjectIdlEdition
 class TOBJ_DTO_SccSingletonPolicy
 class TOBJ_DTO_CanonicalIdentityProfile
 class TOBJ_DTO_IdentityPolicy
 class TOBJ_DTO_IdentifierMapping
 class TOBJ_DTO_IdentityName
 class TOBJ_DTO_IdentityPlan
}
~~~

## TOBJ_PROJECT

Direct includes: TOBJ_DTO, VIEW

```cpp
Status project_objects(const TypeRef&, EquivalenceSelection, const IdentityPolicy&, OperationBudget&, ObjectGraph&) noexcept;
Status plan_identity(const ObjectGraph&, EquivalenceSelection, OperationBudget&, IdentityPlan&) noexcept;
```

~~~mermaid
classDiagram
namespace TOBJ_PROJECT {

}
~~~

## TW

Direct includes: TOBJ_DTO, CDR, COMMON

```cpp
// Reuse existing CompleteXcdr2Wire/MinimalXcdr2Wire identifier codecs; exact vs prefix explicit.
// Every recursive kind, flags, extent and field value is edition-admitted before canonical encode/verify.
// All decode, canonical re-encode and graph work debit the SAME OperationBudget; no fresh phase budget.
// Public preview entry points keep their signatures; internal bounded helpers adapt to shared accounting.
Status encode_identifier(const TypeIdentifier&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_identifier_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeIdentifier&) noexcept;
Status decode_identifier_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeIdentifier&, std::size_t& consumed) noexcept;
Status encode_object(const TypeObject&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status encode_object_seq(const std::vector<TypeObject>&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_object_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&) noexcept;
Status decode_object_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&, std::size_t& consumed) noexcept;
Status decode_object_seq_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&) noexcept;
Status decode_object_seq_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&, std::size_t& consumed) noexcept;
// TypeInformation is a wire DTO here, never verified identity or registry admission.
// Enable only profiles with independently established canonical size/framing rules.
Status encode_information(const TypeInformation&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_information_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeInformation&) noexcept;
// Unlike the other prefix forms, TypeInformation requires a caller-supplied transport extent.
// Validate extent within ByteView; exact decode that slice; consumed changes only on success.
Status decode_information_prefix(ByteView, std::size_t transport_extent, TypeObjectIdlEdition, OperationBudget&, TypeInformation&, std::size_t& consumed) noexcept;
```

~~~mermaid
classDiagram
namespace TW {

}
~~~

## TYPEID

Direct includes: TW, TOBJ_DTO

```cpp
enum class OrderingEvidence { NotRequired, VerifiedSourceNames, Unproven };
struct EvidenceScope { EquivalenceSelection selection; OrderingEvidence ordering; CanonicalIdentityProfile profile; };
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
    // Non-owning pointer, null for empty handle, valid only while this evidence is retained.
    const ObjectGraph* graph() const & noexcept;
    const ObjectGraph* graph() const && = delete;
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
// No single-domain evidence overload for paired advertisement.
Status project_minimal(const ObjectGraph& complete, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&, std::vector<IdentifierMapping>&) noexcept;
Status verify_complete_minimal_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, bool&) noexcept;
Status find_verified_minimal(const VerifiedTypeEvidence&, const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) noexcept;
Status compare_minimal_identity(const VerifiedTypeEvidence&, const TypeIdentifier&, const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, bool&) noexcept;
```

~~~mermaid
classDiagram
namespace TYPEID {
 class TYPEID_OrderingEvidence
 class TYPEID_EvidenceScope
 class TYPEID_OrdinaryRecordExtent
 class TYPEID_SccExtentEvidence
 class TYPEID_VerifiedTypeEvidence
 class TYPEID_State
 class TYPEID_VerifiedOrdinaryMapping
 class TYPEID_TypeInformationRequest
}
~~~

## TOBJ_IMPORT

Direct includes: TOBJ_DTO, TYPEID, BLD_CORE

```cpp
Status import_complete(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) noexcept;
```

~~~mermaid
classDiagram
namespace TOBJ_IMPORT {

}
~~~

