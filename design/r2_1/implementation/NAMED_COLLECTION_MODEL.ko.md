# Named collection의 native 선언 정체성

[DCR-018](../../r2/DCR_018_MODEL_DEFAULT_INVENTORY.ko.md)과 [TypeObject 증거](TYPEOBJECT_EVIDENCE.ko.md)를 따른다. 기존 CompleteXcdr2는 지원 범위에서 이름을 wire DTO에 보존한다. TypeArena의 SequenceSpec/ArraySpec/MapSpec은 shape·bounds·flags를 소유하고, 실제 typedef는 AliasSpec을 계속 사용한다. 이름과 요구 TypeObject 형식은 새 arena-bound sidecar에서 관리한다.

| 클래스 | 소유 및 검증 |
| --- | --- |
| CompleteObjectImport | 첫 범위는 명시 opt-in의 ordinary, annotation-free named sequence/array/map. 기존 importer의 기본 policy는 이전 거부 동작을 유지한다. canonical name 및 기존 shape 검사 후 발행 후보에 이름 추가. SCC·unsupported source evidence에서는 이전 오류 계약. |
| CollectionDeclarationIdentity | NodeId와 name/form record를 하나의 frozen arena와 소유한다. 중복·kind·canonical 이름·logical count/names budget 검증. |
| DeclarationMetadata | 같은 arena에 sidecar와 기존 attachments/defaults 등을 묶는다. |
| TypeGraphDraft | 기존 group-by-source remap을 사용해 실제 살아남은 NodeId들의 record만 복제한다. source arena 숫자 ID를 바로 재사용하지 않는다. |
| TypeView / ResolvedTypeComparison | retained name에 접근하고 exact resolved 비교에 name/form을 추가한다. shape 또는 assignability는 별도다. |

```mermaid
classDiagram
    class TypeArena
    class CompleteObjectImport
    class CollectionDeclarationIdentity
    class DeclarationMetadata
    class TypeGraphDraft
    class TypeRef
    CompleteObjectImport ..> CollectionDeclarationIdentity : validated ordinary names
    DeclarationMetadata *-- CollectionDeclarationIdentity : same arena
    CollectionDeclarationIdentity --> TypeArena : frozen owner
    TypeRef --> DeclarationMetadata : optional sidecars
    TypeGraphDraft ..> CollectionDeclarationIdentity : checked node remap
```

```mermaid
sequenceDiagram
    participant Import as CompleteObjectImport
    participant Arena as TypeArena
    participant Sidecar as CollectionDeclarationIdentity
    participant Ref as TypeRef
    Import->>Arena: validate collection shape and freeze
    Import->>Sidecar: transfer ordinary names with frozen owner
    alt unsupported metadata, invalid name or exhausted limit
        Sidecar-->>Import: no publication
    else valid immutable record
        Import-->>Ref: same arena and new metadata
    end
```

Distinguish absent identity metadata, retained name requiring a TypeObject, and retained anonymous nonplain form (future importer/evidence owner). Current native slice mints only a named record. Original optional detail presence and SCC witness stay with wire evidence. Named and unnamed nodes with the same shape differ in exact retained declaration equality. They may still be assignable. This does not implement native→TypeObject projection, compiler named export, TypeInformation or new PSM operations. Existing anonymous fixtures and named wire-only behavior remain verification targets.
