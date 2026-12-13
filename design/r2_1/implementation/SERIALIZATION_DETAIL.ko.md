# R2.1 Serialization / IR / SIZE / WirePlan 상세 설계

기준 bc5405337baeb13467860c104ab74c2bfecd41b6, 고정 dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353. 설계 후보. [DCR-013](../../r2/DCR_013_RECURSIVE_EXECUTION_SIZE.ko.md), [DCR-016](../../r2/DCR_016_KEY_PSM_BUILTINS.ko.md), [DCR-017](../../r2/DCR_017_ORIGINAL_REVIEW_CORE_CONTRACTS.ko.md), [WirePlan](WIRE_PLAN_BOUNDARIES.ko.md), [COMP](TYPE_COMPATIBILITY_DETAIL.ko.md), [Key](SERIALIZATION_KEY.ko.md)를 보강한다. 규범 기준은 기존 DDS-XTypes 1.3 §7.4/§7.6.8 감사이며 신규 원문 검증 또는 미결 종료를 주장하지 않는다.

## 1. 기존 코드와 단일 책임

| 기존 클래스/계약 | 재사용 및 상세 책임 |
|---|---|
| FixedScalarKeyLayout / FixedScalarKeyWriter / KeyHash.hpp | 기존 MemberId 순서, Core canonical BE, 16-byte/MD5 분기 재사용. legal witness 경로는 후속 확장 필요. |
| PrimitiveArrayXcdr2 / PrimitiveSequenceXcdr2 / typed binding | exact Int32/Boolean, Core size/read/write 및 typed staging 재사용. static include 경계 유지. |
| PrimitiveCodecGenerator | host-only 기존 primitive 생성기 재사용. |
| WireSchema / SerializationIR | semantic projection과 lowering. cursor/sample/HistoryCache/QoS 소유 금지. |
| SIZE / SizeProof | Core 계산기 기반 최대 크기 증명 및 key threshold. DYN/GEN 공용 권위, 별도 DLL 강제 없음. |
| WirePlan / Encoder / Decoder | immutable 실행 계획과 layout/conversion binding, 호출별 frame stack 및 DAT stage. |
| STAT / GEN | host에서 같은 IR/SIZE/rules를 사용해 typed Core 호출 생성. 생성된 runtime은 DAT/TypeArena/IR/SIZE/DYN 의존 없음. |

```mermaid
classDiagram
 class WireSchema
 class SerializationIR
 class KeyProjection
 class SizeProof
 class WirePlan
 class DynamicEncoder
 class DynamicDecoder
 class ConversionPlan
 class GeneratedStaticCodec
 class CdrCore
 SerializationIR --> WireSchema
 KeyProjection --> SerializationIR
 SizeProof --> SerializationIR
 SizeProof ..> CdrCore
 WirePlan --> SizeProof
 DynamicEncoder --> WirePlan
 DynamicDecoder --> WirePlan
 DynamicDecoder --> ConversionPlan
 DynamicEncoder ..> CdrCore
 DynamicDecoder ..> CdrCore
 GeneratedStaticCodec ..> CdrCore
```

## 2. IR과 explicit profile

- lower는 source schema identity, projection 및 immutable node mapping 유지. node index 예약 후 child/alias/recursive reference 연결, 검증 후 발행. recursive graph를 무한 펼치지 않는다. normal aggregate declaration order, canonical KeyHash MemberId order, mutable header order, TypeObject order는 독립 규칙.
- WireSchema known_mask/default_knowledge/bounds_known을 보존. source_node는 ext/kind/bit_bound 등 원래 정보의 권위. 복제 필드는 consistency 검사. 실행에 필요한 Unknown은 InsufficientInformation. optional/default, union branch/no-active, array dimension 및 map key/value graph 보존. 미지원 extended/annotation-only 오류.
- XCDR1 FINAL/APPENDABLE=Plain, MUTABLE=ParameterList; XCDR2 FINAL=Plain, APPENDABLE=Delimited, MUTABLE=ParameterList. nested aggregate에는 자신의 ext를 적용한다. projected root ext와 representation, schema-specific flags 검증. CanonicalKeyHash는 bare PLAIN_CDR2 BE, RTPS encapsulation과 다르다.
- XCDR2 nonprimitive map은 명시 PrintedV13/Counted, wire bytes로 retry/추정 금지. receive-only legacy 옵션과 writer profile 분리. pinned Core RTPS Table60과 Rtps25 edition 차이 유지. 검증된 bridge 없으면 Unsupported.

## 3. SIZE 상세 알고리즘

실제 고정 CdrSizeCalculator.h: scalar/array/sequence/string/wstring/enum_value/bitmask_value/optional_xcdr2/dheader/emheader/compact_emheader/parameter_header/sized_member_header/sentinel/encapsulation/finish_rtps_encapsulation 및 ScopedOrigin. Core는 크기/원점 규칙을 제공하고 legal schema/value는 XTypes가 검증한다. 기본 limit 64MiB를 표준 최대값으로 간주하지 않는다.

1. evaluate(immutable IR node, profile, legal shape, incoming calculator state). nested scope/header/padding은 동일 Core 경로. checked count, multiplication, size_t 및 uint32 wire field limit.
2. union/optional/variable count의 legal alternatives는 동일 incoming calculator state에서 독립 평가하고 continuation까지 포함. 최대 local size만 선택하지 않는다. 최초 구현은 전체 legal shape 계산 또는 bounded frontier. pruning/periodicity/monotonicity는 origin, future alignment, wire-field legality 및 continuation dominance 증명 후. Core private fields 접근 없이 calculator copy/scoped traversal; 가드 수명은 구현 시 확인.
3. 큰 fixed primitive array는 checked product+Core array; primitive sequence는 Core sequence. 일반 bounded collection의 count와 원소 조합은 legal shape에 따라 처리, 모든 탐색 budget charge. upper bound를 exact maximum으로 오인하지 않는다.
4. recursion은 productive cycle, 유한 terminating shape, 양의 byte growth 및 wire limit 증거를 구분. recursion 또는 bound=0만으로 Unbounded 단정 금지. 증거 부족 Unknown, 작업량 소진 BudgetExceeded, 표현 불가 LimitExceeded. key threshold witness는 별도.
5. SizeProof는 immutable IR/profile/maximum을 bind. WirePlan과 host GEN이 동일 SIZE 권위 소비. operation budget 한 번 생성, output unchanged on failed proof.

```mermaid
stateDiagram-v2
 [*] --> Validate
 Validate --> Explore: supported profile and schema
 Explore --> Finite: exact maximum proven
 Explore --> Unbounded: legal unbounded proof
 Explore --> Unknown: evidence insufficient
 Explore --> Failed: resource or invalid input
 Finite --> [*]
 Unbounded --> [*]
 Unknown --> [*]
 Failed --> [*]
```

## 4. Canonical KeyHash

KeyProjection은 semantic KeyHolder/KeyErased와 별개. keyed root, aggregate FINAL projection, key filtering 및 nested aggregation, MemberId ascending, bare PLAIN_CDR2 BE, zero padding은 기존 §7.6.8 감사 후보. inheritance, nested collection/union 등 S07 미결 shape는 지원 확대 금지. unkeyed root Precondition 후보, DDS instance policy는 Core 담당. TypeObject EquivalenceHash와 별개.

| 증명 | mode |
|---|---|
| Finite exact <=16 | Inline16, actual <= maximum, zero fill |
| Finite exact >16 | MD5, actual이 16 이하라도 |
| Proven Unbounded | MD5 |
| exact Unknown + 독립적으로 합법적인 canonical shape >16 증명 | MD5, witness_bytes 기록 |
| Unknown, witness 없음 | InsufficientInformation |

KeySizeDecision proof kind/witness_bytes 명시 및 COMMON finish_key_hash 조합 일치 검사. witness는 같은 projection/profile에서 Core 계산기로 검증한 합법 shape, 현재 표본/추정 상한 아님. SIZE 내부 발행만 허용. GEN은 검증 metadata 생성, static runtime은 IR/SIZE 링크 없음. 기존 KeyHash.hpp helper의 nullopt=Unbounded를 Unknown+witness와 혼용 금지, digest 중복 금지. key bytes는 operation-local scratch, streaming MD5는 측정/API 근거 후.

## 5. opcode와 pinned Core 매핑

고정 Core의 CdrSizeCalculator.h, AggregateCodec.h, CollectionCodec.h, Encapsulation.h, CdrBuffer.h 직접 조회. 다음은 헤더 기반 설계이며 source implementation/fixture parity는 후속 검증.

| 역할 | Core 호출 권위 및 조건 |
|---|---|
| Primitive/String/Enum/Bitmask | ValueCodec/CdrBuffer scalar와 matching size; UTF/enum semantic/bit_bound 검증, float128 host long double 추정 금지. |
| Aggregate | AggregateCodec::write/read(ext); MUTABLE body iteration과 XCDR1 sentinel 별도 책임. |
| Fixed mutable member | write_mutable_member/compact; parameter_header 또는 emheader/compact_emheader와 exact length. |
| Variable member | write_mutable_member_sized, sized_member_header; XCDR1 extended PID/local ScopedOrigin, XCDR2 LC4. body 한 번. |
| Reused length | write_mutable_member_reused_length LC5–7, first uint32 재사용; emheader(lc), NEXTINT 중복 소비 금지. |
| Optional | read/write_optional_xcdr1 또는 read/write_optional. mutable absence는 omission, presence/header 중복 금지. |
| Union | read/write_selected_union 및 mutable union fixed/sized/read; discriminator 먼저, branch MU/no-active proof. |
| Collection | CollectionCodec::read/write, explicit map profile, primitive classification, array count/bound, min_element_bytes. counted zero-size 허용, printed map positive progress. primitive bulk ValueCodec 재사용. |
| Framing | inspect/read/write_encapsulation 및 finish_rtps_encapsulation; edition/transport extent 명시. |
| Rollback/Budget | Read/WriteTransaction, ScopedOrigin, configure_decode_budgets. stream rollback과 DAT stage rollback 분리. Core callback/member/bulk budget 사전 예약, 실패를 새 예산으로 재시도 금지. |

InstructionWireRules에 header form/collection form/classification/minimum bytes를 명시. opcode 적용 가능 필드, LC/fixed size/array count/branch bounds, same entry next와 nonprogress cycle 검증. BranchTarget.entry는 instruction index. Core synchronous callback과 bounded execution frame 결합은 구현 시 검증, 무제한 C++ recursion 금지. skip/default의 byte consumption 분리, unknown MU 우회 금지.

## 6. COMP/DAT binding 및 DDS buffer 계약

- SlotBinding은 conversion node+step, access kind 고정. writer encoding, context, exact source schema/target snapshot/layout, edge kind/action/failure policy 일치 검사. policy-only legacy plan이 encoding-dependent proof 대체 불가.
- Decoder는 DAT stage에서만 mutation. Core success+exact/bounded framing+conversion/target validation 후 commit. malformed/budget/allocation 실패를 try_construct로 복구 금지. decode_with_staging 외부 후보는 동일 account/alias 계약 전 지원 확대 금지.
- encode_atomic은 owned output strong guarantee. encode_direct 실패 written=0, bytes unspecified(DCR-017; 기존 success-only는 유효 길이 발행 의미). DDS 미발행 buffer 사용. pinned CdrBuffer 헤더에서 owned append/reserve/exchange 및 borrowed input 확인, 일반 caller-memory writable output view 미확인. zero-copy로 주장하지 않는다. 초기 후보는 owned output→span checked copy 또는 Unsupported; vector exchange로 DDS 소유권 전달은 S05 실제 allocator/ABI 검토. 외부 output writer 확장은 dds-cdr 변경 별도 승인 전 금지. caller pointer retain 금지.
- exact framed=전체 transport extent, framed prefix=명시 extent>=4 및 범위 검사. bare prefix는 writer schema로 소비 범위를 확정할 수 있을 때만, XCDR1 appendable evolution 경계를 추측 금지. consumed success only. DDS 표본/Instance/HistoryCache는 DDS Core 소유.

```mermaid
sequenceDiagram
 participant G as Host GEN
 participant I as IR / SIZE
 participant D as Dynamic bind
 participant C as DDS caller
 participant E as Existing CDR Core
 participant S as DAT stage
 G->>I: lower and prove supported profile
 I-->>G: typed rules and size metadata
 D->>I: lower/prove same schema and profile
 I-->>D: immutable WirePlan inputs
 C->>D: writer payload and extent
 D->>S: begin target candidate
 loop validated frame/instruction
 D->>E: existing Core read operation
 D->>S: checked typed/compound or conversion action
 end
 alt exact extent and candidate valid
 D->>S: commit
 D-->>C: valid sample
 else any error
 D->>S: abort
 D-->>C: original target retained
 end
```

## 7. 미실행 검증 및 후속

SER-R21-01 IR recursion/order/unknown; 02 optional/union continuation max/nested alignment; 03 huge bounds/zero-size/overflow/unknown/unbounded; 04 key 16/17, small actual of large schema, legal witness; 05 XCDR1/2 LE/BE 및 LC/header/optional; 06 map profile/extent/cursor/budget; 07 conversion bind mismatch/staged rollback; 08 framed prefix 및 strict/legacy isolation; 09 64KiB+ bulk/static-dynamic parity; 10 generated static no native/IR link; 11 output ownership/copy counts/ABI/size-write parity. 기존 fixed slices 회귀 기준. COMMON/IR/SIZE/DYN 선언 및 manifest 동기화. S02/S03/S04/S05/S07/S10 미결, 독립 리뷰 및 D1 NO-GO. 제품 소스/고정 Core 불변, compile/test/CI 없음. 다음 TypeParser/GEN, Discovery/Support, LanguageBinding.

## 2026-12-13 교차 계약 후속

[교차 계약 보강](CROSS_CONTRACT_REFINEMENT.ko.md) 적용. 활성 runtime 40 nodes/82 edges(외부 CDR 포함), GEN C++ history 제외. A04 mandatory C++ rule sharing 제거, parity OPEN. A05 static metadata-only 준비와 실제 S05 adapter 분리, A07 paired native registration/pin 설계, A12 BoundKeyHash immutable binding 설계. 실제 제품/표준/검증 미완. G1–G7 OPEN/D1 NO-GO. 다음 A08/A13/A09/A11/A14.

## 2026-12-13 A08/A13 공통 계약 후속

[공통 budget/오류 계약](RESOURCE_FAILURE_CONTRACT.ko.md)이 상세 경계를 보강한다. 기존 Core local counters rollback과 outer nonrefundable reservation 구분, owner allocator actual capacity 및 stage/pin/candidate accounting, opaque Core false의 원인 추정 금지, API family output/authority matrix. 실제 adapter/allocator/DOM 및 per-method mapping, ABI/검증은 OPEN. 제품 소스/고정 Core/CMake 불변, compile/test 없음. 다음 A09/A11/A14. D1 NO-GO.

## 2026-12-13 공개 TypeSupport 및 print/CDR 보강

[공개 API/print/CDR 상세](TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md)가 최신 계약. PublicTypeSupport/Foo/Dynamic logical declarations cover OMG functions; internal neutral TypeSupport data_to_string/print_data, bounded sink; CDR conversion vs optional attachment, owned exchange/read borrow/copy fallback. No extra dependency, active 41/87. Actual PSM/ABI S05, compatible nonidentical conversion, persistent attachment owner quota, raw pass-through and tests OPEN. 제품/Core/CMake 불변, compile/test 없음. D1 NO-GO.

## 2026-12-13 A11 wire edition / flags / PL framing

[표준 미결 감사](STANDARD_REVIEW_WIRE.ko.md)와 [16개 결정 현황](STANDARD_REVIEW_R21.tsv). S03/S04/S10 fresh source recheck, other rows inherited. 1.3 Table60 vs attached RTPS2.5 Table10.3 visual verification; pinned Core RTPS vs XTYPES distinct framing, explicit executable support guard; raw minimal flag discrepancy retained; strict unpadded XCDR1 and scoped receive compatibility. A11 partial; S03/S04/S10 not conformance PASS. A09/S05 actual adapter still OPEN. No product/Core/CMake change, compile/test 없음. D1 NO-GO.
