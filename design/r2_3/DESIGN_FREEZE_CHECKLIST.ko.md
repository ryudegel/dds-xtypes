> 최신 R2.3-04 판정: 사용자 구현 승인 접수, 아키텍처 GO, D1 TECHNICAL_CONDITIONAL_GO. 기능별 미해결 계약은 해당 기능만 차단. [최종 통합 설계 검토](final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md), [작업 목록](final_review/IMPLEMENTATION_WORKLIST_R23.tsv) 우선. 아래는 R2.3-01 설계 동결 당시 이력이며 G1–G7 제품 검증은 여전히 OPEN. 전체 구현 전 configure/build/test/CI 금지.

# R2.3 동결 및 검증 게이트

현재 설계 보정 단계. D1 NO-GO. 두 독립 리뷰 수신 완료는 구현 승인 아님. 아래 G1–G7은 R2.2 GATE_STATUS_R22.tsv의 의미를 유지하며, G6의 외부 제품 ABI 차단만 독립 제품 범위에 맞게 재분류한다.

| gate | 설계 선행 조건 | 구현 이후 증거 | 현재 |
|---|---|---|---|
| G1 | 제품 1개/11 관리 모듈/leaf include 및 단일 Core 공급자 규칙 | Windows/Linux clean/incremental build/install, independent consumer | OPEN |
| G2 | 계약/overload/authority 정확성, 11 모듈 클래스/선언/의존 관계 및 공개 PSM per-method mapping | independent source consumer 및 실제 의미/수명 매핑 검증 | OPEN |
| G3 | DAT control/payload, borrow/loan/stage/alias 및 raw bulk contract | ASan/UBSan/TSan, fault injection, stale/revoke 및 old/consumed invariant | OPEN |
| G4 | 누적 resource debit/capacity/peak, parser/provider/lookup/attachment, concrete typed publish 및 lifecycle | 반복 실패, quota, peak/allocator/nonthrow proof | OPEN |
| G5 | pinned CDR, independent RX/TX, TypeObject/KeyHash/size/evolution/SCC/parity | 양방향 독립 canonical bytes, invalid fixtures, static/dynamic parity | OPEN |
| G6 | OMG 1.3 S01–S13 지원·제외, S05-A~E 및 beta 구분 | 자체 ABI, PSM 및 지원 vendor interop, 실제 표준 적합성 | OPEN (S05-F 후속) |
| G7 | 리뷰 trace, 정확한 계약/클래스/시퀀스/상태/index, evidence, 인수인계 및 owner approval | 검증 증거 및 사용자/개발 문서 | OPEN |

D1 선행: R23-01/02 P0 concrete support/accounting design, R23-03 자체 ABI 범위, 나머지 계약 불일치 보정, header/manifest 및 derived 산출물 동기화, 근거 미확인 표기, 사용자 승인. 구현 이후 증거를 지금 충족했다고 표시 금지. S05-F는 외부 후속. 이전 83/49 관찰은 독립 종료 없이 보존. 리뷰어가 지적한 70 blob 일치는 의미 전수 audit 아님. 과거 외부 원문 일부 미확인. 직접 렌더/AST/compile/test/CI 미실행. 성능 검증은 통합 및 지원 vendor interop과 별도 기록.
