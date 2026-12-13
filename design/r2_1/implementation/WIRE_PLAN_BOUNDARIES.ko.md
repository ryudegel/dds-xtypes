# T4 profile, 런타임 plan과 generated static 경계

[R2.1 통합 설계](../DESIGN.ko.md), [현재 typed codec](SERIALIZATION_KEY.ko.md), [104개 파일 이관 기록](../SOURCE_DISPOSITION.tsv)을 이어받는다. 같은 스키마의 여러 허용 profile을 계획할 수 있다. XTypes/RTPS 판본, framing과 map profile 선택을 바이트에 맞춰 암묵적으로 변경하지 않는다.

| 클래스·책임 | 기존 코드와 새 범위 |
| --- | --- |
| WireSchema | 기존 TypeRef에서 읽는 kind/flags/bounds를 재사용한다. wire evidence의 Unknown과 source ordering은 원본 그대로 유지한다. |
| ValidatedProfile | encoding/endian/framing/edition/projection/map 선택과 TypeRef representation 허용 여부를 한 번 고정한다. fixed Int32 array/sequence explicit endian/Plain XCDR2가 첫 부분이다. |
| SerializationIR / SizeProof | related key와 fixed max size 규칙을 재사용하고 일반 recursive 구조를 기록한다. 의미 lowering은 Core bytes/cursor를 소유하지 않는다. |
| BoundDynamicPlan | WireSchema/IR/Profile과 native layout에 bind한다. 기존 Int32 adapter의 snapshot·typed 접근을 일반화한다. 호출 대상 pointer를 operation보다 오래 가지고 있지 않는다. |
| Static generated codec | host generator가 같은 의미와 size proof에서 typed 직접 호출을 낸다. 현재 direct Int32 및 fixed scalar key writer가 첫 범위다. runtime IR·DAT·제품 등록과 분리한다. |
| Core | 고정 `f9363e7a68124da5746da2ca1a2cc6383116c353`. alignment/framing/buffer/scalar/bulk를 소유한다. |

```mermaid
classDiagram
    class WireSchema
    class ValidatedProfile
    class SerializationIR
    class SizeProof
    class BoundDynamicPlan
    class GeneratedStaticCodec
    class NativeLayout
    class CdrCore
    SerializationIR --> WireSchema : retains semantics
    SizeProof --> SerializationIR : bounded maximum
    BoundDynamicPlan --> SerializationIR : compiled program
    BoundDynamicPlan --> ValidatedProfile : fixed per plan
    BoundDynamicPlan --> NativeLayout : verified slot and program mapping
    BoundDynamicPlan ..> CdrCore : execute
    GeneratedStaticCodec ..> CdrCore : direct typed calls
    GeneratedStaticCodec ..> SizeProof : generation time proof
```

```mermaid
sequenceDiagram
    participant C as Caller
    participant B as Bind or Generate
    participant P as Profile validator
    participant E as Typed execution
    participant V as Value owner
    C->>B: schema and explicit profile
    B->>P: verify representation, extent and rule availability
    alt unresolved or unsupported
        P-->>C: explicit unsupported, no plan publication
    else allowed
        B-->>C: immutable bound plan or emitted typed codec
        C->>E: current sample and exact extent
        E->>V: checked access or staged candidate
        alt source/profile mismatch or decode failure
            V-->>C: prior outputs and value retained
        else exact success
            V-->>C: budgeted candidate publication
        end
    end
```

DYN cache key 후보는 schema identity, immutable layout revision, explicit profile, projection과 rule version이다. 읽기 공유 plan state는 immutable이다. OperationBudget은 frame·elements·work를 공유하며 DAT old/candidate의 retained bytes를 포함하는 allocator 상한은 별도다. Key profile의 canonical BE와 sample caller-selected LE/BE는 각각 검증한다.

S02 map, S03 RTPS context, S04 Minimal union 증거, S10 XCDR1 및 해당 표준 fixture가 미결이다. 다음은 supported exact primitive를 포함한 typed schema/proof, IR/plan 및 생성기 metadata다. 현재 fixed slice와 공개 ABI는 그대로다. 설치·Windows·벤더 및 측정은 승인된 전체 구현 뒤에 진행한다.

### 첫 정적·동적 빌드 경계의 작성 범위

초기 primitive slice의 static target은 승인된 adapter·foundation 헤더만 만드는 별도 include root와 고정 Core를 노출한다. dynamic target은 adapter 원본 및 native DAT를 사용하고, 격리 root 사본과 같은 헤더를 한 TU에 섞지 않는다. 두 target은 build-only 후보이며 기존 PSM preview 설치와 9개 런타임 전체 목표를 변경하지 않는다. 실제 CMake 생성, standalone/negative include, 링크와 설치 검증은 컴파일·시험 단계에서 한다.

## DAT–DYN 바인딩 상세 및 계약 동기화 (2026-12-13)

기존 Int32/Boolean typed codec과 DAT typed block을 재사용한다. DYN의 SlotBinding에 ValueAccessKind를 추가하고 DAT에는 root scalar/optional presence/active union scalar 접근을 명시했다. execution frame의 instance는 실제 compound/container owner만 가리킨다. scalar collection/map 원소에 가짜 instance ID를 만들지 않는다. WirePlan은 immutable IR/profile, DynamicEncoder/Decoder는 immutable layout/conversion의 binding만 소유하며 sample/HistoryCache를 소유하지 않는다.

| 접근 | DAT read | DAT staged write |
|---|---|---|
| RootScalar | read_root_value | write_root_value |
| MemberScalar | slot_present + read_slot | write_slot / clear_optional |
| CompoundRecord | resolve_child / collection_child | prepare_child / collection_child |
| ScalarCollectionElement | collection_value | write_collection_value |
| PrimitiveBlock | read_collection_block | write_collection_block |
| ScalarMapEntry | map_scalar_entry | write_map_scalar |
| CompoundMapEntry | map_entry | prepare_map_entry |
| UnionScalar | read_union_scalar | select_union 후 write_union_scalar |
| UnionDiscriminator | union_discriminator | select_union |

bind 시 type/Kind/slot/index/alias/shape/representation 및 conversion relation을 확인. immutable context의 종류와 runtime frame의 owner record 일치 확인. optional absent와 invalid access 구분. union discriminator 먼저 처리하고 선택된 branch만 접근하며 no-active를 허용하는 타입에 phantom value 생성 금지. map entry key는 declared kind로 변환/검증, 중복 키 정책은 표준/기존 계약을 적용하기 전 명시 오류. primitive bulk는 exact native kind·width·count에서만 선택, bounded aligned scratch 또는 memcpy 기반 DAT copy와 기존 Core bulk 사용; 변환/endianness/Boolean canonical 처리도 Core와 기존 검증 경로로 위임. typed block을 wire buffer로 reinterpret 하지 않는다. bulk chunking은 CDR alignment·delimiter·count prefix를 한 번만 처리해야 하며 Core 지원 없이는 기존 scalar fallback. DAT output capacity 및 OperationBudget 공유. Static generated codec은 DAT 의존성 없음.

```mermaid
sequenceDiagram
 participant C as DDS caller
 participant D as DynamicDecoder
 participant P as immutable WirePlan
 participant R as dds-cdr
 participant S as StagedWrite
 C->>D: exact payload, target, shared budget
 D->>P: validate profile/layout/conversion binding
 D->>S: begin stage (same owner account)
 loop bound instruction / collection
 D->>R: read validated value or bounded bulk
 D->>S: scalar slot / typed block / compound child
 end
 alt exact extent and all checks succeed
 D->>S: commit
 D-->>C: success
 else failure
 D->>S: abort
 D-->>C: error; original value unchanged
 end
```

Encode_direct는 caller-owned unpublished buffer에 쓰며 실패한 bytes는 DDS가 폐기. written은 성공 시만 publish; encode_atomic은 owned output 보존. 직접 쓰기 실패 시 기존 published DDS sample을 훼손하지 않는 책임은 Core admission 계약이다. decode_with_staging은 두 independent owner budgets를 합쳐 상한을 회피하지 않으며 alias/self/foreign layout은 기존 DAT 규칙대로 검사; 외부 reusable candidate를 허용하는 정확한 API는 S05 및 journal 구현에서 확정. 후속: COMP ConversionPlan의 per-edge try_construct/default/trim 및 recursive context, IR/SIZE proof, Core framed extent/zero-copy ABI, generated static parity. 이번 문서는 설계만 변경했으며 compile/test 없음.
