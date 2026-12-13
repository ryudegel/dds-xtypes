# R2.2 최종 자체 통합 설계 점검 — 독립 리뷰 제출 후보

Canonical contract basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2; R2.1 reviewed fbb717b409a18e82e2a1084d59729aac79108b22; pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353. Current design submission contains the regenerated artefacts in this directory. **Independent delta review candidate with explicit limits; D1 implementation NO-GO until reviewer and owner approve scope.** Not an independent review. No product code, CMake, pinned Core, compile/test/CI. Current design 41 logical responsibilities incl external CDR, 86 acyclic direct dependencies, 11 management groups, one product library. No mandatory new physical targets.

## Verified static document evidence
- 42/42 exact namespace bodies match manifest (HEADER_AGREEMENT_01..03); actual includes preserved separately. Logical DAG recalculated; projector excludes TYPEID/TW/CDR; static leaf excludes DAT.
- 365 lexical declarations/import/forward rows (357 active; includes aliases), 262 concrete declarations including deferred; 31 nested/base relation records, 552 textual reference candidates incl 12 ambiguous (not semantic links). 337 active non-friend Status declaration rows, 159 non-Status candidates (not complete public API). Eleven exact module docs and DOT declaration sources plus runtime DOT.
- 14 sequences, 14 state diagrams (sample size vs key proof split); 163 message rows, 138 transitions, 108 name links matched to current declarations. Conceptual, no render/semantic/AST/call-graph validation. See manifests.
- 83 historical observations retained, 238 evidence rows compared; 23 historical blob links differ from current canonical basis; preserve old source SHA, current SHA and distinction. Related delta paths cluster-based, not proof each issue resolved. 49 recent observations retain original severity and disposition. All gates open. Original raw reports hashes and identifiers recorded; original attachments not copied here.
- 70 prior-only production paths still lack direct refreshed detailed audit; actual code unchanged from reviewed R2.1. Old R2.1 indices are historical, not authoritative. Current canonical declarations are design/r2/CONTRACTS.md and design/r2/contracts/*.hpp; R2.2 current_design is current generated index/flows. Where historical detail contradicts R2.2 corrections, use current delta and canonical declaration; contradictions in current documents must be reviewed.

## Module review
Common: work/account separation, typed errors/header IDs; actual debit/cap/opaque Core status proof pending.
TypeModel: reuse immutable TypeArena and source metadata; CollectionIdentityEntry transient only.
TypeBuilder: explicit owner roots and single reachable union; actual multi-root and source edit fixes planned.
DynamicData: root control/scoped payload pin, one active loan chain, stage phase, typed block; raw ValueInput output and concrete resource proof open.
TypeObject: alias existing DTO, separated parse/evidence/native, logical projector isolation; S01/S04/S06/S09 unresolved.
TypeCompatibility: target-first role types, explicit writer encoding and 3-state outcomes; no implicit narrowing/positive evidence.
Serialization: one pinned CDR, separate static and dynamic plan, explicit RX admission/commit/KeyHash proof; general wire/typed publication proof pending.
TypeParser: bounded resolver and strict accounted policy with explicit source-bounded DOM opt-in; actual backend proof pending.
LanguageBinding: independent facade and shared native authority, exact PSM/ABI blocked.
TypeDiscovery: bounded evidence/store/pin/correlation and registry; actual Core adapter/retained accounting/standard proof open.
TypeSupport: separate static/dynamic execution, owned conversion vs immutable attachment pair; synchronous sample borrow and static registration proof open.

## Before freeze
[Scope](STANDARD_SCOPE_R22.tsv) explicitly excludes unproved support; this is a candidate Phase A matrix, not conformance claim. [Risks](REMAINING_REVIEW_RISKS.tsv) identify remaining concrete boundaries; no blanket closure. I05B-03 typed publication and I05B-07 actual resource proof remain P0; I05B-05 actual public ABI blocked. Product source findings C02/C04/C05/C06/C07/C09/C10 planned, C01/C03 normative/ABI decision preserved, C08 only measured optimization. Current contract direction/representation fixes do not prove runtime behavior. Need exact public method mapping, allocator/CRT, current source semantic coverage, diagram rendering and independent canonical vendor fixtures; all G1–G7 OPEN.
Next: deliver [Gemini request](../INDEPENDENT_DELTA_REVIEW_REQUEST_R22.ko.md) and focused Claude changed contracts; no full repository rereview unless evidence requires. User may provide only missing source/document files as uncompressed UTF-8. Independent reviewer can request further materials. Owner approves exact supported Phase A before implementation; Phase B actual ABI blocked separately. Implement all approved scope first, then compile, module tests, integration, interop/performance. No approval by document count.
