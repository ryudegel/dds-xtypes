# RFA-007b1 — 공통 filtered Kahn 순회 (2026-12-16)

기준 `ee6e3987be9684e8630092e1616297a5bfc15d7d`, DCR-439 PENDING. RFA-007a A01 부분 구현, A02~A04 OPEN.

## 원문 근거 및 변경

FND_GRAPH 계약은 기존 TypeGraph/TypeGraphBuilder 재사용, MDL 계약은 immutable TypeArena 유지. 기존 TypeGraph.hpp와 TypeArena.hpp의 두 Kahn 순회 원문 및 graph_test/arena_test/union_arena_test의 관련 fixture를 대조. 기존 inline 순환 검사 다음 nonaggregate 순환 검사가 수행되며 둘은 서로 다른 정책이다.

| 검사 | 노드 | edge | 실패 |
|---|---|---|---|
| TypeGraph::has_inline_cycle | 전체 | Inline만 | freeze_impl에서 inline type dependency cycle |
| TypeArenaBuilder::validate_recursive_shapes | StructSpec 및 UnionSpec 제외 | 양 endpoint가 포함된 모든 edge | non-aggregate recursive type |

공통 private has_filtered_cycle 템플릿에 노드·edge predicate를 전달한다. 기존 arena node mask, 진입 차수의 중복 edge 계수, queue 처리 순서, 포함 노드 count 비교를 유지한다. TypeArenaBuilder만 friend로 접근; 외부 공개 메서드 추가 없음. 각 검사는 O(V+E) 시간, O(V) scratch. 기존 graph freeze, SCC Kosaraju local labels, alias 해석, validation_steps 차감 및 검사 순서/오류 문구 유지. 두 pass의 scratch 재사용은 아직 수행하지 않았다. 성능 개선 또는 할당 감소를 주장하지 않는다. 제품 152(142 HPP/10 CPP), 파일 수 목표 없음.

## 회귀 fixture 및 검증

graph_test: parallel inline edge + indirect return + 추가 incoming edge 및 SCC partition 검사. arena_test: 모든 노드 제외되는 induced graph와 map key/value 동일 target 검사. 기존 exhaustive 3-node graph, 100000-node chain, invalid sequence/map/alias cycle, legal aggregate recursion 및 union recursion 유지. 추가 fixture 작성만 완료. 현재 단계 configure/build/compile/link/test/install/CI/benchmark 금지에 따라 실행하지 않음. C++17 source-level review만; AST/외부 caller/ABI, 실제 성능, 표준 전수 검증 및 독립 리뷰 OPEN. WP13/WP14/G1~G7 OPEN.

## 다음

RFA-007b2: A02 alias 공유 경로 및 by-value/cumulative budget, A03 VIEW sample/schema 책임·GEN caller, A04 semantic equality vs snapshot 및 visited pair 비용. 007c metadata, 007d draft publication, 007e scope, 007f packaging, 007g audit 미착수. canonical/main/DynamicType/pinned Core 변경 금지. 계정 잔여량 확인 불가로 소배치 1개 종료.
