# R2 — 독립 리뷰 제출 전 G1~G7 간소화 자체 점검

설계 계약 고정 기준 50ec0378906a75bc53b4d3284e39fed93d0cc083. 도식 및 추적 증거 07d4260557d4b6b2755cc2966c429d1a692f1e98. 제품 8ba382ce139f1b791b26e330bd7e0680174f4572, Core f9363e7a68124da5746da2ca1a2cc6383116c353. **REVIEW_READY_WITH_LIMITATIONS / D1 NO-GO**. 이 상태는 독립 설계 리뷰를 수행할 수 있다는 의미이며 최종 설계 승인·표준 적합성·실행 검증 성공이 아니다. 사용자 지시에 따라 자체 점검은 누락/일치/근거 존재만 확인하고 설계의 타당성은 독립 리뷰어에게 맡긴다.

| 게이트 | 이번 설계 점검 실제 결과 | 독립 리뷰에서 판단할 사항 |
|---|---|---|
| G1 모듈 경계 | 41 modules, 92 edges, acyclic; 41 physical rows agree; static/TW isolated; full PSM parser backend injection | SOLID, 실제 물리 분리 후보와 host/target 경계 |
| G2 선언 일치 | 41/41 generated header Git blob SHA agreement; 271 qualified design declaration/retained-alias records | 소유권/상태/API 충분성, 13 ambiguous textual references explicitly recorded |
| G3 DAT | 83 Annex C entries mapped to common native access or descriptor projection; root/loan variant, scoped access and staging | S08 promotion/descriptor/default/public ID and loan self-type/complex copy contract completeness |
| G4 자원·오류 | Budget, DataAccessLimits, DiagnosticSink, transactional semantics and state transitions documented | no-throw publication, allocation quotas, PSM error/nil and lifecycle design |
| G5 Core | pinned Core actual header routing, SIZE single authority, explicit wire/extent/profile contracts | S01–S04/S07/S09/S10 normative alternatives, exact size proof and opcode completeness |
| G6 standards | 182 Traditional candidate rows, 51 flagged cases with proposed choices; 73 Modern documented entries plus source-only coverage; S01–S16; 63 Beta changebar markers | exact target Core public aliases/ref ownership/allocator/exception ABI not supplied; source contradictions and normative choices not independently resolved; 1.4 Beta deferred |
| G7 coverage | 104 source path candidates, 325 canonical existing product records (382 historical minus 55 draft minus 2 duplicate), 65 original findings traced, 59 SVGs | not complete source method/AST semantic parity; actual split and old/new regression after D1; independent disposition for all 65 |

Product/build/test/source comparison: 215 distinct paths, 0 changes against product baseline. Actual checks on Git tree; no compiler, execution, ABI, vendor interoperability or golden bytes tests. No independent reviewer decision yet.

## Review disposition
59 findings have concrete response proposals; 6 previously GAP rows now have explicit response and limitations (REVIEW_WITH_LIMITATION). Zero rows labeled GAP is bookkeeping for availability of a review response, **not zero remaining defects**. 65 remain OPEN/NOT_INDEPENDENTLY_CLOSED. S05 remains a material condition: actual SMART DDS Core PSM ABI integration headers are not available. Reviewer may require additional design amendments before approving implementation. If final design freeze is interpreted as exact approved public binding ABI, that freeze is not complete. All reviewer conditions, S01–S13 normative decisions and owner approval must be satisfied before corresponding implementation work. No D1 Go is inferred from this packet.

## 필수 추가 검토 — 구조 단순화와 유지보수성 (DCR-020)

**[DCR-020 모듈 단순화 및 타 벤더 비교](../DCR_020_SIMPLIFICATION_REVIEW.ko.md)를 반드시 읽고 검토하십시오.** 41개 논리 모듈/물리 타깃 후보가 XTypes 규모에 비해 과도한지, Fast DDS와 Cyclone DDS의 실제 고정 커밋 소스 구조를 비교하여 평가합니다. 12개 상위 관리 그룹 + 외부 dds-cdr 후보를 포함하되 숫자를 강제하지 않습니다. 별도 관리/빌드 타깃이 꼭 필요한 경계와 내부 클래스/함수로 충분한 경계를 구분하고, 권고 모듈·의존 DAG·기존 클래스 재사용/신규/삭제 후보·빌드 경계·유지보수 및 성능 영향과 D1 blocker 여부를 결과에 추가하십시오. 기존 기능, static/dual PSM/TW/host 격리, 단일 TypeArena, dds-cdr 재사용을 보존해야 합니다. 단순화를 별도 필수 평가 항목으로 다루고 G1/G2/G4/G7 및 최종 권고에 반영하십시오.
