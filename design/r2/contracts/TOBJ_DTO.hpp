#pragma once
// R2 DESIGN ONLY: Annex B decoded records; extract existing DTO declarations from importer
#include "COMMON.hpp"
#include <dds/xtypes/detail/TypeObjectDto.hpp>
namespace dds::xtypes::design_r2 {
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
}
