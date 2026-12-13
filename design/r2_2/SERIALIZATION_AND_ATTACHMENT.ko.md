# R2.2 계약 보정 03 — typed publish / profile / attachment / Core plan

Basis fbb717b409a18e82e2a1084d59729aac79108b22; parent 22dfc8594782f4797f4b0d11133a72185dfe57d6. F05/F06/F07, IR21-01/02/08, I05B-01/03/07, Claude #5/6/8. This is current R2.2 design, overriding conflicting R2.1 declarations/details; no actual code or build.

## Static publication and typed staging (P0)

The existing fixed typed path is preserved. No blanket assumption that generic T is no-throw swappable, copyable or allocator-compatible. STAT declares opt-in StaticPublishTraits<T>, default unsupported; reviewed generated or handwritten specialization exposes preflight(const T& target,const T& candidate) noexcept -> Status and publish(T& target,T& candidate) noexcept -> void. At instantiation verify both signatures and noexcept; semantic proof required for concrete type/allocator/member graph. Preflight validates identities, allocator equality or a proven legal propagation rule, no alias with source, target, staging or borrowed input, and commit preconditions; reserve all work/capacity beforehand. A noexcept swap with unequal nonpropagating allocators can still be invalid. No generic fallback to throwing assignment/catch after mutation. Private candidate constructed/copied/decoded within status boundary; exact framing, canonical bool and all required validation before publish. Unsupported T returns Unsupported before target mutation. Existing staged object explicitly may change after failure, but independent target never changes; external staging only enabled for reviewed traits with caller ownership, nonalias and compatible account. StaticTypeSupport::create, copy_data, deserialize, public Foo conversion and SUP_CONVERT::from_native_data follow same contract; not just STAT decode. Static leaf never depends on DAT/TypeArena/IR. No production template instantiation or trait proof yet. Candidate construction and arbitrary caller-side parameter construction remain distinct from noexcept body. Keep test candidates throwing copy/move, unequal allocators, self/alias, preflight rejection, failure after fill, prefix sentinel, output old sample.

## Receive policy vs transmit profile

DynamicSupportOptions.profile is TX, DecodePolicy decode independently controls RX. HeaderIdSet is bounded fixed storage for full uint16_t values (32 explicit IDs, normalized sorted unique count checked before access). Unknown/unimplemented ID never silently accepted; validate edition + actual Core support, projection, framing, map profile and receiver policy at admission. No automatic edition/map fallback. Prebind at support creation one immutable decoder/plan per admitted executable same-type profile, including LE/BE independently, bounded by allowlist. For bare payload, explicit validated receive profile and transport extent/limits; framed exact and framed-prefix derive profile only from validated header + extent. Bare receive plans may be explicitly admitted from the executable same-type profile set represented by policy/header profile mapping; no guess from transmit setting; if not prebound reject Unsupported. No per-sample plan compilation, no mutable global cache. Remote writer bind requires exact writer profile admission, source schema identity, reader layout and conversion context (including writer encoding), stored receive policy; never relax caller policy. Keep S03 XTypes13 TX policy approved only; RTPS25 unsupported in pinned Core. PSM/QoS representation distinct from encapsulation ID. Test LE and BE same type, XCDR1/2 where executable, rejected ID, empty/duplicate/malformed set, wrong bare profile, prefix extent, no fallback.

## Failure output and Q06

| Operation | Failure |
|---|---|
| DYN/STAT encode_direct into unpublished scratch | written=0, scratch bytes unspecified; never publish |
| SUP serialize_into | written=0, caller span unchanged; owned encode then checked single copy fallback |
| encode_atomic/serialize owned output | existing Bytes unchanged |
| exact decode/typed copy | published target unchanged |
| prefix decode | target and consumed unchanged, only publish after commit Ok |
| typed external staging | explicitly private staging may change, target unchanged |
All failures retain successful work debit; no implicit retry. Corrected WIRE_PLAN_BOUNDARIES direct written wording. Q06/S04 new flow in DAT_AUTHORITY_AND_BULK; old R2.1 sequence is historical.

## CDR attachment

```mermaid
classDiagram
 CdrSampleAttachment --> AttachmentAccount : finite quota
 CdrSampleAttachment --> AttachmentSnapshot : current immutable
 CdrBufferLease --> AttachmentSnapshot : retained immutable pair
 AttachmentSnapshot --> AttachmentAccount : capacity charge until final release
 AttachmentSnapshot : Bytes bytes
 AttachmentSnapshot : ValidatedProfile profile
```

AttachmentSnapshot owns exactly one immutable {bytes, profile, charge}, including actual vector capacity and bounded snapshot count; reserve candidate before allocation (allocator charges actual capacity, rollback on failure). Account outlives attachment while leases exist. Retained old snapshot + new candidate + current bytes are all included, dedup same allocation, count once per snapshot, not per lease copy. Reserve control/metadata or state separate bounded count; no global memory limit claim. Snapshot charge released only after backing bytes freed, no throw. set validates input framing/profile/extent before publish, handles alias with previous lease by retaining valid source until copy done. On any failure prior pair unchanged. clear detaches current only. get_cdr_buffer returns one lease; get_profile on that lease is the same snapshot, no separate current attachment profile read. rvalue view deleted, borrow lifetime caller-held lease, no escaping raw pointer. External serialization of attachment/lease operations required; snapshot immutable sharing read-only. Does not verify sample body or authorize DDS pass-through. Conversion to/from_cdr_buffer distinct. Actual public ABI S05 blocked; actual quota allocator implementation and tests open. Test A(XCDR1) lease→set B(XCDR2)→clear→destroy, A pair valid; quota held until final A release; fail allocation and invalid input old pair unchanged.

## KeyHash and workspace

Preserve FixedScalarKeyLayout/Writer/Hash supported bool/int32 path and existing schema maximum helper. For general key projection use KeySizeDecision: finite exact <=16 inline; proven finite >16 or unbounded or witness >16 MD5; no proof -> InsufficientInformation; limits/no-memory separate from semantic proof. Never supply lower-bound witness as finite maximum or fake unbounded. Reuse MD5/zero-pad primitive, adapt explicit decision overload; no general key traversal in static leaf requiring DAT. Static and dynamic independently execute one canonical rule table, same golden bytes; S07 still open. Scratch reuse is caller-scoped and bounded, never shared mutable plan or hidden global cache. Avoid premature workspace abstraction; consider existing typed workspace pattern only when measured allocation/copy evidence supports it.

## Pinned dds-cdr serialization plan disposition (F07)

Source inspection at f9363e7a68124da5746da2ca1a2cc6383116c353:
- serialization/include/dds/serialization/SerializationPlan.h blob f5423037af14565ce7a37a5f3a588fa09efe019f states FINAL only, no APPENDABLE/MUTABLE; schema/access/options/trust/SerializationWorkspace, typed plan. FinalPlan.h alias; SlotSerializationPlan.h blob 3b7d23000ae5822821ad939f05bb3e18e20209ae experimental slot access, same-kind identity and pointer ownership consumer contracts.
- PrimitiveCollection.h blob 41fcc498907e7b10d3ba326b99f0e6848e5235d5 borrowed views rebind after resize/move. Reuse principles, primitive Core operations and proven direct typed paths; no automatic import of a second semantic type graph/plan.
- serialization/CMakeLists.txt blob 8295df31f33e65f573a935af906c5914dfe9a90d dds_serialization STATIC links dds_cdr OBJECT. It is preserved in dds-cdr for its own consumers; not deprecated or removed. R2.2 XTypes runtime does not link dds_serialization or use it as a competing general plan executor. DYN wire plan is XTypes semantic lowering/dispatch over pinned Core; STAT independent typed execution. Future sharing requires separate cross-repo design and parity, not unilateral duplication or change to pinned Core. No duplicate CDR object archives in final XTypes product; existing wire/static leaves are independent verification, aggregate includes one canonical Core provider. Actual final link/install verification G1 deferred.
- docs/integration/MODULE_BOUNDARIES.md blob 4a6f0caf101c971c4ba5f0c3d07a5a438a48410e confirms FINAL prototype, broader shared framework separate work. No source/plan execution inspection claimed beyond selected headers/build/docs, no actual link proof.

## Gate status

F05/F06/F07 design corrected, no runtime closure. I05B-03 static typed commit contract specified but P0 proof remains (traits implementation/fixtures). I05B-07 attachment and DAT account policy specified; LOOK/DOM/Core and actual allocation proof remain. S05 external block, G1–G7 OPEN, D1 NO-GO. No product source, Core, CMake, compile or test changes.
