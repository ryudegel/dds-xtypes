# RFA-008o20 — factory limits and import budget diagnostics

## 2026-12-16 — RFA-008o20 (FACTORY_LIMITS / IMPORT_DIAGNOSTICS, PARTIAL)

부모 `fd95a7b08d0c65fc98b76eced4cc5fe8186f4474`, DCR-506~507 PENDING. explicit FullBindingContext 생성/URI/document/native DAT 생성 시 admitted FactoryContext per-call limits를 기존 caller OperationBudget에 직접 적용: private LimitScope는 초과 allowance만 잠시 보류하고 종료 시 보류분만 복원, 소비 steps/items/bytes 및 최초 실패 진단은 유지. 동일 NativeData/BindingDataReference와 configured DataAccessLimits 재사용, retire 이후 신규 생성 거부 및 기존 sample/snapshot 수명 보존. Traditional import의 실제 caller budget 부족에 Binding 진단 추가(기존 PSM status 및 local limits 유지). 제품 5개/fixture 2개 변경, 신규 제품 파일/모듈/archive 없음. 165 product SHA/bytes, canonical 42 hash 일치, 356 include edges 기존 원장 유지/lexical cycle 0. fixture 작성만; configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. Canonical VerifiedTypeEvidence/verified import, 전체 공개 PSM/ABI, 정확한 전체 semantic/allocation accounting 및 allocator peak, 내장 warning 정책, 전체 함수/외부 caller/독립 리뷰 OPEN. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN. main/DynamicType/pinned Core/009a/승인 canonical 보존. 상세 design/r2_3/RFA_008O20_FACTORY_LIMITS.ko.md.

## Source choices

- Per-call configured limits cap available allowance, rather than replacing the budget or asserting allocator peak. The same exclusive budget object is passed to provider, parser and native data creation. A private scoped limiter restores only the withheld portion on exit. No additional allocation, new counter authority, global registry or layout member. Synchronous use with all inner DepthGuards ended before scope exit is required.
- Native sample creation uses the admitted storage caps and existing BindingDataReference. Retirement does not retire previous owning data. Both internal PSM tags delegate to the same implementation. Public singleton migration and verified import are not complete.
- Traditional import records actual caller BudgetExceeded as Binding diagnostics without fabricating a failure for local arena storage limits. Fixtures cover constrained factory/no-I/O, cumulative nonrefund, configured storage failure, sample retention after retire, and item/byte first-error checks. Source only.
- CompleteXcdr2 decode_type_ref verifies canonical body/hash and native semantic import. OrdinaryWireEvidence is a root-scoped wire-only proof. Neither is the canonical immutable VerifiedTypeEvidence over ObjectGraph/IdentityPolicy. Do not mint proof from raw DTO, pretend ordinary proof covers SCC/Minimal, or bypass 009b. Existing 009a preserved.
- Strict AccountedPeakRequired remains rejected by built-in frontends; capability opt-in is not a measured allocator bound. No complete standard PSM or all-function semantic conformance claim.

## Closure disposition

165-product SHA/byte ledger refreshed, canonical 42 unchanged; previous 356-edge lexical ledger is acyclic. Full PSM/evidence/allocator, exact accounting and semantic audits remain unfinished. Execution ban and independent acceptance gates prevent verified completion. 008 PARTIAL; 009b HOLD.
