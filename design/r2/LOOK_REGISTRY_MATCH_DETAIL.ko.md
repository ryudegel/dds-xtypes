# DCR-004 — LOOK / REGISTRY / MATCH 상태 계약 후보

기준 82df0d571c5764637b35ee87ade6de0ebae092b5. 제품 구현 변경 없음. 아래는 설계 제안이며 표준 TypeLookup wire API 확정 또는 적합성 증거가 아니다.

## LOOK
- 상태: immutable evidence snapshot, generation, record index, complete/minimal association index, bounded pagination session table. IdentityOnly는 closure 완료로 취급하지 않는다.
- insert는 검증된 evidence의 scope/profile/root/closure를 검사하고 모든 index 변경을 staging한 후 단일 publication. SCC는 전체 단위로 게시한다. 동일 ID에 다른 canonical evidence가 충돌하면 기존 상태 유지, 오류 반환. 동일 evidence 재삽입은 idempotent.
- find는 immutable evidence handle 복사 반환. erase는 index에서 제거하되 기존 handle의 수명은 유지한다. complete/minimal 연관은 검증된 대응 근거 없이는 생성하지 않는다.
- dependency traversal은 방문 집합으로 순환/중복 제거, 결정적 순서, snapshot 고정. 페이지 cursor는 해당 store/session/root/snapshot에만 유효. 만료·다른 root·다른 store·재사용 정책 위반은 거절. 세션/record/reply 제한 외에 retained bytes 및 pinned snapshot 상한 필요.
- 현재 ContinuationToken은 store identity가 없고 LookupPolicy는 retained bytes 제한이 없다. 현 선언만으로 위 계약을 만족한다고 주장하지 않는다. wire continuation point와 내부 token은 분리하며 정확한 wire mapping은 OPEN.
- 실패 시 output 및 published state 불변, 작업량 budget은 환불하지 않는다. 동시성 후보: 내부 writer serialization + immutable reader snapshot; 사용자 callback을 lock 아래 호출하지 않는다.

## REGISTRY
- participant 단위 이름 index 및 registration token index를 단일 transaction으로 게시. 이름 동일/동일 타입 재등록의 reference-count 정책은 DDS API mapping에서 확정; 임의로 덮어쓰지 않는다.
- native TypeRef와 evidence의 root 대응을 입증하지 못하면 등록 거절. 현재 register_type에는 root selector가 없으므로 다중 root evidence에서 모호함: 명시적 root 및 검증된 native-evidence binding 필요.
- token은 participant/generation/serial로 stale unregister 방지. serial wrap은 재사용하지 않고 실패. find 결과는 소유 handle로 반환하여 unregister 후에도 기존 사용자의 수명 보장. endpoint pin과 name registration lifetime은 별도 계약으로 설계.
- REGISTRY가 LOOK을 소유하거나 반대로 의존하도록 변경하지 않는다. 현재 DAG 유지.

## MATCH
- 방향: reader target, writer source. endpoint revision뿐 아니라 consistency QoS, representation QoS 및 participant incarnation 변경도 pending invalidation에 포함.
- 상태 후보: initial → pending evidence → compatible/incompatible/indeterminate; stale completion은 새 endpoint 상태에 적용하지 않는다.
- representation intersection과 실제 지원 profile은 별도 검사. 동일 ID만으로 지원되지 않는 encoding을 선택하지 않는다. representation preference 및 QoS 기본값은 DDS/XTypes normative audit 후 확정.
- evidence 부족과 비호환을 구분한다. allow_coercion/force_validation 및 이름 기반 fallback은 표준 근거 확정 전 임의 구현 금지.
- resolve_pending은 request identity, 양 endpoint incarnation/revision, policy revision 및 요청 root를 검사하고 최신 snapshot에서 재평가. 현재 PendingMatch에는 policy revision/incarnation이 없으므로 계약 보강 필요.
- 실패 시 output 불변; pending request 발행/취소는 DDS integration 소유, MATCH는 transport 호출하지 않는다.

## 설계 acceptance matrix (미실행)
| ID | 검증 |
|---|---|
| L01 | SCC 중간 allocation 실패 시 부분 게시 없음 |
| L02 | 충돌 ID, scope/profile mismatch, IdentityOnly closure 거절 |
| L03 | pagination 중 insert/erase, 만료, cross-store/root token 거절 |
| L04 | retained bytes/세션/작업량 상한 및 handle 수명 |
| R01 | 이름 충돌 및 native-evidence root 불일치 |
| R02 | stale token, participant 재생성, unregister 후 pin |
| M01 | reader/writer 방향, QoS 및 representation 교차 |
| M02 | missing evidence와 incompatible 구분 |
| M03 | stale reply, policy revision 변경, request/root mismatch |
| I01 | LOOK→REGISTRY/MATCH producer-consumer 통합 및 lock/lifetime |

## 상태
기존 LOOK/REGISTRY/MATCH/TYPEID/COMP_EVIDENCE/COMMON 선언을 읽고 설계 결함 후보를 식별했다. 이번 배치는 상태 계약 문서만 추가하며 manifest/header 변경, 컴파일, 표준 wire 대조 및 런타임 시험은 미수행. 다음 배치에서 root binding, bounded snapshot/session, pending revision 계약을 manifest와 동기화하고 정확한 표준 조항 대조 및 시험 설계를 완료한다. D1 No-Go, 독립 리뷰 제출 금지.
