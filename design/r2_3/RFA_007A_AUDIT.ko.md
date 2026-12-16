# RFA-007a — TypeModel / TypeBuilder 책임 및 의존성 감사 (2026-12-16)

부모 `85d73e68708acae66ee97ec3949d2802cc1e5f2c`, DCR-438 PENDING. AUDIT_COMPLETED_SELECTED_SCOPE / PARTIAL. 006h 계획된 source batch 종료 후 사용자 지시로 007 시작.

## 감사 범위와 근거

승인 FND_GRAPH, MDL, VIEW, BLD_CORE, BLD_SCOPE 5개 계약 원문을 현재 HEAD에서 재조회. 기존 RFA_006H5_FINAL_FILE_AUDIT.tsv의 WP02/03 historical candidate를 기준으로 41개 현행 헤더(27 WP02 / 14 WP03), UTF-8 486553 bytes 원문을 SHA/size 대조하여 검사. CMake module owner, direct includes, candidate lexical type/alias and signature starts를 원장으로 기록. WP02/03 verification group 전체는 scope/arena뿐 아니라 공유 dynamic_type의 parser/PSM 등도 포함하므로 historical 41개가 전체 그룹의 모든 파일이라는 주장은 아니다.

- RFA_007A_INVENTORY.tsv: 41개 원문 file/owner/size/include evidence.
- RFA_007A_SYMBOLS.tsv: 1427개 lexical row (247 type/alias 후보, 1180 signature-start 후보; 중첩 선언/forward/호출처럼 보이는 줄 등 포함, 함수 개수나 AST 아님).
- RFA_007A_CALLER_WITNESSES.tsv: 선택한 15개 downstream/test 원문에서 247개 symbol-reference lines; 매크로, 간접 호출, 외부 caller 전수 아님.
- RFA_007A_FINDINGS.tsv: 13개 책임/후속 후보, 계약 및 source evidence, 보존 조건, 검증 대상.

## 확인한 구조

TypeGraph/TypeGraphBuilder가 dependency/graph owner. TypeArenaBuilder가 descriptor, graph, validation 및 immutable TypeArena freeze를 담당하고 TypeRef는 arena+node+optional metadata provenance를 유지. DeclarationMetadata는 sparse sidecar composition, CollectionDeclarationIdentity는 기존 arena-bound 이름 sidecar owner. TypeGraphDraft는 owner-bound editable Id와 transactional State를 가지며 TypeBuilderCore/FactoryCore가 내부 construction API를 제공. ScopeRegistry/ScopeSession/ScopeArena 및 scoped model은 namespace/forward declaration/source site 의미를 보유한다. 기존 SCC iterative Kosaraju, alias resolution template, graph draft reachable union, immutable metadata를 재사용; 새로운 type model/graph engine 금지.

## 핵심 후보

1. TypeGraph::has_inline_cycle()과 TypeArenaBuilder::validate_recursive_shapes()의 Kahn traversal은 각각 inline edge와 non-aggregate node induced graph를 검사한다. 같은 algorithm family이나 의미가 다르므로 단순 삭제/동일화 금지. scratch/predicate reuse 및 graph limit을 007b에서 검토.
2. resolve_alias_node는 이미 Arena/Ref/Draft에서 공유한다. 추가 알고리즘 금지. by-value/cumulative work 및 snapshot/equality 구분을 점검.
3. VIEW에는 StructureSlotLayout / StructureSampleIndexView / SampleIndex와 schema ArrayIndexLayout / VariableCollectionIndexLayout가 함께 있다. GEN의 실제 TypeRef path가 두 collection schema helper를 호출한다. sample index는 DAT 책임이라는 계약을 검토하되 schema helper까지 DAT로 옮겨 host generator를 역의존시키지 않는다. 기존 PMR resource 수명/declaring/effective/slot/sample 좌표를 보존.
4. CollectionDeclarationIdentity는 기존 이름 sidecar를 보유하고 TypeGraphDraft::copy_metadata는 import 이름을 remap한다. 현재 Draft State에 collection 이름 편집 override가 보이지 않으므로 승인 set_collection_identity/collection_identity/validate_collection_identities 계약은 후속 이행 후보. 새 published storage 금지. 이름/shape/cap/clear/atomicity를 검증.
5. TypeGraphDraft::build_many는 이미 root owner/defined 확인, 입력 순서·duplicate root 및 한 snapshot 공유, failure output 보존을 구현한다. BLD_CORE publish_draft의 caller OperationBudget/status 경계와 실제 debit을 기존 engine 위에서 구현해야 한다. build_snapshot가 arena.freeze()로 내부 validation_steps를 새로 시작하는 점과 ScopeArena/TypeObjectImport가 사용하는 freeze_with_budget의 차이를 확인; 누적 예산 의도와 비용 측정 이후 007d에서 변경한다. graph algorithm 전체가 이 budget으로 이미 계량됐다고 가정하지 않는다.
6. TypeModel의 lower layer는 독립 interface targets이다. HPP/CPP 분리 시 no-CDR 및 split consumers, existing module dependency checker, single product archive를 함께 설계해야 하므로 DAT나 wire CPP에 억지로 합치지 않는다.

## 개발 순서

007b FND_GRAPH/MDL/VIEW; 007c Annotation/Metadata; 007d TypeGraphDraft/TypeBuilderCore; 007e Scope/descriptor; 007f HPP/CPP 및 packaging; 007g 종합 audit. 분량/근거에 따라 소배치 추가 가능. 007a는 계획대로 audit/decision ledger 배치이며 제품 source 변경/기능 구현 없음. 실제 007b의 함수 변경은 다음 DCR-439 후보. 006h에서 남긴 open issue 및 승인 canonical 변경 금지 유지.

## 제한

전체 클래스/함수/call graph AST와 모든 외부/generated/installed consumer는 확인되지 않았다. 현행 main 비교도 이번 범위에서 수행하지 않았음. 정확한 최적 파일 개수 또는 성능 개선율을 주장하지 않는다. 제품 152(142 HPP/10 CPP) 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. 독립 review PENDING, canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 확인 불가, 1 audit 배치 종료.
