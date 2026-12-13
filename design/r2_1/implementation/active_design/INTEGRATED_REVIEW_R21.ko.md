# DDS-XTypes R2.1 통합 설계 자체 리뷰 — I06

작성 2026-12-13. Review basis `48cfe9cf4cebe50a919e50a37f60f30466160b26`; this commit adds I05-B contract ledger and corrects Q06 documentation. Active branch xtypes-redesign-r2-1-impl-wire. Pinned external dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353. C++17, Windows/Linux, independent Traditional/Modern, OMG DDS-XTypes 1.3 formal/2020-02-04. RTPS transmit policy S03 as approved; 1.4 beta separate.

## 판정

**구조: CONDITIONAL GO for independent design review with explicit limitations. 제품 신규 구현 D1: NO-GO.** This is an assistant self-review, not an independent Gemini/Claude review or user approval. No product source/CMake changes or configure/compile/test/CI. No standard compliance or interoperability pass.

## 검토 근거

| Area | Current artifact | Evidence limit |
|---|---|---|
| Current architecture | [Class design](DESIGN_CLASSES.ko.md) | 42 header body matches, 41 active incl CDR/87 edges, 11 management modules, 313 declaration/reference records; logical graph only |
| Reuse | [Source index](README.ko.md) / [physical routes](PHYSICAL_SOURCE_ROUTES.tsv) | 139 paths, 47 direct source audits, 1640 direct and 207 prior-only symbol/class records, 382 historic reconciliation; 70 prior-only path gaps |
| Runtime flow | [Sequences](SEQUENCES.ko.md), [States](STATES.ko.md) | 14/13, 145 name links; Q06 corrected; no semantic/render proof |
| Review | [Review reconciliation](REVIEW_RECONCILIATION.ko.md) | 83 observations, 238 links, independent closure zero |
| Actual build route | [Physical ownership](PHYSICAL_OWNERSHIP.ko.md) | 81 explicit detail owners/14 legacy INTERFACE groups, 33 selected files/60 includes, wire/static leaf text closure, no actual build |
| Function contract | [Method review](METHOD_REVIEW.ko.md) | 334 active Status declaration records mapped, not complete PSM operation coverage |
| Open standards | [Standard ledger](STANDARD_GATE_R21.tsv) | 16; S03 policy only, S05 blocked, beta deferred |

## 11개 모듈 통합 검토

| 모듈 | 권고 및 핵심 제한 |
|---|---|
| Common | 기존 MemberId/KeyHash 유지. OperationBudget, status and typed resource accounting implement only missing pieces. |
| TypeModel | Single TypeArena/DeclarationMetadata immutable authority; separate metadata, no duplicate graph. |
| TypeBuilder | TypeGraphDraft owner-bound staged graph and one publisher reuse. Multi-root/output consumption and rollback parity pending. |
| DynamicData | typed blocks for scalar collections, compound-only records, one root loan chain and stage. General owner/peak/phase proof pending. |
| TypeObject | Existing DTO and Wire split reused; raw DTO vs verified identity vs native import separated. Canonical flags/order/SCC/edition limited. |
| TypeCompatibility | reader target <- writer source; verified source evidence and conversion plan; recursive/unknown remains Indeterminate. |
| Serialization | Pinned Core only, static independent direct path, dynamic bound plan, legal maximum key proof, explicit profiles/extent. |
| TypeParser | existing XML reuse, bounded IDL/provider; DOM/grammar ownership limits not proved. |
| LanguageBinding | separate public mapping and optional interop; actual DDS ABI absent. |
| TypeDiscovery | store/registry/pin/match separate; Core owns RPC, endpoint, association and history; proof and quotas pending. |
| TypeSupport | Common execution base with independent static/dynamic support; explicit conversion and bounded print; actual public/registration and attachment ABI pending. |

## 발견 사항 및 승인 차단

- **I05B-01 P1 CONFIRMED_DOCUMENT_CONFLICT_CORRECTED:** Q06 consumed=0 contradicted authoritative success-only prefix output; corrected sequence and message ledger. Acceptance: All DYN/STAT/TW/SUP prefix failures preserve caller consumed; test with nonzero sentinel.
- **I05B-02 P1 OPEN_CONTRACT:** StagedWrite::commit rejection phase unspecified in integrated state transition; poisoned mutation cannot publish. Acceptance: Define rejected commit phase, validate stale/closed/stage poison, document query failure vs mutation, no allocation on commit.
- **I05B-03 P0 OPEN_IMPLEMENTATION_PROOF:** Generic noexcept StaticCodec<T>/StaticTypeSupport<T> strong guarantee requires supported T-specific nonthrow publish; cannot infer from template. Acceptance: Constrain admitted typed traits/commit and reject unsupported T; throwing copy/move/alias and failure fixtures.
- **I05B-04 P1 OPEN_CONTRACT:** make_root(NativeData&&) and validate_graph(vector by value) input consumption not equivalent to output strong guarantee. Acceptance: Document pre-move/callee entry exception and source state; test no loss where promised.
- **I05B-05 P0 BLOCKED_EXTERNAL_ABI:** Exact public PSM 182 Traditional and Modern operation error/return/loan/ref/allocator contracts not available. Acceptance: Obtain approved actual interface contract or internal consumer evidence; no ABI freeze.
- **I05B-06 P1 OPEN_CONTRACT:** Cancel/expire/unregister are explicit budgeted lifecycle requests distinct from allocation-free destructor cleanup. Acceptance: Define rejection and idempotence; allow mandatory RAII cleanup without new credits; bounded expiry sweep.
- **I05B-07 P0 OPEN_RESOURCE_SCOPE:** Attachment old pinned bytes and candidate quota, lookup retained peak, XML DOM, Core reservation exact costs still unproved. Acceptance: Specify account and persistent ownership; explicit supported limits; allocation/peak fixtures.
- **I05B-08 P1 OPEN_DIAGRAM_AND_SCOPE:** Logical diagrams reflect partial contracts; nested State scope overlay not rendered, no semantic compiler or reachability proof. Acceptance: Review exceptional branches and updated scope overlays; render and verify diagrams independently before design freeze.

[A01–A15 residual](RESIDUAL_DESIGN_R21.tsv). All G1–G7 remain OPEN. 83 existing review observations remain OPEN (not unique defect count). S01–S13 supported subset/fixture and ABI decisions must be reviewed; S14–S16 deferred beta. No closure by document count. Prior-only source records and per-method ABI cannot be claimed verified. New P0 findings are risk/proof gaps, not confirmed runtime failures.

## Scope approval proposal (not approval)

Independent reviewer evaluates model/builder, DAT, evidence/compatibility, serialization, parser, binding, discovery and support boundaries. Candidate internal runtime scope could be approved separately only after independent findings, explicit supported feature matrix and owner approval; no actual DDS ABI-dependent API freeze or integration without S05. ddsgen independent Python tool not first runtime implementation/review dependency; static typed fixtures and parity remain mandatory. No new DLL count or physical target freeze. Preserve source and existing parity paths; never delete prior implementation solely due to new module grouping.

After D1 approved scope: complete implementation first; only then full compile (C++17 Linux and Windows), module tests, integration/interoperability, then performance/acceptance. No Actions or pinned Core changes without separate authorization. Existing historical test counts are not current evidence.
