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
