# R2 — 기존 개발과 목표 모듈 대응표

기준 설계 커밋 `50ec0378906a75bc53b4d3284e39fed93d0cc083`; 제품 기준 `8ba382ce139f1b791b26e330bd7e0680174f4572`; Core `f9363e7a68124da5746da2ca1a2cc6383116c353`.

이 문서는 현재 계약 manifest와 기존 class/source migration table을 연결하는 **설계 후보 설명**이다. 신규 분류는 구현 소요 시간/코드 재사용률/완료율이 아니다. 실제 재사용 여부는 D1 승인 후 모듈별 구현 및 parity로 확정한다. 14개 기존 내부 CMake 모듈 및 별도 Traditional/Modern preview, XML frontend, CDR adapter와 비교. 41개 논리 모듈(외부 CDR 포함), 92 간선. 382 원본 기록 = 325 제품 이관 후보 + 55 과거 초안 + 2 XML 중복 기록. 166 유지/이동, 159 ADAPT/MOVE_ADAPT/ADAPT_SPLIT. 104 원본 경로(83 제품, 21 초안). 클래스 이관표에 없는 자유 함수는 source migration에도 남는다. 일부 직접 소스 검증, 나머지는 inventory 기반. No implementation, no D1 Go. 

분류: 재사용 중심 6개, 혼합 18개, 신규 중심 16개, 외부 재사용 1개. 신규 중심도 하위 기존 구현을 재사용한다.

## 전체 모듈 요약

| 모듈 | 분류 | 기존 책임/소스 | 기존 기록 | 개발 방향 | 직접 의존성 |
|---|---|---|---:|---|---|
| [COMMON](#common) | 혼합 | foundation | 1 | MemberId/KeyHash 기존 유틸 재사용; profile, budget, diagnostics, size proof 및 공통 digest 경계 신규 | - |
| [CDR](#cdr) | 외부 재사용 | dds-cdr f9363e7 | 0 | 기존 엔진 고정 재사용; R2에서 byte codec 재구현 금지, RTPS2.5 bridge 및 Beta extension 별도 결정 | - |
| [FND_GRAPH](#fnd_graph) | 재사용 중심 | foundation, graph | 15 | TypeGraph/SCC, bitset, union, 이름 규칙 유지; 공통 타입 의존 정리 | COMMON |
| [MDL](#mdl) | 재사용 중심 | arena, annotations | 72 | TypeArena와 metadata/annotation/default/range/usage 권위 유지; named collection sidecar 추가 | FND_GRAPH,COMMON |
| [VIEW](#view) | 재사용 중심 | model_ref, type_view | 9 | TypeRef/TypeView/MemberView 유지; sample index는 DAT 이동, collection identity query 추가 | MDL |
| [BLD_CORE](#bld_core) | 재사용 중심 | arena, dynamic_type | 25 | TypeArenaBuilder 추출; TypeGraphDraft, TypeBuilderCore, descriptor/annotation 로직 재사용; 원자 publish 계약 보강 | VIEW,MDL |
| [BLD_SCOPE](#bld_scope) | 재사용 중심 | scope, scope_binding, declaration_model, foundation | 32 | scope/namespace/source declaration 및 annotation 해석 재사용 | BLD_CORE |
| [DAT](#dat) | 혼합 | dynamic_data, type_view | 16 | ScalarSample/StructureScalarSample, 슬롯/index/loan 검증 재사용; 모든 타입 storage, selector, staged mutation/loan 신규 확대 | VIEW,COMMON |
| [TOBJ_DTO](#tobj_dto) | 혼합 | type_object | 46 | Complete/Minimal DTO 추출 및 wire field 정합화; profile, TypeInformation, immutable decoded records 확대 | COMMON |
| [TOBJ_PROJECT](#tobj_project) | 혼합 | type_object, arena | 1 | 기존 native projection 및 EnumeratedProjection 재사용; source witness/양방향 identity projection 보강 | TOBJ_DTO,VIEW,TYPEID |
| [TW](#tw) | 혼합 | CDR adapter CompleteXcdr2/MinimalXcdr2 | 3 | 기존 CDR codec/byte fixtures 재사용; sequence, canonical profile 및 exact/prefix 확대 | TOBJ_DTO,CDR,COMMON |
| [TYPEID](#typeid) | 혼합 | type_object | 7 | 기존 MinimalProjection, MinimalEquivalence, MinimalDependencyValidator 재사용; SCC, closure proof, TypeInformation 신규 | TW,TOBJ_DTO |
| [TOBJ_IMPORT](#tobj_import) | 혼합 | type_object | 3 | CompleteObjectImport 검증/metadata 재사용; verified-only input 및 transactional publish 추가 | TOBJ_DTO,TYPEID,BLD_CORE |
| [WIRE_SCHEMA](#wire_schema) | 신규 중심 | type_object/VIEW 개념 활용 | 0 | WireSchema, WireNode와 knowledge-bearing wire-only semantic graph 신규 | COMMON |
| [SCHEMA_NATIVE](#schema_native) | 신규 중심 | model_ref, type_view | 0 | TypeRef/TypeView 조회를 재사용하는 schema_from_type 신규 | WIRE_SCHEMA,VIEW |
| [SCHEMA_EVIDENCE](#schema_evidence) | 혼합 | type_object | 1 | MinimalEnumEvidence 일부 재사용; schema_from_evidence 및 unknown knowledge 처리 신규 | WIRE_SCHEMA,TYPEID |
| [COMP_NATIVE](#comp_native) | 신규 중심 | model_ref TypeEquality 및 MinimalAssignability 참고 | 0 | 일반 assignability 및 ConversionPlan 신규; 기존 equality는 동일 알고리즘이라고 가정하지 않음 | WIRE_SCHEMA,VIEW |
| [COMP_EVIDENCE](#comp_evidence) | 혼합 | type_object | 4 | MinimalAssignability의 evidence 비교 재사용/공통화; verified schema pair engine 위임 | COMP_NATIVE,SCHEMA_EVIDENCE |
| [IR](#ir) | 혼합 | key_layout | 2 | FixedScalarKeyLayout 재사용; SerializationIR와 모든 타입 KeyProjection 신규 | WIRE_SCHEMA,COMMON |
| [SIZE](#size) | 신규 중심 | dds-cdr CdrSizeCalculator, 기존 fixed key sizing | 0 | 공통 semantic maximum-size/hash branch proof 신규; byte sizing은 Core 사용 | IR,CDR |
| [DYN](#dyn) | 혼합 | CDR adapter FixedScalarKeyHash | 1 | 기존 fixed-key CDR 경로 재사용; 범용 WirePlan, DynamicEncoder/Decoder 및 recursive frame 신규 | IR,DAT,COMP_NATIVE,CDR,SIZE |
| [STAT](#stat) | 신규 중심 | dds-cdr, 기존 design/interfaces draft는 참고 | 0 | TypeTraits/MemberTraits/StaticCodec 및 생성된 typed direct CDR 신규 | COMMON,CDR |
| [FRONT_SPI](#front_spi) | 혼합 | dynamic_type ExternalTypeSource | 4 | 기존 provider 계약 재사용/명시 주입; resolver, limits, ModelDocument 신규 보강 | BLD_CORE,COMMON |
| [FRONT_IDL](#front_idl) | 신규 중심 | scope, scope_binding, declaration_model | 0 | parse_idl 신규 구현; 기존 scoped model/build/annotation 재사용 | FRONT_SPI,BLD_SCOPE |
| [FRONT_XML](#front_xml) | 혼합 | optional XML frontend | 6 | XmlTypeSource/Session, integer constants 및 expression 재사용; resolver와 bounds/원자 publish 보강 | FRONT_SPI,BLD_SCOPE |
| [GEN](#gen) | 신규 중심 | 기존 타입 모델/직렬화 IR 및 dds-cdr | 0 | Traditional/Modern 코드 생성기 신규 | FRONT_SPI,IR,SCHEMA_NATIVE,TOBJ_PROJECT,TYPEID,CDR,SIZE |
| [TXT](#txt) | 신규 중심 | XML frontend의 parser 경험, DAT | 0 | typed XML data 신규; JSON은 외부 선택 확장, XSD는 type frontend scope | DAT |
| [API_COMMON](#api_common) | 혼합 | dynamic_type BindingFacade/BindingMapping | 11 | 기존 descriptor/binding core 재사용; 명시 context/epoch 및 Status mapping 추가 | BLD_CORE,DAT,VIEW |
| [API_TRAD](#api_trad) | 혼합 | Traditional preview | 11 | 기존 DynamicType/Builder/Member/Descriptor 유지·보강; DynamicData 및 표준 support integration 추가; exact ABI OPEN | API_COMMON |
| [API_MODERN](#api_modern) | 혼합 | Modern preview, psm2012_bridge | 51 | 기존 reference/annotation/collection/struct/union facade 재사용; DynamicData 및 PSM mapping 보강 | API_COMMON |
| [API_INTEROP](#api_interop) | 재사용 중심 | BindingInterop extension | 1 | BindingInteropAccess 이동, native TypeRef 공유; 양 PSM 직접 변환 | API_TRAD,API_MODERN |
| [API_INTEROP_FULL](#api_interop_full) | 혼합 | CompleteTypeObjectBinding extension | 1 | VerifiedCompleteType 재사용; 검증/수신/import와 dual PSM composition 분리 | API_INTEROP,TOBJ_IMPORT,TW,TYPEID |
| [API_TRAD_FULL](#api_trad_full) | 신규 중심 | Traditional factory, ExternalTypeSource | 0 | 명시 provider/import composition 신규; 실제 parsing/build/verification은 하위 모듈 재사용 | API_TRAD,TOBJ_IMPORT,FRONT_SPI |
| [API_MODERN_FULL](#api_modern_full) | 혼합 | Modern TypeProvider | 2 | 기존 TypeProvider 이동; explicit provider context 및 verified import 연계 | API_MODERN,TOBJ_IMPORT,FRONT_SPI |
| [LOOK](#look) | 신규 중심 | 기존 TypeObject validation 재사용 | 0 | TypeLookupStore/assembly/continuation/SCC pin 신규 | TYPEID |
| [REGISTRY](#registry) | 신규 중심 | TypeRef, TYPEID, LOOK | 0 | TypeRegistry/registration token, closure pin/batch 신규 | LOOK,VIEW,TOBJ_PROJECT |
| [SUP_STATIC](#sup_static) | 신규 중심 | STAT, dds-cdr | 0 | StaticTypeSupport<T> 신규; native model runtime에 의존하지 않음 | STAT |
| [SUP_DYNAMIC](#sup_dynamic) | 신규 중심 | DAT/DYN/TYPEID/REGISTRY | 0 | DynamicTypeSupport 신규 composition; 자체 CDR 알고리즘 없음 | DYN,SCHEMA_NATIVE,REGISTRY,TOBJ_PROJECT,TYPEID |
| [SUP_CONVERT](#sup_convert) | 신규 중심 | DAT/STAT/COMP_NATIVE | 0 | static/native data 변환 bridge 신규 | DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE |
| [MATCH](#match) | 신규 중심 | MinimalAssignability, COMP_EVIDENCE, LOOK | 0 | TypeConsistency policy, pending revision, representation negotiation 신규 | LOOK,COMP_EVIDENCE |
| [DDS_COMPOSE](#dds_compose) | 신규 중심 | 기존 DDS 제품 통합 경계 | 0 | 4 builtin type registration 및 DDS lifecycle adapter 신규; DDS Core 전체를 XTypes에서 구현하지 않음 | SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY |

## 모듈별 전체 계약 및 기존 이관 대상

각 모듈의 계약 원문은 CONTRACTS.md에서 추출한 것이다. 신규 선언이 이미 구현되었다는 뜻은 아니다. API_TRAD/MODERN/FULL의 실제 Core public ABI는 S05 미결이며 기존 facade 클래스 및 PSM 후보 문서를 함께 확인해야 한다. 기존 기록의 field/method 수는 원본 inventory 값이며 전체 AST를 재분석한 것이 아니다.

### COMMON

- 분류: 혼합; MemberId/KeyHash 기존 유틸 재사용; profile, budget, diagnostics, size proof 및 공통 digest 경계 신규
- 기존 구조: foundation
- 직접 의존: -; 목표 타깃: xtypes_r2_common (OBJECT)
- [설계 선언 헤더](contracts/COMMON.hpp)

```cpp
using MemberId = std::uint32_t;
using Bytes = std::vector<std::uint8_t>;
using KeyHash = std::array<std::uint8_t,16>; // relocate existing alias; not new hash algorithm
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
enum class [[nodiscard]] Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded, LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error };
struct Limits { std::size_t steps, items, depth, bytes; };
struct Binary128 { std::array<std::uint8_t,16> bits; };
using ScalarValue = std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128,char,char16_t,std::string,std::u16string>;
// Fixed diagnostic storage avoids allocation while reporting failure.
enum class ErrorStage { Validation, Binding, Encoding, Decoding, Publication };
struct ErrorContext { Status code; ErrorStage stage; std::optional<std::size_t> offset; std::array<MemberId,32> path; std::size_t path_size; bool path_truncated; };
struct DiagnosticSink { ErrorContext* output; }; // optional non-owning call-local sink
class OperationBudget final {
public:
    explicit OperationBudget(Limits, DiagnosticSink = {nullptr}) noexcept;
    OperationBudget(const OperationBudget&) = delete;
    OperationBudget& operator=(const OperationBudget&) = delete;
    Status charge(std::size_t steps, std::size_t items, std::size_t bytes) noexcept;
    Status enter() noexcept;
    void leave() noexcept;
    Limits remaining() const noexcept;
    void record_failure(const ErrorContext&) noexcept; // first causal failure only
private:
    Limits remaining_;
    DiagnosticSink diagnostic_; bool failure_recorded_ = false;
    std::size_t active_depth_ = 0;
};
class DepthGuard final {
public:
    explicit DepthGuard(OperationBudget&) noexcept;
    ~DepthGuard() noexcept;
    DepthGuard(const DepthGuard&) = delete;
    DepthGuard& operator=(const DepthGuard&) = delete;
    Status status() const noexcept;
private:
    OperationBudget* entered_ = nullptr;
    Status status_;
};
struct CoreDecodeAllowance { std::size_t callback_elements, bulk_bytes, guard_depth; };
Status reserve_core_decode(OperationBudget&, CoreDecodeAllowance, std::size_t input_bytes) noexcept;
enum class Encoding { Xcdr1, Xcdr2 };
enum class Endian { Little, Big };
enum class Framing { BarePayload, RtpsEncapsulation };
enum class MapProfile { NotApplicable, PrintedV13, Counted };
enum class HeaderEdition { None, XTypes13, Rtps25 };
enum class WireFormat { Plain, Delimited, ParameterList };
enum class RootExtensibility { Final, Appendable, Mutable };
enum class SampleProjection { FullSample, KeyHolder, KeyErased, CanonicalKeyHash };
struct SampleProfile { Encoding encoding; Endian endian; WireFormat format; Framing framing; MapProfile map; HeaderEdition edition; SampleProjection projection; };
enum class Xcdr1HeaderPolicy { Strict, OpenDdsLegacyUserType };
struct ReceiveCompatibility { Xcdr1HeaderPolicy xcdr1_header; bool allow_padded_length; bool ignore_unassigned_rtps_options; };
struct DecodePolicy { std::uint32_t allowed_header_ids; HeaderEdition edition; MapProfile map; SampleProjection projection; ReceiveCompatibility compatibility; };
struct FramedExtent { std::size_t sample_bytes; }; // known by transport, never guessed from header
class ValidatedProfile final {
public:
    ValidatedProfile() noexcept = default;
    static Status validate(SampleProfile, RootExtensibility, bool has_nonprimitive_map, ValidatedProfile&) noexcept;
    explicit operator bool() const noexcept;
    SampleProfile value() const noexcept;
private:
    std::optional<SampleProfile> profile_;
};
struct FrameInfo { std::uint16_t identifier; std::uint8_t padding; std::size_t payload_offset, payload_size; ValidatedProfile profile; };
Status resolve_header_id(const ValidatedProfile&, std::uint16_t&) noexcept;
Status validate_decode_policy(const DecodePolicy&, const ValidatedProfile&) noexcept;
enum class SizeKind { Finite, Unbounded, Unknown };
struct SizeBound { SizeKind kind; std::size_t bytes; };
enum class FailureGuarantee { Strong, Basic };
struct Digest128 { std::array<std::uint8_t,16> bytes; };
Status digest_md5(ByteView, OperationBudget&, Digest128&) noexcept;
enum class KeyHashMode { Inline16, Md5 };
struct KeySizeDecision { SizeBound maximum; KeyHashMode mode; };
Status finish_key_hash(ByteView canonical, const KeySizeDecision&, OperationBudget&, KeyHash&) noexcept;
```

기존 클래스/struct/중첩 기록 1개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::MemberIdInput` | `include/dds/xtypes/detail/MemberId.hpp` | RETAIN | `dds::xtypes::detail::MemberIdInput` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/KeyHash.hpp`
- `include/dds/xtypes/detail/MemberId.hpp`

### CDR

- 분류: 외부 재사용; 기존 엔진 고정 재사용; R2에서 byte codec 재구현 금지, RTPS2.5 bridge 및 Beta extension 별도 결정
- 기존 구조: dds-cdr f9363e7
- 직접 의존: -; 목표 타깃: dds_cdr (PINNED_OBJECT)
- [설계 선언 헤더](contracts/CDR.hpp)

```cpp
// External CdrBuffer, CdrSizeCalculator, ValueCodec, AggregateCodec, CollectionCodec, Xcdr1Codec, Xcdr2Codec, Encapsulation.
// Core framing and opcode mapping: DCR-017. No runtime byte engine here.
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### FND_GRAPH

- 분류: 재사용 중심; TypeGraph/SCC, bitset, union, 이름 규칙 유지; 공통 타입 의존 정리
- 기존 구조: foundation, graph
- 직접 의존: COMMON; 목표 타깃: xtypes_r2_fnd_graph (OBJECT)
- [설계 선언 헤더](contracts/FND_GRAPH.hpp)

```cpp
using detail::TypeGraph; using detail::TypeGraphBuilder;
```

기존 클래스/struct/중첩 기록 15개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::BitfieldSpec` | `include/dds/xtypes/detail/BitsetLayout.hpp` | RETAIN | `dds::xtypes::detail::BitfieldSpec` |
| `dds::xtypes::detail::BitsetLayoutLimits` | `include/dds/xtypes/detail/BitsetLayout.hpp` | RETAIN | `dds::xtypes::detail::BitsetLayoutLimits` |
| `dds::xtypes::detail::RepresentationRestriction` | `include/dds/xtypes/detail/Representation.hpp` | RETAIN | `dds::xtypes::detail::RepresentationRestriction` |
| `dds::xtypes::detail::Components` | `include/dds/xtypes/detail/TypeGraph.hpp` | RETAIN | `dds::xtypes::detail::Components` |
| `dds::xtypes::detail::Dependency` | `include/dds/xtypes/detail/TypeGraph.hpp` | RETAIN | `dds::xtypes::detail::Dependency` |
| `dds::xtypes::detail::GraphLimits` | `include/dds/xtypes/detail/TypeGraph.hpp` | RETAIN | `dds::xtypes::detail::GraphLimits` |
| `dds::xtypes::detail::TypeGraph` | `include/dds/xtypes/detail/TypeGraph.hpp` | RETAIN | `dds::xtypes::detail::TypeGraph` |
| `dds::xtypes::detail::TypeGraphBuilder` | `include/dds/xtypes/detail/TypeGraph.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphBuilder` |
| `dds::xtypes::detail::BitFlag` | `include/dds/xtypes/detail/TypeMetadata.hpp` | RETAIN | `dds::xtypes::detail::BitFlag` |
| `dds::xtypes::detail::CollectionFlags` | `include/dds/xtypes/detail/TypeMetadata.hpp` | RETAIN | `dds::xtypes::detail::CollectionFlags` |
| `dds::xtypes::detail::EnumLiteral` | `include/dds/xtypes/detail/TypeMetadata.hpp` | RETAIN | `dds::xtypes::detail::EnumLiteral` |
| `dds::xtypes::detail::DiscriminatorDomain` | `include/dds/xtypes/detail/UnionCases.hpp` | RETAIN | `dds::xtypes::detail::DiscriminatorDomain` |
| `dds::xtypes::detail::UnionCaseLabels` | `include/dds/xtypes/detail/UnionCases.hpp` | RETAIN | `dds::xtypes::detail::UnionCaseLabels` |
| `dds::xtypes::detail::UnionCaseLimits` | `include/dds/xtypes/detail/UnionCases.hpp` | RETAIN | `dds::xtypes::detail::UnionCaseLimits` |
| `dds::xtypes::detail::UnionCases` | `include/dds/xtypes/detail/UnionCases.hpp` | RETAIN | `dds::xtypes::detail::UnionCases` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/BitsetLayout.hpp`
- `include/dds/xtypes/detail/NameValidation.hpp`
- `include/dds/xtypes/detail/Representation.hpp`
- `include/dds/xtypes/detail/TypeGraph.hpp`
- `include/dds/xtypes/detail/TypeMetadata.hpp`
- `include/dds/xtypes/detail/UnionCases.hpp`
- `include/dds/xtypes/detail/UnionMemberIds.hpp`

### MDL

- 분류: 재사용 중심; TypeArena와 metadata/annotation/default/range/usage 권위 유지; named collection sidecar 추가
- 기존 구조: arena, annotations
- 직접 의존: FND_GRAPH,COMMON; 목표 타깃: xtypes_r2_mdl (OBJECT)
- [설계 선언 헤더](contracts/MDL.hpp)

```cpp
using detail::TypeArena; using detail::DeclarationMetadata;
enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Sparse arena-bound declaration sidecar; no duplicate shape or annotation authority.
struct CollectionDeclarationIdentity {
    detail::NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};
Status validate_collection_identities(const TypeArena&, const std::vector<CollectionDeclarationIdentity>&, OperationBudget&) noexcept;
```

기존 클래스/struct/중첩 기록 72개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::DiscriminatorAnnotations` | `include/dds/xtypes/detail/AggregateResolver.hpp` | RETAIN | `dds::xtypes::detail::DiscriminatorAnnotations` |
| `dds::xtypes::detail::InheritedAggregate` | `include/dds/xtypes/detail/AggregateResolver.hpp` | RETAIN | `dds::xtypes::detail::InheritedAggregate` |
| `dds::xtypes::detail::UnionBranchDeclaration` | `include/dds/xtypes/detail/AggregateResolver.hpp` | RETAIN | `dds::xtypes::detail::UnionBranchDeclaration` |
| `dds::xtypes::detail::AnnotationArgument` | `include/dds/xtypes/detail/Annotation.hpp` | RETAIN | `dds::xtypes::detail::AnnotationArgument` |
| `dds::xtypes::detail::AnnotationDeclaration` | `include/dds/xtypes/detail/Annotation.hpp` | RETAIN | `dds::xtypes::detail::AnnotationDeclaration` |
| `dds::xtypes::detail::AnnotationLimits` | `include/dds/xtypes/detail/Annotation.hpp` | RETAIN | `dds::xtypes::detail::AnnotationLimits` |
| `dds::xtypes::detail::NamedAnnotationArgument` | `include/dds/xtypes/detail/Annotation.hpp` | RETAIN | `dds::xtypes::detail::NamedAnnotationArgument` |
| `dds::xtypes::detail::AnnotationApplicationStorage` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::AnnotationApplicationStorage` |
| `dds::xtypes::detail::AnnotationAttachmentBuilder` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::AnnotationAttachmentBuilder` |
| `dds::xtypes::detail::AnnotationAttachments` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::AnnotationAttachments` |
| `dds::xtypes::detail::AnnotationSite` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::AnnotationSite` |
| `dds::xtypes::detail::AppliedAnnotation` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::AppliedAnnotation` |
| `dds::xtypes::detail::AttachmentLimits` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::AttachmentLimits` |
| `dds::xtypes::detail::DecodedAnnotationOrigin` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::DecodedAnnotationOrigin` |
| `dds::xtypes::detail::ResolvedLexicalAnnotation` | `include/dds/xtypes/detail/AnnotationAttachments.hpp` | RETAIN | `dds::xtypes::detail::ResolvedLexicalAnnotation` |
| `dds::xtypes::detail::AnnotationOrderCounter` | `include/dds/xtypes/detail/AnnotationOrder.hpp` | RETAIN | `dds::xtypes::detail::AnnotationOrderCounter` |
| `dds::xtypes::detail::AnnotationOrderIndex` | `include/dds/xtypes/detail/AnnotationOrder.hpp` | RETAIN | `dds::xtypes::detail::AnnotationOrderIndex` |
| `dds::xtypes::detail::BuiltinCatalogEntry` | `include/dds/xtypes/detail/BuiltinCatalog.hpp` | RETAIN | `dds::xtypes::detail::BuiltinCatalogEntry` |
| `dds::xtypes::detail::BuiltinTextBuilder` | `include/dds/xtypes/detail/BuiltinDetails.hpp` | RETAIN | `dds::xtypes::detail::BuiltinTextBuilder` |
| `dds::xtypes::detail::BuiltinTextDetails` | `include/dds/xtypes/detail/BuiltinDetails.hpp` | RETAIN | `dds::xtypes::detail::BuiltinTextDetails` |
| `dds::xtypes::detail::EnumLiteralNamePolicy` | `include/dds/xtypes/detail/BuiltinDetails.hpp` | RETAIN | `dds::xtypes::detail::EnumLiteralNamePolicy` |
| `dds::xtypes::detail::TextAnnotationLimits` | `include/dds/xtypes/detail/BuiltinDetails.hpp` | RETAIN | `dds::xtypes::detail::TextAnnotationLimits` |
| `dds::xtypes::detail::VerbatimText` | `include/dds/xtypes/detail/BuiltinDetails.hpp` | RETAIN | `dds::xtypes::detail::VerbatimText` |
| `dds::xtypes::detail::AggregateAnnotations` | `include/dds/xtypes/detail/BuiltinResolver.hpp` | RETAIN | `dds::xtypes::detail::AggregateAnnotations` |
| `dds::xtypes::detail::ResolvedAggregateAnnotations` | `include/dds/xtypes/detail/BuiltinResolver.hpp` | RETAIN | `dds::xtypes::detail::ResolvedAggregateAnnotations` |
| `dds::xtypes::detail::StructMemberAnnotations` | `include/dds/xtypes/detail/BuiltinResolver.hpp` | RETAIN | `dds::xtypes::detail::StructMemberAnnotations` |
| `dds::xtypes::detail::StructMemberDeclaration` | `include/dds/xtypes/detail/BuiltinResolver.hpp` | RETAIN | `dds::xtypes::detail::StructMemberDeclaration` |
| `dds::xtypes::detail::BuiltinOccurrence` | `include/dds/xtypes/detail/BuiltinSiteDetails.hpp` | RETAIN | `dds::xtypes::detail::BuiltinOccurrence` |
| `dds::xtypes::detail::BuiltinSiteBuilder` | `include/dds/xtypes/detail/BuiltinSiteDetails.hpp` | RETAIN | `dds::xtypes::detail::BuiltinSiteBuilder` |
| `dds::xtypes::detail::BuiltinSiteDetails` | `include/dds/xtypes/detail/BuiltinSiteDetails.hpp` | RETAIN | `dds::xtypes::detail::BuiltinSiteDetails` |
| `dds::xtypes::detail::BuiltinSiteLimits` | `include/dds/xtypes/detail/BuiltinSiteDetails.hpp` | RETAIN | `dds::xtypes::detail::BuiltinSiteLimits` |
| `dds::xtypes::detail::DeclarationMetadata` | `include/dds/xtypes/detail/DeclarationMetadata.hpp` | RETAIN | `dds::xtypes::detail::DeclarationMetadata` |
| `dds::xtypes::detail::DeclarationMetadataParts` | `include/dds/xtypes/detail/DeclarationMetadata.hpp` | RETAIN | `dds::xtypes::detail::DeclarationMetadataParts` |
| `dds::xtypes::detail::BitFlagDeclaration` | `include/dds/xtypes/detail/EnumeratedResolver.hpp` | RETAIN | `dds::xtypes::detail::BitFlagDeclaration` |
| `dds::xtypes::detail::EnumLiteralDeclaration` | `include/dds/xtypes/detail/EnumeratedResolver.hpp` | RETAIN | `dds::xtypes::detail::EnumLiteralDeclaration` |
| `dds::xtypes::detail::EnumeratedDeclarationLimits` | `include/dds/xtypes/detail/EnumeratedResolver.hpp` | RETAIN | `dds::xtypes::detail::EnumeratedDeclarationLimits` |
| `dds::xtypes::detail::MemberDefaultBuilder` | `include/dds/xtypes/detail/MemberDefaults.hpp` | RETAIN | `dds::xtypes::detail::MemberDefaultBuilder` |
| `dds::xtypes::detail::MemberDefaultLimits` | `include/dds/xtypes/detail/MemberDefaults.hpp` | RETAIN | `dds::xtypes::detail::MemberDefaultLimits` |
| `dds::xtypes::detail::MemberDefaultSelection` | `include/dds/xtypes/detail/MemberDefaults.hpp` | RETAIN | `dds::xtypes::detail::MemberDefaultSelection` |
| `dds::xtypes::detail::MemberDefaultSite` | `include/dds/xtypes/detail/MemberDefaults.hpp` | RETAIN | `dds::xtypes::detail::MemberDefaultSite` |
| `dds::xtypes::detail::MemberDefaultTarget` | `include/dds/xtypes/detail/MemberDefaults.hpp` | RETAIN | `dds::xtypes::detail::MemberDefaultTarget` |
| `dds::xtypes::detail::MemberDefaults` | `include/dds/xtypes/detail/MemberDefaults.hpp` | RETAIN | `dds::xtypes::detail::MemberDefaults` |
| `dds::xtypes::detail::DefaultRangeAssessment` | `include/dds/xtypes/detail/NumericRanges.hpp` | RETAIN | `dds::xtypes::detail::DefaultRangeAssessment` |
| `dds::xtypes::detail::NumericRange` | `include/dds/xtypes/detail/NumericRanges.hpp` | RETAIN | `dds::xtypes::detail::NumericRange` |
| `dds::xtypes::detail::NumericRangeBuilder` | `include/dds/xtypes/detail/NumericRanges.hpp` | RETAIN | `dds::xtypes::detail::NumericRangeBuilder` |
| `dds::xtypes::detail::NumericRanges` | `include/dds/xtypes/detail/NumericRanges.hpp` | RETAIN | `dds::xtypes::detail::NumericRanges` |
| `dds::xtypes::detail::RelatedKeyView` | `include/dds/xtypes/detail/RelatedKeyView.hpp` | RETAIN | `dds::xtypes::detail::RelatedKeyView` |
| `dds::xtypes::detail::RelatedKeyView::Location` | `include/dds/xtypes/detail/RelatedKeyView.hpp` | RETAIN | `dds::xtypes::detail::RelatedKeyView::Location` |
| `dds::xtypes::detail::AliasSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::AliasSpec` |
| `dds::xtypes::detail::AnnotationConstant` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::AnnotationConstant` |
| `dds::xtypes::detail::AnnotationParameter` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::AnnotationParameter` |
| `dds::xtypes::detail::AnnotationSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::AnnotationSpec` |
| `dds::xtypes::detail::ArenaLimits` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::ArenaLimits` |
| `dds::xtypes::detail::ArraySpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::ArraySpec` |
| `dds::xtypes::detail::BitmaskSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::BitmaskSpec` |
| `dds::xtypes::detail::BitsetSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::BitsetSpec` |
| `dds::xtypes::detail::EffectiveUnion` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::EffectiveUnion` |
| `dds::xtypes::detail::EnumSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::EnumSpec` |
| `dds::xtypes::detail::MapSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::MapSpec` |
| `dds::xtypes::detail::PrimitiveSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::PrimitiveSpec` |
| `dds::xtypes::detail::SequenceSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::SequenceSpec` |
| `dds::xtypes::detail::StringSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::StringSpec` |
| `dds::xtypes::detail::StructMember` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::StructMember` |
| `dds::xtypes::detail::StructSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::StructSpec` |
| `dds::xtypes::detail::TypeArena` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::TypeArena` |
| `dds::xtypes::detail::UnionBranch` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::UnionBranch` |
| `dds::xtypes::detail::UnionBranchRef` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::UnionBranchRef` |
| `dds::xtypes::detail::UnionSpec` | `include/dds/xtypes/detail/TypeArena.hpp` | RETAIN | `dds::xtypes::detail::UnionSpec` |
| `dds::xtypes::detail::AliasUsageResolution` | `include/dds/xtypes/detail/TypeUsage.hpp` | RETAIN | `dds::xtypes::detail::AliasUsageResolution` |
| `dds::xtypes::detail::TypeUsage` | `include/dds/xtypes/detail/TypeUsage.hpp` | RETAIN | `dds::xtypes::detail::TypeUsage` |
| `dds::xtypes::detail::TypeUsageBuilder` | `include/dds/xtypes/detail/TypeUsage.hpp` | RETAIN | `dds::xtypes::detail::TypeUsageBuilder` |
| `dds::xtypes::detail::TypeUsageMetadata` | `include/dds/xtypes/detail/TypeUsage.hpp` | RETAIN | `dds::xtypes::detail::TypeUsageMetadata` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/AggregateResolver.hpp`
- `include/dds/xtypes/detail/Annotation.hpp`
- `include/dds/xtypes/detail/AnnotationAttachments.hpp`
- `include/dds/xtypes/detail/AnnotationOrder.hpp`
- `include/dds/xtypes/detail/BuiltinCatalog.hpp`
- `include/dds/xtypes/detail/BuiltinDetails.hpp`
- `include/dds/xtypes/detail/BuiltinResolver.hpp`
- `include/dds/xtypes/detail/BuiltinSiteDetails.hpp`
- `include/dds/xtypes/detail/DeclarationMetadata.hpp`
- `include/dds/xtypes/detail/EnumeratedResolver.hpp`
- `include/dds/xtypes/detail/MemberDefaults.hpp`
- `include/dds/xtypes/detail/MetadataContracts.hpp`
- `include/dds/xtypes/detail/NumericRanges.hpp`
- `include/dds/xtypes/detail/RelatedKeyView.hpp`
- `include/dds/xtypes/detail/TopicPolicy.hpp`
- `include/dds/xtypes/detail/TypeArena.hpp`
- `include/dds/xtypes/detail/TypeUsage.hpp`

### VIEW

- 분류: 재사용 중심; TypeRef/TypeView/MemberView 유지; sample index는 DAT 이동, collection identity query 추가
- 기존 구조: model_ref, type_view
- 직접 의존: MDL; 목표 타깃: xtypes_r2_view (OBJECT)
- [설계 선언 헤더](contracts/VIEW.hpp)

```cpp
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
Status collection_identity(const TypeRef&, OperationBudget&, std::optional<CollectionDeclarationIdentity>&) noexcept;
// Bare arena TypeRef remains supported; metadata-bearing TypeRef must share the same arena.
```

기존 클래스/struct/중첩 기록 9개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::ResolvedTypeComparison` | `include/dds/xtypes/detail/TypeEquality.hpp` | RETAIN | `dds::xtypes::detail::ResolvedTypeComparison` |
| `dds::xtypes::detail::TypeRef` | `include/dds/xtypes/detail/TypeRef.hpp` | RETAIN | `dds::xtypes::detail::TypeRef` |
| `dds::xtypes::detail::AnnotationDescriptorCore` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::AnnotationDescriptorCore` |
| `dds::xtypes::detail::AnnotationDescriptorCore::Validated` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::AnnotationDescriptorCore::Validated` |
| `dds::xtypes::detail::DiscriminatorDescriptor` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::DiscriminatorDescriptor` |
| `dds::xtypes::detail::MemberView` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::MemberView` |
| `dds::xtypes::detail::MemberViewDescriptor` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::MemberViewDescriptor` |
| `dds::xtypes::detail::TypeDescriptorView` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::TypeDescriptorView` |
| `dds::xtypes::detail::TypeView` | `include/dds/xtypes/detail/TypeView.hpp` | RETAIN | `dds::xtypes::detail::TypeView` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/TypeEquality.hpp`
- `include/dds/xtypes/detail/TypeRef.hpp`
- `include/dds/xtypes/detail/TypeView.hpp`

### BLD_CORE

- 분류: 재사용 중심; TypeArenaBuilder 추출; TypeGraphDraft, TypeBuilderCore, descriptor/annotation 로직 재사용; 원자 publish 계약 보강
- 기존 구조: arena, dynamic_type
- 직접 의존: VIEW,MDL; 목표 타깃: xtypes_r2_bld_core (OBJECT)
- [설계 선언 헤더](contracts/BLD_CORE.hpp)

```cpp
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
Status publish_draft(detail::TypeGraphDraft&, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const CollectionDeclarationIdentity&, OperationBudget&) noexcept;
```

기존 클래스/struct/중첩 기록 25개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::AnnotationLiteral` | `include/dds/xtypes/detail/AnnotationLiteral.hpp` | RETAIN | `dds::xtypes::detail::AnnotationLiteral` |
| `dds::xtypes::detail::UnsupportedAnnotationLiteral` | `include/dds/xtypes/detail/AnnotationLiteral.hpp` | RETAIN | `dds::xtypes::detail::UnsupportedAnnotationLiteral` |
| `dds::xtypes::detail::AnnotationMemberInsertion` | `include/dds/xtypes/detail/AnnotationMemberInsertion.hpp` | RETAIN | `dds::xtypes::detail::AnnotationMemberInsertion` |
| `dds::xtypes::detail::AnnotationStringDescriptor` | `include/dds/xtypes/detail/AnnotationStringDescriptor.hpp` | RETAIN | `dds::xtypes::detail::AnnotationStringDescriptor` |
| `dds::xtypes::detail::Binary128Literal` | `include/dds/xtypes/detail/Binary128Literal.hpp` | RETAIN | `dds::xtypes::detail::Binary128Literal` |
| `dds::xtypes::detail::Binary128Literal::UInt` | `include/dds/xtypes/detail/Binary128Literal.hpp` | RETAIN | `dds::xtypes::detail::Binary128Literal::UInt` |
| `dds::xtypes::detail::DescriptorComparison` | `include/dds/xtypes/detail/DescriptorComparison.hpp` | RETAIN | `dds::xtypes::detail::DescriptorComparison` |
| `dds::xtypes::detail::DescriptorConstructionOptions` | `include/dds/xtypes/detail/DescriptorConstruction.hpp` | RETAIN | `dds::xtypes::detail::DescriptorConstructionOptions` |
| `dds::xtypes::detail::MemberConstructionOptions` | `include/dds/xtypes/detail/DescriptorConstruction.hpp` | RETAIN | `dds::xtypes::detail::MemberConstructionOptions` |
| `dds::xtypes::detail::UnsupportedDescriptorConstruction` | `include/dds/xtypes/detail/DescriptorConstruction.hpp` | RETAIN | `dds::xtypes::detail::UnsupportedDescriptorConstruction` |
| `dds::xtypes::detail::EnumeratedInsertionPlan` | `include/dds/xtypes/detail/DescriptorContext.hpp` | RETAIN | `dds::xtypes::detail::EnumeratedInsertionPlan` |
| `dds::xtypes::detail::MemberInsertionPlan` | `include/dds/xtypes/detail/DescriptorContext.hpp` | RETAIN | `dds::xtypes::detail::MemberInsertionPlan` |
| `dds::xtypes::detail::DescriptorTypeLink` | `include/dds/xtypes/detail/DescriptorProperties.hpp` | RETAIN | `dds::xtypes::detail::DescriptorTypeLink` |
| `dds::xtypes::detail::MemberDescriptorProperties` | `include/dds/xtypes/detail/DescriptorProperties.hpp` | RETAIN | `dds::xtypes::detail::MemberDescriptorProperties` |
| `dds::xtypes::detail::TypeDescriptorProperties` | `include/dds/xtypes/detail/DescriptorProperties.hpp` | RETAIN | `dds::xtypes::detail::TypeDescriptorProperties` |
| `dds::xtypes::detail::DraftMemberHandle` | `include/dds/xtypes/detail/TypeBuilderCore.hpp` | RETAIN | `dds::xtypes::detail::DraftMemberHandle` |
| `dds::xtypes::detail::TypeBuilderCore` | `include/dds/xtypes/detail/TypeBuilderCore.hpp` | RETAIN | `dds::xtypes::detail::TypeBuilderCore` |
| `dds::xtypes::detail::TypeBuilderFactoryCore` | `include/dds/xtypes/detail/TypeBuilderCore.hpp` | RETAIN | `dds::xtypes::detail::TypeBuilderFactoryCore` |
| `dds::xtypes::detail::TypeGraphDraft` | `include/dds/xtypes/detail/TypeGraphDraft.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphDraft` |
| `dds::xtypes::detail::TypeGraphDraft::AnnotationHandle` | `include/dds/xtypes/detail/TypeGraphDraft.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphDraft::AnnotationHandle` |
| `dds::xtypes::detail::TypeGraphDraft::Id` | `include/dds/xtypes/detail/TypeGraphDraft.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphDraft::Id` |
| `dds::xtypes::detail::TypeGraphDraft::PendingApplication` | `include/dds/xtypes/detail/TypeGraphDraft.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphDraft::PendingApplication` |
| `dds::xtypes::detail::TypeGraphDraft::Slot` | `include/dds/xtypes/detail/TypeGraphDraft.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphDraft::Slot` |
| `dds::xtypes::detail::TypeGraphDraft::State` | `include/dds/xtypes/detail/TypeGraphDraft.hpp` | RETAIN | `dds::xtypes::detail::TypeGraphDraft::State` |
| `dds::xtypes::detail::TypeArenaBuilder` | `include/dds/xtypes/detail/TypeArena.hpp` | MOVE | `dds::xtypes::detail::TypeArenaBuilder` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/AnnotationLiteral.hpp`
- `include/dds/xtypes/detail/AnnotationMemberInsertion.hpp`
- `include/dds/xtypes/detail/AnnotationStringDescriptor.hpp`
- `include/dds/xtypes/detail/Binary128Literal.hpp`
- `include/dds/xtypes/detail/BuiltinApplication.hpp`
- `include/dds/xtypes/detail/DescriptorComparison.hpp`
- `include/dds/xtypes/detail/DescriptorConstruction.hpp`
- `include/dds/xtypes/detail/DescriptorContext.hpp`
- `include/dds/xtypes/detail/DescriptorProperties.hpp`
- `include/dds/xtypes/detail/TypeArena.hpp`
- `include/dds/xtypes/detail/TypeBuilderCore.hpp`
- `include/dds/xtypes/detail/TypeGraphDraft.hpp`

### BLD_SCOPE

- 분류: 재사용 중심; scope/namespace/source declaration 및 annotation 해석 재사용
- 기존 구조: scope, scope_binding, declaration_model, foundation
- 직접 의존: BLD_CORE; 목표 타깃: xtypes_r2_bld_scope (OBJECT)
- [설계 선언 헤더](contracts/BLD_SCOPE.hpp)

```cpp
using detail::ScopeRegistry;
```

기존 클래스/struct/중첩 기록 32개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::ScopeArenaBuilder` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::ScopeArenaBuilder` |
| `dds::xtypes::detail::ScopedTypeModel` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::ScopedTypeModel` |
| `dds::xtypes::detail::SourceAnnotationDefinitionRef` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::SourceAnnotationDefinitionRef` |
| `dds::xtypes::detail::SourceAnnotationRef` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::SourceAnnotationRef` |
| `dds::xtypes::detail::SourceBitFlagRef` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::SourceBitFlagRef` |
| `dds::xtypes::detail::SourceBitfieldRef` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::SourceBitfieldRef` |
| `dds::xtypes::detail::SourceEnumLiteralRef` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::SourceEnumLiteralRef` |
| `dds::xtypes::detail::SourceTypeRef` | `include/dds/xtypes/detail/ScopeArena.hpp` | RETAIN | `dds::xtypes::detail::SourceTypeRef` |
| `dds::xtypes::detail::AnnotationDefinitionSite` | `include/dds/xtypes/detail/ScopeRegistry.hpp` | RETAIN | `dds::xtypes::detail::AnnotationDefinitionSite` |
| `dds::xtypes::detail::EnumLiteralSite` | `include/dds/xtypes/detail/ScopeRegistry.hpp` | RETAIN | `dds::xtypes::detail::EnumLiteralSite` |
| `dds::xtypes::detail::ScopeLimits` | `include/dds/xtypes/detail/ScopeRegistry.hpp` | RETAIN | `dds::xtypes::detail::ScopeLimits` |
| `dds::xtypes::detail::ScopeRegistry` | `include/dds/xtypes/detail/ScopeRegistry.hpp` | RETAIN | `dds::xtypes::detail::ScopeRegistry` |
| `dds::xtypes::detail::ScopeRegistry::LookupResult` | `include/dds/xtypes/detail/ScopeRegistry.hpp` | RETAIN | `dds::xtypes::detail::ScopeRegistry::LookupResult` |
| `dds::xtypes::detail::ScopeSymbol` | `include/dds/xtypes/detail/ScopeRegistry.hpp` | RETAIN | `dds::xtypes::detail::ScopeSymbol` |
| `dds::xtypes::detail::ScopeSession` | `include/dds/xtypes/detail/ScopeSession.hpp` | RETAIN | `dds::xtypes::detail::ScopeSession` |
| `dds::xtypes::detail::ScopedAnnotationDeclarationBuilder` | `include/dds/xtypes/detail/ScopedAnnotationDeclarations.hpp` | RETAIN | `dds::xtypes::detail::ScopedAnnotationDeclarationBuilder` |
| `dds::xtypes::detail::ScopedAnnotationDeclarationBuilder::Binding` | `include/dds/xtypes/detail/ScopedAnnotationDeclarations.hpp` | RETAIN | `dds::xtypes::detail::ScopedAnnotationDeclarationBuilder::Binding` |
| `dds::xtypes::detail::ScopedAnnotationDeclarations` | `include/dds/xtypes/detail/ScopedAnnotationDeclarations.hpp` | RETAIN | `dds::xtypes::detail::ScopedAnnotationDeclarations` |
| `dds::xtypes::detail::ScopedDeclarationModel` | `include/dds/xtypes/detail/ScopedDeclarationModel.hpp` | RETAIN | `dds::xtypes::detail::ScopedDeclarationModel` |
| `dds::xtypes::detail::ModuleAnnotationSite` | `include/dds/xtypes/detail/ScopedModuleAnnotations.hpp` | RETAIN | `dds::xtypes::detail::ModuleAnnotationSite` |
| `dds::xtypes::detail::ScopedModuleAnnotationBuilder` | `include/dds/xtypes/detail/ScopedModuleAnnotations.hpp` | RETAIN | `dds::xtypes::detail::ScopedModuleAnnotationBuilder` |
| `dds::xtypes::detail::ScopedModuleAnnotations` | `include/dds/xtypes/detail/ScopedModuleAnnotations.hpp` | RETAIN | `dds::xtypes::detail::ScopedModuleAnnotations` |
| `dds::xtypes::detail::SourceCompleteness` | `include/dds/xtypes/detail/SourceCompleteness.hpp` | RETAIN | `dds::xtypes::detail::SourceCompleteness` |
| `dds::xtypes::detail::SourceDefinitionOptions` | `include/dds/xtypes/detail/SourceCompleteness.hpp` | RETAIN | `dds::xtypes::detail::SourceDefinitionOptions` |
| `dds::xtypes::detail::SourceNamedMemberSite` | `include/dds/xtypes/detail/SourceNames.hpp` | RETAIN | `dds::xtypes::detail::SourceNamedMemberSite` |
| `dds::xtypes::detail::AnnotationSetting` | `include/dds/xtypes/detail/ScopeDefaults.hpp` | RETAIN | `dds::xtypes::detail::AnnotationSetting` |
| `dds::xtypes::detail::ModuleDefaultSettings` | `include/dds/xtypes/detail/ScopeDefaults.hpp` | RETAIN | `dds::xtypes::detail::ModuleDefaultSettings` |
| `dds::xtypes::detail::ModuleDefaultsRecord` | `include/dds/xtypes/detail/ScopeDefaults.hpp` | RETAIN | `dds::xtypes::detail::ModuleDefaultsRecord` |
| `dds::xtypes::detail::ScopeDefaults` | `include/dds/xtypes/detail/ScopeDefaults.hpp` | RETAIN | `dds::xtypes::detail::ScopeDefaults` |
| `dds::xtypes::detail::SourceUsageSettings` | `include/dds/xtypes/detail/SourceUsage.hpp` | RETAIN | `dds::xtypes::detail::SourceUsageSettings` |
| `dds::xtypes::detail::TopicAnnotation` | `include/dds/xtypes/detail/SourceUsage.hpp` | RETAIN | `dds::xtypes::detail::TopicAnnotation` |
| `dds::xtypes::detail::TypeUsageLimits` | `include/dds/xtypes/detail/SourceUsage.hpp` | RETAIN | `dds::xtypes::detail::TypeUsageLimits` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/ScopeArena.hpp`
- `include/dds/xtypes/detail/ScopeDefaults.hpp`
- `include/dds/xtypes/detail/ScopeRegistry.hpp`
- `include/dds/xtypes/detail/ScopeSession.hpp`
- `include/dds/xtypes/detail/ScopedAggregateResolver.hpp`
- `include/dds/xtypes/detail/ScopedAnnotationDeclarations.hpp`
- `include/dds/xtypes/detail/ScopedDeclarationModel.hpp`
- `include/dds/xtypes/detail/ScopedModuleAnnotations.hpp`
- `include/dds/xtypes/detail/ScopedTypeUsage.hpp`
- `include/dds/xtypes/detail/SourceCompleteness.hpp`
- `include/dds/xtypes/detail/SourceNames.hpp`
- `include/dds/xtypes/detail/SourceUsage.hpp`

### DAT

- 분류: 혼합; ScalarSample/StructureScalarSample, 슬롯/index/loan 검증 재사용; 모든 타입 storage, selector, staged mutation/loan 신규 확대
- 기존 구조: dynamic_data, type_view
- 직접 의존: VIEW,COMMON; 목표 타깃: xtypes_r2_dat (OBJECT)
- [설계 선언 헤더](contracts/DAT.hpp)

```cpp
struct LayoutAddress { std::uint64_t layout_id; std::uint32_t node; std::uint32_t slot; };
struct ValueAddress { std::uint64_t storage_id, instance_id; std::uint32_t slot; std::uint64_t epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; }; // ultimate base: signed/unsigned integer, string8/16
struct DiscriminatorSelector {};
using SelectorStep = std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
enum class AccessDirection { Read, Write };
enum class MemberLookupMode { ExistingOnly, AllowInsertReservation };
struct DataMemberHandle { std::uint64_t storage_id, view_id, serial, epoch; MemberId public_id; };
struct RuntimeMemberInfo {
    DataMemberHandle handle; TypeRef declared_type;
    std::optional<MemberId> declaration_id;
    bool present, key, optional;
};
Status validate_map_key(const TypeRef& key_type, const MapKey&, OperationBudget&) noexcept;
Status parse_map_key(const TypeRef& key_type, std::string_view, OperationBudget&, MapKey&) noexcept;
Status format_map_key(const TypeRef& key_type, const MapKey&, OperationBudget&, std::string&) noexcept;
Status convert_access_value(const TypeRef& declared_type, Kind api_kind, AccessDirection, const ScalarValue&, OperationBudget&, ScalarValue&) noexcept;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
enum class WriteIntentKind { Existing, OptionalCreate, Append, MapInsert, UnionSelect };
struct WriteIntent { WriteIntentKind kind; std::uint64_t storage_id, parent_instance_id, epoch; ValueSelector selector; };
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues = std::vector<InitialValue>;
struct BulkRequest { std::uint64_t start; std::size_t count; Kind kind; };
struct BulkResult { std::size_t needed, actual; }; // only published on Ok
Status validate_bulk_request(BulkRequest, std::size_t available, std::size_t capacity, OperationBudget&) noexcept;
enum class MutationKind { Write, Insert, Resize, Erase, SelectUnion, Clear, ClearAll, ClearNonKey, Replace };
enum class ClearMode { Value, All, NonKey };
struct LoanToken { std::uint64_t storage_id, view_id, parent_view_id, serial; };
struct LayoutSlot { MemberId member; std::uint32_t declaration_index, slot, child; bool optional, key; };
struct BitfieldSlot { MemberId member; std::uint32_t offset, width; Kind holder; };
struct LayoutNode { Kind kind; std::vector<LayoutSlot> slots; std::vector<BitfieldSlot> bitfields; std::vector<std::uint32_t> dimensions; std::uint64_t bound; std::optional<std::uint32_t> element, key, discriminator, related; };
class ValueLayout final {
public:
    static Status compile(const TypeRef&, OperationBudget&, ValueLayout&) noexcept;
    Status resolve_declared(MemberId, LayoutAddress&) const noexcept;
    TypeRef model_type() const noexcept;
    std::uint64_t identity() const noexcept;
    std::uint32_t root() const noexcept;
    const std::vector<LayoutNode>& nodes() const &;
    const std::vector<LayoutNode>& nodes() const && = delete;
    explicit operator bool() const noexcept;
private:
    struct State { TypeRef model; std::uint64_t layout_id, revision; std::uint32_t root; std::vector<LayoutNode> nodes; };
    std::shared_ptr<const State> state_;
};
struct AggregateValueSlots { std::vector<std::optional<std::uint64_t>> children; };
struct UnionValueSlots { ValueInput discriminator; std::optional<std::uint64_t> branch; };
struct CollectionValueSlots { std::vector<std::uint64_t> elements; };
struct MapValueEntry { MapKey key; std::uint64_t value_instance; };
struct MapValueSlots { std::vector<MapValueEntry> entries; };
struct BitValueSlots { std::vector<std::uint64_t> words; };
using InstancePayload = std::variant<ScalarValue,AggregateValueSlots,UnionValueSlots,CollectionValueSlots,MapValueSlots,BitValueSlots>;
struct InstanceRecord { std::uint64_t id, parent, epoch; std::uint32_t layout_node; bool alive; InstancePayload payload; };
struct LoanRecord { LoanToken token; ValueAddress address; bool active; };
struct LookupToken { DataMemberHandle handle; WriteIntent intent; };
struct DataAccessLimits { std::size_t max_live_instances, max_lookup_tokens, max_live_loans, max_storage_bytes; };
class NativeData;
class ConstBoundAccess;
class StagedWrite;
class LoanLease final {
public:
    LoanLease() noexcept = default;
    LoanLease(LoanLease&&) noexcept;
    LoanLease& operator=(LoanLease&&) noexcept;
    ~LoanLease() noexcept;
    LoanLease(const LoanLease&) = delete;
    LoanLease& operator=(const LoanLease&) = delete;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status return_loan(LoanLease&) noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status describe_member(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status resolve_member(const DataMemberHandle&, OperationBudget&, ValueSelector&) const noexcept;
    Status write_member(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status read_complex_copy(const ValueSelector&, OperationBudget&, NativeData&) const noexcept;
    Status write_complex_copy(const ValueSelector&, const NativeData&, OperationBudget&) noexcept;
    Status read_collection_as(const ValueSelector&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status replace_collection(const ValueSelector&, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    struct StorageState {
        ValueLayout layout;
        DataAccessLimits limits;
        std::size_t live_instances, retained_bytes;
        std::uint64_t storage_id, root_instance, next_instance, next_serial, revision;
        bool root_alive, mutation_in_progress;
        std::vector<InstanceRecord> instances;
        std::vector<LoanRecord> loans;
        std::vector<LookupToken> lookup_tokens;
    };
    std::shared_ptr<StorageState> pin_;
    ValueAddress address_{}; LoanToken token_{};
};
class NativeData final {
public:
    NativeData() noexcept = default;
    NativeData(NativeData&&) noexcept;
    NativeData& operator=(NativeData&&) noexcept;
    ~NativeData() noexcept;
    NativeData(const NativeData&) = delete;
    NativeData& operator=(const NativeData&) = delete;
    static Status create(const ValueLayout&, const InitialValues&, DataAccessLimits, OperationBudget&, NativeData&) noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status describe_member(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status resolve_member(const DataMemberHandle&, OperationBudget&, ValueSelector&) const noexcept;
    Status write_member(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status resolve_existing(const ValueSelector&, ValueAddress&, OperationBudget&) const noexcept;
    Status resolve_for_write(const ValueSelector&, WriteIntent&, OperationBudget&) const noexcept;
    Status apply_write(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status read_complex_copy(const ValueSelector&, OperationBudget&, NativeData&) const noexcept;
    Status write_complex_copy(const ValueSelector&, const NativeData&, OperationBudget&) noexcept;
    Status read_collection_as(const ValueSelector&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status replace_collection(const ValueSelector&, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status measure_bulk(const ValueSelector&, BulkRequest, std::size_t& needed, OperationBudget&) const noexcept;
    Status read_bulk(const ValueSelector&, BulkRequest, ValueInput*, std::size_t capacity, BulkResult&, OperationBudget&) const noexcept;
    Status resize(const ValueSelector&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const ValueSelector&, OperationBudget&) noexcept;
    Status select_union(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status return_loan(LoanLease&) noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status equals(const NativeData&, bool&, OperationBudget&) const noexcept;
    Status bind_read(const ValueLayout&, ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    Status replace_from_staging(NativeData&) noexcept;
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;
private:
    std::shared_ptr<LoanLease::StorageState> state_;
};
class ConstBoundAccess final {
public:
    Status read_slot(std::uint64_t instance_id, LayoutAddress, ValueInput&, OperationBudget&) const noexcept;
    Status root_instance(std::uint64_t&) const noexcept;
    Status resolve_child(std::uint64_t parent, LayoutAddress, std::optional<std::uint64_t>&, OperationBudget&) const noexcept;
    Status collection_count(std::uint64_t instance, std::size_t&, OperationBudget&) const noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept;
    Status map_entry(std::uint64_t instance, std::size_t index, MapKey&, std::uint64_t&, OperationBudget&) const noexcept;
    Status union_discriminator(std::uint64_t instance, ValueInput&, OperationBudget&) const noexcept;
private:
    friend class NativeData;
    std::shared_ptr<const LoanLease::StorageState> pin_;
    std::uint64_t layout_id_ = 0, revision_ = 0;
};
class StagedWrite final {
public:
    StagedWrite() noexcept = default;
    StagedWrite(StagedWrite&&) noexcept;
    StagedWrite& operator=(StagedWrite&&) noexcept;
    ~StagedWrite() noexcept;
    Status write_slot(std::uint64_t instance_id, LayoutAddress, const ValueInput&, OperationBudget&) noexcept;
    Status apply(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status root_instance(std::uint64_t&) const noexcept;
    Status prepare_child(std::uint64_t parent, LayoutAddress, std::uint64_t&, OperationBudget&) noexcept;
    Status clear_optional(std::uint64_t parent, LayoutAddress, OperationBudget&) noexcept;
    Status prepare_collection(std::uint64_t instance, std::size_t count, OperationBudget&) noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept;
    Status prepare_map_entry(std::uint64_t instance, const MapKey&, std::uint64_t&, OperationBudget&) noexcept;
    Status select_union(std::uint64_t instance, const ValueInput&, OperationBudget&) noexcept;
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    enum class Phase { Open, Committed, Aborted };
    struct State {
        std::shared_ptr<LoanLease::StorageState> target, candidate;
        std::uint64_t expected_storage_id, expected_layout_id, expected_revision;
        std::vector<std::uint64_t> affected_instances;
        Phase phase;
    };
    std::unique_ptr<State> state_;
};
// Non-owning, call-local views only; caller pins lifetime and excludes concurrent mutation.
using ConstDataView = std::variant<const NativeData*,const LoanLease*>;
Status equal_data_views(ConstDataView, ConstDataView, OperationBudget&, bool&) noexcept;
```

기존 클래스/struct/중첩 기록 16개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::ScalarSample` | `include/dds/xtypes/detail/ScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::NativeData` |
| `dds::xtypes::detail::StructureSampleLimits` | `include/dds/xtypes/detail/StructureScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::DataAccessLimits` |
| `dds::xtypes::detail::StructureScalarSample` | `include/dds/xtypes/detail/StructureScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::NativeData` |
| `dds::xtypes::detail::StructureScalarSample::Field` | `include/dds/xtypes/detail/StructureScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::InstanceRecord / AggregateValueSlots` |
| `dds::xtypes::detail::StructureScalarSample::InitialValue` | `include/dds/xtypes/detail/StructureScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::InitialValue` |
| `dds::xtypes::detail::StructureScalarSample::Loan` | `include/dds/xtypes/detail/StructureScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::LoanLease` |
| `dds::xtypes::detail::StructureScalarSample::State` | `include/dds/xtypes/detail/StructureScalarSample.hpp` | ADAPT | `dds::xtypes::design_r2::LoanLease::StorageState` |
| `dds::xtypes::detail::ArrayIndexLayout` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::ArrayIndexLayout::FlatIndex` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::SampleIndex` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::StructureSampleIndexView` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::StructureSlotLayout` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::StructureSlotLayout::MemberId` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::StructureSlotLayout::MemberIndex` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::StructureSlotLayout::SlotIndex` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |
| `dds::xtypes::detail::VariableCollectionIndexLayout` | `include/dds/xtypes/detail/TypeView.hpp` | ADAPT | `dds::xtypes::design_r2::ValueLayout / NativeData / LayoutAddress` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/ScalarSample.hpp`
- `include/dds/xtypes/detail/StructureScalarSample.hpp`
- `include/dds/xtypes/detail/TypeView.hpp`

### TOBJ_DTO

- 분류: 혼합; Complete/Minimal DTO 추출 및 wire field 정합화; profile, TypeInformation, immutable decoded records 확대
- 기존 구조: type_object
- 직접 의존: COMMON; 목표 타깃: xtypes_r2_tobj_dto (INTERFACE)
- [설계 선언 헤더](contracts/TOBJ_DTO.hpp)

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
struct ParsedTypeObjectSet { ObjectGraph graph; std::vector<std::vector<std::uint32_t>> scc_groups; };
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

기존 클래스/struct/중첩 기록 46개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::type_object_preview::MinimalAliasType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalAliasType` |
| `dds::xtypes::type_object_preview::MinimalAnnotationParameter` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalAnnotationParameter` |
| `dds::xtypes::type_object_preview::MinimalAnnotationType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalAnnotationType` |
| `dds::xtypes::type_object_preview::MinimalArrayType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalArrayType` |
| `dds::xtypes::type_object_preview::MinimalBitfield` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalBitfield` |
| `dds::xtypes::type_object_preview::MinimalBitflag` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalBitflag` |
| `dds::xtypes::type_object_preview::MinimalBitmaskType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalBitmaskType` |
| `dds::xtypes::type_object_preview::MinimalBitsetType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalBitsetType` |
| `dds::xtypes::type_object_preview::MinimalEnumeratedLiteral` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalEnumeratedLiteral` |
| `dds::xtypes::type_object_preview::MinimalEnumeratedType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalEnumeratedType` |
| `dds::xtypes::type_object_preview::MinimalMapType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalMapType` |
| `dds::xtypes::type_object_preview::MinimalSequenceType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalSequenceType` |
| `dds::xtypes::type_object_preview::MinimalStructMember` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalStructMember` |
| `dds::xtypes::type_object_preview::MinimalStructType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalStructType` |
| `dds::xtypes::type_object_preview::MinimalUnionMember` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalUnionMember` |
| `dds::xtypes::type_object_preview::MinimalUnionType` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalUnionType` |
| `dds::xtypes::type_object_preview::AppliedAnnotation` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::AppliedAnnotation` |
| `dds::xtypes::type_object_preview::AppliedAnnotationParameter` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::AppliedAnnotationParameter` |
| `dds::xtypes::type_object_preview::AppliedBuiltinMemberAnnotations` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::AppliedBuiltinMemberAnnotations` |
| `dds::xtypes::type_object_preview::AppliedBuiltinTypeAnnotations` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::AppliedBuiltinTypeAnnotations` |
| `dds::xtypes::type_object_preview::AppliedVerbatimAnnotation` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::AppliedVerbatimAnnotation` |
| `dds::xtypes::type_object_preview::BuiltinNumericValue` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::AnnotationParameterValue` |
| `dds::xtypes::type_object_preview::CompleteAliasType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteAliasType` |
| `dds::xtypes::type_object_preview::CompleteAnnotationParameter` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteAnnotationParameter` |
| `dds::xtypes::type_object_preview::CompleteAnnotationType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteAnnotationType` |
| `dds::xtypes::type_object_preview::CompleteArrayType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteArrayType` |
| `dds::xtypes::type_object_preview::CompleteBitfield` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteBitfield` |
| `dds::xtypes::type_object_preview::CompleteBitflag` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteBitflag` |
| `dds::xtypes::type_object_preview::CompleteBitmaskType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteBitmaskType` |
| `dds::xtypes::type_object_preview::CompleteBitsetType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteBitsetType` |
| `dds::xtypes::type_object_preview::CompleteComponentMemberId` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteComponentMemberId` |
| `dds::xtypes::type_object_preview::CompleteEnumeratedLiteral` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteEnumeratedLiteral` |
| `dds::xtypes::type_object_preview::CompleteEnumeratedType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteEnumeratedType` |
| `dds::xtypes::type_object_preview::CompleteHash` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteHash` |
| `dds::xtypes::type_object_preview::CompleteMapType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteMapType` |
| `dds::xtypes::type_object_preview::CompleteSequenceType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteSequenceType` |
| `dds::xtypes::type_object_preview::CompleteStructMember` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteStructMember` |
| `dds::xtypes::type_object_preview::CompleteStructType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteStructType` |
| `dds::xtypes::type_object_preview::CompleteTypeDetail` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteTypeDetail` |
| `dds::xtypes::type_object_preview::CompleteUnionMember` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteUnionMember` |
| `dds::xtypes::type_object_preview::CompleteUnionType` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::CompleteUnionType` |
| `dds::xtypes::type_object_preview::MinimalComponentMemberId` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalComponentMemberId` |
| `dds::xtypes::type_object_preview::MinimalHash` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::MinimalHash` |
| `dds::xtypes::type_object_preview::StringIdentifier` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::StringIdentifier` |
| `dds::xtypes::type_object_preview::TypeIdentifier` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::TypeIdentifier` |
| `dds::xtypes::type_object_preview::TypeIdentifier::PlainCollection` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::TypeIdentifier::PlainCollection` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/MinimalTypeObject.hpp`
- `include/dds/xtypes/detail/TypeObjectImport.hpp`

### TOBJ_PROJECT

- 분류: 혼합; 기존 native projection 및 EnumeratedProjection 재사용; source witness/양방향 identity projection 보강
- 기존 구조: type_object, arena
- 직접 의존: TOBJ_DTO,VIEW,TYPEID; 목표 타깃: xtypes_r2_tobj_project (OBJECT)
- [설계 선언 헤더](contracts/TOBJ_PROJECT.hpp)

```cpp
Status project_objects(const TypeRef&, EquivalenceSelection, const IdentityPolicy&, OperationBudget&, ObjectGraph&) noexcept;
Status plan_identity(const ObjectGraph&, EquivalenceSelection, OperationBudget&, IdentityPlan&) noexcept;
```

기존 클래스/struct/중첩 기록 1개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::type_object_preview::EnumeratedProjection` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | MOVE_ADAPT | `IdentityPlan / native projection witness` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/TypeObjectImport.hpp`

### TW

- 분류: 혼합; 기존 CDR codec/byte fixtures 재사용; sequence, canonical profile 및 exact/prefix 확대
- 기존 구조: CDR adapter CompleteXcdr2/MinimalXcdr2
- 직접 의존: TOBJ_DTO,CDR,COMMON; 목표 타깃: xtypes_r2_tw (OBJECT)
- [설계 선언 헤더](contracts/TW.hpp)

```cpp
Status encode_object(const TypeObject&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status encode_object_seq(const std::vector<TypeObject>&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_object_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&) noexcept;
Status decode_object_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&, std::size_t& consumed) noexcept;
Status decode_object_seq_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&) noexcept;
Status decode_object_seq_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&, std::size_t& consumed) noexcept;
```

기존 클래스/struct/중첩 기록 3개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::type_object_preview::CompleteXcdr2` | `adapters/dds_cdr/CompleteXcdr2.hpp` | ADAPT_SPLIT | `TW byte codec; TYPEID proof; TOBJ_IMPORT native publish` |
| `dds::xtypes::type_object_preview::MinimalXcdr2` | `adapters/dds_cdr/MinimalXcdr2.hpp` | ADAPT_SPLIT | `TW byte codec; TYPEID proof; TOBJ_IMPORT native publish` |
| `dds::xtypes::type_object_preview::MinimalXcdr2::DecodedIdentifier` | `adapters/dds_cdr/MinimalXcdr2.hpp` | ADAPT_SPLIT | `TW byte codec; TYPEID proof; TOBJ_IMPORT native publish` |

기존 파일 경로 (복수 소유 가능):
- `adapters/dds_cdr/CompleteXcdr2.hpp`
- `adapters/dds_cdr/MinimalXcdr2.hpp`

### TYPEID

- 분류: 혼합; 기존 MinimalProjection, MinimalEquivalence, MinimalDependencyValidator 재사용; SCC, closure proof, TypeInformation 신규
- 기존 구조: type_object
- 직접 의존: TW,TOBJ_DTO; 목표 타깃: xtypes_r2_typeid (OBJECT)
- [설계 선언 헤더](contracts/TYPEID.hpp)

```cpp
enum class OrderingEvidence { NotRequired, VerifiedSourceNames, Unproven };
struct EvidenceScope { EquivalenceSelection selection; OrderingEvidence ordering; CanonicalIdentityProfile profile; };
struct IdentityPolicy { CanonicalIdentityProfile profile; bool require_source_order_proof; };
// Only verify_closure may mint a nonempty handle. Incomplete input is never evidence.
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept = default;
    explicit operator bool() const noexcept;
    EvidenceScope scope() const noexcept;
    Status contains_root(const TypeIdentifier&, bool&) const noexcept;
    const ObjectGraph& graph() const &;
    const ObjectGraph& graph() const && = delete;
private:
    struct State { ObjectGraph graph; EvidenceScope scope; std::vector<IdentifierMapping> verified_mappings; std::vector<std::vector<std::uint32_t>> scc_groups; };
    std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
};
Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
Status finalize_identity(const ObjectGraph&, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&) noexcept;
struct TypeInformationRequest { TypeIdentifier minimal_root, complete_root; std::size_t max_advertised_dependencies; };
Status describe_information(const VerifiedTypeEvidence&, const TypeInformationRequest&, OperationBudget&, TypeInformation&) noexcept;
Status project_minimal(const ObjectGraph& complete, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&, std::vector<IdentifierMapping>&) noexcept;
Status verify_complete_minimal_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, bool&) noexcept;
Status find_verified_minimal(const VerifiedTypeEvidence&, const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) noexcept;
Status compare_minimal_identity(const VerifiedTypeEvidence&, const TypeIdentifier&, const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, bool&) noexcept;
```

기존 클래스/struct/중첩 기록 7개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::type_object_preview::CompleteToMinimalIds` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `pure Complete-to-Minimal projection + verified mapping` |
| `dds::xtypes::type_object_preview::MinimalDependencyValidator` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `verify_closure / compare_minimal_identity` |
| `dds::xtypes::type_object_preview::MinimalDependencyValidator::Edges` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `verify_closure / compare_minimal_identity` |
| `dds::xtypes::type_object_preview::MinimalDependencyValidator::Resolved` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `verify_closure / compare_minimal_identity` |
| `dds::xtypes::type_object_preview::MinimalEquivalence` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `verify_closure / compare_minimal_identity` |
| `dds::xtypes::type_object_preview::MinimalProjection` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `pure Complete-to-Minimal projection + verified mapping` |
| `dds::xtypes::type_object_preview::MinimalProjectionPolicy` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `pure Complete-to-Minimal projection + verified mapping` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/MinimalTypeObject.hpp`

### TOBJ_IMPORT

- 분류: 혼합; CompleteObjectImport 검증/metadata 재사용; verified-only input 및 transactional publish 추가
- 기존 구조: type_object
- 직접 의존: TOBJ_DTO,TYPEID,BLD_CORE; 목표 타깃: xtypes_r2_tobj_import (OBJECT)
- [설계 선언 헤더](contracts/TOBJ_IMPORT.hpp)

```cpp
Status import_complete(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) noexcept;
```

기존 클래스/struct/중첩 기록 3개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::CompleteObjectImport` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | ADAPT | `import_complete / private import transaction` |
| `dds::xtypes::detail::CompleteObjectImport::PendingApplication` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | ADAPT | `import_complete / private import transaction` |
| `dds::xtypes::type_object_preview::ImportPolicy` | `include/dds/xtypes/detail/TypeObjectImport.hpp` | ADAPT | `import_complete / private import transaction` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/TypeObjectImport.hpp`

### WIRE_SCHEMA

- 분류: 신규 중심; WireSchema, WireNode와 knowledge-bearing wire-only semantic graph 신규
- 기존 구조: type_object/VIEW 개념 활용
- 직접 의존: COMMON; 목표 타깃: xtypes_r2_wire_schema (INTERFACE)
- [설계 선언 헤더](contracts/WIRE_SCHEMA.hpp)

```cpp
enum class WireKind : std::uint8_t { Primitive, String, Enum, Bitmask, Bitset, Array, Sequence, Map, Structure, Union, Alias, Unsupported };
enum class WireExt { Final, Appendable, Mutable };
enum class DefaultKnowledge { Absent, Explicit, TypeDefault, Unknown };
struct WireDefault { DefaultKnowledge knowledge; std::optional<ScalarValue> value; };
enum class NameKnowledge { Absent, FullName, HashOnly };
struct WireName { NameKnowledge knowledge; std::string full_name; std::array<std::uint8_t,4> hash; };
struct WireFlags { bool key, optional, must_understand, external; std::uint8_t try_construct; };
struct WireCaseLabel { std::uint8_t type_kind; ScalarValue value; };
struct WireMember { MemberId id; std::uint32_t child, declaration_index; WireFlags flags; bool default_branch; std::vector<WireCaseLabel> labels; WireName name; WireDefault initial; };
struct WireLiteral { std::int32_t value; bool is_default; WireName name; };
struct WireBitflag { std::uint32_t position; WireName name; };
struct WireBitfield { std::uint32_t position, width; std::uint8_t holder_kind; WireName name; };
struct WireNode {
    WireKind kind; std::uint8_t type_kind; WireExt extensibility;
    bool extensibility_known; WireName name;
    std::optional<std::uint32_t> base, discriminator, element, key, related;
    WireFlags discriminator_flags, element_flags, key_flags;
    std::vector<WireMember> members; std::vector<WireLiteral> literals;
    std::vector<WireBitflag> bitflags; std::vector<WireBitfield> bitfields;
    std::vector<std::uint32_t> bounds; std::uint32_t bit_bound;
    bool declaration_order_known; WireDefault initial;
};
class WireSchema final {
public:
    explicit operator bool() const noexcept;
    const std::vector<WireNode>& nodes() const &;
    const std::vector<WireNode>& nodes() const && = delete;
    std::uint32_t root() const noexcept;
    static Status validate_graph(std::vector<WireNode>, std::uint32_t, OperationBudget&, WireSchema&) noexcept;
private:
    struct State { std::uint32_t root; std::vector<WireNode> nodes; };
    std::shared_ptr<const State> state_;
};
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### SCHEMA_NATIVE

- 분류: 신규 중심; TypeRef/TypeView 조회를 재사용하는 schema_from_type 신규
- 기존 구조: model_ref, type_view
- 직접 의존: WIRE_SCHEMA,VIEW; 목표 타깃: xtypes_r2_schema_native (OBJECT)
- [설계 선언 헤더](contracts/SCHEMA_NATIVE.hpp)

```cpp
Status schema_from_type(const TypeRef&, OperationBudget&, WireSchema&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### SCHEMA_EVIDENCE

- 분류: 혼합; MinimalEnumEvidence 일부 재사용; schema_from_evidence 및 unknown knowledge 처리 신규
- 기존 구조: type_object
- 직접 의존: WIRE_SCHEMA,TYPEID; 목표 타깃: xtypes_r2_schema_evidence (OBJECT)
- [설계 선언 헤더](contracts/SCHEMA_EVIDENCE.hpp)

```cpp
Status schema_from_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, WireSchema&) noexcept;
```

기존 클래스/struct/중첩 기록 1개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::type_object_preview::MinimalEnumEvidence` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `WireSchema enum evidence / knowledge` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/MinimalTypeObject.hpp`

### COMP_NATIVE

- 분류: 신규 중심; 일반 assignability 및 ConversionPlan 신규; 기존 equality는 동일 알고리즘이라고 가정하지 않음
- 기존 구조: model_ref TypeEquality 및 MinimalAssignability 참고
- 직접 의존: WIRE_SCHEMA,VIEW; 목표 타깃: xtypes_r2_comp_native (OBJECT)
- [설계 선언 헤더](contracts/COMP_NATIVE.hpp)

```cpp
enum class Verdict { Assignable, NotAssignable, Indeterminate };
struct AssignabilityPolicy { bool ignore_member_names, ignore_string_bounds, ignore_sequence_bounds, prevent_type_widening; };
struct CompatibilityResult { Verdict verdict; bool strong; std::vector<MemberId> path; };
enum class ConvertAction { Copy, Promote, Recurse, Default, Trim, Discard, Reject };
struct ConversionStep { std::optional<std::uint32_t> source_node, target_node; std::optional<MemberId> source_member, target_member; ConvertAction action; std::optional<std::uint32_t> nested_plan; std::uint8_t try_construct; };
struct ConversionNode { std::uint32_t source_node; TypeRef target_type; std::vector<ConversionStep> steps; };
class ConversionPlan final {
public:
    explicit operator bool() const noexcept;
    WireSchema source() const noexcept;
    TypeRef target() const noexcept;
    std::uint32_t root() const noexcept;
    const std::vector<ConversionNode>& nodes() const &;
    const std::vector<ConversionNode>& nodes() const && = delete;
private:
    struct State { WireSchema source; TypeRef target; AssignabilityPolicy policy; std::uint32_t root; std::vector<ConversionNode> nodes; };
    std::shared_ptr<const State> state_;
    friend Status compile_conversion(const WireSchema&,const TypeRef&,const AssignabilityPolicy&,OperationBudget&,ConversionPlan&) noexcept;
};
Status check_wire_assignability(const WireSchema& target, const WireSchema& source, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_assignability(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, ConversionPlan&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### COMP_EVIDENCE

- 분류: 혼합; MinimalAssignability의 evidence 비교 재사용/공통화; verified schema pair engine 위임
- 기존 구조: type_object
- 직접 의존: COMP_NATIVE,SCHEMA_EVIDENCE; 목표 타깃: xtypes_r2_comp_evidence (OBJECT)
- [설계 선언 헤더](contracts/COMP_EVIDENCE.hpp)

```cpp
Status check_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(const VerifiedTypeEvidence& target, const TypeIdentifier& target_id, const VerifiedTypeEvidence& source, const TypeIdentifier& source_id, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
```

기존 클래스/struct/중첩 기록 4개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::type_object_preview::MinimalAssignability` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `check_evidence_pair / SCHEMA_EVIDENCE / COMP_NATIVE` |
| `dds::xtypes::type_object_preview::MinimalAssignability::ActivePair` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `check_evidence_pair / SCHEMA_EVIDENCE / COMP_NATIVE` |
| `dds::xtypes::type_object_preview::MinimalAssignability::CollectionView` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `check_evidence_pair / SCHEMA_EVIDENCE / COMP_NATIVE` |
| `dds::xtypes::type_object_preview::MinimalAssignability::UnionIndex` | `include/dds/xtypes/detail/MinimalTypeObject.hpp` | ADAPT | `check_evidence_pair / SCHEMA_EVIDENCE / COMP_NATIVE` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/MinimalTypeObject.hpp`

### IR

- 분류: 혼합; FixedScalarKeyLayout 재사용; SerializationIR와 모든 타입 KeyProjection 신규
- 기존 구조: key_layout
- 직접 의존: WIRE_SCHEMA,COMMON; 목표 타깃: xtypes_r2_ir (OBJECT)
- [설계 선언 헤더](contracts/IR.hpp)

```cpp
enum class IROp { Primitive, String, Enum, Bitmask, Bitset, Struct, Union, Array, Sequence, Map, Alias, RecursiveRef };
struct IRMember { MemberId id; std::uint32_t source_declaration_index, child; WireFlags flags; bool default_branch; std::vector<WireCaseLabel> labels; };
struct IRNode { IROp op; std::uint32_t source_node; std::vector<IRMember> members; std::optional<std::uint32_t> base, discriminator, element, key, related, recursive_target; std::vector<std::uint32_t> bounds; };
class SerializationIR final {
public:
    static Status lower(const WireSchema&, SampleProjection, OperationBudget&, SerializationIR&) noexcept;
    explicit operator bool() const noexcept;
    WireSchema schema() const noexcept;
    SampleProjection projection() const noexcept;
    std::uint32_t root() const noexcept;
    const std::vector<IRNode>& nodes() const &;
    const std::vector<IRNode>& nodes() const && = delete;
private:
    struct State { WireSchema schema; SampleProjection projection; std::uint32_t root; std::vector<IRNode> nodes; };
    std::shared_ptr<const State> state_;
};
class KeyProjection final {
public:
    // Canonical KeyHash projection (1.3 §7.6.8), not a general KeyHolder type.
    static Status lower(const WireSchema&, OperationBudget&, KeyProjection&) noexcept;
    explicit operator bool() const noexcept;
    bool keyless() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { bool keyless; SerializationIR ir; };
    std::shared_ptr<const State> state_;
};
```

기존 클래스/struct/중첩 기록 2개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::FixedScalarKeyLayout` | `include/dds/xtypes/detail/FixedScalarKeyLayout.hpp` | ADAPT | `KeyProjection / SerializationIR; DAT-specific slot binding in DYN` |
| `dds::xtypes::detail::FixedScalarKeyLayout::Entry` | `include/dds/xtypes/detail/FixedScalarKeyLayout.hpp` | ADAPT | `KeyProjection / SerializationIR; DAT-specific slot binding in DYN` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/FixedScalarKeyLayout.hpp`

### SIZE

- 분류: 신규 중심; 공통 semantic maximum-size/hash branch proof 신규; byte sizing은 Core 사용
- 기존 구조: dds-cdr CdrSizeCalculator, 기존 fixed key sizing
- 직접 의존: IR,CDR; 목표 타깃: xtypes_r2_size (OBJECT)
- [설계 선언 헤더](contracts/SIZE.hpp)

```cpp
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
Status decide_key_hash(const KeyProjection&, OperationBudget&, KeySizeDecision&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### DYN

- 분류: 혼합; 기존 fixed-key CDR 경로 재사용; 범용 WirePlan, DynamicEncoder/Decoder 및 recursive frame 신규
- 기존 구조: CDR adapter FixedScalarKeyHash
- 직접 의존: IR,DAT,COMP_NATIVE,CDR,SIZE; 목표 타깃: xtypes_r2_dyn (OBJECT)
- [설계 선언 헤더](contracts/DYN.hpp)

```cpp
enum class Opcode { Value, AggregateBegin, AggregateEnd, Member, Optional, UnionBranch, CollectionBegin, CollectionEnd, Call, Return };
using InstructionIndex = std::uint32_t;
using EntryIndex = std::uint32_t;
struct Instruction { Opcode op; std::uint32_t ir_node; std::optional<InstructionIndex> next; std::optional<MemberId> id; std::optional<EntryIndex> child_entry; std::optional<std::uint32_t> branch_table, fixed_wire_size; std::optional<std::uint8_t> length_code; };
struct WireEntry { std::uint32_t ir_node; InstructionIndex first; };
struct BranchTarget { std::vector<WireCaseLabel> labels; std::uint32_t entry; bool is_default; };
struct BranchTable { std::vector<BranchTarget> entries; std::optional<std::uint32_t> no_match_exit; };
struct SlotBinding { InstructionIndex instruction; std::optional<LayoutAddress> address; std::optional<std::uint32_t> conversion_node; };
enum class BoundAction { Access, SkipWriterValue, DefaultReaderValue };
struct BoundCall { InstructionIndex instruction; std::uint32_t target_context; };
struct BindingContextNode { EntryIndex entry; std::optional<std::uint32_t> layout_node, conversion_node; BoundAction action; std::vector<SlotBinding> slots; std::vector<BoundCall> calls; };
struct ExecutionFrame { std::uint32_t context; InstructionIndex pc; std::optional<std::uint64_t> instance; std::size_t collection_index, collection_count; std::optional<InstructionIndex> return_pc; };
class WirePlan final {
public:
    static Status compile(const SerializationIR&, const ValidatedProfile&, OperationBudget&, WirePlan&) noexcept;
    SizeBound maximum_size() const noexcept;
    explicit operator bool() const noexcept;
    ValidatedProfile profile() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeBound maximum; EntryIndex entry; std::vector<WireEntry> entries; std::vector<Instruction> instructions; std::vector<BranchTable> branches; };
    std::shared_ptr<const State> state_;
};
class DynamicEncoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, OperationBudget&, DynamicEncoder&) noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    Status encode_atomic(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status encode_direct(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
private:
    struct State { WirePlan plan; ValueLayout layout; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
class DynamicDecoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) noexcept;
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_with_staging(ByteView, NativeData&, NativeData& staging, OperationBudget&) const noexcept;
private:
    struct State { WirePlan writer_plan; ValueLayout reader_layout; std::optional<ConversionPlan> conversion; ReceiveCompatibility compatibility; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
Status calculate_key_hash(const KeyProjection&, const NativeData&, OperationBudget&, KeyHash&) noexcept;
```

기존 클래스/struct/중첩 기록 1개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::FixedScalarKeyHash` | `adapters/dds_cdr/FixedScalarKeyHash.hpp` | ADAPT | `calculate_key_hash / SIZE::decide_key_hash / COMMON::finish_key_hash` |

기존 파일 경로 (복수 소유 가능):
- `adapters/dds_cdr/FixedScalarKeyHash.hpp`

### STAT

- 분류: 신규 중심; TypeTraits/MemberTraits/StaticCodec 및 생성된 typed direct CDR 신규
- 기존 구조: dds-cdr, 기존 design/interfaces draft는 참고
- 직접 의존: COMMON,CDR; 목표 타깃: xtypes_r2_stat (HEADER_TEMPLATE_PLUS_OBJECT)
- [설계 선언 헤더](contracts/STAT.hpp)

```cpp
template<class T> struct TypeTraits;
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status decode_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_with_staging(ByteView, const DecodePolicy&, T&, T&, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### FRONT_SPI

- 분류: 혼합; 기존 provider 계약 재사용/명시 주입; resolver, limits, ModelDocument 신규 보강
- 기존 구조: dynamic_type ExternalTypeSource
- 직접 의존: BLD_CORE,COMMON; 목표 타깃: xtypes_r2_front_spi (OBJECT)
- [설계 선언 헤더](contracts/FRONT_SPI.hpp)

```cpp
enum class TypeSyntax { Idl, Xml, Xsd, Json };
struct SourceText { std::string uri, text; };
struct ParseLimits { std::size_t source_bytes, path_bytes, include_count, type_count, include_depth; };
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; ParseLimits limits; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; };
class SourceResolver {
public:
    virtual ~SourceResolver() = default;
    virtual Status resolve(std::string_view, std::string_view, OperationBudget&, SourceText&) noexcept = 0;
};
class ExternalTypeSource {
public:
    virtual ~ExternalTypeSource() = default;
    virtual Status load_uri(std::string_view, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) const noexcept = 0;
    virtual Status load_document(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) const noexcept = 0;
};
// Provider is injected as an owning reference into full PSM composition; no global slot.
```

기존 클래스/struct/중첩 기록 4개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::ExternalTypeLimits` | `include/dds/xtypes/detail/ExternalTypeSource.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::ParseLimits` |
| `dds::xtypes::detail::ExternalTypeLoading` | `include/dds/xtypes/detail/ExternalTypeSource.hpp` | ADAPT | `explicit full facade provider context` |
| `dds::xtypes::detail::ExternalTypeSource` | `include/dds/xtypes/detail/ExternalTypeSource.hpp` | MOVE_ADAPT | `dds::xtypes::design_r2::ExternalTypeSource` |
| `dds::xtypes::detail::ExternalTypeSourceUnavailable` | `include/dds/xtypes/detail/ExternalTypeSource.hpp` | MOVE_ADAPT | `Status::Unsupported + PSM translation` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/ExternalTypeSource.hpp`

### FRONT_IDL

- 분류: 신규 중심; parse_idl 신규 구현; 기존 scoped model/build/annotation 재사용
- 기존 구조: scope, scope_binding, declaration_model
- 직접 의존: FRONT_SPI,BLD_SCOPE; 목표 타깃: xtypes_r2_front_idl (HOST_OBJECT)
- [설계 선언 헤더](contracts/FRONT_IDL.hpp)

```cpp
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### FRONT_XML

- 분류: 혼합; XmlTypeSource/Session, integer constants 및 expression 재사용; resolver와 bounds/원자 publish 보강
- 기존 구조: optional XML frontend
- 직접 의존: FRONT_SPI,BLD_SCOPE; 목표 타깃: xtypes_r2_front_xml (HOST_OBJECT)
- [설계 선언 헤더](contracts/FRONT_XML.hpp)

```cpp
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
```

기존 클래스/struct/중첩 기록 6개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::frontend::xml_detail::IntegerExpression` | `frontend/xml/IntegerExpression.hpp` | ADAPT | `dds::xtypes::frontend::xml_detail::IntegerExpression` |
| `dds::xtypes::frontend::xml_detail::IntegerValue` | `frontend/xml/IntegerExpression.hpp` | ADAPT | `dds::xtypes::frontend::xml_detail::IntegerValue` |
| `dds::xtypes::frontend::xml_detail::ScopedIntegerConstants` | `frontend/xml/ScopedIntegerConstants.hpp` | ADAPT | `dds::xtypes::frontend::xml_detail::ScopedIntegerConstants` |
| `dds::xtypes::frontend::(anonymous)::Session` | `frontend/xml/XmlTypeSource.cpp` | ADAPT | `dds::xtypes::frontend::(anonymous)::Session` |
| `dds::xtypes::frontend::(anonymous)::XmlStringDeleter` | `frontend/xml/XmlTypeSource.cpp` | ADAPT | `dds::xtypes::frontend::(anonymous)::XmlStringDeleter` |
| `dds::xtypes::frontend::XmlTypeSource` | `include/dds/xtypes/frontend/XmlTypeSource.hpp` | ADAPT | `dds::xtypes::frontend::XmlTypeSource` |

기존 파일 경로 (복수 소유 가능):
- `frontend/xml/IntegerExpression.hpp`
- `frontend/xml/ScopedIntegerConstants.hpp`
- `include/dds/xtypes/frontend/XmlTypeSource.hpp`

### GEN

- 분류: 신규 중심; Traditional/Modern 코드 생성기 신규
- 기존 구조: 기존 타입 모델/직렬화 IR 및 dds-cdr
- 직접 의존: FRONT_SPI,IR,SCHEMA_NATIVE,TOBJ_PROJECT,TYPEID,CDR,SIZE; 목표 타깃: xtypes_r2_gen (HOST_OBJECT)
- [설계 선언 헤더](contracts/GEN.hpp)

```cpp
enum class CppMapping { Traditional, Modern };
struct GeneratorOptions { CppMapping mapping; std::string namespace_prefix; IdentityPolicy identity; };
struct GeneratedFile { std::string path, text; };
Status generate_type(const TypeRef&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
Status generate(const ModelDocument&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### TXT

- 분류: 신규 중심; typed XML data 신규; JSON은 외부 선택 확장, XSD는 type frontend scope
- 기존 구조: XML frontend의 parser 경험, DAT
- 직접 의존: DAT; 목표 타깃: xtypes_r2_txt (OBJECT)
- [설계 선언 헤더](contracts/TXT.hpp)

```cpp
enum class DataSyntax { Xml, Json };
Status read_text(DataSyntax, std::string_view, NativeData&, OperationBudget&) noexcept;
Status write_text(DataSyntax, const NativeData&, OperationBudget&, std::string&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### API_COMMON

- 분류: 혼합; 기존 descriptor/binding core 재사용; 명시 context/epoch 및 Status mapping 추가
- 기존 구조: dynamic_type BindingFacade/BindingMapping
- 직접 의존: BLD_CORE,DAT,VIEW; 목표 타깃: xtypes_r2_api_common (OBJECT)
- [설계 선언 헤더](contracts/API_COMMON.hpp)

```cpp
struct BindingContext { Limits limits; DataAccessLimits data_limits; };
enum class BindingFailureKind { BadParameter, Precondition, Unsupported, OutOfResources, NoData, Error };
enum class BindingResultKind { ReturnCode, ReferenceOrNil, Predicate, ScalarValue };
struct BindingFailure { BindingFailureKind kind; Status native_status; };
Status translate_failure(Status, BindingResultKind, BindingFailure&) noexcept;
// Operation-specific nil/exception contract overrides generic classification; no false result on errors.
struct FactoryEpoch { std::uint64_t context, generation; };
enum class FactoryState { Active, Retired };
class FactoryContext final {
public:
    explicit FactoryContext(BindingContext);
    ~FactoryContext() noexcept;
    FactoryContext(const FactoryContext&) = delete;
    FactoryContext& operator=(const FactoryContext&) = delete;
    FactoryEpoch epoch() const noexcept;
    FactoryState state() const noexcept;
    Status retire() noexcept;
private:
    struct State;
    std::shared_ptr<State> state_;
};
// PSM singleton handle is a binding-owned context adapter, not a native global TypeArena.
// Native PSM dispatch; reference copies share owner/lease, not a second sample model.
class BindingDataReference final {
public:
    explicit operator bool() const noexcept;
    static Status make_root(NativeData&&, OperationBudget&, BindingDataReference&) noexcept;
    Status read(const DataMemberHandle&, Kind, OperationBudget&, ScalarValue&) const noexcept;
    Status write(const DataMemberHandle&, Kind, const ScalarValue&, OperationBudget&) noexcept;
    Status loan(const DataMemberHandle&, OperationBudget&, BindingDataReference&) noexcept;
    Status return_loan(BindingDataReference&) noexcept;
    Status clone(OperationBudget&, BindingDataReference&) const noexcept;
    Status equals(const BindingDataReference&, OperationBudget&, bool&) const noexcept;
    Status describe(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status read_complex(const DataMemberHandle&, OperationBudget&, BindingDataReference&) const noexcept;
    Status write_complex(const DataMemberHandle&, const BindingDataReference&, OperationBudget&) noexcept;
    Status read_values(const DataMemberHandle&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status write_values(const DataMemberHandle&, Kind, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(OperationBudget&, std::size_t&) const noexcept;
    TypeRef type() const noexcept;
private:
    std::variant<std::monostate,std::shared_ptr<NativeData>,std::shared_ptr<LoanLease>> owner_;
};
```

기존 클래스/struct/중첩 기록 11개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::detail::binding_candidate::DynamicType` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::DynamicType` |
| `dds::xtypes::detail::binding_candidate::DynamicType::FactoryPrimitiveTag` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::DynamicType::FactoryPrimitiveTag` |
| `dds::xtypes::detail::binding_candidate::DynamicTypeBuilder` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::DynamicTypeBuilder` |
| `dds::xtypes::detail::binding_candidate::DynamicTypeMember` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::DynamicTypeMember` |
| `dds::xtypes::detail::binding_candidate::FactoryCore` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::FactoryCore` |
| `dds::xtypes::detail::binding_candidate::VerbatimDescriptorValue` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::VerbatimDescriptorValue` |
| `dds::xtypes::detail::binding_candidate::traditional::DynamicTypeBuilderFactory` | `include/dds/xtypes/detail/BindingFacade.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::traditional::DynamicTypeBuilderFactory` |
| `dds::xtypes::detail::binding_candidate::traditional::AnnotationDescriptorOperations` | `include/dds/xtypes/detail/BindingMapping.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::traditional::AnnotationDescriptorOperations` |
| `dds::xtypes::detail::binding_candidate::traditional::MemberDescriptorOperations` | `include/dds/xtypes/detail/BindingMapping.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::traditional::MemberDescriptorOperations` |
| `dds::xtypes::detail::binding_candidate::traditional::TypeDescriptorOperations` | `include/dds/xtypes/detail/BindingMapping.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::traditional::TypeDescriptorOperations` |
| `dds::xtypes::detail::binding_candidate::traditional::VerbatimDescriptorOperations` | `include/dds/xtypes/detail/BindingMapping.hpp` | RETAIN | `dds::xtypes::detail::binding_candidate::traditional::VerbatimDescriptorOperations` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/detail/BindingFacade.hpp`
- `include/dds/xtypes/detail/BindingMapping.hpp`

### API_TRAD

- 분류: 혼합; 기존 DynamicType/Builder/Member/Descriptor 유지·보강; DynamicData 및 표준 support integration 추가; exact ABI OPEN
- 기존 구조: Traditional preview
- 직접 의존: API_COMMON; 목표 타깃: xtypes_r2_api_trad (OBJECT)
- [설계 선언 헤더](contracts/API_TRAD.hpp)

```cpp
// Public signature authority: audit/TRADITIONAL_SIGNATURES.tsv (182 records).
// Existing preview is preserved; actual DDS Core adapter binds public ref/allocator/error types.
struct TraditionalTypeReference { TypeRef native; };
struct TraditionalDataReference { BindingDataReference native; };
// Annex C methods delegate to API_COMMON/BLD_CORE/VIEW; no Modern dependency.
```

기존 클래스/struct/중첩 기록 11개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::traditional::AnnotationDescriptor` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::AnnotationDescriptor` |
| `dds::xtypes::traditional::DynamicType` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::DynamicType` |
| `dds::xtypes::traditional::DynamicTypeBuilder` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::DynamicTypeBuilder` |
| `dds::xtypes::traditional::DynamicTypeBuilderFactory` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::DynamicTypeBuilderFactory` |
| `dds::xtypes::traditional::DynamicTypeMember` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::DynamicTypeMember` |
| `dds::xtypes::traditional::MemberDescriptor` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::MemberDescriptor` |
| `dds::xtypes::traditional::TypeDescriptor` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::TypeDescriptor` |
| `dds::xtypes::traditional::VerbatimTextDescriptor` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::VerbatimTextDescriptor` |
| `dds::xtypes::traditional::preview_detail::Access` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::preview_detail::Access` |
| `dds::xtypes::traditional::preview_detail::StatusError` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::preview_detail::StatusError` |
| `dds::xtypes::traditional::preview_detail::TypeQueries` | `include/dds/xtypes/traditional/DynamicType.hpp` | ADAPT | `dds::xtypes::traditional::preview_detail::TypeQueries` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/traditional/DynamicType.hpp`

### API_MODERN

- 분류: 혼합; 기존 reference/annotation/collection/struct/union facade 재사용; DynamicData 및 PSM mapping 보강
- 기존 구조: Modern preview, psm2012_bridge
- 직접 의존: API_COMMON; 목표 타깃: xtypes_r2_api_modern (OBJECT)
- [설계 선언 헤더](contracts/API_MODERN.hpp)

```cpp
// Public source-level signature authority: audit/MODERN_SIGNATURES.ko.md.
// 2012 Reference/DELEGATE mapping is independent of Annex C.
struct ModernTypeDelegate { TypeRef native; };
struct ModernDataDelegate { BindingDataReference native; };
// 2012 value() wrappers use common typed access. Additional operations explicit extensions.
```

기존 클래스/struct/중첩 기록 51개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::core::xtypes::Annotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::Annotation` |
| `dds::core::xtypes::AnnotationKind_def` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::AnnotationKind_def` |
| `dds::core::xtypes::BitBoundAnnotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::BitBoundAnnotation` |
| `dds::core::xtypes::ExtensibilityAnnotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::ExtensibilityAnnotation` |
| `dds::core::xtypes::ExtensibilityKind_def` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::ExtensibilityKind_def` |
| `dds::core::xtypes::IdAnnotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::IdAnnotation` |
| `dds::core::xtypes::KeyAnnotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::KeyAnnotation` |
| `dds::core::xtypes::MustUnderstandAnnotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::MustUnderstandAnnotation` |
| `dds::core::xtypes::NestedAnnotation` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::NestedAnnotation` |
| `dds::core::xtypes::preview_detail::AnnotationAccess` | `include/dds/core/xtypes/Annotations.hpp` | ADAPT | `dds::core::xtypes::preview_detail::AnnotationAccess` |
| `dds::core::xtypes::CollectionType` | `include/dds/core/xtypes/CollectionTypes.hpp` | ADAPT | `dds::core::xtypes::CollectionType` |
| `dds::core::xtypes::MapType` | `include/dds/core/xtypes/CollectionTypes.hpp` | ADAPT | `dds::core::xtypes::MapType` |
| `dds::core::xtypes::SequenceType` | `include/dds/core/xtypes/CollectionTypes.hpp` | ADAPT | `dds::core::xtypes::SequenceType` |
| `dds::core::xtypes::TStringType` | `include/dds/core/xtypes/CollectionTypes.hpp` | ADAPT | `dds::core::xtypes::TStringType` |
| `dds::core::xtypes::DynamicType` | `include/dds/core/xtypes/DynamicType.hpp` | ADAPT | `dds::core::xtypes::DynamicType` |
| `dds::core::xtypes::DynamicType::Projection` | `include/dds/core/xtypes/DynamicType.hpp` | ADAPT | `dds::core::xtypes::DynamicType::Projection` |
| `dds::core::xtypes::MemberType` | `include/dds/core/xtypes/MemberType.hpp` | ADAPT | `dds::core::xtypes::MemberType` |
| `dds::core::xtypes::TPrimitiveType` | `include/dds/core/xtypes/PrimitiveTypes.hpp` | ADAPT | `dds::core::xtypes::TPrimitiveType` |
| `dds::core::xtypes::StructType` | `include/dds/core/xtypes/StructType.hpp` | ADAPT | `dds::core::xtypes::StructType` |
| `dds::core::xtypes::StructType::State` | `include/dds/core/xtypes/StructType.hpp` | ADAPT | `dds::core::xtypes::StructType::State` |
| `dds::core::xtypes::TypeKind` | `include/dds/core/xtypes/TypeKind.hpp` | ADAPT | `dds::core::xtypes::TypeKind` |
| `dds::core::xtypes::TypeKind_def` | `include/dds/core/xtypes/TypeKind.hpp` | ADAPT | `dds::core::xtypes::TypeKind_def` |
| `dds::core::xtypes::UnionCase` | `include/dds/core/xtypes/UnionCase.hpp` | ADAPT | `dds::core::xtypes::UnionCase` |
| `dds::core::xtypes::UnionType` | `include/dds/core/xtypes/UnionType.hpp` | ADAPT | `dds::core::xtypes::UnionType` |
| `dds::core::xtypes::UnionType::State` | `include/dds/core/xtypes/UnionType.hpp` | ADAPT | `dds::core::xtypes::UnionType::State` |
| `dds::xtypes::detail::psm2012::CollectionReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::CollectionReference` |
| `dds::xtypes::detail::psm2012::MapReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::MapReference` |
| `dds::xtypes::detail::psm2012::MemberReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::MemberReference` |
| `dds::xtypes::detail::psm2012::PlainMemberInput` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::PlainMemberInput` |
| `dds::xtypes::detail::psm2012::SequenceReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::SequenceReference` |
| `dds::xtypes::detail::psm2012::StringReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::StringReference` |
| `dds::xtypes::detail::psm2012::StructureReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::StructureReference` |
| `dds::xtypes::detail::psm2012::TypeReference` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::TypeReference` |
| `dds::xtypes::detail::psm2012::UnsupportedProjection` | `include/dds/xtypes/detail/Psm2012Reference.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::UnsupportedProjection` |
| `dds::xtypes::detail::psm2012::AnnotationInput` | `include/dds/xtypes/detail/Psm2012UnionAnnotation.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::AnnotationInput` |
| `dds::xtypes::detail::psm2012::PlainUnionCaseInput` | `include/dds/xtypes/detail/Psm2012UnionAnnotation.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::PlainUnionCaseInput` |
| `dds::xtypes::detail::psm2012::UnionCaseReference` | `include/dds/xtypes/detail/Psm2012UnionAnnotation.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::UnionCaseReference` |
| `dds::xtypes::detail::psm2012::UnionReference` | `include/dds/xtypes/detail/Psm2012UnionAnnotation.hpp` | MOVE_ADAPT | `dds::xtypes::detail::psm2012::UnionReference` |
| `dds::xtypes::detail::binding_candidate::modern::AnnotationDescriptorValue` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::AnnotationDescriptorValue` |
| `dds::xtypes::detail::binding_candidate::modern::BuilderReference` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::BuilderReference` |
| `dds::xtypes::detail::binding_candidate::modern::Error` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::Error` |
| `dds::xtypes::detail::binding_candidate::modern::InvalidArgumentError` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::InvalidArgumentError` |
| `dds::xtypes::detail::binding_candidate::modern::MemberDescriptorValue` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::MemberDescriptorValue` |
| `dds::xtypes::detail::binding_candidate::modern::MemberReference` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::MemberReference` |
| `dds::xtypes::detail::binding_candidate::modern::OutOfResourcesError` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::OutOfResourcesError` |
| `dds::xtypes::detail::binding_candidate::modern::PreconditionNotMetError` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::PreconditionNotMetError` |
| `dds::xtypes::detail::binding_candidate::modern::Reference` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::Reference` |
| `dds::xtypes::detail::binding_candidate::modern::ReferenceFactory` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::ReferenceFactory` |
| `dds::xtypes::detail::binding_candidate::modern::TypeDescriptorValue` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::TypeDescriptorValue` |
| `dds::xtypes::detail::binding_candidate::modern::TypeReference` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::TypeReference` |
| `dds::xtypes::detail::binding_candidate::modern::UnsupportedError` | `include/dds/xtypes/detail/BindingMapping.hpp` | MOVE_ADAPT | `dds::xtypes::detail::binding_candidate::modern::UnsupportedError` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/core/xtypes/Annotations.hpp`
- `include/dds/core/xtypes/CollectionTypes.hpp`
- `include/dds/core/xtypes/DynamicType.hpp`
- `include/dds/core/xtypes/MemberType.hpp`
- `include/dds/core/xtypes/PrimitiveTypes.hpp`
- `include/dds/core/xtypes/StructType.hpp`
- `include/dds/core/xtypes/TypeKind.hpp`
- `include/dds/core/xtypes/UnionCase.hpp`
- `include/dds/core/xtypes/UnionType.hpp`
- `include/dds/xtypes/detail/BindingMapping.hpp`
- `include/dds/xtypes/detail/Psm2012Reference.hpp`
- `include/dds/xtypes/detail/Psm2012TypeKind.hpp`
- `include/dds/xtypes/detail/Psm2012UnionAnnotation.hpp`

### API_INTEROP

- 분류: 재사용 중심; BindingInteropAccess 이동, native TypeRef 공유; 양 PSM 직접 변환
- 기존 구조: BindingInterop extension
- 직접 의존: API_TRAD,API_MODERN; 목표 타깃: xtypes_r2_api_interop (OBJECT)
- [설계 선언 헤더](contracts/API_INTEROP.hpp)

```cpp
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit projections only; no TypeObject import or byte serialization dependency.
```

기존 클래스/struct/중첩 기록 1개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::extensions::BindingInteropAccess` | `include/dds/xtypes/extensions/BindingInterop.hpp` | MOVE | `dds::xtypes::extensions::BindingInteropAccess` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/xtypes/extensions/BindingInterop.hpp`

### API_INTEROP_FULL

- 분류: 혼합; VerifiedCompleteType 재사용; 검증/수신/import와 dual PSM composition 분리
- 기존 구조: CompleteTypeObjectBinding extension
- 직접 의존: API_INTEROP,TOBJ_IMPORT,TW,TYPEID; 목표 타깃: xtypes_r2_api_interop_full (OBJECT)
- [설계 선언 헤더](contracts/API_INTEROP_FULL.hpp)

```cpp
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
```

기존 클래스/struct/중첩 기록 1개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::xtypes::extensions::VerifiedCompleteType` | `adapters/dds_cdr/include/dds/xtypes/extensions/CompleteTypeObjectBinding.hpp` | ADAPT | `dds::xtypes::design_r2::VerifiedCompleteType + existing PSM extension facade` |

기존 파일 경로 (복수 소유 가능):
- `adapters/dds_cdr/include/dds/xtypes/extensions/CompleteTypeObjectBinding.hpp`

### API_TRAD_FULL

- 분류: 신규 중심; 명시 provider/import composition 신규; 실제 parsing/build/verification은 하위 모듈 재사용
- 기존 구조: Traditional factory, ExternalTypeSource
- 직접 의존: API_TRAD,TOBJ_IMPORT,FRONT_SPI; 목표 타깃: xtypes_r2_api_trad_full (OBJECT)
- [설계 선언 헤더](contracts/API_TRAD_FULL.hpp)

```cpp
class TraditionalFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, ParseOptions, OperationBudget&, TraditionalFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    struct State {
        std::shared_ptr<FactoryContext> factory;
        std::shared_ptr<const ExternalTypeSource> provider;
        std::shared_ptr<SourceResolver> resolver;
        ParseOptions options;
    };
    std::shared_ptr<const State> state_;
};
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### API_MODERN_FULL

- 분류: 혼합; 기존 TypeProvider 이동; explicit provider context 및 verified import 연계
- 기존 구조: Modern TypeProvider
- 직접 의존: API_MODERN,TOBJ_IMPORT,FRONT_SPI; 목표 타깃: xtypes_r2_api_modern_full (OBJECT)
- [설계 선언 헤더](contracts/API_MODERN_FULL.hpp)

```cpp
class ModernFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, ParseOptions, OperationBudget&, ModernFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    struct State {
        std::shared_ptr<FactoryContext> factory;
        std::shared_ptr<const ExternalTypeSource> provider;
        std::shared_ptr<SourceResolver> resolver;
        ParseOptions options;
    };
    std::shared_ptr<const State> state_;
};
```

기존 클래스/struct/중첩 기록 2개:

| 기존 qualified name | 기존 파일 | 이관 후보 | 대응 위치 |
|---|---|---|---|
| `dds::core::xtypes::TypeProvider` | `include/dds/core/xtypes/TypeProvider.hpp` | MOVE_ADAPT | `dds::core::xtypes::TypeProvider` |
| `dds::core::xtypes::TypeProvider::Projection` | `include/dds/core/xtypes/TypeProvider.hpp` | MOVE_ADAPT | `dds::core::xtypes::TypeProvider::Projection` |

기존 파일 경로 (복수 소유 가능):
- `include/dds/core/xtypes/TypeProvider.hpp`

### LOOK

- 분류: 신규 중심; TypeLookupStore/assembly/continuation/SCC pin 신규
- 기존 구조: 기존 TypeObject validation 재사용
- 직접 의존: TYPEID; 목표 타깃: xtypes_r2_look (OBJECT)
- [설계 선언 헤더](contracts/LOOK.hpp)

```cpp
struct LookupPolicy { CanonicalIdentityProfile profile; std::size_t max_records, max_sessions, max_reply_items, max_retained_bytes, max_pinned_snapshots, max_pending_assemblies; std::uint64_t ttl_ticks; };
struct WireContinuation { Bytes bytes; }; // 1..32 when present; empty wire sequence maps to absent
struct LookupPeer { std::array<std::uint8_t,16> participant_guid; std::uint64_t incarnation; };
struct DependencyQuery { std::vector<TypeIdentifier> roots; std::optional<WireContinuation> continuation; };
struct DependencyPage { std::vector<TypeIdentifierWithSize> ids; std::optional<WireContinuation> continuation; };
struct TypeObjectQuery { std::vector<TypeIdentifier> roots; };
struct TypeObjectReply { std::vector<ObjectRecord> objects; std::vector<IdentifierMapping> mappings; };
struct AssemblyTicket { std::uint64_t store_incarnation, serial; };
class LookupAdvertisementLease final {
public:
    LookupAdvertisementLease() noexcept = default;
    LookupAdvertisementLease(LookupAdvertisementLease&&) noexcept;
    LookupAdvertisementLease& operator=(LookupAdvertisementLease&&) noexcept;
    ~LookupAdvertisementLease() noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
    friend class TypeLookupStore;
};
class TypeLookupStore final {
public:
    explicit TypeLookupStore(std::uint64_t store_incarnation, LookupPolicy);
    ~TypeLookupStore() noexcept;
    Status insert(const VerifiedTypeEvidence&, OperationBudget&) noexcept;
    Status find(const TypeIdentifier&, OperationBudget&, VerifiedTypeEvidence&) const noexcept;
    Status find_minimal_for_complete(const TypeIdentifier&, OperationBudget&, TypeIdentifier&) const noexcept;
    Status get_dependencies(const LookupPeer&, const DependencyQuery&, std::uint64_t now, OperationBudget&, DependencyPage&) noexcept;
    Status get_types(const TypeObjectQuery&, OperationBudget&, TypeObjectReply&) const noexcept;
    Status pin_advertisement(const std::vector<TypeIdentifier>&, OperationBudget&, LookupAdvertisementLease&) noexcept;
    Status begin_assembly(const LookupPeer&, const TypeObjectQuery&, std::uint64_t now, OperationBudget&, AssemblyTicket&) noexcept;
    Status stage_reply(AssemblyTicket, const LookupPeer&, const TypeObjectQuery&, const TypeObjectReply&, std::uint64_t now, OperationBudget&) noexcept;
    Status missing(AssemblyTicket, OperationBudget&, std::vector<TypeIdentifier>&) const noexcept;
    Status verify_and_publish(AssemblyTicket, const IdentityPolicy&, std::uint64_t now, OperationBudget&, VerifiedTypeEvidence&) noexcept;
    Status cancel(AssemblyTicket) noexcept;
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### REGISTRY

- 분류: 신규 중심; TypeRegistry/registration token, closure pin/batch 신규
- 기존 구조: TypeRef, TYPEID, LOOK
- 직접 의존: LOOK,VIEW,TOBJ_PROJECT; 목표 타깃: xtypes_r2_registry (OBJECT)
- [설계 선언 헤더](contracts/REGISTRY.hpp)

```cpp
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
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### SUP_STATIC

- 분류: 신규 중심; StaticTypeSupport<T> 신규; native model runtime에 의존하지 않음
- 기존 구조: STAT, dds-cdr
- 직접 의존: STAT; 목표 타깃: xtypes_r2_sup_static (HEADER_TEMPLATE_PLUS_OBJECT)
- [설계 선언 헤더](contracts/SUP_STATIC.hpp)

```cpp
template<class T> struct StaticTypeSupport {
    static std::string_view type_name() noexcept;
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status serialize(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status deserialize(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
};
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### SUP_DYNAMIC

- 분류: 신규 중심; DynamicTypeSupport 신규 composition; 자체 CDR 알고리즘 없음
- 기존 구조: DAT/DYN/TYPEID/REGISTRY
- 직접 의존: DYN,SCHEMA_NATIVE,REGISTRY,TOBJ_PROJECT,TYPEID; 목표 타깃: xtypes_r2_sup_dynamic (OBJECT)
- [설계 선언 헤더](contracts/SUP_DYNAMIC.hpp)

```cpp
class DynamicTypeSupport final {
public:
    static Status create(const TypeRef&, const ValidatedProfile&, const IdentityPolicy&, OperationBudget&, DynamicTypeSupport&) noexcept;
    Status create_sample(DataAccessLimits, OperationBudget&, NativeData&) const noexcept;
    Status serialize(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
    Status type_information(OperationBudget&, TypeInformation&) const noexcept;
private:
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; DynamicEncoder encoder; DynamicDecoder decoder; KeyProjection key; TypeInformation information; };
    std::shared_ptr<const State> state_;
};
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### SUP_CONVERT

- 분류: 신규 중심; static/native data 변환 bridge 신규
- 기존 구조: DAT/STAT/COMP_NATIVE
- 직접 의존: DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE; 목표 타깃: xtypes_r2_sup_convert (OBJECT)
- [설계 선언 헤더](contracts/SUP_CONVERT.hpp)

```cpp
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### MATCH

- 분류: 신규 중심; TypeConsistency policy, pending revision, representation negotiation 신규
- 기존 구조: MinimalAssignability, COMP_EVIDENCE, LOOK
- 직접 의존: LOOK,COMP_EVIDENCE; 목표 타깃: xtypes_r2_match (OBJECT)
- [설계 선언 헤더](contracts/MATCH.hpp)

```cpp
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
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

### DDS_COMPOSE

- 분류: 신규 중심; 4 builtin type registration 및 DDS lifecycle adapter 신규; DDS Core 전체를 XTypes에서 구현하지 않음
- 기존 구조: 기존 DDS 제품 통합 경계
- 직접 의존: SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY; 목표 타깃: xtypes_r2_dds_compose (OBJECT)
- [설계 선언 헤더](contracts/DDS_COMPOSE.hpp)

```cpp
enum class BuiltinTypeKind { String, KeyedString, Bytes, KeyedBytes };
struct BuiltinTypeDefinition { BuiltinTypeKind kind; std::string physical_name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct BuiltinTypeSet { std::array<BuiltinTypeDefinition,4> types; };
Status register_builtin_types(TypeRegistry&, const BuiltinTypeSet&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
// DDS participant enable is the owning lifecycle boundary; no partial publication.
```

직접 할당된 기존 클래스 기록 없음 (하위 모듈/자유 함수/과거 설계 초안 재사용 가능).

## 기존 14개 내부 CMake 모듈 대응

| 기존 | R2 |
|---|---|
| foundation | COMMON, FND_GRAPH, BLD_SCOPE |
| graph | FND_GRAPH |
| scope | BLD_SCOPE |
| arena | MDL, BLD_CORE |
| scope_binding | BLD_SCOPE |
| annotations | MDL, BLD_CORE |
| model_ref | VIEW |
| declaration_model | BLD_SCOPE |
| type_view | VIEW, DAT |
| key_layout | IR, DYN 및 SIZE 연계 |
| dynamic_data | DAT |
| dynamic_type | BLD_CORE, API_COMMON, FRONT_SPI, API_TRAD/API_MODERN 일부 |
| psm2012_bridge | API_MODERN |
| type_object | TOBJ_DTO, TOBJ_PROJECT, TYPEID, TOBJ_IMPORT, SCHEMA_EVIDENCE, COMP_EVIDENCE |

별도 기존 preview/adapters: Traditional → API_TRAD; Modern → API_MODERN/API_MODERN_FULL; XML → FRONT_XML; Complete/Minimal XCDR2 → TW; FixedScalarKeyHash → DYN; BindingInterop → API_INTEROP; CompleteTypeObjectBinding → API_INTEROP_FULL.

## 리뷰 및 전환 조건

기존 6개 GAP에 대응 후보 및 명시적 제한을 추가하고, 간소화 점검과 최종 59개 SVG 생성 완료. 독립 리뷰용 고정 자료는 review_final/README.ko.md. 실제 Core ABI 및 원문/소스 의미 전수 판단은 조건부이며 D1 No-Go. 59개 REVIEW도 independent closure가 아니라 concrete response candidate. 최종 리뷰/사용자 D1 Go 이후 실제 코드 이관 및 컴파일/시험. 기존 code 삭제는 parity 이후. 설계 폴더를 root에 일괄 복사하지 않는다. 이 문서는 새로운 구현이나 설계 계약 변경 없이 기존 자료를 정리한 설명이다.
