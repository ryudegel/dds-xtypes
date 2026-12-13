# R2.2-04 TypeObject 재사용, 표준 범위 및 기존 코드 개선 계약

Reviewed basis fbb717b409a18e82e2a1084d59729aac79108b22; parent 349cb9e5c7206d3ee780d40eb4f7a85dd0f87d9c. C++17, single TypeArena and one product library. Contract-only; no product code/compile/test/CI or fixed Core change. This delta supersedes conflicting R2.1 DTO, identity and standards text. Source findings are triaged, not runtime-verified.

## 1. One DTO authority (F08, Claude #7)

Existing include/dds/xtypes/detail/TypeObjectDto.hpp blob a80b6c0197c53784623493bc7089ae4aebc5afc9 already declares identifiers and all 10 Complete + 10 Minimal alternatives; wire adapters and native importer use them. Replace speculative duplicate record definitions in TOBJ_DTO with aliases to existing type_object_preview records. Retain only new envelope TypeObject, ObjectRecord/Graph, TypeInformation and identity plan/evidence contracts. No parallel flattened/nested conversion model or duplicate MD5; existing EquivalenceHash/NameHash. Existing CompleteAnnotationType.detail, declaration_order, explicit_default and bitset extent witnesses retained, not simplified to name. Existing CompleteHash annotation ID (ordinary supported subset) stays; SCC or other unsupported annotation IDs not inferred. Unknown wire field/edition/extension must be rejected before publication, not silently erased. No claim that current DTO covers full Annex B. If extension justified, extend one DTO in place with migration and independent byte fixtures; do not replace existing shape wholesale. Wire-only leaf includes existing DTO; transitive AnnotationValue/UnionCases/TypeMetadata/MemberId helpers are current physical dependencies, not permission to pull TypeArena or CDR into projector. Extract minimal Kind/value/name constants/leaf helpers only if actual include audit requires it, no duplicate model. Current logical 41/86 unchanged; physical proof deferred G1.

ScalarValue: remove host char signedness dependence; Kind identifies unsigned Char8/16 values, validate ranges (Char16 scalar validation distinct from UTF-16 string pair validation). Existing AnnotationValue uses uint64_t chars, native float/double, MSB-first binary128 array. Keep existing representation; validate support for exact wire bits, endian conversion and special values, reject unsupported if exact canonical round-trip cannot be proven. Do not hash C++ memory/variant indices or host float padding. PlainCollection.children value/element first then map key; validate count by discriminator. Existing optional source witnesses never participate as wire fields.

```mermaid
flowchart LR
  B[Bounded bytes and edition] --> W[TW parse: existing DTO]
  W --> A[Admit kind flags extent]
  A --> C[Canonical encode and hash]
  C --> E[TYPEID verified closure]
  E --> P[TOBJ_IMPORT native semantic validation]
  P --> N[Single TypeArena publish]
  E --> M[Verified mapping / TypeInformation]
```

Each error stops that path; old output unchanged. Verified evidence is byte identity and closure, not native semantic validity, source ordering witness or assignability. Import consumes exact root/domain/profile and pins evidence until candidate published. graph() on empty evidence returns null, call-local borrowed pointer; no unbudgeted copying roots overload. Keep independent Minimal/Complete/SCC scope.

## 2. Fresh normative cross-check

Sources: OMG DDS-XTypes 1.3 formal/2020-02-04 https://www.omg.org/spec/DDS-XTypes/1.3/PDF; OMG IDL 4.2 formal/18-01-05 https://www.omg.org/spec/IDL/4.2/PDF; normative machine IDL https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl; OMG DDSXTY14-8 https://issues.omg.org/issues/DDSXTY14-8. PDF text retrieved; screenshot attempts for XTypes physical pages 58,91,300,307 and IDL physical102 failed. No claim of image-verified page layout or full standard audit.

C01/F11: 1.3 §7.2.2.4.4.4 printed p43 specifies 28-bit field and narrower application range. §7.5.2.5 printed p189 defines invalid sentinel role; §7.5.2.7.5 p193 uses it. Annex C pp291–306 text has MemberId typedef p295; fresh exact searches did NOT establish a numeric constant there. Older 1.1 numeric sentinel is not proof for 1.3. Therefore do not accept review's alleged Annex C constant unconditionally or change Traditional preview's 0xffffffffu. Keep optional IDs internally, existing StrictV13 policy (max 0x0fffbfff) distinct from wire mask 0x0fffffff; Full28Bit not default, no silent 1.4 correction. Public sentinel per actual mapping (S05/S08), distinguish root access, missing ID and reserved real ID. C01 reclassified as mapping/standard decision, not confirmed product bug.

C03: IDL 4.2 §7.4.13.4.3 printed p93 (physical102) permits Boolean and selects it by default for width1. XTypes 1.3 Annex B CommonBitfield printed p285 (physical300), normative IDL lines821–825, constrain holder to primitive integer. Preserve existing local Boolean bitfield, width=1; strict wire projection/import/verification rejects that unsupported local shape, never auto-rewrite Boolean to Byte/UInt8, never widen allowed TypeObject kinds. Centralize domain policy in one existing holder validation helper or leaf helper: LocalResolved vs AnnexB13; same kind/width constraints, edition admission, explicit Unsupported for valid local shape not representable. Existing local/wire distinction intentional; eliminate duplicate policy without weakening strict wire; full standard resolution/interop remains open.

C04: §7.3.1.2.1.1 pp76–77 sequential ID uses predecessor in declaration order, including inherited last member; §7.5.2.7.5 descriptor missing ID uses current maximum +1. These are distinct operations. Modern IDL-style preview sequential path must use existing assign_member_ids/assign_union_branch_ids with resolved explicit IDs, inheritance and union policy. Do not use member count/ordinal. Do not apply this predecessor rule to Traditional runtime descriptor auto-allocation blindly. Confirm exact Modern PSM mapping before API freeze. Fixtures [9,2,implicit] => [9,2,3] for sequential IDL, maximum-based descriptor =>10; collisions rejected.

## 3. TypeObject edition admission matrix (IR21-04/S01/S04/S06/S09)

| Shape | RequireAgreement | Explicit reviewed edition | Evidence status |
|---|---|---|---|
| Recognized primitive tags common to both | validate context, exact shape | same | candidate |
| TK_NONE | only legal sentinel context | same | candidate |
| Int8/UInt8 identifier or annotation value | Unsupported when disagreement; no retry | PDF/machine support separately proven per discriminator and field | OPEN S06 |
| Unknown/TI_EXTENDED | no positive semantic evidence | unsupported until defined | OPEN |
| Minimal order/flags divergence | reject without agreement | preserve selected exact profile and source witness | OPEN S01/S04 |
| Named collection | preserve declaration identity, reject lossy import | same | limited preview |
| Boolean local bitfield | no strict wire promotion | no silent kind rewrite | OPEN |
| Ordinary verified mapping | exact closure + profile + measured extent | same | existing supported subset, not new runtime pass |
| SCC | explicit group/member distinction; no advertisement | no advertisement until all proof and size rules | OPEN S09 |

No implicit edition fallback or auto-retry on hash mismatch. S02/S03/S07/S10–13 policies unchanged; no new supported wire claim. 1.4 beta S14–16 deferred.

## 4. Source dispositions (implementation only after D1)

| ID | Existing path & observation | Required design/acceptance |
|---|---|---|
| C02 | CompleteXcdr2Wire.hpp blob 2705b875d9ad953cc279b905d1b520fb6f0f2855 L318–343 writes struct/union without all local validation; canonical equality alone not legal semantic fields | Reuse existing local flag/ID/name/label validators in both read and write admission; derive exact edition masks and discriminator domain, reject duplicate ID/name/global label/default and illegal name; inherited and cross-reference semantic validity remains importer/closure responsibility. Never mark hash-equal malformed graph verified. No new visitor where existing writer can record references. |
| C05 | Complete canonical decode read_steps copied; MinimalXcdr2Wire.hpp cedf2f5a… public verify/encode by-value limits; OrdinaryLeafIdentifierMapping.hpp c7e94a9… projection then expected/actual encode with same steps; TypedArrayLayout/TypedSequenceLayout reuse type_steps | Preserve existing preview API behavior as historical; new TW/TYPEID/VIEW adapter shared OperationBudget once per operation, charge read traversal, encode traversal and distinct comparison, do not reset; separately bound live scratch and canonical retained bytes, do not count same debit twice. Legacy per-phase caps are not asserted as total-operation guarantees. Add internal helper accepting budget/ref only where needed; do not modify pinned Core. |
| C06 | MinimalTypeObject.hpp blob 39cf66450942fc2dcf1291f411709f4ed80b2bb3 L601–620 falls through to get<PlainCollection> after primitive/string/hash | Explicit checked alternatives including SCC; unsupported/unverified SCC returns Indeterminate at relation entry (do not collapse to NotEquivalent or compare digest alone); structural identity only after whole-group/domain/index proof. No new SCC positive advertisement. |
| C07 | TypeBuilderCore.hpp blob 94506c18776bcf073955c43e6c669d9d2c495ccf lines153,358,361–362 uses StructMember for member ID/default/range | Resolve actual owner and site kind (struct vs union branch; unsupported op rejected); check base shared authority; preserve transactional draft and source metadata. No implicit edit of unrelated shared root. |
| C08 | TypeGraphDraft.hpp b136bd3… several State candidate copies, not every edit; ExternalTypeSource shared_ptr atomic functions valid C++17 | No confirmed correctness bug from C++20 deprecation. Preserve candidate-swap rollback; optimize only affected slot/import if measured cost and rollback proof warrant; inject provider via FRONT_SPI, no new global registry. |
| C10 | BindingInterop nil behavior differs; TypeObjectImport.hpp cca1328… L778–779 wide length debit vs byte units; UnionCases.hpp bd059d8… transitive unordered_set | Decide extension nil policy with mapping, not public ABI claim; compare all annotation read/write admission branches and UTF16 byte charge with checked multiplication; add self-contained direct include during implementation. |

The original report labels these existing-code defects; this review distinguishes confirmed source observations, actual contract gaps and unproven consequences. No production modification in this batch. Future tests: exact bytes and malformed record matrix, type-edition tags incl nested annotation, evidence nonpublication on any failure, cumulative debit exhaustion at later phase, multi-root shared dependencies, explicit ID sequence, bitfield local/wire profiles, SCC variant no exception leakage. G1–G7 OPEN, S05 blocked, D1 NO-GO.

## 5. R2.2 delta review plan

After batches05–06 and current derived index/diagram synchronization, send only changed contracts, relevant old/new detail and disposition rows, exact original source excerpts necessary to verify reuse, unresolved standard decisions and explicit scope. Gemini checks normative/architecture and newly introduced cross-contract conflicts; Claude receives focused DAT/StaticPublishTraits/RX/attachment/DTO changes (not entire repository). No closure by repeated review count or reviewer agreement. Actual owner approval and implementation proof remain separate gates.
