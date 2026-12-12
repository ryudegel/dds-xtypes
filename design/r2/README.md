> 최신 리뷰 필수 추가 항목: [DCR-020 구조 단순화 검토](DCR_020_SIMPLIFICATION_REVIEW.ko.md). 기존 41개 계약은 비교 기준으로 유지하며, 리뷰에서 상위 기능 그룹/최소 실제 타깃 권고를 받는다.

# 현재 독립 리뷰 제출 자료

[review_final/README.ko.md](review_final/README.ko.md) · [G1~G7](review_final/GATE_STATUS.ko.md) · [전체 도식](review_final/index.html) · [모듈별 재사용 대응](R2_EXISTING_IMPLEMENTATION_MAP.ko.md). 기준 50ec0378906a75bc53b4d3284e39fed93d0cc083; 41 modules/92 edges; 59 SVGs. REVIEW_READY_WITH_LIMITATIONS, D1 No-Go. review_candidate와 diagrams는 역사적 자료. 실제 Core ABI와 규범 결정 등은 독립 검토 조건.

# R2 파일 관리 및 구현 전환 원칙
현재 제품 기준: 8ba382ce139f1b791b26e330bd7e0680174f4572. D1 승인 전 기존 제품 유지.

| 위치 | 권위/역할 | 구현 전환 |
|---|---|---|
| root AGENTS.md, RESUME.md, HANDOFF.md, DEVELOPMENT_STATUS.md | 작업 재개/지시/진척 | 현재 상태 요약과 링크만, 상세 계약 중복 금지 |
| root ARCHITECTURE.md, CONFORMANCE_XTYPES_1_3.md | 실제 제품 상태 | 구현 및 검증에 맞춰 단계적 갱신. R2 후보를 현재 구현이라고 기록 금지 |
| include/, adapters/, frontend/, cmake/, CMakeLists.txt | 실제 제품 | D1 후 기존 기능 재사용 및 책임별 이동/수정; 새 R2 구현은 승인된 단계에서만 |
| design/interfaces/ | R1 설계 초안 | 과거 설계, 설치/제품 빌드 금지; 승인된 대체 계약 및 parity 후 archive 가능 |
| design/r2/CONTRACTS.md | R2 선언의 단일 기준 | 승인 snapshot 보존; 제품 헤더는 실제 구현으로 변환, 단순 복제 금지 |
| design/r2/contracts/ | manifest 파생 설계 헤더 | 생성 전용; 제품 include/install 대상 아님 |
| design/r2/TARGET_DESIGN.ko.md, DCR_*.md, *_DETAIL.ko.md | 설계 설명 및 결정 이력 | 최종 설계에서 최신 결정 통합, 이전 DCR은 이력 유지 |
| design/r2/audit/ | 원문·결정·추적·검증 | 유지, 설계 및 구현 증거 분리 |
| design/r2/diagrams/ | 초기 역사 도식 | 최신 근거 아님 |
| design/r2/review_candidate/ | 특정 설계 snapshot 파생 도식/리뷰 후보 | final freeze 시 재생성, 이전 패키지는 커밋으로 재현 |

## 금지/전환 기준
- design/r2 파일 전체를 루트에 병합/복사하지 않는다. 현재 동일 branch이며 directory 분리는 버전 branch 병합과 무관하다.
- 물리 모듈 타깃과 DLL 수는 별개. 기존 qualified public API는 필요 시 compatibility forwarding 유지, native 의미 권위/TypeArena/serial engine 중복 금지. 각 SOURCE_MIGRATION/CLASS_MIGRATION row 기준으로 기존 기능 보존→모듈별 구현→회귀/상호운용→사용자 승인 후 구 코드 제거.
- D1 Go 후 제품 구현 변경 허용; 제품 구조/테스트 상태가 실제 확인된 시점에 root docs를 갱신한다. R2 contract docs는 설계 기준과 trace로 보존한다. 과거 문서/파일 이동·삭제는 사용자 확인 전 하지 않는다.
- 최종 검토 기준은 정확한 Git commit과 current manifest/decision ledger. 최신 DCR이 이전 문구를 대체하되 모순은 명시적으로 기록. review_candidate의 이전 기준 도식은 stale (DCR-017 이후)이며 최종 리뷰용으로 배포 금지.
