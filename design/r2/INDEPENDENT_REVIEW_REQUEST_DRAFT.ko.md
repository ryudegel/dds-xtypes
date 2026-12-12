# R2 독립 리뷰 요청서 초안 (최종 제출 금지)

대상: SMART DDS XTypes R2, 아키텍처/상세 설계 리뷰. D1 No-Go 상태. 리뷰 candidate hash는 G1~G7 설계 증거 완성 및 전체 다이어그램 재생성 후 단일 immutable commit으로 확정한다. 세 독립 리뷰어는 같은 자료를 사용한다. 구현/컴파일/실행이 없는 상태에서 설계만 판단하며, 미실행 시험을 실패 또는 PASS로 간주하지 않는다.

## 리뷰어에게 제공할 자료
CONTRACTS.md, contracts/*.hpp (설계 선언), TARGET_DESIGN.ko.md, DCR 전체, audit/PHYSICAL_TARGETS.tsv, CLASS_MIGRATION/SOURCE_MIGRATION/REVIEW_TRACE/PSM_MAPPING/CORE_CAPABILITY/STANDARD_DECISIONS_OPEN, 1.4 changebar inventory 및 exact delta dispositions, VERIFICATION, 최종 diagrams (전체 module/class, module별 class, 상태/시퀀스), pinned baseline product and Core source, normative 1.3 / PSM source+docs / 1.4 beta+changebar. 원본 PDF/archives는 사용자 제공; Git에 복제하지 않음.

## 리뷰 판정 질문
G1 모듈 독립성: SOLID, acyclic dependencies, physical build/include/link/install, no static dynamic dependency, Core one inclusion, ABI.
G2 계약: 모든 public/private class/field/state invariant, TypeObject identity/closure proof, native source projection, schema/IR, exact interfaces.
G3 DynamicData: storage, selector/memberId/index, optional/default, union/bitset/map, promotion, mutation atomicity, loan life.
G4 오류/예산: ownership, allocation/rollback, stale identity, thread safety, limits, output and state invariants.
G5 wire/CDR: canonical framing/order/SCC, XCDR1/2 legality, key size/hash, Core API mapping, testable byte scenarios.
G6 standard: clause-level 1.3 and Annex B/C/D, exact Traditional/Modern PSM distinction, documented normative ambiguities, 1.4 beta compatibility delta.
G7 completeness: 104 paths/382 class records, 65 original findings/21 clusters disposition, final diagrams match manifest, no lost behavior.

각 발견은 ID / P0~P3 / 정확한 commit+path+section / 관련 표준 / 반례 / 영향 / 수정 권고 / D1 blocking 여부를 기록. 결론 GO, CONDITIONAL GO, NO-GO 중 하나. CONDITIONAL GO의 경우 조건 목록 명시. Missing design artifact is an evidence gap, not assumed standard compliance. D1은 리뷰 통과만으로 자동 승인하지 않고 사용자 결정으로 확정.

## 현재 준비 상태
DCR-007 LOOK 계약 동기화, DCR-008 물리 경계 후보 및 source-path coverage 검증, Modern 초기 원문 대조까지 수행. G1~G7 전체 설계 종결 미완; final diagram regeneration은 상세 설계 확정 뒤 수행. 1.4 전체 변경 의미 검토, S01–S13, 정확한 PSM signature/semantic mapping, DAT/IR/wire/core/detail, class-level disposition 및 all original finding trace 잔여. 지금은 리뷰 요청서 초안일 뿐 독립 리뷰 최종본이 아님.
