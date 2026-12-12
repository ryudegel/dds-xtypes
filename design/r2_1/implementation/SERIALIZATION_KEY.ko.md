# 정적·동적 canonical key 경계

[구현 이력](../IMPLEMENTATION_HISTORY.ko.md)의 한정 T4 경로와 R2.1의 IR/SIZE/DYN/STAT를 이어받는다. 이전 fixed scalar key의 schema 최대 크기 분기, 기존 DDS-XTypes 1.3 §7.6.8 bytes 및 고정 dds-cdr를 재사용한다.

| 소유권 | 기존 증거 | 다음 역할 |
| --- | --- | --- |
| semantic lowering | FixedScalarKeyLayout의 TypeRef, RelatedKeyView, MemberId 정렬, Boolean/Int32 | static와 dynamic이 공통 의미를 사용한다. recursive IR 및 wire schema는 후속 개발. |
| size proof | FixedScalarKeyHash의 Core CdrSizeCalculator, KeyHash 마무리 | 같은 KeyHolder canonical 증명의 최대 크기를 넘긴다. Unknown을 허용하지 않고, 16/17 분기는 실제 표본 길이와 구분한다. |
| byte write | FixedScalarKeyHash가 Core CdrBuffer의 PLAIN_CDR2 BE를 직접 사용 | 동적 slot 조회에서 기존 typed byte write를 분리한다. FixedScalarKeyWriter는 limit/size 및 bool/int32를 받아 완료 바이트를 계산한다. TypeArena/DAT/runtime IR 없이 정적 호출에서 재사용할 수 있다. |
| static direct / dynamic bound | 고정 구조 동적 slot 경로만 구현됨 | 정적 생성 코드는 증명과 typed 값을 writer에 주고, 기존 동적 경로는 같은 writer에 slot 값을 준다. 정적 생성·범용 dynamic plan은 후속 개발. |

```mermaid
classDiagram
    class FixedScalarKeyLayout
    class FixedScalarKeyHash
    class FixedScalarKeyWriter
    class GeneratedStaticKey
    class CdrCore
    FixedScalarKeyHash --> FixedScalarKeyLayout : owns and binds snapshot
    FixedScalarKeyHash ..> FixedScalarKeyWriter : typed slots and size
    GeneratedStaticKey ..> FixedScalarKeyWriter : generated proof and typed values
    FixedScalarKeyWriter --> CdrCore : owned payload and canonical writes
```

```mermaid
sequenceDiagram
    participant E as Dynamic or generated static entry
    participant W as FixedScalarKeyWriter
    participant C as dds-cdr Core
    E->>W: exact fixed schema size
    W->>C: reserve PLAIN_CDR2 BE payload
    loop ascending canonical MemberId
        E->>W: typed bool or int32
        W->>C: existing write and alignment
    end
    W->>W: check exact final extent and choose padding or MD5
    W-->>E: KeyHash by value
```

Writer는 호출 하나의 buffer를 소유하며 payload를 공개하지 않는다. 실패에는 사용자 출력 작성이 발생하지 않는다. schema 및 output extent 불일치는 오류다. writer에 이미 canonical order로 전달된 값을 기대하고, 순서를 고치거나 wire profile을 추정하지 않는다. Annex B TypeObject EquivalenceHash와 KeyHash를 구분한다. 실제 정적 링크 격리, bytes parity와 성능은 구현 이후 검증에 남긴다.

## 첫 고정 profile 표본 경로 · Int32 sequence 인코딩

정적 typed 입력용 Int32SequenceXcdr2는 endian, 허용 원소 수, 바이트 상한을 구성에 보유한다. XCDR2 primitive sequence의 payload만 계산하고 Core `CdrSizeCalculator`와 `ValueCodec::write_primitive_sequence`에 직접 위임한다. CDR wire version·endian은 명시한다. 캡슐화, key mode, 동적 TypeRef/IR 바인딩과 decode는 다른 경계다. 정적 입력은 호출 중 살아 있는 host-order Int32 배열을 제공한다. encoder가 caller pointer를 보관하지 않는다.

```mermaid
sequenceDiagram
    participant S as Static typed caller
    participant P as Int32SequenceXcdr2
    participant C as Pinned Core
    S->>P: input span with existing storage
    P->>C: checked count and payload size
    alt invalid extent or budget
        P-->>S: explicit failure
    else supported extent
        P->>C: write primitive sequence in chosen endian
        P->>P: confirm exact payload size
        P-->>S: owned byte vector
    end
```

이 slice는 와이어 framing 선택을 추가하지 않는다. 동적 경로는 layout과 profile을 바인딩하고 lease로 타입화한 값을 읽을 수 있을 때 같은 경로를 독립적으로 검토한다. 쓰기 실패 시 local owned output이 해제된다. static consumer 링크·golden parity는 나중에 검증한다.

### 같은 profile의 exact decode

decode_exact는 별도 호출이다. 호출자 bytes를 동기적으로 빌려 읽고 고정 Core read_primitive_sequence에 원소 cap과 폭을 넘긴다. Core가 내놓는 host-order bytes와 typed Int32 목적지를 별도 staging하므로 전환 동안 두 payload가 공존한다. 각 payload는 입력 wire cap과 원소 cap에 의해 제한된다. 결합 RSS나 DAT owner byte 상한으로 해석하지 않는다. 받은 extent가 exact인지 확인하기 전 typed output을 발행하지 않는다. callback·framed prefix·dynamic target 개입은 없다.

```mermaid
sequenceDiagram
    participant Caller
    participant P as Int32SequenceXcdr2
    participant Core
    Caller->>P: exact payload bytes
    P->>Core: borrow input and read sequence with limits
    alt malformed, over limit or trailing
        P-->>Caller: error with no published output
    else valid range
        P->>P: copy host-order bytes to owned Int32 values
        P-->>Caller: typed result
    end
```

### 동적 Int32 encode의 미리 바인딩한 경로

Int32SequenceXcdr2Binding은 immutable TypeRef snapshot, 투입 profile 및 cap을 보관한다. 생성은 이미 검증한 Int32SequenceSample을 기준으로 한다. encode는 전달된 표본의 정확한 arena/node/metadata를 비교하고 DAT의 동기 내부 read access에서 기존 연속 Int32를 읽는다. 원소별 lookup과 primitive boxing을 하지 않는다. callback은 범위를 저장·반환하거나 표본을 수정하지 않으며 호출자가 표본 접근을 직렬화한다. 별도 DAT loan은 제공하지 않는다.

```mermaid
classDiagram
    class Int32SequenceXcdr2Binding
    class Int32SequenceXcdr2
    class Int32SequenceSample
    class Int32SequenceReadAccess
    Int32SequenceXcdr2Binding --> Int32SequenceXcdr2 : immutable profile and limits
    Int32SequenceXcdr2Binding ..> Int32SequenceReadAccess : synchronous read
    Int32SequenceReadAccess ..> Int32SequenceSample : scoped contiguous Int32
```

동적 decode는 계속 보류한다. 정적 decode의 Core byte vector와 typed vector를 DAT staging에 그대로 넘기면 모든 후보 할당이 DAT 계정에 포함되지 않는다. 공통 peak에 실제 allocation을 넣는 경계가 닫힌 뒤 구현한다.

### 동적 Int32 exact decode의 단일 candidate

고정 Int32 profile의 decode는 Core로 uint32 count를 읽고 `encoded_size(count)`로 정확한 전체 payload 및 element/byte cap을 확인한다. 하나의 typed candidate를 만든 뒤 같은 Core의 primitive array read를 그 candidate에 직접 적용한다. 앞서 기록한 정적 double staging 경로를 이 범위에서는 대체한다. codec은 callback을 동기 호출하며 input pointer를 보관하지 않는다. Static은 C++ vector를, dynamic은 대상 표본 allocator를 후보로 제공한다.

```mermaid
sequenceDiagram
    participant B as Int32SequenceXcdr2Binding
    participant P as Int32SequenceXcdr2
    participant D as DAT candidate owner
    participant C as Pinned CDR Core
    B->>B: match native snapshot and explicit profile
    B->>P: exact payload bytes
    P->>C: read uint32 count and check full extent
    alt invalid header or extent
        P-->>B: unchanged sample
    else valid input
        P->>D: reserve typed candidate from target owner
        D->>P: supply one writable candidate span
        P->>C: read primitive array, check end
        alt allocation, cap or read failed
            D->>D: discard candidate, prior sample retained
        else success
            D->>D: no-throw swap, release old payload
        end
    end
```

원소 폭은 PLAIN XCDR2 Int32만 해당한다. byte cap은 read payload, DAT의 field storage cap은 old/candidate capacity를 계산한다. separate staging vector, 새 parser, 외부 callback 또는 raw buffer compatibility fallback을 도입하지 않는다. 시퀀스 loan과 concurrent mutation은 현재 scope 밖이며 호출자가 직렬화한다. generic profile/IR·실제 parity는 추후 확인한다.

## 정적 Int32 배열 canonical payload

Int32ArrayXcdr2는 생성기/호출자가 고정한 양의 extent와 명시 endian, byte cap을 보유한다. primitive 배열 payload는 count prefix 없이 Core size와 primitive array read/write를 사용한다. 스키마에 정해진 IDL 순서의 flat typed span만 받는다. size proof는 static boundary에서 계산하고 runtime TypeRef/IR을 포함하지 않는다. decode 소유 결과는 payload 전체가 맞는 경우에만 반환한다. dynamic array stage/slot, key/RTPS framing 및 nested codec은 별개의 범위다.

```mermaid
sequenceDiagram
    participant S as Static typed caller
    participant A as Int32ArrayXcdr2
    participant C as Core
    S->>A: schema extent, endian, bounded flat buffer
    A->>C: checked primitive array extent
    A->>A: reject wrong count or trailing bytes
    A->>C: direct primitive array read or write
    A-->>S: owned exact result after success
```

### 고정 배열의 native snapshot 바인딩

Int32ArrayXcdr2Binding은 기존 Int32ArraySample의 TypeRef와 고정 flat extent를 대상으로 한다. encode는 동기 read span에서 동일 direct Core 코드를 사용한다. decode는 정확한 size를 확인한 뒤 표본의 기존 allocator에 새로운 typed array block을 준비하고 그곳에 직접 읽는다. 하나의 bounded storage helper를 sequence stage와 재사용한다. 원본과 후보는 같은 cap이며 성공 후에만 swap한다. 잘못된 타입/shape/extent, budget 및 read 오류에서는 이전 배열 값을 보존한다. array loan과 일반 field plan은 아직 범위가 아니다.

### Boolean sequence의 static profile

PrimitiveSequenceXcdr2는 현재 Int32 및 canonical Boolean byte를 한 payload executor로 다룬다. 이전 Int32 진입점은 같은 타입화 프로필을 계속 제공한다. Boolean static caller의 저장 원소는 0/1 byte이며 C++ bool object layout을 wire byte로 가정하지 않는다. `ValueCodec::read_bool`의 strict 조건을 따라 2 이상은 전체 후보 발행 전에 거부한다. count·array 크기·endian·byte cap과 exact frame 확인은 Int32와 공유한다. 첫 구현은 static 진입점만이며 Boolean DAT binding은 다음 계약이다.

BooleanSequenceXcdr2Binding은 Int32 바인딩과 같이 TypeRef snapshot, profile 및 정상 typed source를 검증한다. Boolean sample의 기존 0/1 block을 encode에 사용한다. decode 후보는 동일 표본 예산을 사용한다. wire validation에서 생긴 typed 값과 상관없이 native 후보도 0/1 불변식을 확인한 뒤 publish한다. 현재는 검증 단계가 각각 scan을 수행한다. 비용 최적화는 확인된 실제 CPU 및 실패 계약을 기준으로 이후 결정한다.

### Boolean 고정 배열의 정적·동적 재사용

PrimitiveArrayXcdr2는 기존 exact fixed Int32 path의 Core 경계를 Boolean octet과 공유한다. Array에는 sequence count prefix가 없다. static 호출은 typed 0/1 값 및 고정 extent를 제공한다. dynamic 호출은 동일 snapshot을 확인하고 기존 native 0/1 저장을 대여하지 않는 동기 범위로 전달한다. decode는 candidate를 동일 cap으로 준비하며 Boolean canonical 검사와 exact end 이후만 publish한다. pinned Core의 0/1 정책과 같은 값을 확인하고 wire와 storage 사이의 검사 코드는 공유한다. 두 경계의 실측 재검사 비용은 이후 검증한다.
