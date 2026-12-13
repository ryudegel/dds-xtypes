# TypeObject — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeObject.tsv](../source/TypeObject.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeObject.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## TOBJ_DTO

Annex B decoded records; extract existing DTO declarations from importer. Direct dependencies: COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeObjectDto.hpp; TypeObjectImport.hpp; MinimalTypeObject.hpp
- 잔여 구현 계약: Consolidate DTO and verify exact Annex B edition; no duplicate DTO
- 검토 차단: S04/S06
- [계약 헤더](../../../../r2/contracts/TOBJ_DTO.hpp), blob `2fdfea2e0e09e4bb63f282166c40f3d9af77e768` (manifest body match).

```mermaid
classDiagram
  class C86["PrimitiveIdentifier"]
  class C86 {
    <<struct>>
  }
  class C87["StringIdentifier"]
  class C87 {
    <<struct>>
  }
  class C88["CompleteHash"]
  class C88 {
    <<struct>>
  }
  class C89["MinimalHash"]
  class C89 {
    <<struct>>
  }
  class C90["CompleteComponentMemberId"]
  class C90 {
    <<struct>>
  }
  class C91["MinimalComponentMemberId"]
  class C91 {
    <<struct>>
  }
  class C92["TypeIdentifier"]
  class C92 {
    <<struct>>
  }
  class C93["TypeIdentifier::PlainCollection"]
  class C93 {
    <<struct>>
  }
  class C94["AnnotationFloat32"]
  class C94 {
    <<struct>>
  }
  class C95["AnnotationFloat64"]
  class C95 {
    <<struct>>
  }
  class C96["AnnotationParameterValue"]
  class C96 {
    <<struct>>
  }
  class C97["AppliedAnnotationParameter"]
  class C97 {
    <<struct>>
  }
  class C98["AppliedAnnotation"]
  class C98 {
    <<struct>>
  }
  class C99["AppliedVerbatimAnnotation"]
  class C99 {
    <<struct>>
  }
  class C100["AppliedBuiltinTypeAnnotations"]
  class C100 {
    <<struct>>
  }
  class C101["AppliedBuiltinMemberAnnotations"]
  class C101 {
    <<struct>>
  }
  class C102["CompleteTypeDetail"]
  class C102 {
    <<struct>>
  }
  class C103["CompleteMemberDetail"]
  class C103 {
    <<struct>>
  }
  class C104["CompleteElementDetail"]
  class C104 {
    <<struct>>
  }
  class C105["CompleteCollectionElement"]
  class C105 {
    <<struct>>
  }
  class C106["MinimalCollectionElement"]
  class C106 {
    <<struct>>
  }
  class C107["CompleteAliasType"]
  class C107 {
    <<struct>>
  }
  class C108["MinimalAliasType"]
  class C108 {
    <<struct>>
  }
  class C109["CompleteStructMember"]
  class C109 {
    <<struct>>
  }
  class C110["MinimalStructMember"]
  class C110 {
    <<struct>>
  }
  class C111["CompleteStructType"]
  class C111 {
    <<struct>>
  }
  class C112["MinimalStructType"]
  class C112 {
    <<struct>>
  }
  class C113["CompleteUnionMember"]
  class C113 {
    <<struct>>
  }
  class C114["MinimalUnionMember"]
  class C114 {
    <<struct>>
  }
  class C115["CompleteUnionType"]
  class C115 {
    <<struct>>
  }
  class C116["MinimalUnionType"]
  class C116 {
    <<struct>>
  }
  class C117["CompleteAnnotationParameter"]
  class C117 {
    <<struct>>
  }
  class C118["MinimalAnnotationParameter"]
  class C118 {
    <<struct>>
  }
  class C119["CompleteAnnotationType"]
  class C119 {
    <<struct>>
  }
  class C120["MinimalAnnotationType"]
  class C120 {
    <<struct>>
  }
  class C121["CompleteSequenceType"]
  class C121 {
    <<struct>>
  }
  class C122["MinimalSequenceType"]
  class C122 {
    <<struct>>
  }
  class C123["CompleteArrayType"]
  class C123 {
    <<struct>>
  }
  class C124["MinimalArrayType"]
  class C124 {
    <<struct>>
  }
  class C125["CompleteMapType"]
  class C125 {
    <<struct>>
  }
  class C126["MinimalMapType"]
  class C126 {
    <<struct>>
  }
  class C127["CompleteEnumeratedLiteral"]
  class C127 {
    <<struct>>
  }
  class C128["MinimalEnumeratedLiteral"]
  class C128 {
    <<struct>>
  }
  class C129["CompleteEnumeratedType"]
  class C129 {
    <<struct>>
  }
  class C130["MinimalEnumeratedType"]
  class C130 {
    <<struct>>
  }
  class C131["CompleteBitflag"]
  class C131 {
    <<struct>>
  }
  class C132["MinimalBitflag"]
  class C132 {
    <<struct>>
  }
  class C133["CompleteBitmaskType"]
  class C133 {
    <<struct>>
  }
  class C134["MinimalBitmaskType"]
  class C134 {
    <<struct>>
  }
  class C135["CompleteBitfield"]
  class C135 {
    <<struct>>
  }
  class C136["MinimalBitfield"]
  class C136 {
    <<struct>>
  }
  class C137["CompleteBitsetType"]
  class C137 {
    <<struct>>
  }
  class C138["MinimalBitsetType"]
  class C138 {
    <<struct>>
  }
  class C139["ObjectRecord"]
  class C139 {
    <<struct>>
  }
  class C140["ObjectGraph"]
  class C140 {
    <<struct>>
  }
  class C141["TypeIdentifierWithSize"]
  class C141 {
    <<struct>>
  }
  class C142["TypeIdentifierWithDependencies"]
  class C142 {
    <<struct>>
  }
  class C143["TypeInformation"]
  class C143 {
    <<struct>>
  }
  class C144["OrdinaryReferenceEdge"]
  class C144 {
    <<struct>>
  }
  class C145["ParsedTypeObjectSet"]
  class C145 {
    <<struct>>
  }
  class C146["EquivalenceSelection"]
  class C146 {
    <<enumeration>>
  }
  class C147["MinimalMemberOrder"]
  class C147 {
    <<enumeration>>
  }
  class C148["MinimalMemberFlags"]
  class C148 {
    <<enumeration>>
  }
  class C149["TypeObjectIdlEdition"]
  class C149 {
    <<enumeration>>
  }
  class C150["SccSingletonPolicy"]
  class C150 {
    <<enumeration>>
  }
  class C151["CanonicalIdentityProfile"]
  class C151 {
    <<struct>>
  }
  class C152["IdentifierMapping"]
  class C152 {
    <<struct>>
  }
  class C153["IdentityName"]
  class C153 {
    <<struct>>
  }
  class C154["IdentityPlan"]
  class C154 {
    <<struct>>
  }
  C93 ..> C92 : nested declaration
```

### Exact contract declarations (design only)

```cpp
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
struct IdentifierMapping { TypeIdentifier complete, minimal; };
// Source witnesses are not wire fields and must not affect canonical byte serialization.
struct IdentityName { std::uint32_t record; std::string canonical_name; };
struct IdentityPlan { std::vector<std::vector<std::uint32_t>> groups; std::vector<IdentityName> source_names; EquivalenceSelection selection; };
```

## TOBJ_PROJECT

Native projection without builder. Direct dependencies: TOBJ_DTO, VIEW, TYPEID. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeObjectImport.hpp; MinimalTypeObject.hpp
- 잔여 구현 계약: Native-to-DTO and evidence provenance, general projection
- 검토 차단: S01/S04/S06
- [계약 헤더](../../../../r2/contracts/TOBJ_PROJECT.hpp), blob `d2828fa6cba7dfeeffcd61b084b8788008d4b388` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status project_objects(const TypeRef&, EquivalenceSelection, const IdentityPolicy&, OperationBudget&, ObjectGraph&) noexcept;
Status plan_identity(const ObjectGraph&, EquivalenceSelection, OperationBudget&, IdentityPlan&) noexcept;
```

## TW

Canonical TypeObject and TypeObjectSeq bytes via CDR. Direct dependencies: TOBJ_DTO, CDR, COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: CompleteXcdr2Wire.hpp; MinimalXcdr2Wire.hpp; TypeIdentifierWireExtent.hpp
- 잔여 구현 계약: General exact/prefix and TypeInformation codec via existing byte engine
- 검토 차단: S09/S06
- [계약 헤더](../../../../r2/contracts/TW.hpp), blob `ddcf884c00ff4e84a508e1d3904ee0e67e66a8e5` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
// Reuse existing CompleteXcdr2/MinimalXcdr2 identifier codecs; exact vs prefix explicit.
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
// The transport supplies the precise object extent; trailing input is not guessed.
Status decode_information_prefix(ByteView, std::size_t transport_extent, TypeObjectIdlEdition, OperationBudget&, TypeInformation&, std::size_t& consumed) noexcept;
```

## TYPEID

Verify identity and closure; mint immutable evidence only. Direct dependencies: TW, TOBJ_DTO. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: OrdinaryWireEvidence.hpp; OrdinaryLeafIdentifierMapping.hpp; MinimalTypeObject.hpp
- 잔여 구현 계약: General ordinary closure pair, SCC proof and extents
- 검토 차단: S01/S04/S09
- [계약 헤더](../../../../r2/contracts/TYPEID.hpp), blob `35b0fdd6224d578d9ee72467f006c21ead0017a3` (manifest body match).

```mermaid
classDiagram
  class C155["OrderingEvidence"]
  class C155 {
    <<enumeration>>
  }
  class C156["EvidenceScope"]
  class C156 {
    <<struct>>
  }
  class C157["IdentityPolicy"]
  class C157 {
    <<struct>>
  }
  class C158["OrdinaryRecordExtent"]
  class C158 {
    <<struct>>
  }
  class C159["SccExtentEvidence"]
  class C159 {
    <<struct>>
  }
  class C160["VerifiedTypeEvidence"]
  class C160 {
    <<design>>
  }
  class C161["VerifiedTypeEvidence::State"]
  class C161 {
    <<struct>>
  }
  class C162["VerifiedOrdinaryMapping"]
  class C162 {
    <<design>>
  }
  class C163["VerifiedOrdinaryMapping::State"]
  class C163 {
    <<struct>>
  }
  class C164["TypeInformationRequest"]
  class C164 {
    <<struct>>
  }
  C161 ..> C160 : nested declaration
  C163 ..> C162 : nested declaration
```

### Exact contract declarations (design only)

```cpp
enum class OrderingEvidence { NotRequired, VerifiedSourceNames, Unproven };
struct EvidenceScope { EquivalenceSelection selection; OrderingEvidence ordering; CanonicalIdentityProfile profile; };
struct IdentityPolicy { CanonicalIdentityProfile profile; bool require_source_order_proof; };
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
    const ObjectGraph& graph() const &;
    const ObjectGraph& graph() const && = delete;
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
    Status roots(IdentifierMapping&) const noexcept; // legacy design seam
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
Status describe_information(const VerifiedTypeEvidence&, const TypeInformationRequest&, OperationBudget&, TypeInformation&) noexcept;
Status project_minimal(const ObjectGraph& complete, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&, std::vector<IdentifierMapping>&) noexcept;
Status verify_complete_minimal_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, bool&) noexcept;
Status find_verified_minimal(const VerifiedTypeEvidence&, const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) noexcept;
Status compare_minimal_identity(const VerifiedTypeEvidence&, const TypeIdentifier&, const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, bool&) noexcept;
```

## TOBJ_IMPORT

Verified Complete to native publication only. Direct dependencies: TOBJ_DTO, TYPEID, BLD_CORE. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeObjectImport.hpp; CompleteXcdr2.hpp
- 잔여 구현 계약: Verified evidence-only native import; preserve old wrappers
- 검토 차단: S06/S09
- [계약 헤더](../../../../r2/contracts/TOBJ_IMPORT.hpp), blob `31699a5076a75d2ca3761e2764b8c8f8d81fcd2d` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status import_complete(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) noexcept;
```

## Boundary links

4 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
