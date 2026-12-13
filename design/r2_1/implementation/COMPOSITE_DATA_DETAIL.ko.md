# R2.1 DAT 복합 값·중첩 대여·단계 발행 상세 설계 (2026-12-13)

기준 9ba7762b768d39f037b4ff436d9b5d3dcb449aa0. **설계 후보 / 코드 미구현 / 독립 리뷰 미실행**. 기존 [DAT 계약](../../r2/contracts/DAT.hpp), [R2 access detail](../../r2/DCR_009_DAT_ACCESS_DETAIL.ko.md), [typed slices](DYNAMIC_DATA_STORAGE.ko.md)를 보강한다. 이 문서는 내부 알고리즘과 private state의 델타이며 R2 계약 선언을 몰래 바꾸지 않는다. 공개 S05/S08 및 제품 D1 No-Go 유지.

## 1. 클래스와 기존 코드 이관

| 클래스/기능 | 처분 | 구체 책임 |
|---|---|---|
| TypeRef/TypeView, StructureSlotLayout, ArrayIndexLayout, VariableCollectionIndexLayout, TypedArrayLayout, TypedSequenceLayout | 유지 | immutable schema, declaration/flat index/bound 계산 |
| ScalarSample, MemberDefaults, BasicStringSample, CanonicalBoolean | 유지/공통 helper 추출 후보 | default provenance, scalar/문자열 의미 및 strict boolean 검증 |
| Int32/Boolean Array/Sequence, TypedCollectionReadStorage | 유지 | 독립 typed preview 및 회귀 기준. 일반 owner 내부에 이 객체를 통째로 중첩하지 않는다(각자 loan/account 생성 방지). |
| Int32MapSample, Int32DiscriminatedUnionSample | 유지/알고리즘 재사용 | key+serial 및 union selector. 범용 schema에서 기존 int32 한정 API를 그대로 사용하지 않는다. |
| SampleStorageAllocator | 재사용/보강 | root allocator에서 rebind하여 모든 retained payload에 동일 account. budget 생성은 root에 한 번. |
| ValueLayout | 신규 | 기존 schema helper로 type당 immutable dense slot/recursive edge 및 storage kind 생성 |
| NativeData / StorageState | 신규 | owner identity, root alive, revision, record slots/free-list, payload, lease/intent quota; 기존 계약의 StorageState 하나만 유지 |
| InstanceRecord / ValueAddress | 계약 보강 | 복합 child identity, parent/slot, generation; primitive array 원소마다 record 생성 금지 |
| LoanLease / LoanRecord | 신규 | owner pin, scoped address, parent/view/serial, descendants, read/write 권한. 별도 global loan manager 금지 |
| StagedWrite / ConstBoundAccess | 신규 | private affected-slot journal, no-throw commit, revision-bound read. DYN에서 storage 직접 접근 금지 |

```mermaid
classDiagram
    class ValueLayout
    class NativeData
    class StorageState
    class InstanceRecord
    class TypedBlock
    class SampleStorageAllocator
    class LoanLease
    class LoanRecord
    class StagedWrite
    class ConstBoundAccess
    NativeData *-- StorageState
    StorageState --> ValueLayout : immutable
    StorageState *-- InstanceRecord : compound identity
    InstanceRecord *-- TypedBlock : dense values
    StorageState *-- LoanRecord
    TypedBlock --> SampleStorageAllocator : shared account
    LoanLease --> StorageState : pin and scoped token
    StagedWrite --> StorageState : target and private changes
    ConstBoundAccess --> StorageState : revision pin
```

## 2. Storage 및 주소 계약

- ValueLayout compile: 기존 TypeRef identity를 고정, 방문 중 recursive edge는 기존 node index로 연결한다. layout graph를 무한 펼치지 않으며 OperationBudget charge/DepthGuard로 순회. 임의 서로 다른 arena의 숫자 NodeId를 동일시하지 않는다. layout 실패 시 출력 불변. 새 global cache 없음.
- StorageState는 one root allocator를 생성한다. payload variant는 aggregate dense typed slots/presence, primitive contiguous block, compound child references, union selector/active child, map key/entry serial, string block, bit words로 구성. 기존 R2 `InstancePayload` 초안의 primitive 원소별 ID 방식은 이 델타로 대체하는 후보이며 실제 선언 동기화는 구현 배치 전 진행한다. 구조 안 primitive 값은 dense slot, 가변 primitive collection은 block. Boolean 0/1 byte. Float128 host representation은 명시 adapter. 구조의 복합 child만 ID를 발급한다.
- 내부 ID는 owner, instance ID, slot/selector, epoch를 함께 검사한다. record vector index는 free-list로 재사용하되 ID는 재사용하지 않는다. overflow 전에 거부. lookup은 기존 entry의 serial을 반환하며 record를 할당하지 않는다. string key 사본이 필요한 반환형은 caller output으로 구분하고 조회 토큰을 저장하지 않는다.
- `ValueAddress`의 epoch는 root revision과 별개인 주소 generation. 전체 revision은 stale plan/read/stage 검증에 사용. 기존 R2 구조체의 slot은 uint32이고 index는 uint64이므로 큰 collection의 index를 slot으로 축소하지 않는다. 주소는 layout slot과 collection index/entry serial을 구분하는 selector를 추가하는 후보. signature 동결 전 실제 한도와 표현 범위 대조 필요.

| 성공 mutation | 무효화 범위 | 유지 범위 |
|---|---|---|
| scalar write, string replace | 문자열 내부 borrowed view(존재 시) | field identity, 다른 주소 |
| optional create/clear | 해당 child 및 descendants, 이전 absent intent | 다른 member |
| array element write | 해당 값의 교체된 descendants | flat index, 다른 slot |
| sequence append/grow | 기존 typed raw range는 노출 안 함; 길이 의존 intent | 기존 원소 identity |
| sequence shrink/erase | 제거 원소 및 이동한 suffix의 index-address; generation 증가 | prefix 원소 |
| map insert/erase | 삭제된 key serial 및 entry descendants, 해당 예약 | 다른 key, 같은 key 재삽입은 새 serial |
| union select | branch 변경 시 이전 branch/descendants | 동일 branch의 discriminator 변경은 기존 branch identity |
| root replace | 전체 기존 address/intent | owner ID, immutable layout |
| 실패/abort | 없음 | 모든 이전 값, revision, 유효 주소와 loan |

주소 generation 증가와 신규 ID 발급은 commit 전 wrap 확인. 준비 중 후보 ID는 외부로 발행하지 않으며 성공 시에만 high-watermark를 전진. clear mode/required Unknown은 기존 default resolver로 처리하고 Unknown인 required 값은 명시 초기값 없이는 발행하지 않는다.

## 3. Loan 계약 (내부 후보, 공개 ABI 아님)

`NativeData::loan`, `LoanLease::loan/return_loan/read/write`의 기존 R2 signature를 유지하고 read/write 권한은 내부 정책 필드(추후 명시 mode overload 후보)로 구분한다. 첫 구현은 보수적 **한 활성 root loan chain**: sibling loan 및 직접 root mutation 금지. 중첩은 현재 leaf의 엄격한 descendant에만 허용. parent는 자식 active 동안 접근·반환 금지. read-only chain은 write 권한으로 승격 금지. leaf의 write는 해당 scope 안에만 가능하고 자기 주소를 제거하는 mutation 금지. 안전한 in-place scalar 또는 staged subtree 변경만 허용, 구조 변경 전 descendant conflict 검사. root의 동기 read는 write chain 동안 거부. 별도 reader 동시성은 이번 범위 밖.

```mermaid
sequenceDiagram
    participant R as NativeData
    participant P as Parent LoanLease
    participant C as Child LoanLease
    participant S as StorageState
    R->>S: validate scope, quota, next serial
    S-->>P: active pin and token
    P->>S: loan strict descendant
    S-->>C: child pin; suspend parent
    R->>S: write or replace
    S-->>R: Precondition
    R->>S: return parent with child active
    S-->>R: Precondition; both remain valid records
    C->>S: return matching child token
    S-->>P: parent becomes active
    P->>S: return parent through root
    S-->>R: root mutation allowed
```

```mermaid
stateDiagram-v2
    [*] --> Active
    Active --> Suspended: child loan
    Suspended --> Active: last child returned
    Active --> Returned: valid explicit return / destructor
    Suspended --> Revoked: parent destructor or overwrite
    Active --> Revoked: root destroyed / ancestor revoked
    Revoked --> Returned: drop own pin
    Returned --> [*]
```

- explicit early return fails without change. RAII cannot fail: destructor/move overwrite of a suspended parent revokes its descendant chain, removes active authority and returns loan quota once; descendants keep physical pins until destruction but all access fails. root destruction revokes all. No allocation in revoke; depth/record counts are bounded at issuance. Destruction ordering and quota accounting are explicit test cases. Move transfers token without new serial. Non-empty output lease on loan rejected rather than implicitly returned. Wrong parent/owner, stale token, double return: Precondition, no change. A revoked handle can drop its own pin via RAII; explicit return reports Precondition. No raw pointer exposed beyond synchronous bound callback.
- LoanRecord storage/free slots count toward owner quota; reclaim returned/revoked records without leaving permanent tombstones. old handles use serial mismatch. ReadLease specialized preview semantics remain unchanged. Existing `StorageState` shared pin keeps physical memory charged after owner revoke; immutable owner identity not a raw address. External serialization of root and leases required; no thread safety inferred from atomic byte account.

## 4. StagedWrite (generic strong guarantee)

Choose **affected-container candidate + private mutation journal**, not unconditional full sample clone. Existing `replace_sample_storage` and equal-allocator swap are reference for typed blocks. For sparse structure mutation prepare affected slot only; sequence resize/map insert/erase may prepare replacement affected collection container; nested branch/optional construct candidate subtree. Unaffected storage/IDs remain in place. Initial full decoder may use full root candidate explicitly, not every scalar write. A complete operation uses same root budget across rebind allocations for old, candidate, journal, record vector capacity and any retained pin. Layout memory separately bounded; allocator/control block overhead is not RSS bound.

```mermaid
sequenceDiagram
    participant U as Caller / DynamicDecoder
    participant N as NativeData
    participant J as StagedWrite
    participant B as Root allocator
    U->>N: begin_write(layout, budget)
    N->>N: validate owner/layout/revision/loan gate
    N-->>J: open journal with expected revision
    U->>J: prepare/write/resize/select
    J->>B: allocate affected candidates with same account
    alt error, budget, abort
        J->>B: destroy candidates and refund actual allocations
        J-->>U: original unchanged
    else complete
        U->>J: commit()
        J->>N: recheck alive/revision/loan and prepared limits
        alt stale or conflict
            J->>B: discard candidate
            J-->>U: Precondition, original unchanged
        else valid
            J->>N: nonthrow swaps / prepared index updates / revision advance
            J->>B: destroy replaced values when no pins remain
            J-->>U: Ok
        end
    end
```

- One open stage per owner; direct writes while open rejected. Root destruction invalidates stage authority. Stage methods failing poison stage (abort-only); failure closes publication path. All allocations, validation, checks of identity, final shape, required defaults, affected generation/ID arithmetic and commit work reservation occur before commit. commit is noexcept; allocator equality and no-throw swap/move/destruction must be demonstrated for each payload kind before enabling it. If container cannot guarantee nonthrow publish, use prebuilt indirection at affected-container boundary, not throwing insertion at commit. No new caller callbacks inside commit. `replace_from_staging` routes through same owner contract; cross-owner candidate requires copy under target account; self and incompatible snapshot rejected. No bypass accepting independent budget. `ConstBoundAccess` validates root alive/revision/layout and is synchronous read only, not a mutation authority. Root stage and leaf write loan use same internal publication helper with different authorization; direct root stage blocked during loan.
- Error mapping candidate: invalid selector/type/input InvalidArgument, absent existing NotFound, owner/token/loan/stage Precondition, Unknown or unsupported kind Unsupported (missing wire evidence InsufficientInformation in COMP), declared/local limits LimitExceeded, operation work BudgetExceeded, allocation NoMemory. Existing allocator length_error means owner byte cap; translate at boundary, not by matching error text. This distinction requires typed internal failure or explicit allocator reservation result before implementation. Unexpected exception -> Error, never successful partial publication.
- Tests deferred: DAT-R21-01 all invalidation matrix rows; 02 nested return/suspended parent RAII/move/root revoke; 03 independent siblings rejected and write scope; 04 old+candidate+journal at cap and allocation-failure injection; 05 ID/epoch/revision overflow; 06 recursive type finite values/depth and Unknown; 07 64KiB+ primitive bulk no per-element allocation; 08 stale bound read/stage, self/cross owner; 09 old fixed typed and scalar/structure parity. No tests executed.

## 5. Implementation slices and open issues

A: common status/budget boundary + allocator rebind, layout compile and fixed compound dense slots. B: primitive and nested collections using shared allocator, stable IDs and map serial. C: loan chain and revoke. D: journal/stage and bound read. E: conversion/decoder integration. Existing preview remains until parity. No public ID map, S08 promotion changes, ABI, thread-safe mutation, zero-copy guarantee, or D1 closure. Draft DAT.hpp private declarations and manifest need synchronized review of address selector, primitive payload, lease mode, stage journal and allocator error before code expansion; this is not claimed as final contract freeze.

## 6. 사용자 명시 경계: 개별 값 저장과 DDS HistoryCache 구분

[HistoryCache 소유권](DDS_HISTORY_BOUNDARY.ko.md)을 적용한다. 위 StorageState, InstanceRecord, TypedBlock, LoanLease, allocator 및 stage는 단일 DynamicData 값 객체의 내부 표현 및 작업 공간이다. DDS 송수신 표본의 캐시, topic/instance별 저장소, ResourceLimits QoS 및 reader loan을 DAT에 구현하지 않는다. DDS Core와 외부 버퍼/allocator/pin 연결은 S05에서 확정한다. 기존 설계와 구현을 보존하고 중복 저장소를 만들지 않는다.

## 7. R2.1 선언 동기화와 구현 전 세부 계약 (2026-12-13)

DAT.hpp 및 CONTRACTS.md의 DAT 본문을 동일하게 갱신했다. 이 선언은 설계 전용이며 ABI/제품 컴파일을 의미하지 않는다. 기존 함수는 보존하고 내부 LoanMode 및 scalar collection/map 접근을 추가했다. DYN의 기존 collection_child/map_entry/prepare_map_entry는 복합 타입에서만 사용하며 primitive에 phantom instance ID를 발급하지 않는다. DYN binding/IR의 scalar-vs-compound 분기는 다음 상세 배치에서 동기화한다.

| 내부 표현 | 구체 계약 |
|---|---|
| AddressKind/ValueAddress | Root, MemberSlot, CollectionIndex, MapEntry(serial), UnionBranch, Discriminator 구분. selector는 uint64, layout slot narrowing은 검증 이후. storage_id 및 compound instance_id + selector kind/value + epoch로 검증. |
| StorageState | 한 NativeData root의 layout/identity/revision, 같은 SampleStorageAllocator account, compound records/free-list, bounded loan/reservation 및 stage gate. opaque는 선언 경계이며 객체마다 추가 PIMPL 할당을 강제하지 않는다. |
| TypedBlock | 실제 원소형(T), bool은 0/1 octet, native width 및 endian과 CDR wire 표현 구분. 동일 계정의 연속 저장소. scalar collection에는 per-element object/ID 없음. |
| Address generation | root 교체는 전역 address epoch, slot/union/optional은 해당 scope epoch, map은 non-reused entry serial. sequence는 동질적인 epoch의 index 구간(run)으로 suffix invalidation 표현, append는 새 epoch; erase/shrink 이후 재사용 index는 새 epoch. 구간 분할/병합 및 quota를 prepare에 포함, cap에서 실패 시 이전 상태 유지. per-element generation 배열 강제 금지. |
| Stage | Open→Poisoned/Committed/Aborted; 첫 실패 후 commit 금지. one stage per owner; destructor abort, no callback/allocate at commit. journal은 변경 컨테이너의 후보, ID/generation/revision 계획, no-throw publish actions. |
| Budget failure | 기존 SampleStorageAllocator의 length_error와 bad_array_new_length를 오류 문자열로 분류하지 않음. allocator 내부 typed limit signal(기존 catch 호환 보존) 또는 explicit reserve result를 구현 전 선택; allocation failure와 size overflow 구분. |

Bulk internal draft는 native typed **copy**만 의미한다. Kind가 요청과 정확히 일치할 때에만 사용, width/count/capacity/alignment 및 overflow 검증, bool canonical 확인, input/output alias 안전, output unchanged on error. ByteView의 byte storage를 T*로 임의 cast하지 않고 memcpy 또는 정렬된 typed access를 사용한다. 실제 zero-copy callback/borrow는 별도 계약 및 Core pin 검증 후 허용. 기존 public read_bulk(ValueInput*)는 유지. write_collection_block은 stage candidate만 변경. map scalar 접근은 key와 value 출력 모두 준비 후 publish; compound access는 child ID를 반환한다. 문자열 bulk 경로 및 Float128 host conversion은 아직 미확정. LoanMode 없는 기존 진입점의 public mapping은 S05에서 확정하며 read-only 권한 승격 금지. 

추가 시험 후보 DAT-R21-10: UINT32_MAX 초과 selector truncation/epoch wrap; 11: scalar collection/map에서 instance 수 증가 없음, suffix epoch/재삽입; 12: typed copy alignment/width/count/boolean/alias 및 출력 보존; 13: poisoned stage와 quota/account 실패. 컴파일/시험 없음. 기존 제품 소스, allocator 구현 및 고정 Core 변경 없음. 독립 리뷰, DYN 연동 선언 및 전체 생성 도식 갱신 남음.

## 2026-12-13 A08/A13 공통 계약 후속

[공통 budget/오류 계약](RESOURCE_FAILURE_CONTRACT.ko.md)이 상세 경계를 보강한다. 기존 Core local counters rollback과 outer nonrefundable reservation 구분, owner allocator actual capacity 및 stage/pin/candidate accounting, opaque Core false의 원인 추정 금지, API family output/authority matrix. 실제 adapter/allocator/DOM 및 per-method mapping, ABI/검증은 OPEN. 제품 소스/고정 Core/CMake 불변, compile/test 없음. 다음 A09/A11/A14. D1 NO-GO.
