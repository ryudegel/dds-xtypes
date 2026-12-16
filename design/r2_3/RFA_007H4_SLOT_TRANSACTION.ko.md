# RFA-007h4 — A09 단일 annotation slot transaction (PARTIAL)

- 기준: 807ba10aa2b3d50d4885ec85a508e3d95f53be2f, DCR-449, 승인 BLD_CORE 및 기존 draft transaction.
- 범위: TypeGraphDraft::set_annotation_member_default, assign_missing_annotation_member_ids. 새 제품 파일/엔진 없음.

## 소스 변경
기존 두 경로는 전체 State의 slots, imports, legacy schemas, applications, 각 metadata map과 insertion history를 복사한 후 한 slot을 stage하고 전체 State swap 및 build(root)를 수행했다. 이번에는 기존 stage의 descriptor, dependency, metadata item/name byte, edge cap 검사를 그대로 사용한다. 모든 throwing 준비가 끝난 후 optional displaced Slot에 이전 소유권을 이동하고 새 slot 및 counters를 commit한다. Slot move assignment noexcept를 static_assert로 명시했다. build(root)는 기존 const publication이며 실패하면 이전 Slot과 세 counters를 복원한다. 새 slot 외의 map/slot/history를 변경하지 않는다. 기존 descriptor 공유 소유권과 과거 immutable snapshot 유지.

사전 검증 step debit은 전체 복사 비용에서 slot 1, 기존 annotation_deps 수 및 parameter 수로 바꾼다. 실제 수행하지 않는 전체 복사를 과금하지 않으므로 기존 작은 validation_steps에서 이전에 거부했던 편집이 허용될 수 있다. 기존 value 검증, ID 범위/소진 검사, descriptor storage caps 및 build(root)의 독립 validation_steps는 유지한다. 전체 COMMON budget 또는 실측 memory/CPU 최적화가 아니다.

## 범위와 미완료
- 복합 import, custom/builtin callback, member insertion, topic usage 등 다중 상태를 변경하는 transaction은 그대로 유지. 전체 State copy 제거를 선언하지 않는다.
- COMMON publish_draft Status/OperationBudget의 graph/sidecar steps/items/bytes/depth, 나머지 A09 transaction 정책, A03/A12/A13은 OPEN. 008 미착수.
- 152 제품 (142 HPP/10 CPP), 17 modules 유지. canonical, main, DynamicType, pinned Core 변경 없음.
- fixture: default edit/ID assignment의 allocation failure sweep, 정확한 descriptor pointer와 unrelated imported metadata 보존, immutable snapshot 보존, unresolved dependency post-stage 실패 및 retry. 작성만 했으며 실제 실행하지 않았다.
- configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN. 독립 리뷰에서 Slot noexcept, accounting, rollback 및 실제 allocation/latency 영향 확인 필요.
