[DCR-578 현행 CDR 경계·설계 변경 및 잔여 구현 순서](AR_008_CDR_INTEGRATION.ko.md)

# R2.3-04 현재 개발 상태

[최종 통합 설계](final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md) / [구현 목록](final_review/IMPLEMENTATION_WORKLIST_R23.tsv) / [구현 현황](IMPLEMENTATION_PROGRESS.ko.md). 사용자 승인 완료, 기술적 조건부 GO. 정식 구현 배치 IMPL-001 C09 소스 변경 완료(미컴파일). Canonical design 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; final_review/ is current derived overlay. G1–G7 검증 OPEN, 전체 구현 전 빌드/시험/CI 금지. 아래 기존 기록은 이력.

# R2.3 독립 DDS-XTypes 설계 보정 (2026-12-13)

부모 6e39ef3371c4bf5c05874dd7c6dbbd6d417830a6; 리뷰 원본 af906f4e1af743730748e4c47c31e7b5a62f954d, 계약 c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, Core f9363e7a68124da5746da2ca1a2cc6383116c353.

사용자 확정: DDS-XTypes 독립 라이브러리 완료 목표. 특정 제품 Core 통합은 후속 요청 시 수행. OMG 1.3 및 관련 표준 우선, C++17 Windows/Linux, 제품 1개, 내부 관리 11개, 단일 TypeArena, 고정 dds-cdr 무변경, static/dynamic 실행 독립, Traditional/Modern 공개 API 독립, ddsgen 후속. 오픈소스는 비교/시험 대상이며 제품 의존성 아님.

## 현재 권위와 순서
- [리뷰 처분](REVIEW_DISPOSITION_R23.tsv): Codex 11 + Gemini 10 관찰을 18 작업 묶음으로 연결. 고유 결함 수 아님. IR/F는 각각 R22-IR/R22-F 접두어. 83/49 이전 관찰 및 8 residual 유지. 리뷰 본문은 사용자 첨부이며 여기에는 원문 바이트를 저장하지 않음.
- [독립 완료 범위 및 ABI](STANDALONE_SCOPE_AND_ABI.ko.md): 이전 S05 외부 차단 재분류. 기존 실제 제품 ABI 미확인은 사실로 보존.
- [상세 설계 보정](DESIGN_CORRECTIONS_R23.ko.md): 보정 계약 후보 및 승인 기준. 해당 선언/다이어그램에 동기화 완료 전 구현 금지.
- [동결 게이트](DESIGN_FREEZE_CHECKLIST.ko.md): 현재 D1 NO-GO, G1–G7 OPEN. 리뷰 수신은 완료, 보정 및 구현은 별도.

R2.2 current_design은 af906f4 기준 역사 자료. R2.3 보정 시작 후 실제 계약 헤더 및 CONTRACTS.md를 동기화하고 파생 인덱스/11 모듈 클래스/DOT/14 시퀀스·상태를 재생성한다. 제품 소스, CMake, CI, Core 변경 금지. 승인된 범위 전체 구현 후 최초 컴파일 → 11 관리 단위 시험 → 통합 → interop/성능. 새 창은 HEAD와 CURRENT_CHECKPOINT/AGENTS부터 읽는다.


## R2.3-02 current checkpoint

[Concrete authority and accounting](CONCRETE_AUTHORITY_AND_ACCOUNTING.ko.md). Pinned source evidence 10 paths; narrow scalar candidate design and allocator-request accounting (not RSS). 10 design header edits and manifest synchronized, including private decode stage seal/bind, monotonic lookup clock, paired TypeInformation and bound KeyHash. No include change; actual derived graph/indices still need regeneration, including friend authority edges distinguished from includes. Prior R2.3-01 prose is superseded where exact declarations differ. Remaining P0: complete type/operation/profile support and capacity/debit table including Core unaccounted allocation policy, own PSM per-method/ABI mapping. R23-08/11/17/18 and consumer/legacy seam audit remain. Next R2.3-03: complete support/ABI design and targeted source/derived audit, then regenerate 11 modules and all flow/index/trace artifacts. G1–G7 OPEN; D1 NO-GO; no product/Core/CMake/compile/test/CI. External product integration S05-F deferred.


## R2.3-03 current checkpoint

[Type support matrix](TYPE_OPERATION_SUPPORT_R23.tsv) 24 categories; [Traditional](TRADITIONAL_METHOD_MAPPING_R23.tsv) 182 original rows exact IDL/C++ candidate correspondence; [Modern](MODERN_METHOD_MAPPING_R23.tsv) 73 historical documented-entry routing candidates (source-only helpers remain in prior audit); [standalone API/ABI](STANDALONE_PSM_ABI_DETAIL.ko.md), [source fix dispositions](SOURCE_FIX_DISPOSITION_R23.ko.md), [standard scope](STANDARD_SCOPE_R23.tsv). 7 design headers + manifest sync, canonical basis bf685d8565bd2573a09f83c0c91160a1f79c650c. 42/42 exact namespace bodies and literal include lists verified via HEADER_AGREEMENT_01..03. [Closure](DEPENDENCY_CLOSURE_R23.json) 41 active/87 direct edges acyclic; 6 isolation checks pass, GEN deferred. Explicit REGISTRY→TYPEID direct edge added; not physical compilation proof. R2.2 derived artifacts historical. S05-A~E remain open: per-method normative/ABI and support-identity registration seam; S05-F deferred. Type/operation admission and requested-byte accounting matrix proposals, concrete beyond-scalar proof still incomplete. R23-08 source fixes planned, C09 physical plan, legacy seams not removed before consumer audit. Next R2.3-04: focused remaining concrete typed/allocator/registration contracts and regeneration of class/sequence/state/module/failure/reference/trace artifacts, then integrated design audit. All G1–G7 OPEN D1 NO-GO; no product/CMake/Core/configure/build/compile/test/CI changes.
