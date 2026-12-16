# RFA-008o21~o32 순차 실행계획

사용자 2026-12-16 승인. 시작 HEAD `79686460fe4cfe4b2917e258174b019702ba8f8c`. 기존 FSR-001~010, canonical 42, C++17, single model/registry/pinned dds-cdr 및 실행 금지 유지. 필요한 TYPEID/TOBJ_IMPORT 선행 범위만 DCR로 앞당기며, 009b 일반 작업은 HOLD. 각 단계는 실소스와 fixture/감사 원장, expected HEAD fast-forward [skip ci] 저장. 미완료를 완료로 표시하지 않는다.

| 단계 | 종료 목표 | 현재 상태 |
|---|---|---|
| 008o21 | VerifiedTypeEvidence 선행 계약 및 proof minting | PARTIAL: exact ordinary Complete multi-root union; Minimal/SCC/mixed OPEN |
| 008o22 | verified native import 및 PSM composition | PARTIAL: root-scoped ordinary Complete import + both contexts |
| 008o23 | FRONT_SPI 전체 논리 자원 계상 | PARTIAL: shared steps, IDL/XML lookup, XML URI ownership |
| 008o24 | allocator peak policy/실제 allocation bound | PARTIAL: source pre-admission only; actual peak OPEN |
| 008o25 | Traditional PSM 계약 보완 | PARTIAL: DAT wrapper logical charge |
| 008o26 | Modern PSM 계약 보완 | PARTIAL: DAT type projection logical work |
| 008o27 | 공통 엔진 및 소유권 최적화 | PARTIAL: common typed view reuse and nil clone |
| 008o28 | NativeData/TypeGraphDraft 최종 감사 | PARTIAL: selected audit + override lookup reuse |
| 008o29 | CDR/TypeObject/Discovery 경계 감사 | PARTIAL: selected verified import/discovery/link boundary audit |
| 008o30 | 전체 함수/외부 caller 감사 | PARTIAL: selected internal callers; external/full audit OPEN |
| 008o31 | 전체 파일/모듈/API 구조 최종 감사 | PARTIAL: 168 blob and 363-edge lexical graph audit |
| 008o32 | 008 소스 종료 및 009b 전환 판정 | HOLD: 008 closure criteria not satisfied |

소스 종료와 WP13/WP14 실행·독립 리뷰 구분. 필요한 구현/감사 미완료이면 PARTIAL 유지. 추가 범위 확장은 승인 필요.
