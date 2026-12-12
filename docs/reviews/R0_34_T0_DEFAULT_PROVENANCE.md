# R0.34 T0 — Default provenance / 이전 체크포인트 재검토

## 기준과 재검토
- 2026-12-12. 사용자 제공 branch ZIP의 comment는 부모 35d80d38cdaa2608ed8e99c794d82f04b22a189f; 515개 파일의 raw bytes 및 executable mode로 Git tree를 재구성하여 원격 부모 tree e8a6bf4a5d0cd7f9eebcfdcbf23e863acc73bb75와 정확히 일치 확인. 두 ZIP CRC 검사 통과. XTypes ZIP SHA256 a274a8594208fc3516ce994bac27edc430d71821b0050e8eeccb798337b89f52.
- CDR은 기존 보관 archive comment와 pin f9363e7a68124da5746da2ca1a2cc6383116c353 일치, archive SHA256 a29a895d5e69748551669b8ce1290d114d8a9be544dabad34f794e2b01768945. CMake는 이 로컬 경로 사용; 새 main ZIP은 이번에 검색에서 확인되지 않았고 필요하지 않음. CDR 전체 tree의 별도 원격 대조는 미수행.
- TypeView 독립 경계와 StructureSlotLayout strong types, base-first/optional slot, snapshot 검사 및 budget 설계 유지. 실제 전체 최신 소스를 확보했으므로 이전 DNS로 인한 전체 tree 복원 제약은 해소. 이전 집중 시험과 이 세션 전체 소스 기반 시험을 구분한다. SlotIndex는 layout-local 숫자이며 외부 sample index 또는 wire ID가 아님; 향후 binding이 소유 layout/snapshot을 검증해야 한다. std::map 및 슬롯별 MemberView 보유는 초기 correctness-first 선택으로 성능 미측정.
- AGENTS.md의 범용 XTypes 및 DSS 제외 범위를 재확인. DSS 통합은 별도 프로젝트이며 이 브랜치에 추가하지 않음.

## 표준 근거와 변경
- Owner PDF formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae 일치. 인쇄 pp.46–47 Default Member Value(제목 번호 7.2.2.4.4.4.9): 명시 기본값이 없는 선언은 타입 기본값, optional은 존재하지 않음. Table 9의 generic defaults와 원본 선언의 명시 기본값은 구분된다. Annex B pp.272–273 AppliedBuiltinMemberAnnotations는 unit/min/max/hash_id, CompleteMemberDetail은 ann_builtin/ann_custom; CompleteAliasBody도 같은 built-in annotation 구조를 사용한다. 현재 Complete import preview는 원본 typed member/alias default를 복원하지 못함. 다른 vendor extension이나 미래 복원 경로의 보편적 부재를 주장하지 않음.
- MemberDefaults가 유일한 typed member/alias default authority인 상태를 유지하면서 Unknown을 추가. Unknown은 구현 내부의 원본 정보 상태이며 OMG enum 또는 runtime fallback 정책이 아니다. Optional Absent, native implicit TypeDefault, Explicit, AliasDefault와 분리. 명시 값이 있는 site와 unknown marker가 동시에 존재할 수 없다. Nearest alias precedence를 보존하며 Unknown에서 declaring_alias는 처음 정보가 유실된 alias를 식별한다. AnnotationSpec의 parameter default는 기존 경로 유지.
- CompleteObjectImport는 frozen arena의 모든 dependency nodes 포함 nonoptional struct member/union branch/alias에 unknown을 기록, optional site는 제외. 빈 unknown/custom/builtin이면 기존 no-metadata 반환을 유지. 기존 metadata arena provenance/consistency constructor 경로 사용. Import work budget 및 min(ArenaLimits.metadata_items, MemberDefaultLimits.entries) cap 적용. Marker 삽입 후에만 entry/step budget 소비. Marker 및 freeze 할당 실패 시 retry 가능.
- TypeGraphDraft는 기존 source-site remap 경로에서 Unknown을 보존하며 삽입/삭제 위치 이동, explicit member override, alias set/clear, optional 전환을 반영. ResolvedTypeComparison은 exact retained declaration 비교에 marker를 포함. Wire identity/assignability/hash/serialization 변경 없음. NumericRanges::assess_default는 Unknown이면 Unknown으로 진단, 존재하지 않는 값을 생성/검사하지 않는다.
- 기존 public descriptor의 optional string 표현은 Unknown을 별도 표현할 수 없다. 새로운 공개 PSM API는 추가하지 않았고 현재 mapping을 변경하지 않음. T1은 descriptor string 또는 null pointer만 보고 implicit default를 결정하지 말고 typed selection 및 명시적 런타임 초기화 정책을 사용해야 한다.
- std::set의 site당 저장 공간, 추가 scan 및 lookup 비용과 100000 entry 초기 cap은 correctness-first이며 대규모 모델 측정/튜닝 필요. Full common publication parity, 다른 정보의 출처, Minimal-to-native 확장 및 runtime initialization은 이번 완료 대상 아님.

## 실제 시험
GCC 14.2 Release CMake (C++17, -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Wshadow -Werror), Traditional/Modern preview 및 XML 활성, 로컬 pinned CDR. 최종 집중 CTest 29/29 PASS (총 등록 107개 중 16 executable + 13 dependency/inventory).
- member_defaults_test, model_allocation_failure_test, default_range_assessment_test, declaration_metadata_test, type_view_test, type_graph_draft_test, type_equality_test, type_object_import_test, type_view_isolated_consumer, type_object_metadata_copy_test, type_builder_metadata_test, binding_mapping_test, psm2012_public_consumer, psm2012_public_aggregate_consumer, traditional_public_consumer, complete_binding_consumer.
- module_*_dependencies 12 및 module_inventory 1 모두 PASS, xtypes_header_check_type_view 빌드 성공. Isolated TypeView consumer는 실제 allowlist include path 사용.
- Unknown source test: inheritance, optional, nonoptional, union, alias, known-vs-unknown exact equality; alias precedence, range diagnostic, invalid/conflicting/duplicate marker 및 entry budget, snapshot independence. Import-copy, member edit/insertion/deletion, alias set/clear. Fault-injection executable에서 unknown_add=1, unknown_freeze=3 allocation sites 재현/rollback/retry PASS.
- Clang 17 direct compile/run 4/4 PASS: type_view_test, default_range_assessment_test, type_object_import_test, type_object_metadata_copy_test. -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. ASan/UBSan/LSan 오류 없음.
- 초기 GCC 집중 빌드 20초 실행 제한으로 중단 후 재개, isolated consumer 빌드 종료 전 CTest Not Run 1건은 빌드 완료 후 재실행 PASS. 최종 29/29는 중복 집계가 아니라 한 번의 결합 CTest 실행.
- 최신 전체 107/107, 설치 소비자, Windows/MSVC, 실제 vendor, 성능/peak memory, final independent reviews 미실행. 이번 집중 결과는 final conformance나 T0 전체 GO 아님. GitHub Actions 수동 실행 없음.

## 시험한 코드의 Git blob SHA
Local candidate code-only tree 3a58017f137358eb8d4d48ed307028b616068f58; GitHub create_tree 결과와 동일함을 확인했다. 이후 문서만 추가/갱신.
```
88c647395d2a9428655dc4f334dc4c546e6ca7dd binding_internal_tests/type_object_metadata_copy_test.cpp
8f8f1f27cfd913e76f1e6a7a09bcecdcd594792f include/dds/xtypes/detail/MemberDefaults.hpp
762deee1bf60209428a759ca553d70cd41869132 include/dds/xtypes/detail/NumericRanges.hpp
b91ed2d9d08da34d256f36a7f276bf492c86a5ea include/dds/xtypes/detail/TypeEquality.hpp
4420e14296747f3bf373d7eb6cabdffa3d906ad0 include/dds/xtypes/detail/TypeGraphDraft.hpp
526c41b0c9ea5122d6234419a40e40d6a2cc42d9 include/dds/xtypes/detail/TypeObjectImport.hpp
5e37cd538008b1c790618a1746c4fd1819ee6d90 tests/default_range_assessment_test.cpp
e348b43261f664eab932ce3070f59f2d5f3bf7a0 tests/model_allocation_failure_test.cpp
80d69b6175c2ceeb104a1d7becc4f830bfa9f5b9 tests/type_object_import_test.cpp
```

## NEXT (T0 OPEN; T1 미착수)
Range/key의 typed authority와 출처/unknown 정책, native/import common publication parity 및 allocation failure evidence 확대. Union/collection address 및 sample index/value/loan 상태표, draft DAG, Unknown default runtime initialization policy 확정. 최신 전체 Linux 및 install gate. 해당 subset 통과 후 T1 native scalar/structure부터 진행. main/stable/CDR 변경 및 수동 Actions 금지. 성능 가설과 실제 측정 구분. 전체 구현 후보 완성 후 동일 커밋으로 독립 Gemini/Claude 리뷰.
