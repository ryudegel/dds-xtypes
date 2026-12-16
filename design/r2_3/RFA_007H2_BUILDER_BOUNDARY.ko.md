# RFA-007h2 — TypeBuilder 독립 소비 경계

기준 `ca3641d96c60f2c3c4bf266f215929106468f7b2`, DCR-447 PENDING. 007f/A12 추가 소스 배치.

## 결정

기존 dynamic_type 소유인 AnnotationMemberInsertion.hpp, TypeGraphDraft.hpp, TypeBuilderCore.hpp의 직접 include는 model_ref/annotations/type_view 및 표준 헤더이다. 기존 경로와 내용은 변경하지 않고 manifest의 type_builder INTERFACE owner로 이동한다. dynamic_type 및 psm2012_bridge는 직접 include를 보존한다. type_builder는 DAT runtime/parser/PSM/CDR에 의존하지 않는다. 새 archive/CPP/제품 header는 없다. 기존 xtypes_model aggregate의 범위는 변경하지 않는다.

7개 builder-only test 소유 이관: annotation_type_view_test, type_graph_draft_allocation_test, type_builder_metadata_test, type_equality_test, type_builder_queries_test, annotation_member_id_graph_test, annotation_order_graph_test. 기존 dynamic_type 선택에 type_builder 자동 포함, 이동 test의 기존 dynamic_type CTest label 유지, WP03/08/09 group 명시 포함. Parser 등을 사용하는 나머지 시험은 기존 소유 유지.

## 원문 확인과 제한

- detail 93 HPP lexical 참조 확인. legacy layout/index classes의 다른 detail header 직접 사용은 FixedScalarKeyLayout의 StructureSlotLayout 확인; GEN 및 시험은 별도 소비자. 외부 및 AST 전수 감사 아님.
- JS manifest 원문 검사: 16→17 module, 93 detail header 단일 소유, 101 test 명칭 집합 동일/중복 없음. DAG 순서 유지, 기존 16 module 각각의 전이 header closure 동일. type_builder closure = type_builder/type_view/model_ref/annotations/arena/graph/foundation. 이동 7 시험의 직접 include와 변경된 owner edge 원문 확인. 실제 CMake 스크립트 실행 또는 compiler 검증 아님.
- 기존 152 제품(142 HPP/10 CPP) 유지. 신규 INTERFACE target만 추가, 실제 product/preview export/설치/ABI/link 성능은 미검증. 별도 lower CPP archive 강제 도입 보류.

## 007 잔여

A03 legacy sample layout 물리 ownership/외부 caller, A05 requirement/status/validation/view, A07~A09 full COMMON OperationBudget/status/items/bytes/graph+sidecar debit 및 transactional copy 최적화, A12 lower CPP owner의 실제 link/설치 정책, A13 전체 caller/AST/ABI/성능/독립 리뷰. 007 PARTIAL; 008 미착수. WP13/WP14/G1~G7 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. canonical/main/DynamicType/pinned Core 불변.
