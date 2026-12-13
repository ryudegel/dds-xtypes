# R2.1 TypeDiscovery 상세 설계 — DDS Core 경계, LOOK / REGISTRY / MATCH

부모 f68e04deb443dd2dd02f129fdb2cc85465b32e5d. [기존 DCR-007](../../r2/DCR_007_LOOKUP_MATCH_CONTRACTS.ko.md), [기존 상태 계약](../../r2/LOOK_REGISTRY_MATCH_DETAIL.ko.md), [TypeInformation](TYPE_INFORMATION.ko.md), [COMP](TYPE_COMPATIBILITY_DETAIL.ko.md)를 이어받는다. DDS-XTypes 1.3 §§7.3.4.5/.9.3, 7.6.3.3.4/.4는 기존 감사 기준이다. 이번 배치는 저장소의 기존 규범 감사 및 실제 evidence source 대조이며 규범 원문 신규 검증/표준 적합성 확정은 아니다. S01/S04/S05/S09/S12/S13 OPEN, D1 NO-GO.

## 1. 소유권과 기존 구현

| 책임 | 담당 |
|---|---|
| SPDP/SEDP, participant/endpoint GUID, DDS discovery database, built-in endpoints, TypeLookup RPC wire request/reply correlation, transport, QoS, retransmission, timer/retry, participant lifetime | 기존 DDS Core. XTypes에서 중복 구현 금지. |
| TypeIdentifier / TypeObject / TypeInformation canonical wire, closure 및 Minimal/Complete evidence | M05 기존/확장 TYPEID/TW. |
| 타입 메타데이터 보관, 조회/의존성 페이지, bounded pending assembly | M08 LOOK. DDS 기존 type cache가 동일 역할을 수행하면 adapter로 통합, 둘 다 강제 생성하지 않음. |
| participant type name 등록 및 token/advertisement pin | M08 REGISTRY, DDS registration lifecycle은 Core. 기존 Core registry와 동일 기능 중복 시 Core-owned adapter를 선택(S05). |
| reader target <- writer source type relation 및 representation 후보 판단 | M08 MATCH + M06 COMP. DDS 전체 endpoint match는 Core. |
| data sample/history/reader-writer proxy | DDS Core 전용. |

실제 OrdinaryWireEvidence/OrdinaryLeafIdentifierMapping, Complete/Minimal wire codec 및 기존 compatibility 알고리즘 재사용. 현재 LOOK/REGISTRY/MATCH는 설계 선언 위주이며 이전 draft TypeLookupStore.hpp도 제품 구현 완료 근거가 아니다. 새로운 hash/TypeObject codec/semantic graph/assignability 알고리즘을 추가하지 않는다.

```mermaid
classDiagram
 class DDSCore
 class TypeLookupStore
 class TypeRegistry
 class LookupAdvertisementLease
 class VerifiedTypeEvidence
 class VerifiedOrdinaryMapping
 class PendingMatch
 class EndpointMatcher
 class TypeCompatibility
 DDSCore --> TypeRegistry : participant registration adapter
 DDSCore --> TypeLookupStore : request reply and clock
 DDSCore ..> EndpointMatcher : type decision only
 TypeRegistry --> TypeLookupStore : injected shared evidence store
 TypeRegistry --> LookupAdvertisementLease : name pin
 TypeLookupStore --> VerifiedTypeEvidence : immutable evidence
 TypeLookupStore --> VerifiedOrdinaryMapping : scoped positive pair
 EndpointMatcher ..> TypeLookupStore : verified lookup
 EndpointMatcher ..> TypeCompatibility
 EndpointMatcher ..> PendingMatch
```

EndpointMatcher는 MATCH의 함수 책임명이며 독립 class나 DDS Endpoint database를 강제하지 않는다. Registry는 LOOK을 주입받고 LOOK은 REGISTRY를 참조하지 않는다. DDS Core가 기존 cache/registry를 제공할 때 별도 저장소가 필요한지 S05에서 결정한다. TypeRegistry constructor 변경은 설계 draft이며 기존 제품 ABI 수정이 아니다.

## 2. TypeLookupStore 상세

### 2.1 immutable evidence 및 memory ownership

- Store incarnation/profile과 record ID(종류/domain/전체 identifier, SCC length/index 포함)로 scope를 고정. root 및 reachable closure에 대한 verified handle만 insert. plain/self-descriptive ID는 로컬 resolution 대상이지 가짜 TypeObject record가 아니다. canonical equality, conflicting same-ID bytes, profile/edition/order scope 검사. SCC 전체 group atomic admission, 부분 그룹은 pending에서만 유지.
- 실제 evidence는 기존 VerifiedTypeEvidence 공유 handle. 하나의 immutable snapshot/record index와 verified mapping index만 유지. insert_mapping은 TYPEID의 VerifiedOrdinaryMapping proof에서만 mapping을 얻는다. 매핑에 필요한 Complete/Minimal root/closure가 해당 store의 verified index에서 reachable하고 정확히 동일한 proof provenance인지 검사. 동일 ID의 충돌 mapping 거부. many-to-one 허용, 한 Complete ID에 상충 Minimal 금지. decoded mapping hint 단독 삽입 금지. SCC는 별도 증명 전 지원하지 않음.
- find는 immutable evidence를 반환하지만 advertised pin과 다르다. store-owned/accounted retained bytes에는 현재 snapshot, 아직 store lease/session으로 pin된 old snapshots, pending records, mapping/index/token allocation, staged candidate의 동시 peak가 포함되어야 한다. shared state allocation은 identity로 dedup하고 refcount release 때 실제 책임 계정에서 차감한다. 반환된 일반 외부 VerifiedTypeEvidence handle의 caller 보유 메모리는 별도; process RSS/모든 외부 참조 수명 상한을 보장한다고 주장하지 않는다. 외부 pin까지 전역 제한이 필요하면 별도 Core ownership contract.
- max_records/sessions/reply_items/retained_bytes/pinned_snapshots/pending_assemblies, per-peer sessions/assemblies 및 single OperationBudget을 적용. insert/rebuild 준비 중 quota 예약, expired/failed candidate 해제. eviction은 unpinned verified record만; 그 record에 의존하는 reachable roots 및 mappings를 고아로 만들지 않도록 closure-index 검증/atomic remove. advertised closure erase 거부. 고정 TTL은 pending/page session에 적용하며 verified records에 자동 TTL 강제하지 않는다.
- immutable snapshot read, writer commit under one lock with revision recheck. prepare/verify outside lock; lock 아래 외부 callback/transport/allocator callback 호출 금지. commit에 필요한 allocation 사전 준비, revision 변화는 bounded retry 또는 Precondition. pin release는 no-throw/no allocation; store shutdown 후에도 control state 수명 보장, 신규 query는 store owner lifetime에 한정. pin과 mapping publication의 동시성 proof 및 allocator 계정 구현은 미완.

### 2.2 outgoing TypeLookup

get_dependencies: 기존 DCR-007의 candidate 규칙(ordinary direct hash 또는 whole SCC query index 0, homogeneous domain)을 적용; get_types는 별도 규칙이며 homogeneous restriction을 임의 추가하지 않는다. SCC index 1..N은 member, index0은 group query. 원문/fixture 검증 전 SCC/unsupported profile 응답 확대 금지. dependency traversal의 visited set, stable ordering, root exclusion 및 actual serialized sizes는 TYPEID verified closure/size 증거만 사용한다. TypeInformation advertised partial count와 lookup full closure를 혼동하지 않는다.

page는 peer GUID+incarnation, store incarnation, normalized root set/domain/profile, pinned snapshot, next position, deadline에 bind. wire continuation 1..32 bytes opaque local token, empty→absent. 내부 pointer/struct memory/assembly ticket를 wire로 전송하지 않는다. token은 store/session 내 non-reused identity로 검증, 다른 peer/root/store/expired/replayed consumed token 거부. 최초 page와 다음 page의 snapshot 동일, ordering/duplicate policy deterministic. 다음 page 준비·quota 확인 후 cursor/token 교체 및 output publish를 함께 수행; 마지막 page는 session/pin release. Core가 reply 전송 실패하면 새 query 또는 Core retry 정책을 사용하고 consumed token replay를 임의 허용하지 않는다. 이 replay 정책은 S12 검토 대상. get_types reply의 ObjectRecord.canonical은 internal bytes이며 별도 wire field 아님. actual RPC schema/return codes/size framing은 DDS Core adapter에서 규범 확인.

### 2.3 incoming assembly

```mermaid
stateDiagram-v2
 [*] --> AwaitingReply: begin_assembly
 AwaitingReply --> Collecting: matching peer and request accepted
 Collecting --> AwaitingReply: expect_reply for missing IDs
 Collecting --> Ready: all required records present
 Ready --> Verifying: verify_and_publish
 Verifying --> Published: full verified evidence atomically admitted
 Verifying --> Collecting: insufficient evidence and bounded session retained
 Verifying --> Ready: recoverable budget failure
 AwaitingReply --> Closed: invalid conflict / cancel / expiry
 Collecting --> Closed: cancel / expiry
 Ready --> Closed: cancel / expiry
 Verifying --> Closed: invalid or expired
 Published --> [*]
 Closed --> [*]
```

- Core가 nonreused request correlation ID와 peer/incarnation을 제공. ticket=(store incarnation,serial); 하나의 assembly에 outstanding request 하나만. begin_assembly는 initial root query와 request, scope 및 deadline을 보관. missing/progress는 검사 가능한 상태만 반환하고 요청을 송신하지 않는다. expect_reply는 이전 reply를 소비한 상태에서 missing set의 허용된 subset에 대한 새 request를 원자 기록한다. 동일 ID 재사용 금지. Core retry가 실제 새 request ID를 필요로 하면 기존 ticket 취소 후 새 assembly 또는 별도 승인된 replace contract; 현재는 자동 retry 없음.
- stage_reply는 ticket/peer/incarnation/exact request ID/query/root selection/deadline을 먼저 비교. 다른 request/peer나 stale reply는 private/published state를 변경하지 않는다. 동일 outstanding reply 내부의 identical duplicate records는 dedup. 이미 소비한 reply는 stale로 처리(기존 duplicate-idempotent는 record 수준); 상충 canonical record/mapping은 해당 assembly를 종료. unsolicited record는 requested type 또는 규범이 허용하는 group closure에 한정. group complete 여부/actual sizes/mapping은 TYPEID 검증 전 untrusted. expected advertised sizes/count와 mismatch는 확정 규칙을 적용하기 전 evidence 부족 또는 invalid 판단으로 분리.
- verify_and_publish는 full root/closure/domain/profile 검증, mapped pair 검증 및 quota 확인, ticket revision/expiry 재검사 후 all-or-none insert. partial graph never evidence. 실패 시 published state 및 out unchanged. invalid/conflict/cancel/expiry는 pending reservation 해제; InsufficientInformation은 bounded pending 유지; BudgetExceeded/NoMemory는 기존 candidate가 일관된 경우만 유지. deadline은 Core가 주입한 monotonic ticks, checked addition, wrap/backward time 오류, 만료 시점 now>=deadline. expire/cancel_peer는 caller-driven, bounded all-or-none removal; background thread/timer 없음. stale completion/peer recreation은 기존 store incarnation/peer token과 불일치. Assembly ticket 및 request ID exhaustion은 오류, wrap 금지.

```mermaid
sequenceDiagram
 participant D as DDS Core
 participant L as TypeLookupStore
 participant V as TYPEID
 D->>L: begin assembly(peer,request,roots,now)
 L-->>D: ticket
 D->>D: send standard RPC using existing DDS
 D->>L: correlated reply(ticket,peer,request)
 L->>L: stage untrusted bounded records
 loop missing dependency IDs
 L-->>D: progress / missing
 D->>L: expect new correlated reply
 D->>D: transmit next RPC
 D->>L: stage reply
 end
 D->>L: verify_and_publish
 L->>V: full graph/identity/mapping verification
 V-->>L: verified evidence or failure
 L-->>D: atomic admission or explicit error
```

## 3. TypeRegistry 상세

- participant/generation/serial은 Core lifetime token이며 GUID를 대체하지 않는다. RegistryLimits는 names/tokens/cumulative name bytes cap, LOOK retained accounting 별도. name exact/case-sensitive binding 정책은 DDS public API에서 확인. native TypeRef projection 및 requested root/evidence profile/closure correspondence를 기존 TOBJ_PROJECT/TYPEID로 검증. caller bool assertion 금지. 동일 name+root+native provenance 재등록은 별도 lease serial의 refcount 후보, 충돌은 Precondition. same type 다른 alias 이름은 별도 name binding.
- register_batch: validate all names/projections/token capacity; injected LOOK store에서 이미 verified evidence admission 확인 또는 별도 cache insert; 광고 closure pin 획득 및 준비; registry revision/generation recheck; name/token/root index와 retained pin을 단일 registry commit으로 publish. 준비한 pin은 registry publication 전에 DDS 광고를 발생시키지 않는다. register 실패 시 기존 registration/index/output 불변, 준비 pin 해제. 독립적으로 admit한 유효 evidence cache entry는 남을 수 있으며 DDS registration 실패와 cache admission은 다른 transaction이다. cross-store global rollback을 약속하지 않는다. pin acquisition/registry lock을 중첩하지 않고 revision으로 재검증. unregister batch는 token 모두 검증 후 제거, 마지막 registration lease 제거 시 name binding pin 해제. 외부 endpoint pin은 유지. find 결과 owning handle은 unregister 뒤에도 유효, 신규 registration lookup은 불가.
- pin_endpoint(token)은 Core가 endpoint/advertisement 생성 전에 명시적으로 요청. registry token snapshot을 얻고 store에서 새 독립 pin을 준비, token revision/generation recheck 후 반환. unregister와 경쟁하면 stale이면 실패 및 pin 해제. 기존 name pin과 별개, endpoint 파괴/광고 종료 시 Core release. pin에는 이름/Topic/data sample을 저장하지 않는다. Registry/LOOK 객체는 participant lifetime에서 주입, owner 종료 후 새 작업 금지, 기존 lease의 안전한 destructor만 보장. built-in atomic batch 및 제품 registration API는 M09/S05 다음 상세 설계.

```mermaid
sequenceDiagram
 participant C as DDS participant
 participant R as Registry
 participant V as TYPEID
 participant L as Injected LOOK
 C->>R: register batch
 R->>V: verify native projection and root
 R->>L: admit or find verified closure; prepare pins
 alt all ready and current registry revision
 R->>R: publish name / root / tokens
 R-->>C: registration tokens
 C->>R: pin_endpoint
 R->>L: separate advertisement pin
 R-->>C: lease
 C->>R: unregister token
 R->>R: remove name when final registration released
 Note over C,L: endpoint pin survives until Core releases
 else validation / quota / revision failure
 R->>L: release prepared pins
 R-->>C: no new registration
 end
```

## 4. EndpointMatcher 상세

- Core는 topic name/domain/security/partition/other QoS 및 actual endpoint lifetime을 관리. MATCH는 전체 endpoint match나 association 생성 권한 없음. 입력 reader/writer immutable advertisement snapshot은 Core가 제공하는 endpoint local identity, participant incarnation, revision 및 reader policy revision; endpoint 번호는 wire GUID가 아니라 Core-assigned opaque local token. Core가 instance uniqueness를 보장. WriterRepresentation.offered는 DDS DataRepresentationId이지 encapsulation ID가 아니다. Core composition에서 지원된 mapping을 verified_encoding으로 공급. reader accepted set 및 writer single offer, 지원 profile 함께 검증. MATCH가 wire에서 encoding 추측하거나 다른 representation으로 자동 전환하지 않는다. actual profile availability/representation QoS default 및 ID mapping S13/S05.
- MatchOutcome/Reason을 분리. representation 불일치=>Incompatible with IncompatibleRepresentation, type_verdict는 평가 전 Indeterminate; unknown unsupported local profile=>Indeterminate UnsupportedProfile(실제 제품 정책은 Core). advertised invalid=>Incompatible 후보 InvalidEvidence(별도 policy review); absent and force_validation false only: 기존 DCR-007의 exact type name fallback. present but pending/invalid는 absent로 치환 금지. force validation이 요구하는 증거가 없으면 positive 없음. 양측 advertised verified roots는 TYPEID/COMP에 의해 판단. disallow coercion=verified Minimal equivalence, allow coercion=reader target <- writer source with CompatibilityContext(reader policy, writer encoding). equality/strong/base relation과 actual sample conversion을 혼동하지 않는다. S13 text contradiction 및 remote default policy는 기존 감사 후보로 남긴다. native target/local registration과 remote evidence mapping은 upper compose에서 root scope 검증.
- missing evidence는 요청 가능한 roots가 있을 때 PendingEvidence와 PendingMatch, 그렇지 않으면 Indeterminate. PendingMatch에는 endpoint/policy/representation snapshot, requested roots, request ID, deadline. Core가 송신과 timeout/retry 담당. resolve_pending은 전달된 current context.request 및 양 endpoint의 entire snapshot/participant incarnation/revision/QoS/root/encoding을 대조, now>=deadline이면 Precondition 및 out unchanged(Expired는 Core diagnostic/새 결정 이유 후보). request ID 불일치/stale는 기존 DCR-007대로 Precondition. 같은 store의 verified root로 재평가하고 caller-supplied unverified result를 신뢰하지 않는다. store replacement는 Core participant revision에 포함시키며 실제 adapter contract에서 보증. 새 missing set이 생기면 새 Core request를 명시적으로 시작. MatchDecision::Compatible은 type + representation positive이고 other QoS/association success를 의미하지 않는다. profile, representation_compatible, selected_representation, outcome, pending 조합 검증; selected_representation은 실제 지원된 공통 offer일 때만 반환.

```mermaid
flowchart TD
 A[Core endpoint snapshot] --> R{Representation supported?}
 R -->|No| I[Incompatible or Indeterminate]
 R -->|Yes| E{Type advertisement state}
 E -->|Invalid| I
 E -->|Absent| N[Force-validation and exact-name policy]
 E -->|Advertised| V{Verified roots available?}
 V -->|No| P[Pending evidence or Indeterminate]
 V -->|Yes| C[TYPEID / COMP directed relation]
 P --> S{Current request and revisions valid?}
 S -->|No| X[Stale or expired, no output]
 S -->|Yes| V
 C --> O[Type decision only]
 N --> O
```

## 5. 검증 계획 및 남은 항목

DISC-R21-01 scope/profile/hash collision and all-or-none SCC; 02 plain IDs vs direct hash/group query; 03 pagination snapshot/cross-peer/replay/expiry; 04 assembly request identity/stale duplicate/cancel/timeout; 05 partial/malformed/size or mapping conflict; 06 old/new pinned memory quota and release; 07 registry native root/name conflict/batch rollback; 08 unregister and independent endpoint pin lifetime; 09 reader/writer direction, coercion/force_validation, absent/pending/invalid; 10 representation ID vs encapsulation/unsupported profile; 11 stale QoS/incarnation/revision/timeout; 12 Core existing SPDP/SEDP/TypeLookup RPC/registration integration without duplicate discovery stores and actual standard vendor bytes. No tests performed.

LOOK/REGISTRY/MATCH draft declarations and manifest synchronized. Existing product code and fixed Core unchanged. Actual store/accounting, TTL and RPC wire/continuation policy, standard S12/S13/S09 audit, exact Core integration/ABI S05 and independent review remain. No compile/test/CI. Next M09 TypeSupport, M12 LanguageBinding; GEN DEFERRED_GEN, D1 NO-GO.
