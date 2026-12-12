# DCR-006 — R2 TypeLookup/QoS 규범 대조 및 G1–G7 종료 계약 후보

- 기준 HEAD: `b4f5181a58064131450a76a49c9e2a3ddb8fdd89` (DCR-005). 제품 기준 8ba382ce139f1b791b26e330bd7e0680174f4572, Core f9363e7a68124da5746da2ca1a2cc6383116c353.
- 변경 범위: 설계 및 검증 기록만. D1 **No-Go**. 이 문서는 선언 변경 전 상세 후보이며 제품 또는 표준 적합성 PASS가 아니다.
- 규범: [DDS-XTypes 1.3 formal/2020-02-04](https://www.omg.org/spec/DDS-XTypes/1.3/PDF), §§7.6.3.1, 7.6.3.3.4.1–.2 (인쇄 226–228), 7.6.3.4.1–.2 (228–230), Annex D; §7.3.4.5 (110–111). 공개 PDF 텍스트 확인. PDF 페이지 242–245의 화면 검증은 접근 오류; 사용자 공급본 SHA256 재확인 불가. 1.4 초안은 baseline 아님.

## 1. DCR-005에서 확인한 설계 결함과 처분 후보

| ID | 현 선언의 문제 | 상세 설계 결정 후보 | 게이트 |
|---|---|---|---|
| L-06 | DependencyRequest 단일 root | 다중 root 목록; 요청 전체 identity가 continuation에 귀속 | G2/G6 |
| L-07 | 내부 token 5×uint64 (40 bytes) | wire continuation은 최대 32 octets의 opaque sequence; 구조체 memcpy 금지 | G2/G5/G6 |
| L-08 | getTypes 서비스 선언 없음 | whole SCC 단위 복수 요청/응답, Complete→Minimal 대응 근거 함께 처리 | G2/G6 |
| L-09 | verified closure만 store 삽입 시 미완 의존성 수집 경로 없음 | unverified reception staging과 published closure 분리, 상한 있는 pending assembly | G2/G4 |
| M-04 | id 하나, type_name/광고 상태 없음 | 광고 부재, 광고 후 미해결, verified evidence를 구분 | G2/G6 |
| M-05 | representation 비트 집합만으로 교차 선택 | Writer 단일 offered representation과 Reader accepted sequence를 구분; writer offer를 그대로 선택 | G5/G6 |
| M-06 | allow_coercion false에서 assignability만 호출 가능 | equivalence 독립 판정; 타입 이름 fallback은 광고 부재 경로만 | G2/G6 |
| R-03 | native root와 evidence root 동일 의미 입증 없음 | native projection+canonical identity 비교, provenance 및 profile 검증 후 등록 | G2/G7 |

## 2. LOOK 상세 계약

§7.6.3.3.4.1–.2: dependency 요청은 direct hash 식별자로 구성하고 동종 Complete/Minimal만 허용한다. SCC 개별 타입이 아닌 전체 그룹으로 조회. 의존성은 전이적이며 페이지는 동일 요청의 continuation을 사용한다. getTypes의 Complete 요청에는 Complete object, Minimal 요청에는 Minimal 또는 대응표가 있는 Complete object를 반환할 수 있다. SCC 응답은 그룹 전체 또는 없음이다. TypeInformation에 광고한 식별자에 응답할 수 있도록 advertisement pin을 DDS 조립 경계에서 유지한다.

설계 후보 인터페이스 (CONTRACTS.md 반영 전; 새로운 제품 클래스 아님):

```cpp
struct WireContinuation { std::vector<std::uint8_t> bytes; }; // 0..32
struct DependencyQuery {
    std::vector<TypeIdentifier> roots;
    std::optional<WireContinuation> continuation;
};
struct DependencyPage {
    std::vector<TypeIdentifierWithSize> ids;
    std::optional<WireContinuation> continuation;
};
struct TypeObjectQuery { std::vector<TypeIdentifier> roots; };
struct IdentifierMapping { TypeIdentifier complete, minimal; };
struct TypeObjectReply {
    std::vector<ObjectRecord> objects;
    std::vector<IdentifierMapping> mappings;
};
// LOOK internal SPI candidates, not normative DDS-RPC signatures:
Status get_dependencies(const DependencyQuery&, std::uint64_t now,
                        OperationBudget&, DependencyPage&) noexcept;
Status get_types(const TypeObjectQuery&, OperationBudget&,
                 TypeObjectReply&) const noexcept;
```

Wire DTO는 Annex D/TypeLookup IDL 그대로 별도 mapping하며 ObjectRecord.canonical 등 내부 필드는 절대 wire에 기록하지 않는다. RPC header, request correlation과 DDS endpoints는 DDS product가 소유한다. token은 고정 길이 정수 tuple의 wire 복사본이 아니라 store가 발급한 고유 opaque handle로 session table에서 해석한다. 구현 시 32-byte 상한, session 재사용 금지, store incarnation/peer/request root set/snapshot/expiry/cursor 바인딩 및 중복·순서 정책을 확정한다. clock은 monotonic tick, checked addition, wrap 거절. 세션 수/retained bytes/snapshot pin 상한을 publication 전에 검사하고 예산 소진 시 출력·공개 상태 유지. LRU/TTL은 unpinned 세션만 제거; 이미 발급된 토큰 만료 오류와 정상 마지막 페이지를 구분한다.

```mermaid
stateDiagram-v2
    [*] --> Receiving
    Receiving --> Receiving: bounded fragment / dependency
    Receiving --> Verifying: complete candidate
    Receiving --> Rejected: conflict or limit
    Verifying --> Published: identity and closure verified
    Verifying --> Rejected: invalid
    Published --> Retired: erase index
    Retired --> [*]: last owning pin released
    Rejected --> [*]
```

Pending assembly의 private state 후보: peer/request key, requested roots, received record map, verified partial identity status, required missing IDs, SCC group members, mappings, cumulative retained bytes, attempt budget, deadline. 원자 게시 전 Complete→Minimal 매핑도 실제 재구성/identity 검증 필요; 원격 선언만 신뢰하지 않음. 기존 published snapshot과 pending을 한 인덱스로 섞지 않는다. 별도 lifetime/resource reservation, 중복 응답 idempotence, 실패/timeout/cancel에 따른 release. TYPEID/LOOK 경계에서 partial evidence가 native import/registry로 전달되지 않도록 별도 타입 사용.

## 3. MATCH 상세 계약

§7.6.3.4.1–.2: reader policy만 사용, enabled 후 변경 불가. local default allow coercion, 원격 policy 누락 시 disallow. default flags: sequence/string bound 무시 true, member name 무시 false, widening 방지 false, force validation false. disallow이면 equivalent type 필요; coercion이면 reader target ← writer source. §7.6.3.4.1의 ignore_member_names 설명에는 true/false 문장 모순이 있어 .4.2의 명시적 매칭 규칙을 후보로 채택하고 표준 discrepancy ledger에 남긴다. 이름 기반 fallback은 TypeObject 미제공 때 정확한 type_name 비교이며 force_validation이면 실패. 광고가 있으나 아직 조회 중인 상태를 미제공으로 오인하여 fallback하지 않는다(내부 안전 정책 후보). malformed/검증 실패도 legacy fallback 금지. §7.6.3.1.1 writer offered representation이 reader requested 집합에 속해야 한다; 교집합에서 writer offer를 임의로 대체하지 않는다. TypeConsistency 결과와 Representation QoS 불일치 상태를 구분하여 DDS layer에 전달한다.

```cpp
enum class AdvertisementState { Absent, Advertised, Resolved, Invalid };
struct EndpointAdvertisement {
    std::uint64_t participant_incarnation, endpoint, revision;
    std::string type_name;
    AdvertisementState state;
    std::optional<TypeInformation> type_information;
};
struct WriterRepresentation { std::uint16_t offered; };
struct ReaderRepresentation { std::vector<std::uint16_t> accepted; };
enum class MatchReason {
    Equivalent, Assignable, LegacyName, MissingEvidence, InvalidEvidence,
    InconsistentType, IncompatibleRepresentation, Stale
};
```

Endpoint discovery의 identity, reader QoS revision, writer offer revision, participant incarnation을 immutable snapshot으로 고정한다. request ticket은 대상 endpoint와 요청 ID 목록에 귀속, late reply는 현재 결정/상태에 영향 없음. evidence verified 여부는 bool이나 caller-provided enum으로 인정하지 않고 TYPEID가 발급한 handle로 판정. 동일 타입의 representation 부적합은 InconsistentTopic으로 오분류하지 않는다. DCR-005 PendingMatch의 단일 requested_root를 복수 요청과 구분하고 명시적으로 pending retry/cancel ownership 결정 필요.

```mermaid
sequenceDiagram
    participant DDS as DDS integration
    participant M as MATCH
    participant L as LOOK
    participant I as TYPEID
    participant C as COMP_EVIDENCE
    DDS->>M: immutable reader/writer snapshots
    M->>L: resolve advertised roots
    alt unresolved
        M-->>DDS: pending ticket
        DDS->>I: assemble and verify reply
        I->>L: publish verified closure
        DDS->>M: resume with current snapshots and ticket
    end
    M->>C: equivalence or target-from-source
    C-->>M: verdict
    M-->>DDS: type result + representation result
```

## 4. REGISTRY / TW / TYPEID 상세 이관 후보

- Native root proof: TypeRef immutable snapshot → TOBJ_PROJECT → identity finalize → verified closure. Compare expected root identity, canonical profile, selection, SCC/dependency closure; reject ambiguous proof. REGISTRY는 제공자 역의존 없이 발급된 증거를 소비하도록 설계한다. 신규 proof 발급 경계의 DAG 검증 전 선언 확정 금지.
- TW: canonical object/sequence는 XCDR2 LE, Annex B IDL과 §7.3.4.5 순서 규칙의 동일 bytes; sample profile 또는 RTPS encapsulation 재사용 금지. Decode prefix/exact 분리 및 staging. Sequence codec의 decode counterpart, ordering checks와 canonical re-encode equality 필요. SCC group identity 계산 단계는 placeholder와 final hash 구별; 원본 이름 근거 부재 시 증명 수준 강등. 14-byte EquivalenceHash, 4-byte name hash, 16-byte KeyHash 혼용 금지.
- TOBJ DTO wire leaf에 provenance/mapping proof/byte cache를 포함하지 않는다. ObjectRecord.canonical은 검증용 sidecar로서 검증된 canonical byte와 결합; 미검증 cache는 신뢰하지 않는다. wire DTO와 semantic schema는 독립 검증 후 변환한다.
- REGISTRY name index, root index, token index, pins는 하나의 transaction으로 게시. 이름 재등록 refcount 정책, participant 재생성 및 advertisement/endpoint lifetime 분리 필요. stale token이나 native-evidence mismatch의 실패는 기존 등록에 영향 없음.

## 5. FRONT / GEN / SUP 계약 상세화 후보

| 경계 | 소유/실패/검증 계약 |
|---|---|
| FRONT_SPI | SourceResolver 외부 주입; canonical URI와 include stack으로 cycle 차단, 전체 include bytes/depth/budget 공유, parse session 실패 시 arena publication 없음. diagnostics 출력 실패 정책 별도 결정. |
| FRONT_IDL / FRONT_XML | syntax tree와 semantic arena 분리; source locations, declaration order, aliases/annotations 보존. 미지원 XSD/JSON은 Unsupported, 조용한 부분 파싱 금지. IDL 4.2 profile과 XTypes 1.3 clause별 corpus mapping 필요. |
| GEN | TypeRef→WireSchema→IR→typed code. stable generated filenames/escaping/ordering; namespace_prefix로 원래 IDL scope 변형 금지. collision은 결과 파일 목록 발행 전 검출. static-only consumer는 TypeRef/DAT/IR/parser와 링크하지 않음. |
| SUP_STATIC | typed traits와 직접 Core codecs, type identity 등록 별도 host metadata; 생성물에 runtime TypeRef 없음. serializer staging/aliasing 규칙 STAT과 동일. |
| SUP_DYNAMIC | immutable layout/plan/evidence owning handle, create_sample은 독립 storage. exact profile 바인딩 검증 후 serialize/deserialize; root type mismatch와 stale addresses 거절. |
| SUP_CONVERT | static→native 및 native→static 명시 bridge, type compatibility/optional presence/union/map 확인 후 candidate commit; 암묵적 serialize roundtrip 금지. |
| DDS_COMPOSE | built-in String/KeyedString/Bytes/KeyedBytes 등록은 Annex E 타입별 evidence와 원자 batch; DDS lifecycle/QoS/discovery는 제품 책임. |

## 6. G1–G7 재검증 종료 조건

| Gate | 이번 검증 범위 | 종료 증거 / 잔여 |
|---|---|---|
| G1 | pinned manifest DFS, selected header body agreement | physical CMake target, public/private interface, standalone include/link/install positive/negative, full generator rerun OPEN |
| G2 | LOOK/MATCH 결함 식별, proposed DTO/evidence states | complete private State/IR/identity schema; declarations synchronized, all header TUs and actual DTO isolation OPEN |
| G3 | DCR-001/002 storage/loan/selector 기반 유지 | map key/promotion, absent/default, alias/array/sequence/union, loan revocation matrix and exact PSM routing OPEN |
| G4 | bounded staging/token/clock contract | explicit budget unit/Core reservation proof, error mapping all 182 PSM inventory entries, allocation rollback, MSVC ABI design OPEN |
| G5 | representation writer offer and canonical distinction | XCDR1/2 header editions, map discrepancy, key size proof, pinned Core API compatibility and independent golden bytes OPEN |
| G6 | §§7.6.3.1/.3/.4 and §7.3.4.5 textual review | exact Annex C Traditional and 2012 Modern archive all signatures/lifetimes; version discrepancies, remaining normative tables OPEN |
| G7 | DCR trace and targeted producer-consumer contracts | source class-by-class old→new owner/keep/adapt/retire matrix; all 65 findings/21 groups disposition, regenerated diagrams, frozen review candidate OPEN |

### 추가 acceptance IDs (실행 계획, PASS 아님)
- LOOK-A12: multiple roots, mixed equivalence rejection, whole SCC lookup, dependency closure with diamond/cycle, replay pagination across store/request/snapshot, 32 octet wire limit, expired vs completed.
- LOOK-A13: Complete reply to Minimal request with verified mapping, missing/corrupt mapping, partial SCC, advertised records retained.
- LOOK-A14: pending partial reply cannot register/import; budget/timeout/cancel release; allocation failure before publish retains previous snapshot.
- MATCH-A04: local default vs missing remote QoS, strict equivalence vs directional coercion, ignore_member_names discrepancy fixture, force validation and exact legacy names.
- MATCH-A05: writer single offered encoding rejected when not accepted even if alternative would intersect; unsupported local profile rejected; representation incompatibility distinct.
- MATCH-A06: advertised-but-pending/invalid versus absent, stale participant/revision/policy/request and delayed replies.
- REG-A03: native projection/root/profile mismatch; multiple native names referencing verified same root, stale generation, rollback and pin lifetimes.
- GEN-A01: deterministic generation, static include/link isolation, matching static/dynamic golden bytes under both mappings.
- TW-A01: object/sequence canonical order, SCC hash, incomplete group, exact/prefix failure, independent bytes vs pinned Core.

## 7. 실제 검증 결과 (DCR-006)

Pinned remote manifest logical checks: {"modules":39,"edges":84,"static":["CDR","COMMON","STAT"],"dto":["COMMON"],"tw":["CDR","COMMON","TOBJ_DTO"],"match":["CDR","COMMON","COMP_EVIDENCE","COMP_NATIVE","FND_GRAPH","LOOK","MDL","SCHEMA_EVIDENCE","TOBJ_DTO","TW","TYPEID","VIEW","WIRE_SCHEMA"]}.
Selected generated declaration body checks (exact text comparison, not compiler): 10/10; COMMON:PASS, CDR:PASS, STAT:PASS, SUP_STATIC:PASS, TOBJ_DTO:PASS, TW:PASS, TYPEID:PASS, LOOK:PASS, REGISTRY:PASS, MATCH:PASS.
PSM inventory rows 182; kind counts {"operations":157,"properties":25}. Inventory existence/count only; not exact PSM validation.
No native compilation, production runtime, full diagram generation, source class migration audit, external review, Windows, vendor or performance tests executed. Earlier test evidence remains historical. Official [DDS-PSM-Cxx 1.0](https://www.omg.org/spec/DDS-PSM-Cxx/1.0/) source/API-doc archives ptc/12-10-03, ptc/12-10-04 still need raw bytes; prior audit docs/reviews/R0_34_PSM2012_REFERENCE.md is historical. Do not silently resolve archive defects.

## 8. 다음 배치 및 독립 리뷰 준비 조건

Synchronize accepted LOOK/MATCH/TW/TYPEID/REGISTRY declarations in CONTRACTS.md and generate.py outputs, update exact normative discrepancy ledger; then finish PSM/physical graph/remaining DAT/core and full migration. Run full generator and design checks on actual pinned source and Core; record compiler versions, exact blobs, result logs. Prepare one identical commit for three independent reviews only when all design gates have evidence; runtime acceptance remains later implementation gate. No external review submission or D1 approval assumed.
