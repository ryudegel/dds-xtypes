#pragma once
// R2 DESIGN ONLY: Annex B decoded records; extract existing DTO declarations from importer
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
// Decoded wire records. Discriminator octets are validated, never cast to native Kind here.
using EquivalenceHash = std::array<std::uint8_t,14>;
using NameHash = std::array<std::uint8_t,4>;
struct PrimitiveIdentifier { std::uint8_t kind; };
struct StringIdentifier { std::uint8_t discriminator; std::uint32_t bound; };
struct CompleteHash { EquivalenceHash bytes; };
struct MinimalHash { EquivalenceHash bytes; };
struct CompleteComponentMemberId { CompleteHash component; std::int32_t length, index; };
struct MinimalComponentMemberId { MinimalHash component; std::int32_t length, index; };
struct TypeIdentifier {
    struct PlainCollection {
        std::uint8_t discriminator, equivalence_kind;
        std::uint16_t element_flags, key_flags;
        std::vector<std::uint32_t> bounds;
        std::vector<TypeIdentifier> children;
    };
    std::variant<std::monostate,PrimitiveIdentifier,StringIdentifier,PlainCollection,CompleteHash,MinimalHash,CompleteComponentMemberId,MinimalComponentMemberId> value;
};
struct AnnotationFloat32 { std::array<std::uint8_t,4> bits; };
struct AnnotationFloat64 { std::array<std::uint8_t,8> bits; };
using AnnotationPayload = std::variant<bool,std::int64_t,std::uint64_t,AnnotationFloat32,AnnotationFloat64,Binary128,char,char16_t,std::string,std::u16string>;
struct AnnotationParameterValue { std::uint8_t kind; AnnotationPayload value; };
struct AppliedAnnotationParameter { NameHash paramname_hash; AnnotationParameterValue value; };
struct AppliedAnnotation { TypeIdentifier annotation_typeid; std::optional<std::vector<AppliedAnnotationParameter>> param_seq; };
using AppliedAnnotationSeq = std::vector<AppliedAnnotation>;
struct AppliedVerbatimAnnotation { std::string placement, language, text; };
struct AppliedBuiltinTypeAnnotations { std::optional<AppliedVerbatimAnnotation> verbatim; };
struct AppliedBuiltinMemberAnnotations { std::optional<std::string> unit, hash_id; std::optional<AnnotationParameterValue> min, max; };
struct CompleteTypeDetail { std::optional<AppliedBuiltinTypeAnnotations> ann_builtin; std::optional<AppliedAnnotationSeq> ann_custom; std::string type_name; };
struct CompleteMemberDetail { std::string name; std::optional<AppliedBuiltinMemberAnnotations> ann_builtin; std::optional<AppliedAnnotationSeq> ann_custom; };
struct CompleteElementDetail { std::optional<AppliedBuiltinMemberAnnotations> ann_builtin; std::optional<AppliedAnnotationSeq> ann_custom; };
struct CompleteCollectionElement { std::uint16_t flags; TypeIdentifier type; CompleteElementDetail detail; };
struct MinimalCollectionElement { std::uint16_t flags; TypeIdentifier type; };
struct CompleteAliasType { std::uint16_t flags, related_flags; CompleteTypeDetail detail; TypeIdentifier related_type; CompleteElementDetail body; };
struct MinimalAliasType { std::uint16_t flags, related_flags; TypeIdentifier related_type; };
struct CompleteStructMember { MemberId id; std::uint16_t flags; TypeIdentifier type; CompleteMemberDetail detail; };
struct MinimalStructMember { MemberId id; std::uint16_t flags; TypeIdentifier type; NameHash name_hash; };
struct CompleteStructType { std::uint16_t flags; TypeIdentifier base; CompleteTypeDetail detail; std::vector<CompleteStructMember> members; };
struct MinimalStructType { std::uint16_t flags; TypeIdentifier base; std::vector<MinimalStructMember> members; };
struct CompleteUnionMember { MemberId id; std::uint16_t flags; TypeIdentifier type; std::vector<std::int32_t> labels; CompleteMemberDetail detail; };
struct MinimalUnionMember { MemberId id; std::uint16_t flags; TypeIdentifier type; std::vector<std::int32_t> labels; NameHash name_hash; };
struct CompleteUnionType { std::uint16_t flags, discriminator_flags; CompleteTypeDetail detail; TypeIdentifier discriminator; std::optional<AppliedBuiltinTypeAnnotations> discriminator_builtin; std::optional<AppliedAnnotationSeq> discriminator_custom; std::vector<CompleteUnionMember> members; };
struct MinimalUnionType { std::uint16_t flags, discriminator_flags; TypeIdentifier discriminator; std::vector<MinimalUnionMember> members; };
struct CompleteAnnotationParameter { std::uint16_t flags; TypeIdentifier type; std::string name; AnnotationParameterValue default_value; };
struct MinimalAnnotationParameter { std::uint16_t flags; TypeIdentifier type; NameHash name_hash; AnnotationParameterValue default_value; };
struct CompleteAnnotationType { std::uint16_t flags; std::string annotation_name; std::vector<CompleteAnnotationParameter> parameters; };
struct MinimalAnnotationType { std::uint16_t flags; std::vector<MinimalAnnotationParameter> parameters; };
struct CompleteSequenceType { std::uint16_t flags; std::uint32_t bound; std::optional<CompleteTypeDetail> detail; CompleteCollectionElement element; };
struct MinimalSequenceType { std::uint16_t flags; std::uint32_t bound; MinimalCollectionElement element; };
struct CompleteArrayType { std::uint16_t flags; std::vector<std::uint32_t> dimensions; CompleteTypeDetail detail; CompleteCollectionElement element; };
struct MinimalArrayType { std::uint16_t flags; std::vector<std::uint32_t> dimensions; MinimalCollectionElement element; };
struct CompleteMapType { std::uint16_t flags; std::uint32_t bound; std::optional<CompleteTypeDetail> detail; CompleteCollectionElement key, element; };
struct MinimalMapType { std::uint16_t flags; std::uint32_t bound; MinimalCollectionElement key, element; };
struct CompleteEnumeratedLiteral { std::int32_t value; std::uint16_t flags; CompleteMemberDetail detail; };
struct MinimalEnumeratedLiteral { std::int32_t value; std::uint16_t flags; NameHash name_hash; };
struct CompleteEnumeratedType { std::uint16_t flags, bit_bound; CompleteTypeDetail detail; std::vector<CompleteEnumeratedLiteral> literals; };
struct MinimalEnumeratedType { std::uint16_t flags, bit_bound; std::vector<MinimalEnumeratedLiteral> literals; };
struct CompleteBitflag { std::uint16_t position, flags; CompleteMemberDetail detail; };
struct MinimalBitflag { std::uint16_t position, flags; NameHash name_hash; };
struct CompleteBitmaskType { std::uint16_t flags, bit_bound; CompleteTypeDetail detail; std::vector<CompleteBitflag> bits; };
struct MinimalBitmaskType { std::uint16_t flags, bit_bound; std::vector<MinimalBitflag> bits; };
struct CompleteBitfield { std::uint16_t position, flags; std::uint8_t bitcount, holder_type; CompleteMemberDetail detail; };
struct MinimalBitfield { std::uint16_t position, flags; std::uint8_t bitcount, holder_type; NameHash name_hash; };
struct CompleteBitsetType { std::uint16_t flags; CompleteTypeDetail detail; std::vector<CompleteBitfield> fields; };
struct MinimalBitsetType { std::uint16_t flags; std::vector<MinimalBitfield> fields; };
using CompleteTypeObject = std::variant<CompleteAliasType,CompleteAnnotationType,CompleteStructType,CompleteUnionType,CompleteBitsetType,CompleteSequenceType,CompleteArrayType,CompleteMapType,CompleteEnumeratedType,CompleteBitmaskType>;
using MinimalTypeObject = std::variant<MinimalAliasType,MinimalAnnotationType,MinimalStructType,MinimalUnionType,MinimalBitsetType,MinimalSequenceType,MinimalArrayType,MinimalMapType,MinimalEnumeratedType,MinimalBitmaskType>;
using TypeObject = std::variant<MinimalTypeObject,CompleteTypeObject>;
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
