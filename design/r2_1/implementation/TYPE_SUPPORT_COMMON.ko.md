# DDS-XTypes R2.1 TypeSupport 공통 기반 계약 — OMG / RTI 7.7 대조

부모 3434e64be6d5db254a2ca29ec491323a1310304f. 사용자 승인: 공통 TypeSupport 상속, OMG 명칭 우선 및 RTI 7.7 호환 고려. [기존 TypeSupport 상세](TYPE_SUPPORT_DETAIL.ko.md), [교차 계약](CROSS_CONTRACT_REFINEMENT.ko.md), [resource/failure](RESOURCE_FAILURE_CONTRACT.ko.md) 보강. 실제 DDS Core 헤더/allocator/PSM ABI 미제공(S05), 기존 코덱 구현 유지. 11 관리 모듈 유지; SUP_COMMON은 M09 내부 중립 책임 1개(헤더 설계), 별도 DLL/타깃 강제 없음. 활성 41 nodes/87 edges(외부 CDR 포함), 전체 추적 manifest 42/94 incl historical GEN. 이전 41/89 및 40/82 수치는 그 시점 역사. 신규 제품 명칭 대신 DDS, DDS Core, dds-xtypes, dds-cdr, ddsgen 사용.

## 1. 근거와 공개 API 경계

기존 원문 감사 및 직전 대화에서 확인한 문서:
- [OMG DDS 1.4](https://www.omg.org/spec/DDS/1.4/PDF), §2.2.2.3.6, Figure 2.8: TypeSupport logical interface register_type(participant,type_name), get_type_name(), no standardized fields; specific FooTypeSupport.
- [OMG DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF), §7.6.6.1, Figure 32, Annex C: get_type(), Foo conversion operations create_sample(DynamicData), create_dynamic_sample(Foo), DynamicTypeSupport create_type_support/delete_type_support. DCR-016: nil/nested create fails, snapshot independence, delete nil no-op. TypeSupport public mapping is binding-specific; no claim all functions virtual/static in all PSMs.
- [RTI Traditional FooTypeSupport](https://community.rti.com/static/documentation/connext-dds/7.7.0/doc/api/connext_dds/api_cpp/structFooTypeSupport.html): static register/unregister, get_type_name, create/delete/copy_data, serialize_data_to_cdr_buffer[_ex], deserialize_data_from_cdr_buffer.
- [RTI DDSDynamicDataTypeSupport](https://community.rti.com/static/documentation/connext-dds/7.7.0/doc/api/connext_dds/api_cpp/classDDSDynamicDataTypeSupport.html): instance methods, get_data_type returns legacy TypeCode, not equivalent to standard DynamicType get_type; DynamicData has to_cdr_buffer/from_cdr_buffer/get_cdr_buffer/set_cdr_buffer. [RTI generated TypePlugin example](https://community.rti.com/static/documentation/connext-dds/7.7.0/doc/api/connext_dds/api_c/HelloWorldPlugin_8c-example.html): function pointers serializeFnc, deserializeFnc, getSerializedSampleSizeFnc, getSerializedSampleMaxSizeFnc, createSampleFnc, destroySampleFnc, copySampleFnc, instanceToKeyHashFnc etc. Public generated example, not proof of private implementation. Modern topic_type_support<T> / rti::topic::to_cdr_buffer and from_cdr_buffer are separate mapping.
이번 배치에서 원문/PDF/벤더 헤더 신규 대조는 하지 않았다. 이전 조사 결과를 계약 설계에 반영; final normative/ABI review remains.

| 표준 공개 명칭 | 내부 실행 / 연동 |
|---|---|
| register_type, get_type_name | DDS Core participant adapter, common support name |
| get_type | dynamic immutable TypeRef projection; static metadata verified/lazy projection through DDS_COMPOSE |
| create_sample(src DynamicData) | explicit SUP_CONVERT from_native_data, typed candidate |
| create_dynamic_sample(src Foo) | explicit SUP_CONVERT to_native_data, caller/configured target limits |
| create_type_support, delete_type_support | public DynamicTypeSupport factory/lifetime mapping; nil/nested and snapshot rules |
| unregister_type | vendor-compatible extension, Core lifecycle |
| serialize, deserialize, get_serialized_sample_size/max_size, get_key_hash, is_keyed, create_data, copy_data, delete_data | local internal common execution, not OMG-specified signatures |
| min-size, get_key_kind, serialize_key/deserialize_key, serialized sample/key→hash, initialize/finalize/reset | candidate optional adapter operations only when semantic need and existing Core seam verified; CanonicalKeyHash != general KeyHolder; no invented required virtuals |

Common TypeSupport here is internal C++ execution base in design_r2 namespace, distinct from public PSM TypeSupport surface. Traditional generated FooTypeSupport can retain static public wrappers; Modern typed traits remain independent. No duplicate internal plugin engine. If existing DDS Core TypePlugin already supplies equivalent type erasure/callback contract, bind these derived implementations via thin adapter or align base to existing interface, not double dispatch/duplicate registry. Public actual signatures/types/namespace ABI pending S05.

## 2. Class structure and binding

```mermaid
classDiagram
 class TypeSupport {
   <<abstract>>
   +serialize()
   +deserialize()
   +get_serialized_sample_size()
   +get_serialized_sample_max_size()
   +get_key_hash()
   +create_data()
   +copy_data()
   +delete_data()
 }
 class StaticTypeSupport~T~
 class DynamicTypeSupport
 class ConstSampleRef
 class SampleRef
 class OwnedSample
 class StaticCodec~T~
 class DynamicEncoder
 class DynamicDecoder
 class DDSCompose
 TypeSupport <|-- StaticTypeSupport
 TypeSupport <|-- DynamicTypeSupport
 TypeSupport ..> ConstSampleRef
 TypeSupport ..> SampleRef
 TypeSupport ..> OwnedSample
 StaticTypeSupport ..> StaticCodec
 DynamicTypeSupport --> DynamicEncoder
 DynamicTypeSupport --> DynamicDecoder
 DDSCompose ..> TypeSupport : optional public facade
```

SUP_COMMON depends only COMMON; no TypeRef, DAT, TypeObject, registry, IR or parser. StaticTypeSupport<T> retains old typed static methods and adds instance virtual overrides with distinct signatures, no code duplication. create binds exact ValidatedProfile + DecodePolicy, validated TypeTraits metadata including name, key presence and maximum size proof; no inference from sizeof(T) or type name. If unsupported trait/codec/default constructor, explicit failure/Unsupported. Static-only leaves SUP_COMMON/STAT/CDR; no TypeArena. get_type_name stable static metadata, dynamic state owns string; view valid while handle alive, empty handle returns empty name, Status APIs Precondition. DynamicTypeSupport retains immutable TypeRef/layout/WirePlan/encoder/decoder/BoundKeyHash; adds neutral execution overrides and optional default_data_limits for create_data. create_sample(InitialValues,limits) remains typed native API, not OMG conversion function. No per-sample support construction.

Binding identity is a shared opaque capability of the immutable local support State, not a type hash, TypeIdentifier or raw pointer identity alone. Copies sharing State accept same refs. Independently constructed support instances (even same schema/profile) require fresh typed binding; fail foreign binding. Same native model/layout alone cannot authorize unchecked void cast. Only concrete typed borrow_sample overloads or validated owned-sample borrow_data mint internal ConstSampleRef/SampleRef; no public constructor taking void*, no caller-provided identity. For DynamicData verify exact bound layout, sample authority and revision through existing DAT checks; static T actual C++ type supplied by trusted typed call. Nonempty output references replaced only after validation; stale/nil/foreign fails before cast. No RTTI-name compare, reinterpret unrelated samples, or arbitrary public raw memory API. References are synchronous borrowed call-local handles, external caller guarantees sample lifetime, address stability, and exclusion of concurrent mutation/deletion; cannot detect dangling external T if caller violates contract. No cross-thread/async storage of borrowed refs, no per-member virtual call. A support-binding pin alone does not keep external data alive. DDS Core must retain the actual sample owner during its operation. Cross-DLL allocator, module lifetime and RTTI ABI are not assumed.

OwnedSample is move-only owning internal handle; its creator installs allocator-aware typed deleter; sample destroyed before binding state. No delete on borrowed T; create_data rejects nonempty output, allocation/capability failure leaves prior output; dynamic needs configured DataAccessLimits and valid default initial state, otherwise Unsupported or defined default failure; explicit InitialValues through typed API. delete_data(empty) idempotent, foreign binding rejected unchanged, no allocation/operation budget required for release. No deleting while borrowed calls active (caller synchronization). OwnedSample destruction and move overwrite release via creator deleter, not caller CRT. copy_data validates both binding and actual owners, self-copy no-op only after validation; static typed stage+no-throw publish, native DAT destination-owned stage with existing limits; no raw memcpy for arbitrary nontrivial T or whole graph copy for scalar. Actual product pooling/reuse and allocator hooks S05; not new DDS HistoryCache.

Serialize/deserialize use bound full-sample profile and exact extent. Owning Bytes strong guarantee; bounded span written=0 and bytes unspecified on failure; pinned Core has no general writable borrow, A09 still open. get_serialized_sample_max_size returns Finite/Unbounded/Unknown, not fabricated 0. get_key_hash delegates existing bound decision; keyless Precondition, unprepared keyed Unsupported. Shared OperationBudget through adapter/codec, no reset/redundant per-field dispatch. Current DynamicDecoder remote writer conversion is explicit bind_reader; common deserialize is same-type binding only; remote evolution/representation negotiation bound by DDS Core before selecting appropriate receive adapter, not guessing from bytes or implicitly claiming all evolution paths supported.

```mermaid
sequenceDiagram
 participant W as DDS Writer/Reader
 participant T as TypeSupport base
 participant S as Concrete support
 participant C as Existing codec / dds-cdr
 W->>S: typed borrow or owned sample bind
 S-->>W: checked borrowed sample ref
 W->>T: serialize / deserialize / size / key
 T->>S: one sample-level virtual dispatch
 S->>S: check binding and sample authority
 S->>C: typed codec or bound DynamicPlan
 alt success
 C-->>W: status and completed output
 else failure
 C-->>W: error; no sample publication
 end
```

## 3. Public type projection / registration / lifetime

Standard get_type is a required public capability even for registered static type; codec-only static support remains lean. DDS_COMPOSE project_static_type consumes independently verified Complete/Minimal pair, validates domain/root/profile and local typed correspondence at trusted adapter boundary, imports existing Complete native graph through TOBJ_IMPORT when requested; never mint TypeRef solely from name/hash or Minimal. If complete metadata/required source witness unavailable, return explicit error; this means incomplete public conformance, not permission to silently return nil on valid supported request. Cache only immutable projection if measured/useful, per support/type authority; no automatic import on static serialize/register when metadata sufficient. No native model for codec-only usage. DDS_COMPOSE depends on SUP_CONVERT and TOBJ_IMPORT; public bridge delegates prior typed conversion, no duplicate serialization roundtrip or new algorithm. Typed conversion actual compatibility beyond same semantic type remains open; label restricted scope. Product public wrapper must provide exact PSM factory/return/refcount/participant signatures once verified.

create_type_support requires valid eligible non-nested DynamicType, owns immutable snapshot; nil/nested failure per existing DCR-016. Public delete_type_support(nil) no-op; nonnil handle release must not invalidate registered support or active endpoint, subject actual DDS PSM lifetime. DDS Core owns participant registration map and endpoint support reference, not XTypes duplicate participant. Repeated same support + same participant/name public registration success idempotent (one logical binding, no extra retained token/pin); conflicting identity/profile/implementation fails according to standard/product policy. Internal registry register_type can issue distinct tokens for explicit owners; adapter must not confuse token acquisitions with public idempotent repeat, uses one participant binding record and separate endpoint pins. Static metadata verified identity is not proof of typed codec behavior; still need trusted typed correspondence and S05. Same name different type not silently accepted; actual standard repeated registration equality/conflict scope and unregister while entities exist require exact PSM audit. Existing single/paired registration atomic and lookup lease contracts stay. Register/unregister must not call Core while holding native locks or publish incomplete evidence. No new registry.

```mermaid
stateDiagram-v2
 [*] --> Bound: validate profile and type
 Bound --> Registered: Core verified registration
 Registered --> Registered: idempotent same registration
 Registered --> Bound: successful unregister
 Registered --> EndpointPinned: create endpoint
 EndpointPinned --> Registered: release endpoint
 EndpointPinned --> EndpointPinned: existing pin remains until Core release
 Bound --> Released: final owner release
 Released --> [*]
```

State diagram is a logical lifecycle illustration, not exclusive single state for multiple participants/endpoints: actual reference counts and separate leases remain Core-owned. Public unregister prerequisites/endpoint lifecycle take precedence; do not infer forced unregister from diagram.

## 4. API naming and RTI compatibility

OMG name first where specified; local internal names above are RTI-inspired snake_case, not RTI ABI. RTI traditional static serialize_data_to_cdr_buffer / deserialize_data_from_cdr_buffer and DynamicData to_cdr_buffer / from_cdr_buffer are separate public compatibility wrappers; Modern rti::topic helper names similarly adapter layer. Do not force RTI-specific names into neutral byte engine or copy vendor-private plugin fields. get_cdr_buffer/set_cdr_buffer represent existing attached CDR, distinct from conversion; no implementation or zero-copy promise here. A09 next: actual borrowed vs owned serialized buffers, input lifetime/representation and key validation, no automatic deserialize/reserialize when pass-through can be proven safe. Current product TypePlugin/PSM and exact signatures remain blocked S05.

## 5. verification scope

SUP-COMMON-01 static/dynamic calls via base produce same profile bytes as typed paths; 02 wrong support/nil/foreign refs fail before cast, copy shared binding vs independent bind; 03 const/mutable and owned/borrowed lifetime/creator deleter, default/unknown failures; 04 actual size/max/key and strong/raw output contracts, profile mismatch; 05 public standard get_type and lazy static projection, nested/nil factory, create_sample/create_dynamic_sample conversions; 06 idempotent participant registration vs independent token/endpoint pin; 07 standalone static consumer without DAT/IR/discovery/GEN; 08 sample-level virtual overhead and 64KiB+ copies, existing vendor and manual static fixtures; 09 actual Core TypePlugin/Traditional/Modern ABI. No compile/test/CI. A05/S05/A07 actual product adapter and registration proof remain; A09 next. D1 NO-GO. Existing source and pinned dds-cdr unchanged.

## 2026-12-13 공개 TypeSupport 및 print/CDR 보강

[공개 API/print/CDR 상세](TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md)가 최신 계약. PublicTypeSupport/Foo/Dynamic logical declarations cover OMG functions; internal neutral TypeSupport data_to_string/print_data, bounded sink; CDR conversion vs optional attachment, owned exchange/read borrow/copy fallback. No extra dependency, active 41/87. Actual PSM/ABI S05, compatible nonidentical conversion, persistent attachment owner quota, raw pass-through and tests OPEN. 제품/Core/CMake 불변, compile/test 없음. D1 NO-GO.
