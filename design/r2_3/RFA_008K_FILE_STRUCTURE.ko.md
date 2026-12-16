# RFA-008k — 파일 생성·통합 규칙 적용 및 전수 후보 원장

기준 `340090b3391e687a5a166bacee6785d78fd1e4d8`, tree `d62733f3faf99d13c3f60d71db6ddf4db65bf939`. DCR-473 PENDING. 사용자 승인 FSR-001~010은 [AGENTS.md](../../AGENTS.md)의 최신 지침에 명시한다. 기존 파일 수 목표 폐기, canonical 및 실행/검증 제한 불변.

## 범위와 근거

- RFA_006H5_FINAL_FILE_AUDIT.tsv의 현행 152개 경로 모두 최신 tree에 존재. 이후 manifest에 추가된 6 CPP를 합쳐 158개 제품(142 HPP/16 CPP), 이전 집계 기준 유지. 시험/도구 등 범위 밖 파일은 별도; 158은 전체 저장소 C++ 파일 수가 아니다.
- cmake/XTypesModules.cmake의 detail 93 HPP + src 13 CPP 소유 manifest를 현재 tree와 정확히 대조(누락/중복 0). 나머지 52개는 이전 제품 원장 및 경로 범위이며 이 원장에서는 manifest 단일 소유를 새로 증명하지 않는다.
- RFA_008K_FILE_INVENTORY.tsv: 전체 경로/현재 blob SHA/bytes/기존 WP·계약 후보/역사 판정/소유 또는 범위/근거 수준/검토 후보/최종 판정 OPEN. 8개 현재 원문 재확인, 13개 직전 동일 HEAD 원문 확인 근거 재사용, 나머지는 tree/역사 blob만. 줄 수 미확인 OPEN; 전체 원문·AST·caller 감사 완료 아님. 줄 수는 원문 trimEnd 후 LF 분할, 기존 blank/comment 포함 물리 줄; bytes로 줄 수 추정하지 않는다.
- 기존 99개 이관 원장 및 008j 변경 원장 보존. 규칙 적용은 제품 파일 삭제/통합 승인으로 해석하지 않는다.

## 우선 후보

| 대상 | 줄 수 | 검토 |
|---|---:|---|
| CanonicalBoolean.hpp | 15 | native/static 공통 Boolean 검사 caller와 static leaf 경계 |
| WireLeafAssignment.hpp | 19 | constexpr assignment 책임, TypeMetadata/WireAssignability closure |
| TopicPolicy.hpp | 19 | TypeArena/SourceUsage 방향 및 topic lowering |
| AnnotationMemberInsertion.hpp | 32 | type_builder/binding_model Table 53 공통 계획 |
| ByteView.hpp / ScalarValue.hpp | 10 / 14 | 경량 COMMON 계약 예외, 무거운 의존성 금지 |
| NativeConversion.hpp | 17 | 독립 실행 인터페이스; include 최적화 검토 |
| IdlTypeParser.hpp | 32 | backend 인터페이스 유지; grammar include 실제 caller 감사 |
| DynamicExecutionTypeSupport.hpp / Int32ArrayXcdr2.hpp | 3 / 7 | 설치·호환 경로 유지, 외부 이관 증명 전 삭제 금지 |
| NativeData.cpp | 5676 | 최우선 대형 책임 감사, 단일 상태/owner/loan/stage 보존 |
| TypeGraphDraft.hpp | 1845 | builder-only closure, 비템플릿 CPP 배치 검토 |
| DynamicCodec.cpp / NativeData.hpp / IdlTypeParser.cpp / BindingModel.cpp | 1471 / 1462 / 1450 / 1216 | 800줄 초과 감사; 실제 분리는 별도 근거 필요 |
| BindingFacade.hpp / BindingMapping.hpp | 638 / 331 | 줄 수와 무관한 기존 WP09 미완 책임 유지 |
| TypeParser.cpp | 93 | 100줄 미만은 신규 내부 HPP 제한; 기존 compiled boundary 유지 근거 검토 |

## 단계 순서

- 008k: FSR 적용 및 전체 후보 원장 작성 (이번 제한 범위 완료, 전체 감사 PARTIAL).
- 008l: 초소형/공통 유틸, TU 전용 선언과 실제 caller/include/설치 경로 조사. 안전성이 증명된 항목만 통합 또는 내부 은닉. 변경 시 FSR-010 DCR.
- 008m: 대형 파일/클래스 책임, 특히 NativeData/TypeGraphDraft/DynamicCodec. 단일 권위 및 private 상태 유지, 템플릿 정의·ABI·archive extraction 검토. 800/1500 강제 분리 금지.
- 008n: 기존 008k 후보였던 BindingFacade/BindingMapping/Traditional/Modern/API, Parser/Provider/Descriptor 잔여 비템플릿 및 WP08/09 include/caller closure를 처리. 기존 99+008j 이관 반복 금지. 008l/m과 순서 조정은 안전한 선행 의존성이 있을 때 DCR에 기록.
- 008o: 전체 001~008 파일/클래스/함수 책임, 공통 상태/중복 구현, 메모리·실행 경로, source ownership, static DAT 비의존 및 PSM 독립성을 최종 소스 감사. FRONT_SPI 진단/peak accounting/PSM composition 등 기존 OPEN을 감추지 않는다. 009b HOLD.

이번 제품·시험·CMake 변경 없음. 정적 tree/manifest 및 문서 원장만. configure/build/compile/link/install/test/CI/benchmark 미실행. WP13/WP14/G1~G7 및 독립 리뷰/ABI/실측 OPEN. 사용자 계정 사용량 직접 조회 불가이므로 기존 1배치 저장 규칙 적용.
