# RFA-007b2~007g — 선택 범위 구조 정리 및 잔여 원장

기준 `b659d750025a55306d1eb219db2a3e98e6f9bfd9`, 사용자 007 전체 진행 요청. DCR-440~445 PENDING. 소스 변경 6 HPP 및 3 test; 추가 제품 owner 없음. 이번 변경은 모든 007의 완료 판정이 아니라 다음 후보에 대한 구현/판정과 잔여 원장이다.

| A | 이번 조치 | 잔여 |
|---|---|---|
| A01 | 007b1 filtered Kahn 유지 | scratch reuse/성능 |
| A02 | TypeArena::resolve_alias_with_budget 기존 공통 walk; TypeView select_union_member/visit_members/StructureSlotLayout/ArrayIndexLayout 사용 | 전체 caller/예산 감사 |
| A03 | TypeView sample index와 schema index, GEN witness 및 module owner 검토; 물리 이동하지 않음 | 전체 installed/external caller, DAT 책임 분리 설계 |
| A04 | ResolvedTypeComparison visited set raw identity key; work vector가 동일 snapshot을 소유; std::less 사용 | 재사용/recursive fixture 실행, 실제 비용 |
| A05 | collection 이름 draft override/clear/import, 기존 sidecar validator 및 put_override 사용 | 승인 CollectionIdentityRequirement/status/view, 전체 cap 및 TypeObject fixture |
| A06 | DeclarationMetadata composition 및 require_metadata_arena 공통 검사 원문 유지 | default/range/order cumulative consistency audit |
| A07 | 기존 build_many_impl 공유, opt-in size_t cumulative entry | 승인 COMMON publish_draft Status/OperationBudget 전체 구현 |
| A08 | opt-in path freeze_with_budget로 기존 steps 사용; 실패 소비 미환불 | graph/metadata consistency/sidecar items bytes 정확 계량, 기존 경로 전환 |
| A09 | draft override map State swap 및 copy-work 차감 반영; 기존 import/transaction 보존 | State copy 비용 최적화 |
| A10 | 기존 TypeBuilderFactoryCore builder/type convenience 구현 및 동일 engine 검토, 변경 없음 | 전체 factory/PSM caller |
| A11 | ScopeRegistry 두 complete 검사 공통화; source/arena provenance, lookup/resolve semantics 별도 유지 | ScopeArena budget/전체 parser/annotation caller |
| A12 | CMakeLists.txt, XTypesModules.cmake, CheckModuleDependencies.cmake 대조: model_ref/type_view/arena/annotations/scope interface, DAT object archive 별도 | 독립 lower CPP owner와 single/split install/link/export 설계; 이번 강제 이동 금지 |
| A13 | 이 원장과 DCR, 선택 변경 원문 | 전체 caller/AST/ABI/main 알고리즘 역추적/실측 및 독립 리뷰 |

## 변경 검증 조건

Equality raw keys는 enqueue 성공한 각 pair의 TypeRef가 work_에 남는 동안 주소가 유효하다. compare 재호출 시 seen_ 먼저 clear; allocation failure 뒤 같은 compare를 계속하지 않는다. metadata 주소 및 node까지 비교, snapshot fast path와 debit 유지. std::less로 unrelated pointer 순서 정의. 새 collection name은 draft에만 저장; 기존 put_override의 count/bytes accounting, null tombstone 및 source snapshot 보존. publish 시 reachable mapping만 적용하고 override된 imported entry는 복사하지 않음. 이름 없는 강제 TypeObject 정책은 이 구현에서 표현하지 않는다.

Legacy build_many는 기존 독립 freeze cap 유지. build_many_with_budget은 root admission, closure, arena의 기존 semantic debit, metadata remap을 하나의 size_t 잔여량에 연결; graph cap, consistency_steps by value 및 full COMMON items/bytes 미계량은 별도 OPEN. 실패 소비 환불 없음, out.swap은 성공 후만. ScopeRegistry는 source-only와 graph 검사 모두 per-symbol state check 순서를 유지. 신규/삭제 제품 파일 없음; 152 (142 HPP/10 CPP). 007b2~e fixture 작성 미실행. 빌드/컴파일/링크/설치/테스트/CI/benchmark 금지 준수. 파일 수/성능 개선 주장은 하지 않음.

다음 007h: A03 실제 caller/설치 및 책임, A05~A09 승인 계약/예산, A12/A13 packaging/종합 audit의 미완료분을 먼저 처리. WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned dds-cdr 불변.
