# RFA-004-2 NativeData 물리 구현 분리 — 소스 범위 완료 (2026-12-15)

## 1. 기준 및 배치
- 기준 HEAD: `5cb14428bf74d70886170d8128044588a4ed305c` (004-1 감사 완료)
- 004-2a: `cd8bb7754e3db02d9083f85c06a5b6932fbcfcb0`, DCR-406.
- 004-2b: `4da24859c2f8aa5b76cad827bc441ffb165b5c2e`, DCR-407.
- 004-2c: 본 기록, 설치 소비자 fixture, DCR-408.
- 사용자 요청의 004-2 범위는 NativeData 비템플릿 구현 및 내부 전용 template의 CPP 배치와 실제 DAT 구현 소유권 정리이다. 나머지 DAT 헤더/allocator/변환/전체 제품 패키징 최적화는 004-3~7이며 현재 승인되지 않은 추가 API나 PIMPL/별도 저장 클래스를 도입하지 않았다.

## 2. 실제 소스 결과
| 항목 | 이전 | 이후 |
|---|---:|---:|
| NativeData.hpp UTF-8 bytes | 380103 | 103980 |
| NativeData.hpp newline 수 | 6186 | 1462 |
| src/NativeData.cpp UTF-8 bytes | 없음 | 330184 |
| src/NativeData.cpp newline 수 | 없음 | 5676 |
| 이관 비템플릿 정의 | 0 | 326 |
| 이관 CPP 내부 전용 template 정의 | 0 | 14 |

- 004-2a 원장 313행, 004-2b 원장 27행. 기준 및 원격 최종 소스를 다시 fetch하여 signature 위치와 original body 문자열을 대조: 337/340의 qualified signature/body 일치 및 namespace MapKey 함수 3개의 원문 전체(기존 inline 지정자 제외) 일치 확인. 이는 소스 문자열 감사이며 C++ AST/semantic equivalence/빌드 검증이 아니다.
- default argument는 HPP 선언만 유지하고 CPP에서 제거; static/explicit은 선언에 유지; constructor initializer 및 private return type qualification을 반영.
- 잔존 outer body 중 public template write_root_text는 유지. BindingDataReference의 read_typed_block, replace_typed_block, read_text_values, replace_text_values 및 transitive template closure(assign_text, write_text_value, rebuild_text) 유지. StringSampleStorage/alias 등 template와 private state layout은 caller 가시성 때문에 유지한다. 별도 PIMPL을 도입해 owner allocation을 증가시키지 않는다.
- NativeData, ConstBoundAccess, LoanLease, StagedWrite, 기존 payload/control/allocator/Stage 및 MapKey 책임 그대로. Storage ID 발급의 NativeData::next_storage_id 정의 한 곳, HPP body 없음. DLL/SO 경계의 ID 및 ABI 보장은 실측/링크 검증 전 주장하지 않는다.
- 제품 NativeData.cpp 한 개 추가. 헤더 감소는 72.64%; 합산 소스량은 선언/정의 분리로 증가할 수 있으며 실행속도/메모리/빌드시간 개선 수치로 해석하지 않는다.

## 3. 실제 build/link ownership
| 구성 | DAT 실제 구현 | 소비자 연결 |
|---|---|---|
| CDR 미설정 standalone DAT | xtypes_dat_objects → xtypes_dat_runtime STATIC | dds::xtypes_dynamic_data |
| CDR 설정, single product OFF | 같은 DAT object → runtime, 기존 xtypes_wire_core는 Core만 | DYN은 두 target 링크, static leaf는 wire_core |
| single product ON | xtypes_dat_objects 및 pinned dds_cdr object → 기존 xtypes_wire_core (OUTPUT_NAME dds_xtypes) | dds::xtypes / dynamic_data; 별도 DAT archive 생성 없음 |
| Traditional/Modern preview | 각 INTERFACE target의 DAT runtime transitive dependency | build-tree target 및 installed DatPreviewConfig |
| optional complete binding preview | 같은 DAT runtime import + 기존 wire archive | standalone preview only |

모듈 manifest에서 src/NativeData.cpp 소유권을 명시하고 CheckModuleDependencies.cmake에 중복/실제 src inventory 및 직접 include 검사를 연결하였다. CMake graph상 XML single product에서 dynamic_type을 통한 wire_core 자체 링크 cycle을 방지하도록 headers/scope private dependency를 사용. XML parser source/공개 header/TypeBuilderCore에는 DAT 직접 참조가 없음(정적 조회). 전체 XML install/link 및 transitive dependency 검증은 OPEN. static leaf 기존 header allowlist를 수정하지 않았다.

설치형 preview는 component별 같은 actual archive 및 동일 runtime export를 설치하며 preview Config가 이를 먼저 import한다. 서로 다른 compiler/configuration 또는 standalone/single product 산출물을 같은 prefix에 혼합하는 설치/update 동작은 아직 검증되지 않았다. 최종 DLL/SO, export ABI, 전체 제품 install/update는 WP12/004-6에서 검증한다.

## 4. 실행하지 않은 fixture와 후속 검증
- `native_data_link_test`: 서로 다른 2 TU, unity off, storage ID, 독립 owner, revision invalidate, cross-TU write와 stage commit.
- `binding_internal_tests/installed_dat_consumer/CMakeLists.txt`: source-tree include/library 없이 설치된 Traditional/Modern package 각각 및 양쪽 동시 import, 기존 public DAT 소비자 및 다중 TU fixture를 사용.
- 검증 단계에서 no-CDR standalone, pinned CDR + single OFF/ON, PSM 각각/동시, component-only install과 전체 install, Windows/Linux, Debug/Release, XML on/off, static isolation, 기존 rollback/budget/allocator 및 기존 전체 DAT suite를 실행할 것.
- 설치 소비자 예시(검증 게이트 승인 후에만 실행):
  `cmake -S binding_internal_tests/installed_dat_consumer -B <build-dir> -DCMAKE_PREFIX_PATH=<install-prefix>`
  한 PSM만 설치한 경우 `-DTEST_TRADITIONAL=OFF` 또는 `-DTEST_MODERN=OFF` 사용.
- 실제 configure/build/compile/link/test/install/CI/benchmark 미실행. DCR-406~408 PENDING, 독립 리뷰 및 WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가.

## 5. 다음 단계
004-3: ValueLayout/TypedBlock/FixedScalarStorage의 실제 함수 책임, HPP/CPP 배치 및 필요한 template 유지. 이미 도입된 xtypes_dat_objects 및 module manifest를 재사용한다. CDR 직접 재사용 및 single product, 기존 owner/rollback/budget, Traditional/Modern 독립 계약 유지. 파일 수 목표 없음. canonical/main/DynamicType/pinned dds-cdr 불변.
