# R2.2 계약 보정 02 — DAT 권한·수명·stage·typed block

Basis review fbb717b409a18e82e2a1084d59729aac79108b22; parent 301890c30462cd76097ca5af9f6cb494fab7a792. F03/F09, IR21-02/05, Claude followup #1–5, I05B-02/04/07. This document overrides conflicting R2.1 DAT/PSM/detail/flow text; old preview implementation not changed. One NativeData value, no DDS HistoryCache, one immutable TypeArena; no new runtime module.

## 1. Control vs payload

```mermaid
classDiagram
 NativeData --> StorageState : root authority
 LoanLease --> StorageState : control + address/token
 ConstBoundAccess --> StorageState : control + revision
 StorageState --> PayloadState : live root owns current payload
 StagedWrite --> StorageState : checked stage serial
 StagedWrite --> CandidateJournal : same owner account
 ScopedAccess --> PayloadState : call-local physical pin
 PayloadState --> TypedBlock : contiguous primitive
 PayloadState --> InstanceRecord : compound only
```

StorageState fields are logical control, not fixed production ABI/layout. Bounded LoanRecord/reservation ledger is accounted; revoked/returned records reclaimed, old token rejected by owner + serial, not permanent tombstones. PayloadState holds existing typed blocks, strings, compound/free-list/metadata/account. Existing SampleStorageAllocator rebind candidate pattern reused. Control may retain account while payload absent, not old data. Root destructor revokes and detaches payload, no allocation; scoped access in progress may retain allocation until call exits. Do not invalidate an actual borrowed pointer. Ordinary long-lived LoanLease/ConstBoundAccess holds control only, cannot access after root revoke. No persistent raw pointer exposed. Root move construction transfers authority (old moved-from invalid); move assignment revokes/detaches overwritten root then transfers source. Self move is no-op. Clear/replace on live root with active loan/stage/scoped access rejects rather than silently revoking; successful root replacement increments revision/generation, invalidates stale handles. Existing StructureScalarSample orphan-valid preview and TypedCollectionReadStorage retained-pin preview remain documented, not silently changed. Generic façade uses unified semantics. External serialization across root, leases, stage, scoped callback and destruction required; no concurrent mutation promise; no callback re-entry into same sample operations; destructor nonthrow and invalidates any pending publication. S05 mapping separately open.

## 2. Authority and stage

One active root loan chain. Descendant loan only from Active leaf, no permission escalation, strict descendant, parent Suspended; parent read/write/return rejected until child returned. Wrong owner/parent, self/ancestor output alias, nonempty output, stale generation/serial, invalid mode: reject unchanged before any permission mutation. Explicit failed return preserves prior authority; RAII parent destruction/move-overwrite revokes descendant chain, releases active quota exactly once, no allocation. No root write/second chain while active loan. Read of disjoint data by permitted active view uses existing validation; public operation semantics S08/S05 remain pending. No active loan or scoped borrow at root begin_write. Loan-local direct mutation validates permission/scope and uses same affected-container candidate mechanism without introducing another root authority.

| Operation | Open stage | Poisoned stage |
|---|---|---|
| read published target | allowed only valid root, outside callback | same |
| stage const query | valid candidate, query failure leaves phase | reject Precondition |
| stage mutation | validate then mutate candidate; pre-mutation rejection keeps Open | reject Precondition |
| root/loan mutation, new loan, second stage, clear, replace | Precondition, unchanged | same |
| clone published target | allowed, independent owner/account, outside callback | same |
| return loan | no live loan admitted at stage start; stale/foreign return Precondition | same |
| move root | transfer source authority; overwrite revokes old target; stage bound to control not address | same |
| root destruction | revoke, detach, stage loses authority | same |
| commit | recheck identity/layout/revision/root alive/stage serial/borrow count; no allocation; success publishes once | Precondition |
| abort / RAII | release candidate, close gate once | same |

Stage pre-mutation failure (bad kind/owner/range, no candidate change) preserves Open **only when proven**; after any candidate mutation or callback entry followed by failure, or lost authority/revision, mark Poisoned, abort-only. Budget consumed remains charged even if Open. Failed const query cannot poison except lost authority prevents any later commit. commit rejection due to lost authority/invalid candidate poisons Open; repeat commit on Committed/Aborted rejects without transition. Publication consists solely of prevalidated nonthrow actions, generation/revision advance checked before mutation. If no proof of no-throw action, do not admit operation. abort idempotent, no budget/new allocation. On commit rejection output/target unchanged; prefix consumed published only after Status::Ok.

```mermaid
stateDiagram-v2
 [*] --> Open: begin_write admitted
 Open --> Open: validation failure before candidate mutation
 Open --> Poisoned: failed partial change or lost authority
 Open --> Committed: commit recheck Ok and nonthrow publish
 Open --> Aborted: abort or destruction
 Poisoned --> Aborted: abort or destruction
 Committed --> [*]
 Aborted --> [*]
```

## 3. Typed bulk and direct fill

NativeData, LoanLease and BindingDataReference expose native copy block and measure/resize/erase/select operations with scope, kind, exact count/capacity/alignment and checked arithmetic; Binding handle resolves once. BulkResult counts elements, primary output only on success. PSM inout sequence mapping remains independent, not raw byte API. Primitive DAT/DYN/SUP_CONVERT never use vector<ValueInput> or per-element InstanceRecord. For exact primitive typed storage (first fixed Boolean octets / Int32 subset), ConstBoundAccess::with_collection_block and StagedWrite::fill_collection_block are internal trusted synchronous function-pointer+context paths. Not public arbitrary callback, no std::function or extra virtual dispatch per element. Validate current root/lease, revision, range, width, alignment, kind and work budget before acquiring call-local pin or candidate. Block with 0 count uses null-or-valid pointer, no dereference; checked count*sizeof(T). Scoped guard prevents mutation/reallocation/reentrant access for duration. Pointer must not escape callback; no untrusted extension/caller callback. Read invokes exactly once, no internal publication by consumer; decoder owns fill, checks full admitted extent, canonical bool, framing and semantics, only then calls commit. Callback must never own publication; failure/throw handling at adapter boundary before noexcept callback return. Copy fallback for unsupported storage/layout, conversion, endianness or Core constraints; no direct external writable CDR promise. No generic swap of independent NativeData staging. Static external T staging separately constrained in batch03.

```mermaid
sequenceDiagram
 participant D as DynamicDecoder
 participant S as StagedWrite
 participant C as pinned dds-cdr
 participant T as NativeData
 D->>T: begin_write(layout,budget)
 D->>S: prepare_collection
 D->>S: fill_collection_block
 S->>C: trusted fill candidate once
 C-->>S: Status and validated range
 alt fill and full frame valid
  D->>S: commit
  alt commit Ok
   S-->>D: Ok
   D-->>D: publish consumed
  else commit rejected
   S-->>D: failure; target unchanged
   D->>S: abort
  end
 else failed fill or framing
  D->>S: abort
 end
```

## 4. Allocation and acceptance

Independent clone uses new account and copy into target allocator (existing StructureScalarSample::clone); stage candidate uses target allocator and equality precheck (existing replace_sample_storage). Cap covers actual retained capacity old+candidate+journal+pin and bounded control storage, no blanket 2x/3x requirement; unaffected subtrees not duplicated, allocation failure leaves published data unchanged. Layout/immutable metadata and process overhead separately bounded/documented. No fixed memory multiplier or measured performance claimed. Distinguish cap vs overflow vs bad_alloc (bad_array_new_length before bad_alloc), typed causal status. Existing direct read adapter reentrancy guard candidate in later implementation. Test fixtures after approved implementation: nested wrong-owner/suspended/return/revoke/move, nonzero consumed sentinel, phase matrix, actual cap old/new and scoped pin, same-account swap, failure injection, large typed range/zero count/alias/canonical Boolean, callback reentry and single fill, no extra intermediate allocation, 64KiB/1MiB/10MiB. No tests executed. D1 NO-GO; exact public binding/ABI and actual allocator layout remain open.
