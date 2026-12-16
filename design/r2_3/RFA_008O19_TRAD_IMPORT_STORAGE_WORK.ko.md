# RFA-008o19 — Traditional explicit import storage work

## 2026-12-16 — RFA-008o19 (TRAD_IMPORT_STORAGE_WORK, PARTIAL)

부모 `abc8cd24c6feeba3db80325e7d0d480466086b77`, DCR-505 PENDING. Traditional explicit FactoryCore type copy에 builder/graph 및 신규 slot/import key/work TypeRef, descriptor 논리 item/name byte, custom annotation dependency/legacy schema 선택적 사전 debit 추가. 기존 TypeGraphDraft import transaction/rollback 및 TypeArenaBuilder::charge_descriptor 재사용, 기존 step settlement와 items/bytes 분리, 기존 미계상 overload 유지. allocator control block/vector capacity/map overhead/전체 work·peak 보장 아님. 기존 fixture exact logical budget 및 item/byte -1 실패·기존 output 보존 사례 추가, 실행 없음. 제품 4개/fixture 1개 수정, 신규 파일/모듈/archive 없음(감사 문서 제외). 165 product SHA/byte 및 canonical 42 hash 일치, lexical include topology 356 유지. 008 PARTIAL: verified import 선행 proof 부재, full PSM/strict allocator/정확 work 및 warning policy, 전체 semantic/caller/ABI/실측/독립 리뷰 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 009b HOLD, canonical/main/DynamicType branch/pinned dds-cdr/009a 보존. 상세: design/r2_3/RFA_008O19_TRAD_IMPORT_STORAGE_WORK.ko.md.

## Source decisions

- Existing caller-budget FactoryCore overload reserves logical builder, graph and core object records before construction; selected draft import debits precede reserve/copy/append. The previous step-only overload and other non-budgeted caller paths retain behavior.
- Reuse descriptor logical accounting rather than reimplement descriptor semantics. Separate step settlement from item/byte charges, preserve append-only rollback and output swap on success. Failed charges do not refund earlier work.
- This is a logical cumulative accounting candidate, not exact memory allocation, actual vector/map capacity accounting, RSS or hard peak. Exception-to-status mapping remains the existing boundary; caller-wide diagnostic precision and complete coverage require review.
- Existing binding_mapping_test fixture checks measured logical exact and one-less item/byte budgets, preserved output on failure. Test source only; no verification executed.
- 165 product tree hash/byte checks and 42 canonical hash checks passed against candidate tree. No include additions in changed source; previous 356-edge lexical ledger remains. No all-function semantic or external caller proof.

## Gate

008 remains PARTIAL and 009b HOLD; missing VerifiedTypeEvidence and verified import, exact allocator/semantic accounting, full PSM and warnings, comprehensive source/ABI audit and authorized tests/independent review remain OPEN. No scope expansion into 009b.
