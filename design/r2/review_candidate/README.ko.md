> **Historical candidate — stale after DCR-017/018.** These diagrams and header-agreement evidence are tied to design basis aae04ae61971af7b6644d71cce60bdb85317ce16. Do not distribute as final current R2 review package. Use [current design index](../README.md) and latest [resume](../RESUME.ko.md). Final diagrams regenerated only after remaining detailed design freeze.

# SMART DDS XTypes R2 — 독립 아키텍처/상세설계 리뷰 패키지 (후보)

이 패키지는 **현재 설계 후보에 대해 독립 검토를 실제 수행할 수 있게 구성한 자료**다. 최종 전체 상세 설계 완료본이나 구현 승인본은 아니다. D1 No-Go 유지. 기존 사용자의 최종 제출 조건(전체 상세 계약 완성/최종 도식/독립 리뷰/사용자 승인)을 우회하지 않는다. 세 리뷰어가 동일한 Git snapshot을 사용한다. 이 문서가 포함된 커밋을 고정해서 전달한다.

## 1. 기준선 및 자료
- Repository: ryudegel/dds-xtypes; branch xtypes-redesign-wip-annotation-type.
- 설계 선언 기준 aae04ae61971af7b6644d71cce60bdb85317ce16; 후보 도식 생성 commit c26f8dd6234cf27fd0c68baf0d4e08524cfa69e3.
- 제품 소스 baseline [8ba382ce139f1b791b26e330bd7e0680174f4572](https://github.com/ryudegel/dds-xtypes/archive/8ba382ce139f1b791b26e330bd7e0680174f4572.zip), CDR pin [f9363e7a68124da5746da2ca1a2cc6383116c353](https://github.com/ryudegel/dds-cdr/archive/f9363e7a68124da5746da2ca1a2cc6383116c353.zip).
- Product/build/test source comparison: 215 unique tracked paths, 0 differences (scope include/src/source/adapters/frontend/tools/cmake/tests/binding_internal_tests/design/interfaces/CMakeLists.txt/.gitmodules). 설계 전용 변경.
- [R2 계약 원본](../CONTRACTS.md) 및 [설계 선언 헤더](../contracts/), [전체 설계서](../TARGET_DESIGN.ko.md)와 DCR-001~016 (최신 DCR이 이전 후보를 대체).
- [전체 HTML 도식](index.html), [모듈 그래프](modules.svg), [전체 클래스 인벤토리](classes_overview.svg), [클래스 참조 DOT](class_relationships.dot), [모듈별 도식](modules/), [시퀀스/상태 도식](flows/README.md), [도식 manifest](diagram_manifest.json), [헤더 일치 증거](HEADER_AGREEMENT.json). HTML은 저장소 내려받은 후 로컬에서 열 수 있음. 최신 후보는 기존 diagrams/ 및 XTypes_R2.html의 역사적 도식과 구분.
- [G1–G7 현재 검증 및 잔여](GATE_STATUS.ko.md), [표준 결정](../audit/STANDARD_DECISION_CANDIDATES.tsv), [기존 클래스 이관](../audit/CLASS_MIGRATION.tsv), [소스 이관](../audit/SOURCE_MIGRATION.tsv), [기존 리뷰 추적](../audit/REVIEW_TRACE.tsv), [Traditional mapping](../audit/TRADITIONAL_SIGNATURES.tsv), [Modern mapping](../audit/PSM2012_SURFACE.ko.md), [Beta delta](../audit/XTYPES_1_4_DELTA.tsv).
- 규범 원본은 Git에 복제하지 않음: formal-20-02-04.pdf, ptc-12-10-03.tar.gz, ptc-12-10-04.tar.gz, ptc-26-02-06.pdf, ptc-26-02-01.pdf; SHA-256 [reference inputs](../audit/REFERENCE_INPUTS_2026-12-12.ko.md) 및 changebar inventory 참조. 1.3 정식 baseline, 1.4 Beta는 향후 확장성 검토.

## 2. 독립 리뷰어에게 요청하는 검토
1. SRP/OCP/LSP/ISP/DIP 및 의미 권위 중복, 41 logical modules의 필요성과 의존 방향, 정적 runtime 격리, TypeArena 단일 권위, Core reuse, PSM 단독/interop 조립 경계를 반례로 검토.
2. 모든 신규 class/state/field/function 및 producer→consumer 계약의 충분성. 특히 recursive execution context, canonical profile, VerifiedTypeEvidence, DAT loan/staged transaction, SIZE proof.
3. 1.3 Annex B/C/D/E 및 clause-level 적합성. 표준 자체 충돌 S01~S13의 구체적 후보를 평가; 1.4 Beta S14~S16의 전방 확장성을 별도 평가. 서로 다른 IDL/wire profile을 자동 수용하지 않음.
4. 기존 382 class records와 104 path mapping이 기능을 빠뜨렸는지, R1 65 findings/21 clusters와 대응 evidence를 대조. Inventory-only와 direct-source inspected 항목을 구분하고 missing contract를 지적.
5. G1~G7 설계 증거와 구현 시험 계획을 구분. 아직 작성하지 않은 구현을 컴파일 실패로 판단하거나 PASS로 추정하지 말 것. 구현 단계에서 반드시 검증할 항목은 별도 표로 제시.

## 3. 보고 형식
각 발견: 고유 ID / P0~P3 / commit + 정확한 path/section / 표준 조항 또는 계약 / 구체 반례 / 영향 모듈 / 수정 제안 / D1 blocker 여부 / 기존 R1 ID 관련성. 
게이트별 판단: DESIGN_SUFFICIENT / CONDITIONAL / INSUFFICIENT, 근거 포함. 전체 결론: GO / CONDITIONAL GO / NO-GO for **implementation after owner approval**. Missing evidence must not be called PASS. 리뷰어의 독립 의견과 사용자 D1 Go가 필요.

## 4. 현재 명시된 blocker 및 자료 요청
- S05 exact Traditional DDS Core reference/valuetype/return type ABI 및 Modern public operation/source/API-doc mapping. DCR-011/016은 명시 candidate; 실제 DDS Core binding contract가 필요하면 해당 header/source를 요청.
- S07/S08/S11 구체 proposal with limitations; exact recursive key/descriptor/byte/profile rules reviewed before final freeze. Complete opcode↔Core function matrix and retained class per-method source audit pending.
- 원본 R1 보고서 C는 Library 검색에서 확인됨. 원본 A `XTypes_Design_R1_Review.md` 및 B `DDS_XTypes_Design_R1_Independent_Review_8ba382c.ko.md.txt`는 현재 exact raw file을 Library/conversation 검색으로 찾지 못했음. 통합 문서와 65 ID inventory는 존재하지만 A/B 원문으로 직접 재대조한 것으로 간주 금지. 사용자가 원본 두 파일 업로드 시 전체 original finding audit 가능. 
- 제품 baseline archive ZIP은 connector로 source paths에 접근 가능하므로 mandatory missing input은 아님. 다만 로컬에서 전체 AST/qualified declaration field/method audit와 최종 Graphviz regeneration을 위해 [exact baseline archive] 링크의 ZIP을 사용자 제공하면 작업 효율이 개선됨. 현재 표준 PDF/PSM 아카이브는 확보 완료.
- 도식 53개는 최신 후보 전체 모듈의 재생성 자료. 실제 완전한 C++ AST 클래스 관계/상속/소유권 그림이라고 주장하지 않는다. Final design freeze 후 최종 도식 재생성.
