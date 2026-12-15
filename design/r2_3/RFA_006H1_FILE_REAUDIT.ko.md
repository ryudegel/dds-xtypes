# RFA-006h1 — 001~006 물리 파일 재감사 및 첫 실제 최적화 (2026-12-16)

부모 `0e4c8416794c5d6d39b2c84d3ef6c61803646cdf`, DCR-433 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN. **RFA-007 HOLD** (사용자 지시).

## 범위와 집계

001 RFA_SOURCE_INVENTORY.tsv 원본 163개, 003l RFA_CURRENT_SOURCE_AUDIT.tsv 143개, 현재 tree 153개를 대조. 20개 전용 sample/layout/binding/hash 파일의 역사 삭제 및 10개 신규 CPP 확인. 이번 배치 NativeConversionPlan.cpp 삭제 후 152개(142 HPP/10 CPP). 최초 대비 순감 11개. 모든 파일 경로/현재 SHA/크기 및 역사 owner 후보를 RFA_006H1_FILE_REAUDIT.tsv 173행(현재 153 + 역사 삭제 20)에 기록. tree-only와 현재 원문/이전 lexical 감사 증거를 명시하여 전수 source 검토로 오인하지 않음.

| 범위 | 재감사 판정 |
|---|---|
| 001 | 기준 inventory의 owner 후보와 실제 현재 tree 갱신. 역사 수치 목표 부활 금지. |
| 002 | string/map 전용 storage 제거 유지, 복원/별도 엔진 추가 없음. |
| 003 | scalar/union/array/sequence/typed layout 전용 저장 및 binding 제거 유지. 기존 003l X01~X14 책임 경계 보존. NativeData/ValueLayout/TypedBlock 및 budget/owner/loan/transaction 권한은 별개. |
| 004 | 18-file DAT 감사 원장과 current source/manifest 대조. NativeConversionPlan.cpp와 NativeConversion.cpp는 동일 DAT object target 및 동일 conversion family, 외부 API는 그대로 두고 구현 단위 통합. allocator CPP는 별도 PMR/owner 책임이 있어 유지. NativeSchema는 independent projection, ValueLayout/TypedBlock/FixedScalarStorage는 별도 데이터 책임 유지. |
| 005 | DynamicCodec HPP/CPP와 IR/SIZE/KEY/GEN, static leaf 분리 유지. 네 Boolean/Int32 array/sequence Xcdr2 alias는 실제 설치/staged/consumer 경로 때문에 유지. 잔여 non-template 및 include closure/GEN 호출자 확인 다음 배치. |
| 006 | DynamicExecutionTypeSupport.hpp는 152-byte compatibility include이며 설치 목록 및 설치 fixture에서 사용. 삭제 보류. 4개 변환 header는 typed template/friend/field pack 구조라 단순 병합 금지; non-template body 이관과 compatibility 경로 검토. TypeRegistry는 별도 participant authority, BuiltinExecutionTypeSupport는 compose 경계. 기존 wire archive 소유와 static DAT 비의존 유지. |

## 실제 변경 (source placement)
- src/NativeConversionPlan.cpp의 make, step, resolve 정의를 기존 src/NativeConversion.cpp에 이관. 기존 execute, trim 정의 유지. namespace 본문 두 부분 각각 UTF-8 5017 / 3425 bytes byte-identical; 새 파일 8561 bytes. 별도 plan/execute class 및 두 header(API, state, budget, failure, staged write)는 변경하지 않음.
- cmake/XTypesModules.cmake의 xtypes_sources_dynamic_data에서 삭제된 CPP 한 항목 제거. 같은 xtypes_dat_objects 소유, product archive 또는 기존 split DAT runtime에 들어감. 현재 tree의 14개 CMakeLists/.cmake/build script/workflow 경로 전부 원문/sha/byte 검증하고 NativeConversionPlan.cpp 직접 참조가 위 manifest 한 곳인 것을 확인. 다른 build 시스템/외부 소비자/매크로/AST 전수는 OPEN. 실제 compile/link/install 및 archive extraction granularity, plan-only consumer binary size 영향은 검증 필요; 성능 향상 주장하지 않음. 이관으로 plan-only archive extraction 시 execute 의존성까지 링크될 수 있다.
- 기존 native_data_test/value_layout_test/native_dynamic_codec_test의 plan/execute fixture 유지(미실행). 신규 storage/codec/class 없음.

## 잔여 및 진입 게이트
006h2: 005/006 DYN/SUP HPP/CPP, alias 및 GEN/설치 caller, include closure 실제 감사. 006h3: conversion typed/non-template 책임 및 파일 배치. 006h4: registry/builtin 및 packaging 경계, 필요 시 CPP/헤더 이관. 006h5: 001~006 전체 후보에 대해 유지/통합/삭제/보류 이유와 제품 파일 수 및 미검증 원장 마감. 순서 후보이며 근거에 따라 소규모 추가 배치 가능. 007은 사용자의 요청대로 최적화 범위 종료 판정 전 시작하지 않는다. 007의 DCR-433 예정은 본 배치 사용으로 더 이상 유효하지 않다. 외부 호환성 확인 없이 설치 header 삭제 금지, 강제 파일수 목표 없음. 독립 리뷰 PENDING. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가로 이번 1배치 종료.
