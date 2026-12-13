# R2.3 상세 계약 보정 — 설계 후보, 제품 구현 아님

리뷰 원본 af906f4; 고정 Core f9363e7. 작업 ID는 REVIEW_DISPOSITION_R23.tsv. Codex 및 Gemini의 보고서에 있는 소스 관찰과 아래 설계 결정은 구별한다. 이 배치에서 Core DecodeBudget.h, CdrBuffer.cpp:410–450, CollectionCodec.h를 해당 SHA로 직접 재열람했다. 기존 코드 수정 및 실행은 승인 이후.

## 1. R23-01 typed candidate/publication (P0)

공개 strong guarantee: T target, consumed(기존 값), 이전 output은 전체 decode/semantic/frame 승인 전 그대로. candidate만 변경. preflight는 candidate·target의 allocator, 내부 alias, owner/domain, publish 적격 여부를 확인한다. 주소 불일치만으로 내부 독립성을 주장 금지. 후보의 생성/해제는 생성 모듈의 동일 allocator/deleter에 귀속. noexcept 선언만으로 성립하지 않는다.

| 형식 | 후보 생성 및 실패 | 발행 및 해제 | 초기 허용 |
|---|---|---|---|
| bool | 독립 scalar, wire 정규성 검증 | bool 대입 noexcept, 할당 없음 | concrete 후보 |
| int32_t | 독립 scalar, endian/범위/extent 확인 | int32_t 대입 noexcept, 할당 없음 | concrete 후보 |
| std::array<int32_t,N> / bool | N 고정, checked byte extent, 독립 후보; stack/owner cap 증명 | 원소 대입 noexcept; alias 금지 | 해당 N/layout/codec 증명 후 |
| std::vector<int32_t> / byte-backed bool | target과 동일 allocator/account로 별도 candidate, cap 예약 | equal allocator 또는 전파가 증명된 swap; 소멸 책임 유지; vector<bool> raw block 금지 | 해당 concrete specialization 증명 후 |
| string, sequence, map, union, optional, nested generated struct | 멤버별 candidate construction, 소멸/allocator/alias 증명 | 전체 publish가 실패 불가능한 경우만 | 일반 지원 목표; 증명 전 Unsupported |
| 임의 T/외부 staging | 검토되지 않은 trait 또는 외부 alias | arbitrary swap/rollback 복원 금지 | Unsupported |

기존 Boolean/Int32 codec 및 existing vector staging 재사용. 설계 단계에서 scalar 2종의 concrete codec/traits 경로를 먼저 구체화하고 승인된 구현 순서에서도 우선하되 최종 지원 목표를 2종으로 축소하지 않는다. 나머지 지원 형식은 D1 범위에서 type×operation×profile별 admission으로 명시하고 신규 승인 없이 성공 광고 금지. candidate의 모든 fallible work -> full-frame/semantic check -> preflight -> allocation-free publish -> consumed/result commit. copy_data/from_native_data/PublicFooTypeSupport도 동일 contract. preflight 실패, alias, unequal allocator, throwing candidate, late malformed, owner/CRT boundary 시험 계획. typed traits 실제 생성/해제 코드 증명 미완.

## 2. R23-02 resource accounting (P0)

세 개 단위를 합산하지 않는다.
- OperationBudget: 하나의 top-level 호출 안에서 steps/items/bytes 누적. 각 성공 debit은 terminal 실패나 local rollback으로 환불하지 않는다. 재시도는 동일 budget을 사용해야 누적 효과가 유지되며 별도 새 호출의 정책/peer rate limit은 상위 주체 책임.
- Core local allowance: fixed Core split mode의 callback elements, bulk/string wire bytes, guard depth. DecodeBudget.h는 RSS가 아님을 명시. CdrBuffer.cpp ReadTransaction은 local snapshot 복원, 외부 객체/외부 work는 복원하지 않는다. CollectionCodec positive progress와 counted zero-byte 원소 조건 유지. 한 번의 decode attempt마다 admitted extent 및 보수적 allowance를 outer에 선예약하고 실패해도 환불 금지. 내부 alternative decode 자동 재시도 금지.
- owner capacity: 실제 owner allocator가 확보한 live capacity + metadata, scratch, journal, control, retained leases. store-owned quota는 외부 복사/RSS 보장 아님. 알 수 없는 allocator/backend의 hard-cap 지원은 Unsupported. 내부 예약과 actual allocation의 중복 회계 금지.

| phase | work debit | capacity 및 실패 |
|---|---|---|
| profile/extent admission | 입력 extent 검증/메타 방문 | 할당 전 overflow 및 cap 검사, output unchanged |
| CDR decode | 한 attempt Core allowance 선차감; callback에서 외부 미예약 의미 처리만 별도 | old + candidate + Core scratch + journal + pin; rollback은 local only |
| canonical encode/project/compare | 각 phase 별 실제 visited/processed byte debit | 임시 encode/projection/DTO overlap; old payload 유지 |
| DAT prepare/fill | element/slot/bytes charge, count×width checked | reserve before allocation, allocator actual granted bytes; 후보 및 old 모두 charged |
| publish/abort | preflight 및 bounded publication 비용 선차감 | publish 이후 old release 시만 해당 capacity 반환; abort 시 candidate release, work nonrefund |
| attachment | admitted bytes+copy | old snapshot/old leases + new capacity; last lease release 후 회수 |
| parser | resolver materialization/IO와 traversal 별도 debit | source capacity+backend scratch+DOM+builder; strict는 계측 가능한 provider만, SourceBoundedDom opt-in은 hard cap 아님 |
| LOOK/REGISTRY | validation/dependency traversal, budgeted sweep | live/pinned snapshots+candidate+index; 외부 사본 store quota 밖, 명시 |
| mandatory cleanup | bounded single retire/cancel/release no new credit | allocation-free, revoke/release 순서; bulk expire/unregister는 budgeted |

회계 알고리즘 후보: owner cap L, live A, in-flight reservation R. checked reserve(n): n <= L-A-R (각 항목 nonnegative/invariant), allocation 전에 R 증가. allocator가 요청보다 큰 actual capacity m을 사용한다면 m을 사전에 결정하거나 계측 allocator가 상한을 강제; 모르는 allocator는 strict admission 불가. 성공 시 reservation을 실제 live capacity로 전환, 미사용 예약 반환, 할당 실패 시 reservation 반환. old/pinned 객체가 해제될 때만 live 감소. 실제 allocator 확보량·metadata 범위 명시, RSS/OS allocator bookkeeping 전체 보증 금지. vector capacity 확대 전 보수적 peak 또는 exact-cap allocator, UTF16 code units×2 checked. operation debit과 allocation quota는 별도; budget 실패 후 같은 값 재시도에서 consumed sentinel 유지.

실제 DAT allocator 및 CDR scratch의 모든 allocation sites와 provider capability의 수치 상한표 미완: R23-02 OPEN. 기존 Core 무변경. strict cap을 증명할 수 없는 범용 CDR encode/decode나 DOM 경로는 해당 strict profile에 미지원. 구현 승인 전 concrete accounting table 추가 필요.

## 3. R23-04/05/12/14/15/16 수명 및 profile/함수 계약

- ConstSampleRef는 support pin만 가지므로 sample lifetime pin 아님. lvalue-only, const/nonconst rvalue deleted, 하나의 내부 동기 작업 범위(mint/use/discard)에서만 사용. owner move/reset/delete/rebind 및 동시 접근 금지. 범위 밖 보관·반환·비동기 capture 금지. public sample handle은 owner-backed로만.
- Framed admission: HeaderIdSet 0..32 explicit sorted unique; count 0은 framed 없음. Bare admission: bounded list of validated bare profiles, independently configured, count 0은 bare 없음. None/Framing::BarePayload, format/ext/map/projection/endian 일치 및 executable Core 검증. 두 집합 모두 empty면 receive disabled (TX only). TX에서 RX 추론 금지; remote writer plan은 exact writer schema/profile/compatibility/projection checked before DYN bind. DYN은 internal only, untrusted caller가 직접 우회하지 못함. 별개 encoding/endianness; framed extent from transport, bare prefix from exact profile. no automatic retry.
- serialize_into strong caller span unchanged and written=0 retained. 기존 encode_direct의 bytes unspecified는 내부 codec 계약. pinned Core는 writable borrow 없음; atomic scratch/copy 필요 시 명시. public direct extension은 실제 필요/지원 시 별도 승인, 이번에 새 범용 API 추가하지 않음. to/from_cdr_buffer는 conversion, get/set_cdr_buffer는 attachment.
- StaticTypeSupport typed bare exact/prefix 대칭. 기존 deserialize_bare는 design alias로만 유지 여부 확인, 새로운 구현의 기본 이름은 exact/prefix.
- Target/Source role explicit constructors, no temporary reference. HeaderIdSet default zero. ParseLimits 필수 session/diagnostic bytes 앞쪽, mandatory zero invalid 또는 explicit disabled라는 각 의미를 provider admission에서 결정.
- ValidatedProfile::value() nonempty precondition; bool guard first. invalid에는 Status 경계가 책임.

## 4. R23-06/13 DAT 권한 및 동시성

같은 StorageState에 속한 root, loan, scoped access, stage, 이동/소멸은 const 포함 외부 직렬화. 별개 authority의 객체는 병렬 가능; immutable type/layout은 동시 공유 가능. 단순 atomic counter는 전체 authority를 보호하지 못하므로 초기 내부 락 추가 없음. callback reentrancy reject, no borrow escape. raw ValueInput* bulk는 nontrivial output을 first scope에서 제외 (owning vector read_collection_as 유지). fixed primitive block만 kind/size/alignment/overlap/Boolean normalized 검증 및 all-fallible preflight 후 copy. 일반 edit stage는 edit commit; trusted decode stage는 내부 실행 경계에서 full-frame 성공 이전 commit 불가능해야 한다. 필요한 private friend/구조를 상세 header에 반영할 것. 공개 loan 동작은 표준별 매핑 별도.

## 5. R23-07/09/10 discovery 및 identity

LOOK: 하나의 injected monotonic tick domain; tick origin 및 unit 고정, unsigned wrap에 의존하지 않고 deadline checked add, overflow reject, now >= deadline 만료. verify snapshot 밖 검증 후 lock reacquire, commit 직전 같은 clock 재샘플링 및 peer incarnation/request/ticket/revision/deadline 재검사; sweep 유무와 독립. timer/thread 추가 안 함. 실제 clock seam/lock 순서는 후속 계약 선언. stale cancel은 새 세션에 영향 없음.
BoundKeyHash: immutable projection+layout+decision+plan 함께 보유. finish helper private implementation, 독립 caller-supplied decision을 public execution 경로에서 금지. legal witness가 16보다 큰 경우만 MD5 하한 증명. same actual bytes with bounded maximum 16 vs 17 시험. 범용 nested key proof 전 광고 금지.
TYPEID: paired TypeInformation publication requires VerifiedOrdinaryMapping; both requested roots/profile/closure match; single-domain evidence에 pair 입력을 허용하지 않음. SCC group size/advertisement 기존 unsupported. helper 제거 전 호출 및 dependency 확인.

## 6. R23-08/11/17/18 source/derived 보정

C02 duplicate member/union semantic admission, C04 IDL predecessor(9,2,implicit→3) vs descriptor max, C05 cumulative work, C09 generated staging stale cleanup: 기존 소스 최소 변경 예정. C06 checked SCC variant/proof path, C07 annotation owner/site actual path, C08 measured optimization only, C10 nil/wide accounting/direct include는 범위 확인 후. No product changes.
F07 typed publish tags, lifecycle budgeted vs no-credit; F08 nested State scope 및 enum enumerator 제외; F09 actual blob column and historical labels, RAII arrow, alias diagram; F10 prefix transport extent 의미 검토, unused seams 제거 여부, REGISTRY 직접 TYPEID use/include 및 edge re-evaluation. 현재 41/86은 R2.2 historical baseline이며 새 closure 계산 전 유지로 단정하지 않는다.
11 관리 모듈의 class/module docs, DOT, 14 sequences/14 states, method failure/declaration/reference/edge/trace/manifest agreement 재생성 및 원문 일치 확인. 이 문서는 semantic AST/render/runtime 증명이 아니다.

## 7. 설계 흐름 후보 (원본, 렌더 미실행)

~~~mermaid
sequenceDiagram
 participant U as Caller
 participant S as TypeSupport
 participant B as Budget/Owner
 participant C as CDR
 participant T as Candidate
 U->>S: profile + input + target
 S->>B: validate and reserve
 S->>C: decode with local allowance
 C->>T: write candidate only
 S->>S: full-frame and semantic validation
 S->>T: concrete publication preflight
 alt success
   S->>U: publish target then consumed
 else failure
   S->>B: release candidate capacity (no work refund)
   S-->>U: unchanged target and consumed
 end
~~~

~~~mermaid
stateDiagram-v2
 [*] --> Open
 Open --> Open: prepare/fill success
 Open --> Poisoned: partial candidate failure or lost authority
 Open --> Verified: trusted decode full-frame approval
 Verified --> Committed: authority and allocation-free publish
 Open --> Committed: generic edit preflight and commit only
 Open --> Aborted: abort or RAII
 Poisoned --> Aborted: abort or RAII
 Verified --> Aborted: authority lost or abort
~~~

## 8. 현재 상태

상세 보정 후보를 기록했으며 G1–G7 및 D1 OPEN/NO-GO. R23-01/02 concrete admission/accounting 완전 증명, remaining contract header/manifest changes, derived regeneration, independent delta check 및 owner approval 미완. 기존 83/49 원본 일부 접근 제한, 실제 runtime/성능/ABI 시험 미실행. 특정 제품 Core 연동 S05-F만 후속.
