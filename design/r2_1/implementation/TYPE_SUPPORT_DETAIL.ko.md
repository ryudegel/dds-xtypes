# R2.1 TypeSupport 상세 설계 — native codec / DDS composition 분리

부모 a3f1b7a56c734e7dc4f6d60b41d53d7d1c162e90. [기존 경계](TYPE_SUPPORT_BOUNDARIES.ko.md), [DDS History](DDS_HISTORY_BOUNDARY.ko.md), [Serialization](SERIALIZATION_DETAIL.ko.md), [Discovery](TYPE_DISCOVERY_DETAIL.ko.md), [DCR-016](../../r2/DCR_016_KEY_PSM_BUILTINS.ko.md), [DCR-017](../../r2/DCR_017_ORIGINAL_REVIEW_CORE_CONTRACTS.ko.md) 보강. DDS-XTypes 1.3 §7.6.5/.6/.8 및 Annex E는 기존 감사 기준. 실제 DDS ABI/제품 헤더 미제공, 규범 원문 신규 대조 없음. S05/S07/S08/S09/S11 등 미결 및 D1 NO-GO.

## 1. 책임과 기존 코드

| 기능 | 재사용/보강 |
|---|---|
| StaticTypeSupport/StaticCodec | 기존 PrimitiveArrayXcdr2/PrimitiveSequenceXcdr2, fixed scalar key writer, 직접 작성 typed metadata/traits. GEN 실행 의존 없음. |
| DynamicTypeSupport | 기존 Int32/Boolean typed binding 및 TypeRef snapshot check, DAT layout, IR/WirePlan, DynamicEncoder/Decoder 재사용. 새로운 CDR 엔진 없음. |
| SUP_CONVERT | 기존 typed access/staged replacement; explicit static-native bridge. 자동 CDR roundtrip 없음. |
| DDS_COMPOSE | 기존 VerifiedCompleteType의 verified import 및 PSM projection 경험; TYPEID/TOBJ_PROJECT/REGISTRY/LOOK/MATCH를 재사용하여 제품 adapter 구성. VerifiedCompleteType는 현재 preview extension이지 DDS TypeSupport ABI가 아님. |

기존 SUP_DYNAMIC 설계가 REGISTRY/TOBJ_PROJECT/TYPEID를 직접 포함해 codec-only 사용에도 discovery/identity를 강제했다. 수정: native facade는 DYN/SCHEMA_NATIVE만 의존, TypeInformation 및 register_type에 필요한 metadata preparation은 DDS_COMPOSE로 옮긴다. 41 논리 책임/12 관리 모듈 유지, class/file 수 증가 목표 없음. 기존 draft signature 변경이며 제품 public ABI 변경 아님. SUP_STATIC은 STAT→COMMON/CDR만 참조, generated-code 소비 계약은 유지하되 GEN은 DEFERRED_GEN. DDS Core의 기존 타입 지원/등록 wrapper를 대체하지 않고 실제 adapter seam에서 연결한다.

```mermaid
classDiagram
 class StaticTypeSupport
 class StaticCodec
 class DynamicTypeSupport
 class DynamicEncoder
 class DynamicDecoder
 class ValueLayout
 class NativeData
 class TypeAdvertisement
 class TypeRegistry
 class DDSCompose
 class CdrCore
 StaticTypeSupport ..> StaticCodec
 StaticCodec ..> CdrCore
 DynamicTypeSupport --> ValueLayout
 DynamicTypeSupport --> DynamicEncoder
 DynamicTypeSupport --> DynamicDecoder
 DynamicTypeSupport ..> NativeData : caller-owned sample
 DynamicEncoder ..> CdrCore
 DynamicDecoder ..> CdrCore
 DDSCompose ..> DynamicTypeSupport
 DDSCompose ..> StaticTypeSupport
 DDSCompose ..> TypeAdvertisement
 DDSCompose ..> TypeRegistry
```

## 2. DynamicTypeSupport의 immutable native facade

- create(TypeRef,DynamicSupportOptions): nonnil immutable root snapshot, nested root legality 및 지원 종류, explicit FullSample profile, receive options 검증. nested type으로 독립 TypeSupport를 생성할 수 있는 범위는 §7.6.6 기존 audit와 PSM 계약 검토 전 확정하지 않는다. TypeRef→WireSchema→IR→WirePlan/SizeProof, ValueLayout compile, same-type encoder/decoder bind. 중간 결과는 private candidate; 모든 요청 capability가 성공한 뒤 state publish. TypeObject/hash/registry 불필요. profile마다 독립 handle을 caller가 보유하며 endian/map/encoding 자동 선택·변경 금지. default/nil handle은 Precondition 또는 public nil mapping.
- create_sample(InitialValues,DataAccessLimits)는 NativeData::create에 위임. no-values overload는 빈 InitialValues. required Unknown default는 caller가 지원된 값을 제공하지 않으면 명시 오류; default 값을 임의 0으로 합성 금지. owner/account는 sample별 독립. Support는 layout/plan을 공유하지만 샘플 자체, 샘플 리스트, HistoryCache, loan pool을 보유하지 않는다. sample/plan snapshot 불일치는 cast 또는 name match로 우회 금지.
- size는 실제 값의 정확한 serialized bytes, maximum_size는 schema+profile의 SizeBound. Unknown/Unbounded를 0으로 대체하지 않는다. CDR encoded size와 동일 framing/padding. key_hash는 prepare_key_hash=true에서만 지원하며 create 시 KeyProjection 생성; keyless는 별도 keyless 상태, 실제 hash 요청은 Precondition. key proof 실패는 기존 SIZE 결과로 반환, 현재 sample 크기로 mode 선택 금지. key 미준비는 Unsupported; 이미 요청한 key capability 실패를 silently ignore하지 않는다. key proof의 실행 시점은 SIZE와 동일 권위 사용.
- serialize는 existing encode_atomic, serialize_into는 bounded output seam (기존 encode_direct 계약을 소비하되 현재 고정 Core의 owned output→checked copy 또는 Unsupported). deserialize는 same-type exact wire profile, prefix 함수는 explicit transport extent/검증된 bare grammar. receive compatibility는 trusted configuration, wire retry로 추정 금지. bind_reader는 verified writer WirePlan, explicit ConversionPlan, target layout 및 reader policy/profile 일치 확인 후 immutable DynamicDecoder 반환. 실제 COMP proof 및 DYN binding 책임 유지. TypeSupport가 MATCH 결정/remote lookup를 수행하지 않는다. writer plan과 source schema/profile이 다른 경우 실패. Core가 endpoint별 bound decoder를 소유 가능; Support에 무제한 plan cache를 추가하지 않는다.
- state는 immutable; 호출별 budget/temporary CDR buffer/staging 분리. 동일 sample의 mutable 호출 외부 직렬화 계약 유지. 출력과 input이 alias하는 경우 기존 CDR/DAT 경계에 맞춰 검사/거부. support 객체의 copy는 동일 state 공유, destroy는 사용 중인 sample/layout과 별개. 실제 public refcount/allocator/CRT/exception mapping은 S05.

```mermaid
sequenceDiagram
 participant A as Caller
 participant S as DynamicTypeSupport
 participant P as IR / WirePlan
 participant N as NativeData
 participant C as dds-cdr
 A->>S: create(type, explicit profile, options)
 S->>P: schema / lower / proof / bind
 P-->>S: immutable plan
 S-->>A: support handle
 A->>S: create_sample(initial values, limits)
 S->>N: create independent value owner
 N-->>A: sample
 A->>S: serialize or size
 S->>C: bound encoder and Core
 C-->>A: bytes / status
 A->>S: deserialize exact
 S->>N: begin target stage via decoder
 S->>C: checked decode
 alt full success
 S->>N: commit stage
 else error
 S->>N: abort
 end
```

## 3. StaticTypeSupport

TypeTraits<T>/MemberTraits<T,Id>/StaticCodec<T> specialization 계약을 사용. 초기 static fixture는 기존 primitive codec와 hand-authored C++ struct/traits. TypeTraits는 native layout reinterpretation/sizeof를 wire size로 취급하지 않는다. declared semantic kind, profile support, typed field read/write, bounds/key and size proof metadata를 일치 검증. immutable type_name string lifetime, no dangling string_view. 모든 static 함수는 same Core alignment, XCDR framing and error guarantees를 적용. StaticTypeSupport은 기능 호출 thin wrapper이며 등록, DynamicData, TypeArena, TypeObject, parser, GEN 링크 금지.

serialize/deserialize exact는 profile-bound; static decode는 independent typed candidate와 allocator-aware no-throw final publication을 요구. 외부 staging을 넘기는 경우 self/alias, allocator mismatch, existing state preservation 검사. commit 가능한 swap/move가 입증되지 않는 arbitrary T에는 Unsupported; 예외를 noexcept 경계에서 status로 매핑. raw caller span 실패 written=0, bytes unspecified; owned Bytes 및 T output strong guarantee. 직접 외부 Core buffer 지원은 별도 승인 전 미확정. static metadata와 native TypeRef가 필요한 제품 registration/bridge는 compose 쪽 선택 dependency. static runtime alone에 full metadata model 강제 금지.

## 4. SUP_CONVERT 명시적 bridge

첫 범위는 검증된 동일 semantic type. typed traits와 target/source NativeData type/layout의 exact semantic correspondence 및 declared member IDs/kinds/shape를 확인. native snapshot이 다른 경우 단순 이름/sizeof 비교 금지. bridge adapter가 기존 model/semantic equality로 provenance를 확인하며 unknown이면 InsufficientInformation. static field→DAT staged write 및 DAT const access→typed candidate; primitive collection은 기존 typed block/checked span 경로. optional absent/union active branch/map key/default/UTF 및 bounds를 양쪽 계약에 따라 보존. CDR bytes를 중간 데이터로 쓰는 자동 roundtrip, pointer-cast, implicit coercion 금지. 변환 대상은 caller-owned; publish는 complete validated target에만. evolving types는 COMP ConversionPlan을 소비하는 별도 명시 bridge를 설계·승인하기 전 지원하지 않음. static-only 소비자는 SUP_CONVERT를 link하지 않는다.

## 5. DDS_COMPOSE: type advertisement, registration, builtins

- prepare_type_advertisement(native,identity,cap): TYPEID/TOBJ_PROJECT의 기존 project_objects→plan_identity→finalize_identity→verify_closure 및 ordinary paired proof를 호출. 두 domain의 root/closure와 scoped mapping이 확인되면 describe_information. TypeAdvertisement는 준비 결과(owning TypeRef 및 verified handles), 자체가 proof mint 또는 registration token은 아님. public fields 변경 여부를 신뢰하지 않고 store/registry가 root/domain/profile/native relation을 재검사. ordinary nonempty closure 및 SCC 미완 영역은 explicit Unsupported/InsufficientInformation. 성공 조건은 등록 자체가 아니라 metadata 준비 성공. 제품이 legacy name-only 등록을 허용하는지 S05/S13 확인 전 강제하지 않는다.
- Core가 같은 participant의 기존 registry/evidence store를 주입. verified closure admission과 mapping publication, complete/minimal 광고 root에 대한 독립 lease 준비, registry native-root proof 및 registration token 확보 뒤 DDS 실제 등록/광고를 publish. 완전한 양쪽 root pin을 확보하기 전 paired TypeInformation 광고 금지. 기존 REGISTRY의 single-root pin만으로 Minimal domain lifetime을 주장하지 않는다. 실패 시 새 registration 및 준비 pin을 해제; 이미 독립적으로 입장한 verified cache는 기존 DISCOVERY 계약에 따라 남을 수 있음. 외부 DDS Core side effect atomicity는 실제 product adapter 계약 필요. Core registration 및 endpoint lifetime 유지, unregister 후 endpoint pin 별개.
- builtins는 기존 DCR-016 감사 후보 DDS::String / KeyedString / Bytes / KeyedBytes. APPENDABLE, unbounded string/octet sequence 및 key flag, exact physical name, autoid/MemberId semantics와 verified root 확인. IDL escaped _String token과 native name 구분. 4개 모두 준비한 후 TypeRegistry::register_batch 하나 사용. 기존 DDS builtins가 이미 있으면 exact identity/profile 검증 후 재사용 adapter; 별도 중복 등록 금지. 생성기 의존하지 않고 hand-authored reviewed type metadata/fixtures로 1차 준비, 실제 wire identity golden 및 S11 승인 전 conformant 주장 금지. DDS Core participant enable/teardown이 owning lifecycle. Annex E array offset/length validation 및 sample writer/reader overload는 Core 책임.
- DDS/DSS integration convenience names to_cdr_buffer/from_cdr_buffer/get_cdr_buffer/set_cdr_buffer는 표준 API로 단정하지 않는다. serialized output/input 방향, buffer ownership, encapsulation, extent, allocator and lifetime을 명시한 별도 public extension/adapter 후보. 기존 RTI/DDS compatibility signature와 실제 제품 API 확인 후 LanguageBinding/S05에서 결정. 이번 배치는 새 공개 명칭을 확정하지 않는다.

```mermaid
sequenceDiagram
 participant C as DDS Core
 participant A as DDS Compose
 participant T as TYPEID
 participant L as Injected LookupStore
 participant R as TypeRegistry
 C->>A: prepare native type advertisement
 A->>T: project / finalize / verify both domains
 T-->>A: verified handles and paired proof
 A-->>C: prepared metadata or error
 C->>L: admit verified metadata and mappings
 C->>L: prepare advertisement pin for both roots
 C->>R: register verified native/root
 alt all validations and Core registration succeed
 C->>C: publish DDS registration and advertisement
 else failure
 C->>R: undo new registration if created
 C->>L: release prepared pins
 end
```

## 6. 설계 검증 계획 및 보류

SUP-R21-01 same snapshot reuse/profile mismatch/nil; 02 independent samples/required Unknown init; 03 exact size/owned output vs bounded span and failure; 04 exact/prefix/reader plan policy/target mismatch; 05 keyless/threshold/capability; 06 static fixture without GEN/native model dependencies; 07 typed bridge same-type/alias/invalid defaults/rollback; 08 advertisement pair proof, registry/dual-root lifetime/registration failure; 09 four builtin atomic batch/idempotence/physical names; 10 actual DDS Core adapter ABI/allocator/RTI-compatible extension, 64KiB+ copy/allocation counts and vendor interoperability. No tests performed.

SUP_STATIC/SUP_DYNAMIC/SUP_CONVERT/DDS_COMPOSE design headers and manifest synchronized. SUP_DYNAMIC direct dependency removed from REGISTRY/TOBJ_PROJECT/TYPEID; manifest DAG/closure checked textually, not CMake/link/compiler verification. Existing source, CMake and fixed dds-cdr unchanged. Actual Core registration/allocator/public ABI, dual-root pin composition, normative rules and independent review open. Next LanguageBinding; then whole runtime contract/diagrams/gates audit. GEN DEFERRED_GEN; D1 NO-GO.

## 2026-12-13 교차 계약 후속

[교차 계약 보강](CROSS_CONTRACT_REFINEMENT.ko.md) 적용. 활성 runtime 40 nodes/82 edges(외부 CDR 포함), GEN C++ history 제외. A04 mandatory C++ rule sharing 제거, parity OPEN. A05 static metadata-only 준비와 실제 S05 adapter 분리, A07 paired native registration/pin 설계, A12 BoundKeyHash immutable binding 설계. 실제 제품/표준/검증 미완. G1–G7 OPEN/D1 NO-GO. 다음 A08/A13/A09/A11/A14.

## 2026-12-13 공통 TypeSupport 및 명칭 변경

[공통 TypeSupport](TYPE_SUPPORT_COMMON.ko.md)가 최신 계약. M09 내부 SUP_COMMON, StaticTypeSupport<T>/DynamicTypeSupport 상속, checked sample references and owning lifecycle; public OMG get_type/registration/conversion separate from internal execution, RTI compatibility wrappers optional. 11 관리 모듈 유지, 활성 41/87 incl CDR, 전체 42/94 incl historical GEN. S05 actual ABI 및 A05/A07/A09 잔여. 신규 개발 문서/코드/보고는 DDS/DDS Core/dds-xtypes/dds-cdr/ddsgen 중립 명칭. 제품/CMake/Core 불변, compile/test 없음. D1 NO-GO.

## 2026-12-13 공개 TypeSupport 및 print/CDR 보강

[공개 API/print/CDR 상세](TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md)가 최신 계약. PublicTypeSupport/Foo/Dynamic logical declarations cover OMG functions; internal neutral TypeSupport data_to_string/print_data, bounded sink; CDR conversion vs optional attachment, owned exchange/read borrow/copy fallback. No extra dependency, active 41/87. Actual PSM/ABI S05, compatible nonidentical conversion, persistent attachment owner quota, raw pass-through and tests OPEN. 제품/Core/CMake 불변, compile/test 없음. D1 NO-GO.
