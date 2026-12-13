# A14-B09 — TypeGraphDraft staging, edit and publication audit

부모 `406f7116b15d049fc542027a8c85bdb6ae1e6480`. 1/1 current body/blob match (`b136bd345a621946d4b35102b81f0f9c2b501044`), 1485 lines inspected. [심볼 장부](SOURCE_SYMBOL_AUDIT_B09.tsv) 137 manual declaration records (CLASS 2, FIELD 33, METHOD 94, STRUCT 4, ALIAS 4); 6 prior class rows current match. Explicit overloads/deleted declarations/local named aliases included; forward/friend/lambda/implicit specials excluded. Not AST, compilation, tests or normative compliance.

## Reuse and boundaries
- TypeGraphDraft::Id is an owner token plus local slot, not NodeId from a published arena. Slots hold immutable descriptor payloads and optional source TypeRef; the mutable State carries maps, sidecars and logical counts. reserve/define/stage preserve owner witnesses and check logical quotas; full semantic validation is deferred to build. Some operations (e.g. descriptor link) can publish only an independently valid closure while the owner is incomplete.
- import_type is a candidate State transaction; imports deduplicate exact arena/metadata/node identity. import_into reserves before remapping recursive dependencies, also imports annotation schemas and parameter links, and canonicalizes legacy annotation schemas. Do not replace the existing algorithm with independent type model or wire identity deduplication.
- Editing has distinct contracts: native append/replace and metadata overrides stage logical data, while insert_resolved_member, annotation default/ID edits and inherited annotation lowering validate a complete prospective root with rollback. Preserve per-method distinction, not a blanket claim that every edit runs freeze. Builtin callback scope explicitly excludes external effects; no generic callback reentrancy/non-escape proof.
- Insertions shift staged declaring-site metadata and record imported index history; source_index/current_index reverse/forward map. Functional removal uses a fresh filtered draft and preserves surviving sites and wire IDs; restricted builtin removal restores preview semantic defaults, not arbitrary enclosing source defaults. No arbitrary deletion on live draft; no undo after imported index remap.
- build_filtered constructs a reachable closure (including annotation deps) via the existing TypeArenaBuilder, freezes and then copies metadata to the new arena. Only a completed TypeRef is returned. Old snapshot remains separate and immutable. copy_metadata groups by source metadata, preserves decoded origins, explicit/unknown defaults, ranges, builtin occurrences, named collections, usage and lexical schema consistency; staged overrides and tombstones take precedence.
- Local steps, logical counts and copied state storage are not a global operation CPU/peak memory bound. Multiple build/sidecar passes use their own local limits. Existing candidate/rollback and clone_annotation_value paths must remain parity oracles.

## Design follow-up
| ID | Existing behavior / remaining contract | Disposition |
|---|---|---|
| B09-01 | Owner-bound draft references, published snapshot independence | Retain Id/Slot/State/TypeRef; PSM handle lifetime and ABI gate |
| B09-02 | Staged edits versus prospectively validated edits | Retain explicit per-method atomicity and failure parity; document deferred checks and callback restrictions |
| B09-03 | Import graph and metadata identity remap | Retain exact source snapshot dedup; shared semantic publisher; no duplicate schema model |
| B09-04 | Imported insertion/removal and annotation provenance | Preserve local site mapping and restricted edit policy, no fabricated unknown metadata |
| B09-05 | Budget/temporary candidate + snapshot allocation | Integrate shared OperationBudget and resource/typed failure contract; verify after design approval |
| B09-06 | Current class declarations and historic carry-forward | Match all six existing rows; parity remains pending, no implementation claim |

A14 detailed source review queue 47/47 (34 newly inventoried runtime + 13 changed). Historical GEN deferred separately. This closes only the A14 detailed queue, not all 139 inventory paths or overall design/implementation. Next active class/field/function index and diagram synthesis, review trace, A09/A11/A14 and other residual contracts, G1–G7/ABI/S01–S16. No product/Core/CMake changes, compile/test/CI; D1 NO-GO.
