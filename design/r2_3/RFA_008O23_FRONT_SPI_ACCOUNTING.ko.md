# RFA-008o23 — FRONT_SPI shared work (PARTIAL)

## 2026-12-16 — RFA-008o23 (FRONT_SPI SHARED SEMANTIC STEPS, PARTIAL)

부모 `48130d17349666c84bf3913b2a0eca604d91dbf6`, DCR-513 PENDING. ParserSemanticWork는 destructor 사후 차감 대신 동일 OperationBudget의 steps를 동기식 borrow; nested/direct 소비 누락 방지. IDL type/enumerator/annotation/boolean lookup을 기존 ScopeRegistry의 local+shared 검증에 연결, typed budget 진단 보존. XML aggregate/enum 조회 연결 및 canonical URI active→loaded set node 이동, lookup/retained logical charge, 최종 scope 검증 count 수정. 신규 엔진/파일 없음. 전체 parser exact semantic/items/bytes/depth 및 실제 peak는 미완료, 008o21~22 scope/ABI 등 OPEN. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 금지 유지 [skip ci]; 009a 불변, 009b remainder HOLD, WP13/14 G1~G7 OPEN. 다음 o24. 상세 design/r2_3/RFA_008O23_FRONT_SPI_ACCOUNTING.ko.md.

### Change
- ParserSemanticWork now directly borrows the synchronous operation's authoritative step count. Existing legacy-local bridge remains; no direct step charging inside its local-counter callback. Fixture covers nested borrow and mixed direct charges, exhausted debit nonmutation.
- IDL named type, enum, annotation and boolean constant lookup uses existing scoped resolution + shared allowance. Preserve look-before-introduce semantics and distinguish caller exhaustion from local limit.
- XML aggregate prelookup and enum label resolution use shared work; move active URI node to loaded set without a second string allocation. Count selected tree lookup/URI retention and scope validation. Legacy noninjected path unchanged.

### Residual
Logical descriptor construction, qualified names, sidecars, graph validation loops and allocation peaks not exhaustively metered. Shared counter is internal and decrement-only; internal layout ABI requires review. Exact standard semantics, tests, installed consumers and independent review remain OPEN. No claim of full FRONT_SPI or 008 completion.
