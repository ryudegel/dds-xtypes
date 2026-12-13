# R2.2 independent review remediation — active design checkpoint

Baseline reviewed: dds-xtypes fbb717b409a18e82e2a1084d59729aac79108b22; pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353. Parent active 4c4e2c37d99efa0a12532bfb71ba5c774767dc67. User authorizes design corrections, not D1 implementation. One product library, 11 management groups; C++17 Windows/Linux. No product source/build/compile/test/CI or Core change. All G1–G7 OPEN.

Review source identifiers (user supplied attachments, not stored original bytes here): DDS_XTypes_R21_Independent_Review_fbb717b.ko.md.txt (IR21-01..10); XTypes_R2_1_Independent_Review.md and XTypes_R2_1_Followup_Review.md (same 8 observations, final Claude severity P1 3/P2 5); DDS-XTypes R2.1 독립 통합 설계 리뷰 보고서.md (R21-F01..13, C01..10); own I05B 8. 49 observation rows, overlapping causes not unique defects. 83 historical observations retained unchanged, no independent closure. Reports' claims are input, not blanket accepted findings. Ledger status CONTRACT_UPDATED denotes design-only, no execution proof.

## Authority
Current canonical declarations: design/r2/CONTRACTS.md and synchronized design/r2/contracts/*.hpp. R2.1 active_design derived files remain historical snapshot at fbb717b (Claude packet docs parent 4c4e2c37), **not current R2.2** until regenerated. Current runtime_dependency_closure.json recalculated 41/86. Read CURRENT_CHECKPOINT.ko.md for next batch. Do not build before explicit D1 approval.

## Work queue
01 model/COMP/projector contract updated; 02 DAT/loan/typed block/authority; 03 static publish, receive profile, CDR attachment/plan; 04 identity and wire/standards/source dispositions; 05 parser/lookup/PSM/physical; 06 regenerate derived classes/flows/methods/traces and integrated review. Actual code fixes only after design and owner approval. S05 remains blocked; unsupported standard choices explicit; ddsgen deferred as separate tool.

## 02 completed design delta

[DAT authority and typed bulk](DAT_AUTHORITY_AND_BULK.ko.md). Contract changes only; next 03. Derived R2.1 files remain historical; scoped state and flow diagrams in this document supersede DAT portions until regeneration.

## 03 completed design delta

[Serialization and attachment](SERIALIZATION_AND_ATTACHMENT.ko.md). Next 04. Actual trait/allocator/link and wire acceptance remain open.

## 04 completed design delta

[TypeObject standard and reuse](TYPEOBJECT_STANDARD_AND_REUSE.ko.md). Next 05. Focused independent delta review after full design synchronization, not whole repository re-review. Actual standards/ABI/product proofs open.

## 05 completed design deltas

[Parser/discovery](PARSER_DISCOVERY_BOUNDARY.ko.md), [binding/physical](BINDING_PHYSICAL_BOUNDARY.ko.md). Next 06 regenerate and cross-check. Independent focused delta review after 06; no full repo repeat needed. All implementation gates remain open.

## 06 synchronized design — current authority

[current_design](current_design/README.ko.md), [integrated delta review](current_design/INTEGRATED_DELTA_REVIEW.ko.md), [Gemini request](INDEPENDENT_DELTA_REVIEW_REQUEST_R22.ko.md). Historical R2.1 files remain historical; current derived set regenerated. Stop before independent review; D1 NO-GO. Actual implementation/ABI/standard proof and semantic/render checks remain open.
