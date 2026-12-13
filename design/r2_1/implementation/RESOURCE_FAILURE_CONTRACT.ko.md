# R2.1 공통 작업량·메모리·실패 계약 (A08 / A13)

부모 8865aaf7ed117b0314dbd80b067405030acccc2d. [DAT 상세](COMPOSITE_DATA_DETAIL.ko.md), [Serialization](SERIALIZATION_DETAIL.ko.md), [LanguageBinding](LANGUAGE_BINDING_DETAIL.ko.md), [교차 계약](CROSS_CONTRACT_REFINEMENT.ko.md), DCR-017의 보강. 설계 후보. 고정 dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353의 실제 CdrBuffer.h/.cpp, detail/DecodeBudget.h, CollectionCodec.cpp, AggregateCodec.cpp, ValueCodec.cpp와 XTypes SampleStorageAllocator.hpp를 직접 대조. 새로운 표준 해석/제품 ABI 확정, compile/test/CI 없음.

## 1. 세 가지 제한을 구분

| 제한 | 소유자 / 범위 | 단위와 복원 |
|---|---|---|
| OperationBudget | caller-owned, public/native operation 하나 및 모든 nested calls | steps 논리 작업, items 방문한 원소/record 위치, bytes byte-processing/할당 작업 credit. 누적 소비, rollback해도 환급하지 않음. depth는 active semantic nesting slots, RAII leave 시 반환. |
| Core DecodeBudget | 기존 CdrBuffer 한 decode attempt | split callback/member count, dynamic payload bytes, independent guard depth 1..128. Core ReadTransaction은 cursor/limits와 local budget을 복원한다. |
| owner/storage quotas | DAT root allocator, LOOK store, FRONT session, caller buffer capacity | 실제 소유/예약된 용량과 live count. 실제 release 또는 reservation 취소 시 반환. OperationBudget과 별개. |

OperationBudget은 CPU 시간/RSS를 정확하게 측정하는 장치가 아니다. steps/items/bytes는 상한용 논리 accounting이다. 세 counter를 checked compare 후 동시에 debit; 부족하면 모두 unchanged. 별도 internal operation마다 새로운 budget 생성/재설정 금지. semantic depth는 enter/leave 또는 DepthGuard로 균형 유지, failed enter는 no debit/leave. 입력 byte cap, schema declared bounds, owner storage cap, budget cap은 서로 다른 검증이다. 기본 64MiB 및 Core 1,000,000 callbacks는 정책 기본값이며 표준 wire 크기 제한 아님. unlimited sentinel, overflow, default policy는 실제 제품 승인 전 별도 명시; 0은 실제 0 allowance, SIZE_MAX도 arithmetic check 유지. Cleanup/RAII destruction/revocation에는 새로운 budget 요구 금지: 필요한 publication work는 prepare에서 debit, cleanup 비용은 admission 시 bounded live records로 제한.

## 2. 실제 Core budget 대조 및 연결

| 실제 경로 | 확인한 동작 |
|---|---|
| CdrBuffer::configure_decode_budgets | idle only, guard depth 1..128, split counters reset |
| detail::DecodeBudget::consume_elements | callback/member count; 부족 시 no debit |
| CollectionCodec::read | counted collection count를 callback 전 debit, printed nonprimitive map iteration별 debit 및 positive progress |
| AggregateCodec mutable iteration | unknown member도 consume_elements(1), duplicate detection |
| ValueCodec primitive sequence | validated payload width*count, split에서는 bulk bytes debit |
| strings | encoded payload bytes (narrow terminator 포함), Core의 동적 byte limit |
| ReadTransaction | rollback 시 pos/origin/extent/limit stack과 local budget snapshot 복원 |
| WriteTransaction | append rollback, 이미 확보한 capacity는 유지 가능; destination/owner rollback은 아님 |

Pinned public CdrBuffer API에는 외부 OperationBudget callback/remaining-consumption getter가 확인되지 않았다. private DecodeBudget 접근, const_cast, Core 수정으로 우회하지 않는다. 따라서 정확한 actual-debit 동기화가 아니라 conservative reservation을 사용한다.

- adapter는 validated input extent E, configured max callback/member C, dynamic bulk B, guard depth G를 정한다. E는 exact sample extent 또는 bounded prefix envelope, 실제 buffer capacity 아님. B는 Core 규칙상 가능한 cumulative dynamic payload의 허용 상한이며 필요 시 E보다 낮게 설정; zero-size counted aggregate도 C가 제한. G는 semantic depth와 독립. E/C/B/G는 caller 정책 및 remaining work에서 분리, XTypes callback/semantic work에도 별도 allowance를 남긴다. fixed scalar/typed fast path는 작은 증명된 C/B를 사용 가능. 모든 선택은 명시적이며 실패 후 더 큰 budget으로 자동 retry 금지.
- reserve_core_decode는 G 1..128, checked extent/counters를 검증하고 one atomic charge(C + 1 logical steps, C items, max(E,B) byte credits). +1은 top-level Core attempt, overflow LimitExceeded. byte envelope는 Core wire traversal 및 dynamic payload allowance의 admission credit이며 CPU/pass 수를 뜻하지 않는다. B는 E에 포함된 payload에 대해 별도 추가 debit하지 않음; 실제 별도 semantic scan/copy/materialize에는 해당 owner debit. fixed scalar arrays/strings의 여러 Core 내부 passes를 정확한 실측 byte count로 주장하지 않는다.
- reservation 성공 후 caller-owned local CdrBuffer 구성, validated borrowed input 또는 explicit copy; configure_decode_budgets(C,B,G) 한 번 idle에서 적용. 초기화/borrow 실패 시에도 OperationBudget refund 없음. top-level decode 한 번, nested Core callbacks share same buffer/allowance, no reset/reconfigure/rebind. Core consumed callbacks의 reservation을 XTypes에서 동일 사건으로 다시 debit하지 않는다. XTypes의 실제 semantic conversion, native field validation, graph traversal, allocation/copy는 별도 작업으로 charge. callback false/exception 즉시 propagation; 실패 무시 후 같은 bytes 재시도 금지. Semantic try_construct의 검증된 복구는 명시 action이며 Core wire parse 실패와 구분. Core transaction rollback은 local 상태만 복원; 외부 reservation 및 실제 작업은 남는다.
- Core bool false의 exact 원인이 public API로 식별되지 않는 경우 Status::Error + Decoding/Encoding diagnostic (offset only if available). 명시한 extent/limit/semantic check에서 원인이 입증된 경우만 Malformed/LimitExceeded/BudgetExceeded 등 사용. Core false를 무조건 Malformed 또는 BudgetExceeded로 오인하지 않는다. Core std::bad_alloc은 NoMemory, size arithmetic은 LimitExceeded, 예측 불가 예외 Error. 예외 catch ordering은 bad_array_new_length before bad_alloc. 실제 Core failure classification 개선은 별도 Core API 승인 필요; 고정 Core 변경 없음.
- reserve 방식은 과다 debit 가능. 처음 안전한 구현의 tradeoff이며 per-sample 전체 잔여량을 무조건 예약하지 않는다. profile/type bound와 실제 extent에 맞게 envelope를 축소하고 64KiB 이상 primitive blocks에서 per-element XTypes counters/allocations를 강제하지 않는다. measured bottleneck 또는 exact reason/consumption 필요 시 별도 dds-cdr 승인 요청. write path는 Core read budget 적용을 주장하지 않고 caller wire/output cap 및 shared semantic budget으로 제한.

```mermaid
sequenceDiagram
 participant U as Caller operation
 participant B as OperationBudget
 participant D as XTypes decoder
 participant C as Existing CdrBuffer
 participant S as DAT stage
 U->>D: bounded input and policy
 D->>B: reserve Core envelope
 D->>C: configure once and borrow input
 D->>S: begin owner-bound candidate
 loop validated callbacks / typed blocks
 C->>D: decoded value or callback
 D->>B: distinct semantic work debit
 D->>S: prepare staged mutation
 end
 alt success and complete frame
 D->>C: commit stream transaction
 D->>S: nonthrowing commit
 else failure
 D->>C: rollback local stream and local counters
 D->>S: abort candidate
 Note over B: consumed operation credits are not refunded
 end
```

## 3. Allocation and peak ownership

실제 SampleStorageAllocator<T>는 allocator rebind가 shared SampleStorageByteBudget를 공유, allocate(count*sizeof(T)) 전에 CAS reserve, allocation exception에서 release, deallocate 시 실제 capacity refund. std::length_error는 byte cap, std::bad_array_new_length는 arithmetic count overflow. replace_sample_storage는 동일 allocator candidate와 swap. 이 구현은 payload capacity를 제한하고 allocator metadata/control blocks/일반 heap/RSS까지 제한하는 것은 아니다.

- DAT: 기존 allocator rebind를 모든 retained typed blocks/string/map entries/record/free-list/loan token/journal/candidate에 적용. old pinned capacity+new candidate+commit metadata가 동시에 owner cap에 포함. root create는 finite configured max_storage_bytes; no-limit existing preview는 별도 호환 slice. independent clone은 독립 owner/account, same-root stage는 동일 allocator identity. root metadata, external pins 및 immutable layout 메모리의 별도 scope 명시. actual charged bytes introspection은 DataStorageUsage를 통해 caller-synchronized snapshot; actual allocator counter getter/record count implementation 보강 필요. peak limit을 current element size로 산정하지 않는다.
- 기존 allocator의 std::length_error를 전부 owner cap으로 번역하지 않는다. typed internal subclass of length_error 또는 explicit reserve signal 후보; 기존 catch 호환 유지. count multiplication overflow는 LimitExceeded; allocator capacity overflow/owner cap LimitExceeded; allocation failure NoMemory. 제품 allocator/CRT는 S05. 구현 단계에서 기존 allocator 최소 변경으로 해결하며 별도 allocator 엔진 생성 금지.
- OperationBudget byte credit은 materialization/copy/validation 단계에서 사전 debit. retained storage refund는 실제 allocation release에만. std::vector growth는 requested size뿐 아니라 실제 allocated capacity에 owner cap이 적용. allocation attempt의 논리 byte charge는 실패 후 refund 없음. allocate/deallocate accounting과 logical debit를 같은 물리 메모리 상한이라고 주장하지 않는다. avoid recharging the same native copy at façade and DAT; distinct CDR serialization/copy is separate work.
- LOOK: existing retained_bytes semantics includes actual store-owned immutable evidence, pinned old snapshots, index/mapping/token/assembly allocations and reserved candidate peak. External caller-held evidence outside store ownership separately stated. Dedup by immutable allocation identity, reservation under store lock with generation/revision check, no external callback under lock, candidate allocation outside lock only after reserved capacity. Exact cost cannot be known from vector size alone; use bounded allocator/rebind or conservative pre-reservation with explicit retained accounting. Actual store allocator/ownership audit required. No new global sample/metadata store. release without new budget.
- FRONT: resolver enforces remaining source byte cap before read/alloc and charges I/O/materialization; parser separately charges actual traversal/token/AST/model construction. Repeated includes consume work even if source bytes deduplicated; loaded source and parse result ownership separate. path/source count/depth/diagnostic count and diagnostic text bytes bounded. Libxml DOM uses separate allocator: source cap does not guarantee DOM peak. Until bounded DOM ownership/measurement available, document limited supported provider scope rather than claiming global memory cap. No parser-global allocator hook without separate concurrency/ABI review.
- TypeModel/Builder/TypeObject/COMP/IR/SIZE: graph/node/edge/shape traversal charge before visit; checked multiplication and bounded worklist; immutable publication only after all allocations ready. TypeArena ownership separate from DAT; no second graph solely for accounting. Repeated graph traversal avoided by verified snapshots/bound plans, not by skipping validation on new input.

## 4. Failure / output / authority matrix (A13)

| API family | On failure / authority |
|---|---|
| COMMON budget | failed charge unchanged; previous successful debits retained; diagnostic first causal terminal failure only |
| TypeModel/Builder publication | prior TypeRef/result unchanged; draft prevalidated transaction, incomplete candidate never published; documented consumed/moved-from input semantics audited separately |
| DAT get/measure/bulk | outputs unchanged including BulkResult; measure reports need only on success; capacity failure LimitExceeded, no partial copy |
| DAT scalar/collection/mutation | existing value/IDs/epochs unchanged before commit; validate same owner, authority, bounds, aliases; no full clone for scalar |
| DAT loan/return | failed acquire leaves prior output/authority unchanged, nonempty out lease rejected; failed return retains permission; RAII revoke nonallocating |
| DAT stage | first failed mutation poisons stage; commit fails, abort allowed; target unchanged, staging internal state may change; pre-reserved nonthrow publication |
| DYN/STAT encode_atomic | owning Bytes unchanged, private CDR append rollback; capacity of private scratch may remain |
| DYN/STAT encode_direct / SUP serialize_into | written=0 on any failure; caller bytes unspecified, never published to DDS history |
| DYN/STAT decode_exact/prefix | destination unchanged on failure; consumed unchanged on failure; successful exact consumes required extent; external staging may change under explicit contract |
| KeyHash/SizeProof/ConversionPlan | primary output unchanged on failure, no fabricated zero/default/positive relation |
| TW/TYPEID/import | parsed DTO not evidence; malformed/incomplete candidate never published, output unchanged |
| LOOK stage/publish | stale/wrong peer/request no mutation; valid matching conflict may close private assembly; verified store unchanged on failed publish; explicit cancel/expiry own mutation semantics |
| REGISTRY batch | no new registration/name/pin on failure; separately admitted valid evidence cache may remain; paired closure pin prepared before name commit |
| MATCH | Status failure leaves decision unchanged; Ok with negative/pending/indeterminate is a real outcome, not error; current token/revision check |
| FRONT | ModelDocument unchanged; optional bounded ParseFailure updated on failure only; SourceText unchanged on resolve failure; provider external I/O not rolled back |
| API factory admission | retired/stale rejects new work; published type/data survive; already admitted call uses same pinned context |
| Traditional/Modern outputs | prepared conversion then no-throw publication; method-specific nil/exception/return rules override generic classification; no false/0/nil on unexplained error |

Authority is validated before mutation and before publication where revision may change. Stage/loan/snapshot operations with external synchronization do not add a mutex or reference-copy per field. Diagnostics do not allocate, are optional, call-local, first causal terminal error only; recovered legal alternatives do not record a terminal failure. Offset is input-relative only when known, fixed member path truncation flag. Public API translation must preserve actual failure source; for malformed wire, unsupported profile, missing evidence, no-data and predicate false, generic result-kind alone is insufficient. Existing BindingMapping/Psm signatures reused; 182 Traditional declarations + Modern source/documentation per-method audit still required. Native internal Error mapping is not a final product ABI. No public no-throw blanket guarantee for unverified external callbacks.

```mermaid
stateDiagram-v2
 [*] --> Validate
 Validate --> Prepare: authority and limits valid
 Prepare --> Ready: all work and allocations reserved
 Ready --> Committed: no-throw publish
 Validate --> Failed: invalid
 Prepare --> Failed: any failure
 Ready --> Failed: stale authority or failed final validation
 Failed --> Aborted: release candidate / retain prior output
 Committed --> [*]
 Aborted --> [*]
```

## 5. Hot path and acceptance

Prebind immutable layout/profile/KeyHash and typed access; prevalidate schema and invariant rule selection once, but validate each untrusted input extent, count, wire framing, target authority and values required by standard. Bulk primitive debit per contiguous block with checked width/count, no per-primitive heap allocation. Callback-heavy compound operations bounded by C and semantic steps. No new thread/lock on per-field hot path. Candidate+journal only changed subtree except full replacement decode; no unconditional full clone. No zero-copy/performance claim until measurement. A09 external buffer/copy/allocator contract next.

BUD-R21-01 charge all-or-none and overflow/depth; 02 nested Core rollback with nonrefunded outer reservation; 03 counted zero-byte elements, unknown mutable members and primitive bulk split; 04 insufficient envelope/opaque Core failure/no retry; 05 actual allocator peak old/new/journal/pinned, allocation exception vs cap; 06 external owner/clone/lookup pin and cleanup at exhausted budget; 07 provider byte/DOM accounting and diagnostics; FAIL-R21-01 per-family unchanged output, written=0 exception; 02 stage poison and no-throw publication; 03 loan authority and alias; 04 stale assembly/registry partial cache boundary; 05 Traditional 182/Modern per-method exact error mapping, 06 independent 64KiB+ allocation/latency baseline. No tests executed.

A08 design partial: common units, conservative Core reservation and allocator ownership specified; exact adapter implementation, allocator/revision and FRONT DOM cap evidence remain. A13 design partial: family failure matrix specified, actual per-method normative/ABI mapping and exception tests remain. COMMON/DAT/LOOK/FRONT_SPI/API_COMMON declarations synchronized. No dependency changes, 40 active/82 edges incl external CDR. G1–G7 OPEN, D1 NO-GO. Next A09 output ownership/actual Core buffer API, A11 normative and A14 source/diagram audit. GEN deferred.
