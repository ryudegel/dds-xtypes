# RFA-008o3 — TypeInformation Wire/Native 격리 수정

기준 `81fa02986ff4fbe1cb354333084655a5135c6246`, DCR-479 PENDING. DCR-478의 P0 staged wire leaf 직접 include 위반을 소스에서 수정했다. 전체 RFA-008 완료 판정은 아니다.

## 1. 근거 및 선택

기존 wire_leaf_headers에는 OrdinaryTypeInformation.hpp가 있으나 MinimalXcdr2.hpp는 없었다. MinimalXcdr2.hpp는 TypeObjectImport.hpp를 include하고, 실제 native importer를 수행한다. 단순히 허용 목록을 넓히거나 MinimalXcdr2::verify_*를 wire codec의 검증으로 대체하면 의미 proof/격리 계약을 훼손할 수 있다.

FSR-001/005/006/007: 기존 wire archive 내에서 Native 의미 증거 검증을 별도 CPP에 배치한다. DynamicCodec.cpp/DynamicTypeSupport.cpp는 DAT 실행 책임이므로 해당 CPP에 섞으면 정적 archive extraction 시 불필요한 DAT 의존성을 확대할 수 있다. 새 HPP/모듈/archive/엔진/상태는 만들지 않는다. 단일 기존 클래스와 friend seal authority를 유지한다.

## 2. 실제 변경

| 클래스 | 이관 함수 |
|---|---|
| OrdinaryTypeInformation | describe_closure, describe_closure_with_annotations, describe_closure_impl |
| OrdinarySccPairEvidence | verify, verify_received |
| ClosedSccPairEvidence | verify_received, verify_lookup_objects, verify, verify_with_ordinary, verify_with_dependencies, verify_received_with_dependencies |

11개 out-of-line 구현의 signature와 함수 본문을 원본과 정확하게 대조했다. 기존 CompleteObjectImport::import, MinimalXcdr2::verify_* 및 원본 body/카탈로그 대조, status/예외/선차감 budget/성공 후 output publication 순서를 변경하지 않았다. 클래스 필드/생성자/권한 구조 및 canonical wire 동작은 유지한다. TypeInformationAdvertisement부터 MinimalSccIdentityEvidence까지 원본 구간 byte-identical 확인.

- OrdinaryTypeInformation.hpp: 855→514줄. Native include 제거, MinimalXcdr2Wire.hpp/TypeLookupDto.hpp 및 필요한 Core/std 직접 include, struct ArenaLimits 전방 선언. Native limits by-value API signature 유지(정의는 CPP). Native 호출자는 완전한 ArenaLimits 및 native helper가 필요하면 소유 헤더 직접 include. 확인된 TypeDiscoveryXcdr2.hpp는 CompleteXcdr2.hpp를, complete_xcdr2_test는 CompleteXcdr2.hpp를, minimal_xcdr2_test는 MinimalXcdr2.hpp를 직접 include한다. 외부 전이 include 호환은 OPEN.
- OrdinaryTypeInformation.cpp: 450줄, 기존 xtypes_wire_core STATIC에 정확히 1회 등록. Native-dependent implementation 전용 TU; 기존 native importer를 그대로 호출. pure wire advertisement encode/decode 및 minimal identity는 HPP 유지. ordinary closure 공통 compiled 구현은 native annotation branch도 포함하므로 해당 symbol을 호출하는 소비자는 같은 archive를 링크한다. 새 standalone header-only/link ABI 보장 아님.
- adapters/dds_cdr/CMakeLists.txt: 기존 20 wire / 21 static staged allowlist 그대로. 선택 type_object 시험 범위에 generated OBJECT xtypes_type_information_isolated 추가. 오직 staged wire target으로 include, UNITY_BUILD OFF, C++17 is_complete<ArenaLimits> false와 decode 반환형 static_assert. 실제 configure/compile/실행 없음. 기존 complete/minimal_xcdr2_test의 semantic proof 회귀 경로는 변경 없이 유지.

## 3. 정적 대조 결과

| 항목 | 결과 |
|---|---:|
| 이관 본문/선언 일치 | 11/11 |
| 제품 원장 path/blob/UTF-8 byte 일치 | 160/160 |
| 프로젝트 직접 include edges | 341 |
| 모듈 직접/전이 reachability 위반 | 0 |
| project lexical cycle | 0 |
| wire leaf allowlist 이탈 | 0 (이전 1) |
| static leaf allowlist 이탈 | 0 |
| Traditional/Modern 직접 교차 include | 0 |
| module manifest owner | 107 (93 HPP/14 CPP) |

제품 160(142 HPP/18 CPP). adapter CPP 1개 추가, 삭제 없음. 008o 원장 159개에 변경 HPP 및 추가 CPP만 갱신, 나머지 최신 tree SHA/bytes 재대조. 외부 Core/libxml include는 dependency로 별도; 실제 compiler preprocessing/ABI/link/extraction 검증 없음.

## 4. 종료 판단과 다음 작업

DCR-478 P0의 직접 include 경계 위반은 소스상 해결했다. 실제 isolated compile/link/install, native caller transitive compatibility, independent review 및 WP13/WP14/G1~G7는 OPEN. 009a proof 기능 변경 없이 물리 구현만 이관했다. 009b HOLD.

전체 008은 PARTIAL: 다음 우선순위 NativeData.cpp 4537줄 core의 private template/mutation/rollback 책임 분석, TypeGraphDraft 1845줄 builder-only compiled boundary 검토, DynamicCodec/TypeObject wire 대형 파일과 소형 HPP 개별 책임·외부 caller/실측 및 FRONT_SPI diagnostics/peak accounting/PSM composition. 파일 수/줄 수 성능 목표 아님. 기존 금지에 따라 configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], pinned Core/main/DynamicType/canonical 불변. 사용량 직접 조회 불가 1배치 저장.
