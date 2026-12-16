# RFA-007h8 — physical sample boundary and transaction narrowing (PARTIAL)

기준 344672c8b23f911273fc772035c6cf704621fb19; DCR-453/454. 승인 VIEW/BLD_CORE, A03/A09.

## A03
- 기준 tree의 비-design C++ source 283개(93 detail headers + 190 other files)를 SHA 대조 후 SampleIndex, StructureSampleIndexView, VariableCollectionIndexLayout 토큰으로 어휘 검색. TypeView.hpp 정의 외 직접 사용: binding_internal_tests/type_object_metadata_copy_test.cpp:144,154,159; tests/loan_clone_allocation_test.cpp:154,156,158; tests/scalar_sample_test.cpp:233,243; tests/type_view_test.cpp:107~110,202~206. 다른 repo 내 직접 토큰 참조 없음. AST/매크로 확장/외부 생성물은 미검증.
- 5602 UTF-8 bytes의 두 class와 SampleIndex 정의를 기존 DAT ValueLayout.hpp로 byte-identical 이동. TypeView에는 schema StructureSlotLayout, ArrayIndexLayout, variable_collection_element_limit 유지. FixedScalarKeyLayout/GEN은 DAT 의존 없이 기존 schema path 사용.
- 두 sample 시험 block을 신규 DAT sample_index_view_test.cpp로 그대로 이관, schema-only bounds는 type_view_test에 유지. 나머지 세 caller의 include를 ValueLayout.hpp로 명시. 17 module, detail 93 HPP, 102 manifest tests. 공개 PSM 불변. 내부 detail 헤더 소비자는 이제 ValueLayout.hpp를 include해야 한다; 외부 source compatibility/ABI는 독립 검토 대상.

## A09
- import_type은 기존 append-only import_into를 호출, 실패 시 최초 slot cutoff 이상의 imports/legacy_schemas entry와 appended slots 제거, items/bytes/edges 복원. 기존 slot은 restage하지 않는다. rollback scan은 실패 시만 O(cache size), allocation/budget 불필요. 성공 때 whole State copy 제거. 벡터 capacity는 실패 후 달라질 수 있으나 공개 descriptor/ID/counters는 복원.
- topic usage lowering은 기존 single-slot rollback을 공통 stage_slot_transaction으로 사용하고 마지막 strong-guarantee put_override를 수행한다. 기존 annotation edits도 같은 helper. 복합 custom/callback/member insertion은 아직 whole State copy 유지; 실제 복사하는 imports.size를 debit_copy_work에 추가.
- local validation admission 변화: 실제 하지 않는 copy debit 제거, 남은 복합 copy의 import map debit 추가. 실패/할당 sweep/legacy cache/graph cap retry/COMMON custom metadata fixture 작성만.

제품 152(142 HPP/10 CPP) 유지. A12/A13 최종 disposition, residual full accounting 및 compound transaction 검토 OPEN. 008 미착수. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN, independent review PENDING.
