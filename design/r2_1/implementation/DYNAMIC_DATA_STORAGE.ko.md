# Native DynamicData 저장·대여·staging 설계

R2.1 DAT 그룹의 R2-03, F01/F09를 다룬다. [이력](../IMPLEMENTATION_HISTORY.ko.md)의 ScalarSample·StructureScalarSample과 기존 TypeView를 보존한다. S05 공개 ABI 및 S08 공개 매핑은 보류한다.

| 경계 | 기존 제품 | 새 구현 경계 |
| --- | --- | --- |
| 스키마 | StructureSlotLayout, 배열/가변 index, union selector | 같은 TypeRef snapshot에 바인딩한다. DAT가 표본 값과 실제 주소를 소유한다. |
| 값 | Boolean/Int32 structure 필드 및 optional·Unknown | primitive collection은 형식별 연속 block, compound value만 instance ID를 가진다. |
| 대여 | StructureScalarSample::Loan의 epoch와 storage 수명 | 새 owner에 move-only LoanLease. 기존 preview 호환 수명은 보존한다. |
| staging | 기존 단순 field 변경 | 같은 owner account의 allocator와 StagedWrite. old/pin/candidate allocation을 모두 청구한다. |

```mermaid
classDiagram
    class NativeData
    class ValueLayout
    class ValueStorage
    class LoanLease
    class StagedWrite
    class StorageByteBudget
    NativeData *-- ValueStorage : current
    NativeData --> ValueLayout : immutable TypeRef and slots
    LoanLease --> ValueStorage : pin and owner epoch
    StagedWrite *-- ValueStorage : candidate at revision
    ValueStorage --> StorageByteBudget : same owner account
```

```mermaid
sequenceDiagram
    participant R as Root owner
    participant S as StagedWrite
    participant B as Shared storage byte budget
    R->>S: prepare with owner and expected revision
    S->>B: reserve payload bytes before allocation
    alt cap or allocation failure or abort
        S-->>B: refund after failure or actual deallocation
        R->>R: retain old state and leases
    else candidate complete
        S->>R: check revision and lease conflicts
        alt stale or conflicting loan
            R->>S: discard candidate
        else commit
            R->>R: no-throw swap and advance revision
            Note over R,B: Old pins keep old bytes charged
        end
    end
```

- 실제 allocator payload 청구는 capacity를 포함한다. snapshot metadata와 플랫폼 allocator overhead는 값 상한과 별도다. 예산은 RSS 보장과 구분한다.
- 예약 성공 후 실제 allocate가 실패하면 반환한다. 성공한 allocation은 release·deallocate가 끝난 후 반환한다. 변경 후보가 독립 cap을 만들지 않는다. account 변경은 동기화한다. 표본 mutation 호출은 호출자가 직렬화한다.
- loan 상태 idle → active → returned/revoked. wrong owner, stale revision, double return, parent의 이른 반환은 precondition이다. root 폐기는 접근 권한의 폐기이며 pin은 실제 메모리 수명을 책임진다. old pin이 교체된 저장을 보유하면 청구가 유지된다.
- read lookup은 allocator나 새 토큰을 요구하지 않는다. append/map insert intent는 staging에서 검증하고 실패·취소·clear에 회수한다. Boolean은 형식별 저장과 명시 변환, Float128은 canonical 비트와 저장 표현을 분리한다.
- 구현 순서는 공유 byte 상한 및 bounded storage 소비자, typed block, 새 owner/lease와 stage다. 컴파일·모듈별 시험·통합시험은 승인 범위 전체 구현 뒤 진행한다.

## 첫 typed block · 명시 Int32 시퀀스

내부 Int32SequenceSample은 TypeRef 하나와 선언/local element cap, `vector<int32_t>`를 소유한다. VariableCollectionIndexLayout과 TypeDescriptorView로 sequence/element를 바인딩한다. 내부 pointer는 노출하지 않고, 호출자가 타입에 맞는 buffer와 count를 제공한다.

- `read_into(index, out, count)`와 `write_from(index, in, count)`는 전체 범위와 pointer 조건을 확인한 뒤 복사한다. count가 0이면 null을 허용한다. index와 count는 overflow 없는 차감 비교를 사용한다.
- `append_from(in, count)`는 명시 값으로만 성장한다. 선언 및 local cap 또는 byte budget을 넘으면 기존 값을 보존한다. 재할당 old/new allocation이 vector capacity와 같은 account를 사용한다.
- storage loan, Optional/Map/Union, implicit default growth와 배열은 후속 범위다. 이동·복제 API는 owner 계약과 함께 확정한다.

```mermaid
stateDiagram-v2
    [*] --> Empty
    Empty --> Filled: append explicit values
    Filled --> Filled: checked read, write or append
    Empty --> Empty: empty or failed operation
    Filled --> Filled: invalid extent or quota retains values
```

## 고정 구조 교체의 staging 입구

StructureScalarSample::replace_values_from은 다른 표본에서 같은 schema snapshot의 기존 값과 presence를 가져온다. 자신을 source로 받거나 다른 TypeRef snapshot이면 오류다. target에 활성 loan이 있으면 모든 교체를 거부한다. source의 loan은 호출자가 직렬화하는 동안 읽기 snapshot으로 사용한다. 후보 vector는 target의 allocator를 명시해 생성하므로 old capacity와 후보 capacity가 같은 바이트 상한을 소비한다. 성공하면 동일 allocator의 vector를 swap하고 범위를 벗어날 때 old allocation을 반환한다. allocation 실패 시 기존 target, source, loan gate를 보존한다.

기존 preview의 단일 필드 write/clear 및 loan ABI를 확장하지 않는다. 이 API는 다중 타입/Decoder staging, 교체 중 target loan을 허용하는 pinned storage, 범용 revision을 도입하기 전에 검증할 첫 경로다.

## 고정 Int32 array slice

Int32ArraySample은 기존 ArrayIndexLayout과 하나의 Int32 block을 소유한다. 스키마의 rank·dimension·flat extent 및 local element cap은 현재 layout으로 확인하고 선택한 byte cap은 해당 allocation에 적용한다. 소유자가 타입을 복사하거나 arena를 다시 만들지 않는다.

```mermaid
classDiagram
    class Int32ArraySample
    class ArrayIndexLayout
    class SampleStorageAllocator
    Int32ArraySample *-- ArrayIndexLayout : immutable schema and coordinates
    Int32ArraySample --> SampleStorageAllocator : typed block capacity
```

첫 API는 전체 값을 명시 입력한다. 요구한 extent가 다르거나 타입이 Int32 배열이 아니면 생성 전 오류를 낸다. 배열은 크기가 고정된다. 좌표를 계산할 때 IDL dimension 순서와 현재 layout의 work limit을 그대로 사용한다. flat read/write와 전체 bulk output에는 길이를 검사한다. 생성과 복사는 내부 raw storage를 내보내지 않는다. alias Default/Unknown을 통한 암묵적인 물질화, 대여 및 CDR는 별도 구현이다.

### typed collection의 기본값

고정 배열의 기본 생성 및 Int32 sequence의 grow는 동일 원소 TypeRef에 기존 ScalarSample 기본값 resolver를 사용한다. 알려진 type/alias default만 복제한다. Unknown은 값 없는 grow/배열 생성을 거부하고 명시 입력 경로를 그대로 제공한다. shrink와 동일 길이 resize는 기본값이 필요 없다. shape/한도를 먼저 검사하고 allocation/publish 전에 기본값을 해소한다.

## Boolean sequence와 재사용할 typed layout

TypedSequenceLayout은 sequence TypeRef, resolved element TypeRef 및 선언/local element cap을 소유한다. Int32와 Boolean storage가 같은 bounds/subrange 검사를 사용한다. 실제 표본의 현재 길이는 값 저장소에서 전달한다. 각 builder의 alias·default 해석은 기존 TypeRef와 ScalarSample에서 가져오며 element별 schema 조회가 없다.

BooleanSequenceSample은 연속 byte block에 0/1을 보관한다. bool buffer의 값을 경계에서 변환하며 vector<bool> proxy를 공개하지 않는다. write/append는 입력 조건 및 cap을 먼저 확인한다. append allocation이 실패하면 이전 상태를 유지하고, 성공 이후 변환은 값을 대입하는 단계다. 명시 값, 기본값 grow 및 shrink는 Int32와 같은 의미다. Boolean wire conversion은 별도 검증 범위다.

## Int32 시퀀스의 한정 읽기 lease

Int32SequenceSample의 내부 owner state가 값 block, owner alive, serial 및 활성 lease 여부를 소유한다. ReadLease는 move-only이며 해당 state와 범위/serial을 보유한다. 범위를 벗어난 loan과 두 번째 loan은 명시 오류다. 한 lease는 값 자체를 대입하거나 raw pointer를 반환하지 않고 순차 read와 copy만 제공한다. 루트를 파괴하면 읽기 권한을 revoke하고, 실제 block은 마지막 pin을 내릴 때 해제해 allocation 회계를 보존한다. 기존 고정 구조 preview의 수명 계약은 별도다.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Borrowed: valid range and next serial
    Borrowed --> Idle: return the owning serial or RAII release
    Borrowed --> Borrowed: reject root or staged mutation
    Borrowed --> Revoked: root expires, lease still pins bytes
    Revoked --> Released: last pin drops, refund allocator bytes
    Idle --> Released: root expires
```

소유자 또는 serial이 다르거나 이미 반환한 lease는 명시 반환 실패다. 활성 lease 중 기존 값 쓰기부터 append, resize, decode stage replacement까지 동일 mutation precondition을 따른다. 표본 접근을 호출자가 직렬화한다. nested loan 및 동시 independent field mutation은 이 slice가 보장하지 않는다.

## Int32→Int32 Map의 내부 주소와 수명

기존 VariableCollectionIndexLayout이 선언 bound와 local cap을 확인한다. MapSample의 내부 주소는 map owner, typed key 및 삽입 serial을 묶는다. 조회는 실제 entry에서 token을 계산하고 별도 테이블이나 새 heap 객체를 붙이지 않는다. erase 후 같은 키가 삽입되면 serial이 달라져 이전 주소는 무효다. owner가 제거되면 모든 주소 access가 실패한다. 일반 MemberId/문자 key 문법 및 PSM mapping은 별도다.

```mermaid
classDiagram
    class Int32MapSample
    class EntryHandle
    class Entry
    class SampleStorageAllocator
    Int32MapSample *-- Entry : key, serial and Int32 value
    EntryHandle ..> Int32MapSample : weak owner
    EntryHandle ..> Entry : key and serial
    Int32MapSample --> SampleStorageAllocator : charged nodes
```

```mermaid
sequenceDiagram
    participant C as Caller
    participant M as Int32MapSample
    participant A as Owner byte budget
    C->>M: insert explicit key/value
    M->>M: check duplicate, count and next serial
    M->>A: allocate node under owner cap
    alt rejected or allocation failed
        M-->>C: previous entries and serial preserved
    else success
        M-->>C: new owner/key/serial handle
    end
    C->>M: read, write or erase using handle
    M->>M: compare owner, key and live serial
    M-->>C: current value or stale handle error
```

시퀀스·배열의 표본 index와 map의 entry identity를 혼용하지 않는다. 최초 slice는 ordinary Int32 key 및 Int32 value, explicit insertion, typed lookup과 mutation만 다룬다. alias 순회는 생성 단계에 있다. map CDR profile, published key grammar, 대여와 nested allocation은 이 scope 밖이다.

## Int32 discriminator와 scalar union 가지

Int32DiscriminatedUnionSample은 동일 TypeRef, discriminator 값 및 가시적인 active branch 하나를 소유한다. TypeView의 기존 selector가 branch, default 또는 no-active를 결정한다. 첫 구현은 Int32 discriminator와 선택된 Boolean/Int32 branch의 값을 처리한다. 명시값으로 branch를 준비하고, 생략 시 해당 선언 기본값을 기존 MemberView/ScalarSample 권위에서 구한다. default가 Unknown이면 기존 discriminator와 branch를 함께 보존한다.

```mermaid
stateDiagram-v2
    [*] --> Select
    Select --> NoBranch: no explicit or default branch
    Select --> ActiveBranch: validate explicit or selected default
    NoBranch --> Select: change discriminator
    ActiveBranch --> Select: change discriminator
    ActiveBranch --> ActiveBranch: selected branch unchanged or typed write
```

기존과 같은 branch로 discriminator가 이동할 때 값 생략은 값을 유지한다. 다른 branch의 준비는 실패할 수 있는 validation이 끝난 뒤 한 단계로 발행한다. no-active는 정상 상태이며 discriminator만 가시적이다. 공개 MemberId 정책, union branch loan, 임의 discriminator promotion 및 wire plan은 별도 범위다.

### Boolean 고정 배열

TypedArrayLayout은 Int32·Boolean이 같은 ArrayIndexLayout, element TypeRef·kind 검증, flat/rank 주소를 공유한다. BooleanArraySample은 0/1 byte block으로 명시 초기화와 기존 선언 기본값, flat read/write 및 bulk copy를 제공한다. 고정 extent와 TypeRef를 생성 때 확정한다. Unknown 기본 생성, 잘못된 extent 및 allocation 실패는 표본을 발행하지 않는다. bool host memory와 0/1 block은 변환을 통과한다. Boolean array의 wire, 값 대여 및 C++ 공개 ID는 별도다.

## 내부 String8 storage와 기본값

String8Sample은 existing StringSpec/alias TypeRef와 선언·local octet cap을 유지한다. 기존 native UTF-8·NUL 검증을 재사용한다. 명시 입력, known alias/type default, Unknown을 구분한다. 기본값 view는 동일 immutable TypeRef를 보유하는 동안만 내부에서 사용한다. 공개되는 값은 호출자가 소유한다.

```mermaid
sequenceDiagram
    participant U as Native caller
    participant S as String8Sample
    participant M as TypeRef metadata
    participant A as Shared value allocator
    U->>S: explicit string or reset to default
    S->>M: require known default only for reset or omitted input
    S->>S: check UTF-8, NUL and octet extent
    S->>A: allocate candidate under the same owner cap
    alt unknown, malformed or over budget
        S-->>U: prior string preserved
    else success
        S->>S: swap candidate and release old allocation
    end
```

Allocator cap은 실제 payload 할당을 포함한다. 호스트 short-string 내부 storage 및 외부 반환용 복사, 장래 String16·wire와 public Char8 index 의미는 별도다. raw byte index를 문자 접근으로 해석하지 않는다.

### String16과 문자열 공용 저장 경계

String16Sample은 String8과 동일한 owner/default/staged allocation을 사용하되 선언 bound를 UTF-16 code unit으로 검증한다. 기존 UTF-16/NUL 검사와 type default를 사용하고, 잘린 surrogate 또는 알려지지 않은 기본값은 후보 발행을 차단한다. allocator가 실제 Char 크기로 byte를 청구한다. String8의 octet 단위와 String16의 code unit 단위는 options에서 구별한다. 각 타입 별자리를 유지하고 중립 wire/codegen은 이후 배치다.

## Int32/Boolean 시퀀스의 공용 읽기 수명

첫 Int32 `ReadLease`의 상태와 지연 해제 정책을 DAT의 `TypedSequenceReadStorage<Stored, Value>`에 둔다. 각 sequence sample이 정확히 하나의 owner를 보유한다. boolean의 물리 byte와 공개 함수의 bool은 별도로 유지한다. SampleIndex 범위 검사, serial, 상태 및 allocator pin을 공유하고, 타입별 layout·기본값·growth·wire 교체 validation은 기존 클래스에 둔다.

```mermaid
classDiagram
    Int32SequenceSample *-- TypedSequenceReadStorage
    BooleanSequenceSample *-- TypedSequenceReadStorage
    TypedSequenceReadStorage *-- State : root owns until destruction
    ReadLease --> State : transient allocation pin
    State *-- TypedBlock : owner allocator
```

```mermaid
sequenceDiagram
    participant R as Sample
    participant S as TypedSequenceReadStorage
    participant L as ReadLease
    R->>S: loan first and count
    S->>S: validate bounds and allocate next serial
    S-->>L: retain existing block and serial
    R->>S: staged or direct mutation
    S-->>R: active loan precondition error
    R->>S: return matching lease or revoke at destruction
    S-->>L: access invalid, retain allocation until last pin
```

한 타입 표본에서 활성 lease는 하나이며 release는 명시 반환과 RAII 양쪽에서 가능하다. 잘못된 owner·serial·반복 반납은 precondition error다. 같은 thread 또는 외부 동기화 조건이며 배열, map, 중첩 대여와 공개 ABI는 별도 설계 및 구현 범위다.

## 고정 배열 읽기 대여 — 공용 typed collection owner (2026-12-13)

기존 `TypedSequenceReadStorage`의 상태·allocator·serial·revoke를 `TypedCollectionReadStorage<Stored, Value, Index>`로 일반화한다. 기존 시퀀스 이름은 내부 alias로 유지하고 시퀀스/배열은 각각 `SampleIndex`/`TypedArrayLayout::FlatIndex`를 사용한다. lease 내 index는 대여 시작점 상대 좌표이며, array의 다차원 좌표 변환은 기존 `TypedArrayLayout`의 책임이다. 새로운 TypeArena, 데이터 복사본, token registry는 만들지 않는다.

```mermaid
classDiagram
    Int32ArraySample *-- TypedCollectionReadStorage
    BooleanArraySample *-- TypedCollectionReadStorage
    Int32SequenceSample *-- TypedCollectionReadStorage
    BooleanSequenceSample *-- TypedCollectionReadStorage
    TypedCollectionReadStorage *-- State : one owner
    ReadLease --> State : allocation pin
    State *-- Values : shared budget allocator
    Int32ArraySample *-- TypedArrayLayout
    BooleanArraySample *-- TypedArrayLayout
```

```mermaid
sequenceDiagram
    participant C as Native caller
    participant A as Fixed array sample
    participant S as TypedCollectionReadStorage
    participant L as ReadLease
    C->>A: loan_read(flat first, count)
    A->>S: validate range and next serial
    S-->>L: move-only pin, relative flat range
    C->>A: direct write or staged wire replacement
    A->>S: mutable_values()
    S-->>C: active lease precondition error
    C->>A: return_loan(lease)
    A->>S: verify same owner and serial
    S-->>C: revoke access and release pin
```

- 동일 owner에서 활성 read lease 하나, 0 길이는 끝 위치까지 허용한다. 범위 검사는 `first <= size && count <= size-first`이며 overflow를 만들지 않는다. 반환은 동일 owner/serial만 허용하고 move/RAII와 root 폐기 시의 revoke 정책은 기존 시퀀스와 같다.
- 배열의 extent는 고정이다. 모든 공개 내부 write 및 decoder의 staged replace는 기존과 동일한 mutation gate를 통과한다. Boolean은 0/1 byte만 보관하며 strict candidate 검사를 유지한다. 대여 중 읽기와 synchronous adapter read는 허용하되 콜백은 포인터 보존이나 mutation을 하지 않는다.
- payload allocation은 기존 예산 계정으로 유지한다. root 폐기 후 lease가 pin을 놓기 전까지 payload 청구가 유지된다. owner state/control block 자체는 기존과 동일하게 payload cap 밖이다. 배열에 새 shared-state allocation 1개가 추가되므로 비용 측정은 후속 검증에서 수행한다.
- 후속 시험: Int32/Boolean × sequence/array의 범위/빈 대여/동시 대여/잘못된 owner/반복 반환/move/RAII/root revoke/직접 write 및 staged replace 차단, strict Boolean 실패와 예산 실패의 기존 값 보존, 기존 코덱 바이트 및 독립 include/설치 회귀. 이번 배치는 내부 읽기 대여만 대상으로 하며 nested/map/write loan 및 공개 PSM은 범위 밖이다. 컴파일과 시험은 전체 승인된 구현 뒤 수행한다.

## 범용 복합 저장·nested loan·staging 후속 상세 설계

[COMPOSITE_DATA_DETAIL.ko.md](COMPOSITE_DATA_DETAIL.ko.md): 기존 typed preview를 유지하면서 root allocator, dense primitive slots, compound ID, address invalidation matrix, loan chain과 nonthrow affected-container journal을 구체화했다. 계약 후보이며 기존 DAT.hpp 선언/manifest와 동기화 및 독립 리뷰 필요. 구현·컴파일 없음.
