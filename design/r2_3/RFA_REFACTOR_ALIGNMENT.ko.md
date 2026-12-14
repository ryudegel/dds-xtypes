# R2.3 구현 구조 정리 RFA-001 — 기준과 전수 파일 후보 매핑

- 승인 설계: `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`; 현재 제품 기준 `ef0bd0355153b769ebdcf4f867c6296c3876516f`. 원래 canonical 42개 계약(40 내부 책임 + CDR + GEN 보류), 11 WP, 단일 라이브러리 유지. 이 문서는 canonical 변경이나 독립 리뷰가 아니다.
- 사용자 최신 지시: 기존 코드 재사용은 필요한 알고리즘/구현을 **참조**한다는 뜻이다. 기존 클래스/파일 보존 의무 없음. dds-cdr는 기존 합의대로 고정 엔진 직접 재사용. 승인된 설계의 책임과 인터페이스가 우선한다.
- 전체 기능 추가(064d~064l, 164q 등)는 구조 정리 우선으로 보류. 숫자 목표 강제 금지(83은 제안에 불과). 삭제·통합은 호출자와 기능/실패/owner·budget·PSM·wire 보존 근거로 결정한다.

## 집계 및 근거

동일 기준 두 Git tree 전체 조회(truncated=false). 시험/예제/설계/CMake/외부 Core 제외: 이전 117, 현재 163, 추가 46, 삭제 0. 현재 162 header/1 cpp. 108 내부 header는 XTypesModules.cmake의 16 owner와 대조 가능. 실제 물리 책임과 WP 검증 그룹은 동일하지 않다. [파일 후보 원장](RFA_SOURCE_INVENTORY.tsv)은 163/163 실제 경로, blob, bytes, 기존/추가, 현재 CMake 소유 및 **제안** 설계 책임을 기록한다. 한 파일에 여러 계약이 있을 수 있으며 primary는 파일 배치 후보일 뿐 클래스/함수 전수 매핑을 의미하지 않는다. SELECTED_SOURCE_READ는 이전 대화 및 이번 직접 열람 대상의 일부이고 나머지는 파일명/원장 기반 후보. 클래스/함수 전수 검토, 전 호출자 증명, 컴파일은 아직 OPEN이다.

| 설계 계약 | 승인 direct deps | primary 후보 파일 수 | 판정 |
|---|---|---:|---|
| COMMON | - | 9 | 후보 매핑, 메서드 검증 OPEN |
| CDR | - | 0 | 외부 고정 Core |
| FND_GRAPH | COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| MDL | FND_GRAPH,COMMON | 22 | 후보 매핑, 메서드 검증 OPEN |
| VIEW | MDL | 4 | 후보 매핑, 메서드 검증 OPEN |
| BLD_CORE | VIEW,MDL | 4 | 후보 매핑, 메서드 검증 OPEN |
| BLD_SCOPE | BLD_CORE | 10 | 후보 매핑, 메서드 검증 OPEN |
| DAT | VIEW,COMMON | 21 | 후보 매핑, 메서드 검증 OPEN |
| TOBJ_DTO | COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| TOBJ_PROJECT | TOBJ_DTO,VIEW | 1 | 후보 매핑, 메서드 검증 OPEN |
| TW | TOBJ_DTO,CDR,COMMON | 4 | 후보 매핑, 메서드 검증 OPEN |
| TYPEID | TW,TOBJ_DTO | 4 | 후보 매핑, 메서드 검증 OPEN |
| TOBJ_IMPORT | TOBJ_DTO,TYPEID,BLD_CORE | 1 | 후보 매핑, 메서드 검증 OPEN |
| WIRE_SCHEMA | COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SCHEMA_NATIVE | WIRE_SCHEMA,VIEW | 1 | 후보 매핑, 메서드 검증 OPEN |
| SCHEMA_EVIDENCE | WIRE_SCHEMA,TYPEID | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| COMP_NATIVE | WIRE_SCHEMA,VIEW | 4 | 후보 매핑, 메서드 검증 OPEN |
| COMP_EVIDENCE | COMP_NATIVE,SCHEMA_EVIDENCE | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| IR | WIRE_SCHEMA,COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| SIZE | IR,CDR | 4 | 후보 매핑, 메서드 검증 OPEN |
| DYN | IR,DAT,COMP_NATIVE,CDR,SIZE | 1 | 후보 매핑, 메서드 검증 OPEN |
| STAT | COMMON,CDR | 9 | 후보 매핑, 메서드 검증 OPEN |
| FRONT_SPI | BLD_CORE,COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| FRONT_IDL | FRONT_SPI,BLD_SCOPE | 5 | 후보 매핑, 메서드 검증 OPEN |
| FRONT_XML | FRONT_SPI,BLD_SCOPE | 4 | 후보 매핑, 메서드 검증 OPEN |
| GEN | FRONT_SPI,IR,SCHEMA_NATIVE,TOBJ_PROJECT,TYPEID,CDR,SIZE | 0 | 별도 개발 보류 |
| TXT | DAT | 1 | 후보 매핑, 메서드 검증 OPEN |
| API_COMMON | BLD_CORE,DAT,VIEW | 11 | 후보 매핑, 메서드 검증 OPEN |
| API_TRAD | API_COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| API_MODERN | API_COMMON | 11 | 후보 매핑, 메서드 검증 OPEN |
| API_INTEROP | API_TRAD,API_MODERN | 1 | 후보 매핑, 메서드 검증 OPEN |
| API_INTEROP_FULL | API_INTEROP,TOBJ_IMPORT,TW,TYPEID | 1 | 후보 매핑, 메서드 검증 OPEN |
| API_TRAD_FULL | API_TRAD,TOBJ_IMPORT,FRONT_SPI | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| API_MODERN_FULL | API_MODERN,TOBJ_IMPORT,FRONT_SPI | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| LOOK | TYPEID | 3 | 후보 매핑, 메서드 검증 OPEN |
| REGISTRY | LOOK,VIEW,TOBJ_PROJECT,TYPEID,SUP_COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SUP_COMMON | COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SUP_STATIC | STAT,SUP_COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SUP_DYNAMIC | DYN,SCHEMA_NATIVE,SUP_COMMON | 7 | 후보 매핑, 메서드 검증 OPEN |
| SUP_CONVERT | DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE | 4 | 후보 매핑, 메서드 검증 OPEN |
| MATCH | LOOK,COMP_EVIDENCE | 2 | 후보 매핑, 메서드 검증 OPEN |
| DDS_COMPOSE | SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY,TOBJ_IMPORT,SUP_CONVERT | 1 | 후보 매핑, 메서드 검증 OPEN |

## 확인된 설계 차이

| 항목 | 근거 | 방향 |
|---|---|---|
| DAT 기존 좁은 저장 | Int32MapSample, Int32DiscriminatedUnionSample, StructureScalarSample, String8/16Sample, TypedCollectionReadStorage | NativeData와 TypedBlock의 단일 authority로 수렴. StringSampleStorage 등 실제 공통 helper만 필요한 구현 참조. 기존 lease 동작을 최종 계약으로 채택하지 않음. |
| 기존 adapter | Int32ArrayXcdr2Binding, BooleanSequenceXcdr2Binding이 전용 sample 포함 | NativeData/DynamicCodec 사용으로 caller 이관 후 삭제. 기존 독립 시험 의미 보존. |
| IR | 설계 IR.hpp는 WireSchema 기반; 현재 SerializationIR.hpp는 ValueLayout 직접 include/lower_native | 설계 방향으로 의존성 바로잡기. Static 경로 DAT 비의존 유지. |
| SUP_DYNAMIC | 설계 DynamicTypeSupport : TypeSupport; 실제 DynamicTypeSupport + DynamicExecutionTypeSupport : TypeSupport | 실행/공개 타입 경계 및 registry identity 검증 후 통합 후보. |
| FRONT_SPI | 설계 SourceResolver/ExternalTypeSource/ModelDocument; 현 TypeParserBackend/TypeSourceResolver/ParsedTypeDocument | 기능 보존 및 계약 정합성 확인. |
| 구현 은닉 | NativeData.hpp 약 350KB, 거의 전체 header-only | 비템플릿 CPP 전환, internal state private. 단일 DLL/SO, C++17, 독립 PSM 목표 유지. |
| 소스 오류 | native_data_test.cpp의 064b/c 호출명 2건 | 실제 공개 union_active_member로 수정. 시험 미실행. |

## 구조 정리 순서

1. RFA-001: 기준 동결 및 전수 파일 후보 매핑, 확인된 시험 호출명 수정. 완료는 이 산출물 범위만.
2. RFA-002: WP04 실제 클래스/함수와 DAT 계약 일대일, 전용 Sample/adapter 포함 직접 include 및 실제 caller 역추적. 유지해야 할 구현과 삭제 가능한 클래스를 확정. 기존 테스트를 공통 계약으로 이관.
3. RFA-003: WP04 통합 실제 수정, 중복 저장/레이아웃/codec wrapper 제거. 단일 native owner 유지; 기존 root/stage/loan/rollback/limit 보호.
4. RFA-004: WP04 파일 책임 및 HPP/CPP 배치, single product link/install/update. 생성/static 템플릿 예외는 분리. CMake 실제 ownership 업데이트.
5. RFA-005 이후: WP01~03, WP05~11 클래스/함수 전수 매핑, IR 경계 우선, SUP_DYNAMIC, parser/PSM/lookup 통합. 한 번에 전체 rewrite 금지.
6. 구조 정합성/기능 보존 감사 후 보류 구현 재개. 전체 구현 완료 이후 configure/compile/test/CI 순서 유지. G1~G7 OPEN.

이번에는 소스 삭제 없음. 기존 전체 소스 유지가 목표가 아니라 아직 모든 호출자 증명이 없기 때문이다. Codex 잔여량을 직접 확인할 수 없어 한 소규모 배치 후 중단. main 및 고정 Core 변경 금지. 각 후속 배치 실제 source delta와 검증 미실행 여부, DCR 추적을 남긴다.
