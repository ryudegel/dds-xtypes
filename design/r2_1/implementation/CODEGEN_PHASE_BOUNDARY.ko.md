# R2.1 개발 범위 결정 — CodeGenerator 후순위 분리

2026-12-13 사용자 요청 반영. 부모 b32f7bf1b367941b68a3c313c8d36b927192f861. 기존 41 논리 책임/12 관리 모듈은 이력 및 최종 범위 추적용으로 유지하되, M11 GEN은 1차 XTypes runtime 개발·독립 리뷰의 직접 대상에서 제외하고 최하위 후속 작업으로 관리한다. D1 NO-GO 및 표준/ABI 미결 유지. 제품 소스/CMake/기존 GEN 구현 삭제·이동 없음.

## 책임 및 리뷰 범위

| 항목 | 1차 XTypes runtime | 별도 후속 |
|---|---|---|
| M11 GEN: host IDL/XML 모델→정적 C++ declarations, traits, codec source, type metadata 출력 | 실행·상세 구현·GEN 자체 리뷰 제외 | 생성기 설계, 구현, 독립 리뷰 및 생성 결과 검증 |
| M07 STAT/static leaf 및 shared COMMON/IR/SIZE/KeyProjection/CDR 호출 계약 | 라이브러리 설계·구현·리뷰 포함 | 생성기에서 같은 계약을 소비 |
| M09 SUP_STATIC 및 runtime type metadata/registration 경계 | 포함(실제 ABI 승인 범위 내) | 자동 생성된 타입의 통합 검증 |
| M10 TypeParser | runtime XML/IDL 동적 타입 지원에 필요한 범위 포함 | GEN 전용 CLI/options/output integration 후속 |
| 기존 primitive generator | 현재 소스/이력 보존, 재작성·확장·제품 승격 보류 | 기존 slice 재사용 |

GEN은 host 개발 도구(배포 형태 dds-idlgen 실행 파일 후보)이며 target runtime이 GEN이나 CLI를 링크하지 않는다. GEN은 검증된 parser/model/IR/SIZE/type metadata 등을 host에서 소비할 수 있다. 1차 런타임 정적 타입 검증에는 기존 hand-authored/typed fixture 또는 수작업 작성한 representative StaticCodec/TypeTraits를 사용한다. 자동 생성기를 실행해야만 runtime build/test가 가능한 구성 금지. 해당 fixture는 실제 public API/codec 계약에 맞춰 review/test하고 generated code general correctness를 증명했다고 기록하지 않는다. 기존 독립 static include/negative dependency, XCDR1/2 bytes/size/key 및 runtime static/dynamic parity 검증을 제거하지 않는다.

```mermaid
flowchart TD
  A[IDL / XML] --> G[Host CodeGenerator: deferred]
  G --> O[Generated C++ source and metadata]
  O --> S[Static runtime contract]
  F[Existing or hand-authored typed fixture] --> S
  D[DynamicData / Dynamic codec] --> C[dds-cdr]
  S --> C
  R[TypeSupport / DDS integration] --> S
  R --> D
```

## Gate와 순서

1. 1차: TypeParser(runtime 범위), TypeDiscovery, TypeSupport, LanguageBinding 및 공통 runtime 계약의 잔여 상세 설계 → 해당 범위 전체 다이어그램/독립 리뷰 → 사용자 승인 → 승인된 runtime 전체 구현 → compile → 모듈 시험 → 통합시험 및 applicable interoperability/performance. GEN 자체 상세 설계·구현·리뷰·실행이 1차 완료의 선행 조건이 아니다.
2. G1–G7 기존 gate/지적 추적을 삭제하지 않는다. GEN 전용 미결 및 테스트는 DEFERRED_GEN으로 분리하고 1차 리뷰 요청 시 명시한다. shared IR/SIZE/STAT/SUP_STATIC, runtime dependency isolation, generated-code 소비 계약과 원본 리뷰의 공용 이슈는 계속 1차 scope에 포함. D1 또는 G1–G7을 이 범위 변경만으로 통과 처리 금지. GEN 없는 build/fixture를 실제 검증하기 전 PASS 금지.
3. 후속: GEN 상세 설계→독립 리뷰(별도, 배포 전)→구현→compile/test→생성 결과의 독립 vendor/byte parity 검증. 1차 runtime 승인 범위와 후속 generator 승인 범위는 구분. 자동 코드 생성 지원 완료 또는 전체 표준 적합성을 미리 주장하지 않는다. 기존 review candidate/final artifacts는 당시 이력으로 보존, 최종 runtime review package에서 범위 표기 갱신.

CodeGenerator를 별개 저장소로 물리 분리하거나 별도 executable/packaging을 확정하는 것은 이번 승인 범위가 아니다. 저장소 내 host 모듈로 유지하고 실제 배포 설계에서 선택한다. 고정 dds-cdr 불변.

## 2026-12-13 후속 사용자 지시

GEN 상세 설계와 전체 설계 정합성 검토는 지금 수행한다([상세](CODE_GENERATOR_DETAIL.ko.md), [감사](INTEGRATED_DESIGN_AUDIT.ko.md)). 이전 문서에서 GEN 상세 설계를 후속으로만 둔 일정은 대체. 독립 host 도구, 최하위 구현 우선순위, 1차 runtime 자체 독립 리뷰 제외 및 static runtime 검증 유지. GEN release review 별도.

## 2026-12-13 최신 설계 방향: ddsgen

사용자 확정 명칭은 **ddsgen**. [DDSGEN_DECISION](DDSGEN_DECISION.ko.md)이 이전 명칭/언어/GEN 공용 IR 의존 설명에 우선한다. Python 기반 독립 개발 도구 방향이며 기존 C++ GEN 상세 계약은 역사적 후보로 보존. 공통 C++ IR 및 WirePlan 재사용을 강제하지 않는다. runtime 11개 모듈 및 도구 별도 관리, 정적·동적 wire parity 검증 유지. D1 NO-GO.
