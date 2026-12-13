# R2.3 동결 및 검증 게이트

현재 설계 보정 단계. D1 NO-GO. 두 독립 리뷰 수신 완료는 구현 승인 아님.

| gate | 설계 선행 조건 | 구현 이후 증거 | 현재 |
|---|---|---|---|
| G1 | 제품 1개/11 관리 모듈/leaf include 규칙 | Windows/Linux clean/incremental build/install, Core 공급자 1개 | OPEN |
| G2 | OMG 1.3 S01–S13 지원·제외, S05-A~E 및 beta 구분 | 표준 API per-method, independent consumer | OPEN |
| G3 | DAT/borrow/loan/typed publish failure 계약 | ASan/UBSan/TSan, fault injection, old/consumed invariant | OPEN |
| G4 | resource debit/capacity/peak, parser/provider/lookup/attachment | 반복 실패, quota, peak 측정 | OPEN |
| G5 | XCDR profile/KeyHash/TypeObject canonical goldens 계획 | 양방향 독립 bytes/invalid fixtures | OPEN |
| G6 | static/dynamic parity, discovery/compatibility/registration seam | 통합 및 지원 vendor interop, 성능 | OPEN |
| G7 | 리뷰 trace, 정확한 계약/클래스/시퀀스/상태/index, 인수인계 | 결과 및 사용자/개발 문서 | OPEN |

D1 선행: R23-01/02 P0 concrete support/accounting design, R23-03 자체 ABI 범위, 나머지 계약 불일치 보정, header/manifest 및 derived 산출물 동기화, 근거 미확인 표기, 사용자 승인. 구현 이후 증거를 지금 충족했다고 표시 금지. S05-F는 외부 후속. 이전 83/49 관찰은 독립 종료 없이 보존. 리뷰어가 지적한 70 blob 일치는 의미 전수 audit 아님. 과거 외부 원문 일부 미확인. 직접 렌더/AST/compile/test/CI 미실행.
