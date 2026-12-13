# A14-B07 — Complete TypeObject native import audit

부모 `af1b20b97d48d0f8417763f1d63238baa1686fcc`. 1/1 current body/blob match (`cca1328c0252c0b052e6aff5d599a3162a4fed65`). [심볼 장부](SOURCE_SYMBOL_AUDIT_B07.tsv) 76 manual declaration records (ENUM 1, STRUCT 2, FIELD 25, CLASS 1, ALIAS 8, METHOD 39). prior class 3 current match; 31 historical DTO moves from B06 retained unchanged. Explicit declarations/overloads and local named alias included, lambda/friend/implicit specials excluded. Not AST/compiler/runtime verification.

## 재사용 경계
- CompleteObjectImport is per-call native semantic adapter; import/import_component build via existing TypeArenaBuilder, then freeze, verify imported SCC membership/order, publish sparse metadata, return owning TypeRef. Neither API by itself recomputes equivalence hashes or authenticates source witnesses. No second model or publication engine.
- identifier dispatches primitives/string/plain collection/Complete ordinary or SCC; scalar interning by kind/bound; resolved/active maps reject ordinary direct cycles. SCC reserves every member slot before definition, accepts only policy-appropriate relative/resolved references and one-based index. validate_components compares actual graph SCC and order; anonymous inferred labels only for unambiguous direct aggregate containment; strict mode rejects unknown. S09 remains partial.
- collect_custom resolves annotation declaration and matches sorted NameHash, validates value domain, saves decoded origin/parameter presence; finish publishes via AnnotationAttachmentBuilder. Builtin unit/hash/verbatim/ranges reuse existing builders. Source spelling/order/omitted arguments not reconstructed. publish_unknown_defaults explicitly preserves unknown for alias and nonoptional struct/union defaults; no fabricated zero or explicit default.
- Enum/bitmask require original extensibility and order permutation, bitset requires unbased extent, annotation requires explicit-default/order witness. Source-only information is not authenticated by canonical wire bytes. Named collections are opt-in, restricted to non-SCC and supported annotation subsets; sidecar collection names only, no replacement semantic model.
- ImportPolicy is not DDS wire profile. Default DecodedPreview is different from Resolved strict canonical options in CompleteXcdr2. Keep identity proof, root semantic validation and publication separate; imported DTO dependency catalog is borrowed synchronous input.

## 남은 계약 및 설계 추적
| ID | 계약 | 처리 |
|---|---|---|
| B07-01 | wire/native boundary | TOBJ_DTO remains independent of TypeRef; native adapter consumes verified DTO/evidence; maintain current preview APIs for parity |
| B07-02 | source witness | preserve explicit evidence/unknown states; no hash-based source authenticity inference |
| B07-03 | SCC | S09 group/member size and canonical order/closure proof; no expanded advertisement |
| B07-04 | budget | import steps, arena freeze steps, sidecar limits are separate logical bounds; shared OperationBudget/typed errors and peak memory accounting pending |
| B07-05 | annotations | decoded custom attachment and builtin sidecars preserved; unsupported source/edition/projection domains remain explicitly gated |
| B07-06 | failure publication | session-local state and no returned TypeRef until finish; test allocation/exception parity after design approval |

No product/Core/CMake change, compile/test/CI. D1 NO-GO. A14 45/47, remaining changed TypeGraphDraft.hpp and MinimalTypeObject.hpp. Active class/sequence/state synthesis, original review trace, ABI and standard gates pending.
