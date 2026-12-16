# RFA-008o16 — Traditional explicit parser selection / import work (PARTIAL)

기준 부모 `fef71d49a44318611217a101661c41eef5fa30eb`. DCR-497~498. 008o15 이후 실제 잔여 WP09 경로를 조사했다.

- 기존 ExternalTypeLoading::find_named의 단일 검색/정규화 의미 재사용. legacy 2-argument symbol 및 예외 경로 유지, 명시 parser 경로에서만 requested/name validation, root 방문(items), 비교의 논리 steps를 caller OperationBudget에 차감. 실패 시 output 및 vector 이동 없음; fixed COMMON Binding failure 기록. 기존 case-sensitive/absolute-name policy 유지.
- TypeGraphDraft 기존 import transaction을 import_type_impl로 추출, legacy 경로 기존 local validation limit 유지. explicit import_type_with_budget는 COMMON with_validation_step_limit으로 더 작은 local/caller step cap과 실제 차감량 정산, 실패 rollback 그대로. 캐시 hit 및 미계상 allocation/비교/descriptor work를 exact metering으로 주장하지 않는다.
- TypeBuilderCore/FactoryCore에 additive import work overload. 기존 FactoryCore::make 및 TypeBuilderFactoryCore 재사용. FactoryCore는 call-local candidate, 기존 import step delta를 성공/실패 모두 COMMON budget에 정산 후 성공에만 handle swap. Traditional URI/document injected preview 경로에서 해당 선택/복사 overload 사용. 표준-form API와 legacy global slot 유지, Modern 기존 projection 정책 변경 없음.
- type_parser_boundary_test, binding_mapping_test, type_graph_draft_test에 선택 예산/NotFound 및 move/atomicity, import step 부족/handle 유지/rollback/retry fixture 작성. 실행하지 않음.
- 제품 8개, 기존 시험 3개 수정; 신규 제품 파일/모듈/archive 없음. ExternalTypeSource 직접 OperationBudget include는 이전에 이미 전이로 접근한 foundation 계약. closure 원장 348→349 직접 edges, 163개 전이 도달 집합 동일, lexical cycles 없음; 실제 preprocessing/compile/link/ABI/전체 caller 검증 아님. 원장 changed 8 blob/byte 갱신 및 008o15 XML standard optional include 기록 보완. canonical 42 및 pinned Core/main/DynamicType branch/009a 불변.
- 남은 008: Traditional import allocation/items/bytes/peak 및 모든 semantic steps; Modern 개별 projection accounting; full injected standard PSM composition; FRONT_SPI built-in diagnostics policy, provider 사전 allocation, 정확 peak/semantic depth/work; 전체 함수 의미/중복/외부 caller, ABI/실측/독립 검증. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci].

## 변경 제품 blob

- `include/dds/xtypes/detail/ExternalTypeSource.hpp` — `223980673f8eefe053ce4290b8020e3d10bb4edc`, 7473 bytes, 133 lines
- `src/TypeParser.cpp` — `1ce047e85ed019a96cc8fc1db6cf42e4c9e34604`, 9941 bytes, 185 lines
- `include/dds/xtypes/detail/TypeGraphDraft.hpp` — `d07af2c17cfabe993d27ab595ac7ae3f4594f041`, 79017 bytes, 1260 lines
- `src/TypeGraphDraft.cpp` — `f4300779a8a72c8f589097cc8083c186cbcdb172`, 38270 bytes, 650 lines
- `include/dds/xtypes/detail/TypeBuilderCore.hpp` — `e049339d9800dc5c5b89cf7e5b9f037bf37777c7`, 31981 bytes, 495 lines
- `include/dds/xtypes/detail/BindingFacade.hpp` — `a4603fa2d461fff61b580b7a6ca911813fddc034`, 28956 bytes, 419 lines
- `src/BindingModel.cpp` — `66f8067f2a603f72fe9dad291971cd8e1c5706f8`, 57998 bytes, 948 lines
- `include/dds/xtypes/traditional/DynamicType.hpp` — `8a419a2b9dd5f3f5b058a4955008140af4408e58`, 37349 bytes, 503 lines

계정 사용량 직접 조회 불가.
