# R2.3-02 — concrete source mapping and authority contracts
2026-12-13. Parent 32dfd15aebee9f8ddef28fc390a114e460b88bf0. Design declarations only; product source and fixed dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 unchanged. R23-01/02/05/06/07/09/10/03. All G1–G7 OPEN; D1 NO-GO.

## 1. Direct source evidence (not new runtime test)
| repository/path | blob | source observation |
|---|---|---|
| XTypes include/dds/xtypes/detail/SampleStorageAllocator.hpp | 7265d3421b0e5d05bbc4bba81a3faa6e90f40830 | count*sizeof(T) overflow check; CAS account reserve before allocation, release on exception/deallocation; replace_sample_storage builds same-allocator vector and swaps |
| XTypes include/dds/xtypes/detail/TypedCollectionReadStorage.hpp | 212329d5ef9424085bd41f320e745688481265b2 | make_shared<State> outside payload allocator; one read lease, root flag/serial, mutable access blocked while leased; external serialization |
| XTypes adapters/dds_cdr/PrimitiveArrayXcdr2.hpp | 4f915c7177663a80e3c8301d63048d9656aa63a6 | Int32 or canonical Boolean octets; fixed extent; borrow_input; owner callback; validate remaining and bool octets before owner publication |
| XTypes adapters/dds_cdr/PrimitiveSequenceXcdr2.hpp | 2b5fb148116838c6e780a02ec8eb20058317311b | count bound, exact encoded size, borrow_input, owner stage, then checked array; output std::vector default allocator in convenience path |
| XTypes adapters/dds_cdr/FixedScalarKeyWriter.hpp | 0ade021f253b0b22225014b8d81f1959b1560744 | canonical XCDR2 BE, exact schema size, bool/Int32, existing finish_key_hash |
| XTypes adapters/dds_cdr/FixedScalarKeyHash.hpp | 3f7641bc728c8246888d0abdb93cfc7539480b81 | immutable layout/size, sample.model_type matches, then fixed writer |
| CDR src/ValueCodec.cpp:14–25 | 1189b6783fea0cea4f51bc66e3fdbd4b5d96341e | bool encoded 0/1, read checks alias, transaction and x<=1 before publishing |
| CDR src/CdrBuffer.cpp:292–314,155–167 | 6d184e027cd7e04965dce6822560e6e23916e24c | scalar validates extent/alias/depth, then copy/endian; write vector resize; reserve growth |
| CDR include/dds/cdr/CdrBuffer.h:258–295 | f2997740652c6f110f22ace7ae486f3664c4724c | four inline limit slots, overflow std::vector with retained capacity |
| CDR include/dds/cdr/ValueCodec.h | 836ceacffc77fd4db3cc18962c13c4ebf794040e | scalar bool and primitive sequence declarations; read sequence can allocate output |
These pinned paths were directly fetched in R2.3-02. All other source claims from prior reviews remain marked as historical or unverified in the ledger.

## 2. Concrete first scalar design (R23-01)
Scope: bool and std::int32_t, bare PLAIN root, origin zero, explicit admitted XCDR1 or XCDR2 + LE/BE. This is a design admission candidate, not evidence all standalone types/profiles are implemented. Root bool wire 1 byte, int32 wire 4 bytes. No endian conversion for bool. Exact requires input extent equal width; prefix requires extent >= width and consumes width on success only. Reject null nonempty span, wrong kind/profile, input overlap with target where relevant, invalid Boolean, insufficient budget or bytes. No implicit TX-to-RX mapping. For bool use ValueCodec::read_bool; int32 read_scalar(&candidate,4). Independent local scalar candidate initialized false/0. CdrBuffer uses borrowed input. No application heap needed for that scalar candidate; no limit-stack push and no vector output allocation in this narrow read path. Core bool transaction local snapshot does not debit outer budget. Validate exact/prefix horizon, all framing/semantic checks and alias preflight, then scalar assignment target=candidate (built-in assignment no allocation, no throw), trivial candidate destruction, consumed publication last. This is concrete C++17 design proof for the narrow typed operation, not a compiled trait specialization. Input borrow entry and full function path still require final source audit and runtime fault tests.
For reusable staging, bool/int32 can use local candidate without extra staging interface; caller staging overload remains Unsupported until necessity and independence are proved. For arrays/sequence use existing adapter callback into same-owner staging; no vector<bool> raw borrow. Existing convenience default-allocator vectors are not automatically strict accounted storage. String/map/union/optional/nested generated types require individual candidate+publish proof. Conversion and copy_data must share same guarantees. No blanket arbitrary T support or final feature reduction.

## 3. Quantitative accounting boundary (R23-02)
Existing SampleStorageByteBudget accounts **allocator-requested bytes** (count*sizeof(T)), not malloc usable size, RSS or all owner allocations. Preserve that proven semantic, not rename it to total process memory. If owner budget covers all relevant allocation requests, propagate to each payload/container/control allocation (allocate_shared, rebind) where appropriate; std::make_shared<State>, default allocator scratch and nested allocations are gaps, not charged just because payload has budget.
- Native typed vector requested bytes A_old = old capacity*sizeof(Stored), candidate A_new = allocator request count*sizeof(Stored), peak payload at replacement = A_old + A_new + other live pinned blocks; same allocator preserves account identity. Candidate reserve before allocation; old remains charged until actual deallocation, release only once. Add distinct metadata/scratch/control/loan/index/journal requests by their actual owner. No double-count when a pin points at same allocation. std::allocator internal overhead excluded.
- Example illustrative arithmetic, not benchmark: replacing 1 MiB int32 payload with 2 MiB payload requires at least 3 MiB payload request headroom during overlap, plus metadata/scratch. If old is separately pinned, its bytes remain charged after publication until pin release.
- Fixed Core scalar borrowed read: candidate width sizeof(T), local CdrBuffer object and bool transaction on stack, no dynamic payload/limit-stack allocation in narrow path above. Compute sizeof on supported toolchain in eventual compile gate, no invented stack byte total. Borrowed input belongs to caller; include admitted extent as processing debit, not owner allocation. Guard depth >= needed, outer work nonrefund. Candidate work/bytes charge before read; fixed scalar path charges one visited item and one scalar dispatch; admitted extent and width processed recorded separately when distinct work, conservative (no refund).
- Fixed Core vector-backed encode: max logical output length is not capacity; reserve/resize can overallocate, growth can retain capacity. limit-stack overflow after four slots has default-allocator capacity retained. Unmodified Core does not expose a universal allocation accounting hook. Thus strict owner-wide hard-cap cannot be claimed for generic Core encode/decode. Explicit policy distinguishing bounded logical wire + separately accounted owner storage vs strict all-internal-request budget; strict unsupported when any required allocation cannot be bounded or accounted BEFORE it happens. No new Core fork.
- Attachment/LOOK/parser: count actual owning allocation requests, including old/pinned/new overlap, indexes and scratch; source length is not DOM capacity. Strict admission requires measured/enforced resolver and backend allocator. Store-owned quota excludes external evidence copies. Work accounting follows R2.3-01 phase table, not local rollback. Need concrete per-type/operation capacity+debit rows beyond scalar/payload before final scope freeze; no claim P0 closure.
- Distinguish wire cap, allocator request cap, peak measurements. Tests: small limit at old+candidate boundary, unequal allocator, exception in reader callback, pinned lease retention, failure repeated under same budget, 64 KiB/1 MiB/10 MiB, count overflow, Core depth overflow, actual allocated bytes via instrumented fixture after approval.

## 4. Authority and state transitions (R23-05/06)
DAT has private NativeData::begin_decode and StagedWrite::seal_verified_decode, friend DynamicDecoder. No reverse include: forward declaration only. Generic begin_write creates Purpose::Edit. Only decoder creates Purpose::Decode. Stage phase Open permits candidate writes; successful full-frame validation seals Verified, prohibits further mutation. commit rejects Decode Open, Poisoned, Aborted, stale/lost authority; Verified -> Committed only after allocation-free recheck. Edit Open -> Committed only after preflight. Failed commit cannot publish output; RAII abort releases candidate and retains work debit. Decode stage never escapes synchronous decoder. Private DynamicDecoder::bind only accessible to DynamicTypeSupport after independent RX policy validation; callers get bound decoder via checked bind_reader. No new public permission token. Include DAG and lexical friend relationships tracked separately. No generic raw nontrivial output.

~~~mermaid
sequenceDiagram
 participant S as DynamicTypeSupport
 participant D as DynamicDecoder
 participant N as NativeData
 participant W as StagedWrite
 S->>S: validate RX writer/schema/profile
 S->>D: private bind
 D->>N: private begin_decode
 N-->>D: Decode stage
 D->>W: fill candidate
 D->>D: validate frame and semantics
 alt verified
 D->>W: seal_verified_decode
 D->>W: commit
 W-->>D: success
 D-->>S: publish consumed
 else failure
 D->>W: abort / RAII
 D-->>S: unchanged output
 end
~~~

~~~mermaid
stateDiagram-v2
 [*] --> Open
 Open --> Verified: trusted Decode seal
 Open --> Committed: Edit preflight only
 Verified --> Committed: authority recheck
 Open --> Poisoned: partial write / lost authority
 Open --> Aborted: RAII / abort
 Verified --> Aborted: invalid authority / abort
 Poisoned --> Aborted: RAII / abort
~~~

## 5. Discovery clock and evidence (R23-07/09/10)
LookupClock owns trusted context and bounded noexcept function pointer, not arbitrary public callback; fixed tick origin/unit, monotonic unsigned range, reject decreasing time. Store serializes sampling and checks, including locked publication recheck; internal unlocked helper under already-held lock, public current_tick synchronized. No now supplied per lookup operation. MatchRequestContext and PendingMatch bind deadline to store incarnation. Deadline checked addition; expiration at now>=deadline; overflow reject. Core commit rechecks endpoint revisions/deadline; match is advisory. Peer incarnation, outstanding request, ticket, snapshot revision verified before publish. No extra timer/thread. Test-only injected clock valid with deterministic increments; production use monotonic steady_clock adapter. Same store clock for all deadlines. Need actual storage/locking proof after approval; matching commit seam is standalone test fixture, not actual DDS Core.
TypeInformation paired describe_information only accepts VerifiedOrdinaryMapping. Removes general evidence overload in design; source consumer audit before production change. Exact requested root pair and profile, dependency closure/count/extent validation. SCC general advertisement excluded as before. KeyHash finishing no longer public in COMMON target contract; old fixed helper in existing source retained, generic binding private implementation invokes shared MD5/padding only from immutable projection/decision. No duplicated engine or hash. FixedScalarKeyHash provides prior narrow reuse evidence. Nested/collection maximum proof still open.

## 6. Independent ABI boundary and next
TypeRegistry comments clarify test participant seam, idempotence only with verified same support correspondence. Real external product integration deferred S05-F. Own ABI/PSM mapping S05-A~E remains OPEN, including exact PSM signatures and allocation/ownership per-method table. REGISTRY direct TYPEID include issue and legacy seams need targeted audit; no change to include graph in this batch. Prior R2.2 derived documents are historical; new 11 module diagrams, dependency closure, failure/role/scope indices and trace must be generated from canonical headers before freeze. No compile/configure/test/render/CI run. Current evidence and proposals do not grant D1.
