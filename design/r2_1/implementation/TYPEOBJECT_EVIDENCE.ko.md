# TypeObject 수신과 증거 경계

설계 기준 `6008d1a89e148a60ec54e3b0ebe74e19bd3145db`. [구현 이력](../IMPLEMENTATION_HISTORY.ko.md)의 기존 codec과 DTO를 재사용한다. 관련 리뷰는 F02·F08·F10, R2-02·R2-07이다. S01·S04·S09는 미결이다.

| 책임 | 기존 구현 | 다음 계약 |
| --- | --- | --- |
| TOBJ_DTO | TypeObjectDto.hpp의 Annex B 레코드·식별자·카탈로그 | ParsedTypeObjectSet이 decoded DTO와 canonical byte 범위를 소유한다. |
| TW | CompleteXcdr2Wire·MinimalXcdr2Wire의 exact ID/Object와 기존 hash | exact는 입력의 끝까지 확인한다. prefix는 명시 transport extent 요구가 닫힐 때 추가한다. |
| TYPEID | MinimalDependencyValidator 및 기존 hash·closure·ordered SCC 확인 | VerifiedTypeEvidence에 지정 root·equivalence 도메인·profile·검증된 closure·정렬 증거를 불변으로 묶는다. |
| TOBJ_IMPORT | CompleteObjectImport, Complete 호환 경로 | 검증된 Complete root와 native 의미 지원을 따로 판정하고 한 TypeArena를 발행한다. |
| COMP / DYN | 한정 Minimal assignability | 구체 writer root/profile을 검증한 뒤 중립 schema에 밀어 넣는다. |

```mermaid
classDiagram
    class ParsedTypeObjectSet
    class VerifiedTypeEvidence
    class CompleteObjectImport
    class CompleteXcdr2Wire
    class MinimalXcdr2Wire
    class TypeRef
    class WireSchema
    CompleteXcdr2Wire ..> ParsedTypeObjectSet : decode
    MinimalXcdr2Wire ..> ParsedTypeObjectSet : decode
    VerifiedTypeEvidence ..> ParsedTypeObjectSet : verify and mint
    CompleteObjectImport ..> VerifiedTypeEvidence : Complete root
    CompleteObjectImport ..> TypeRef : semantic publication
    WireSchema ..> VerifiedTypeEvidence : writer root and profile
```

```mermaid
sequenceDiagram
    participant C as Caller
    participant W as TW
    participant V as TYPEID verifier
    participant N as TOBJ_IMPORT
    C->>W: bytes, exact extent, profile, budget
    W->>W: discriminator, frame, canonical bytes and hash
    alt malformed, limit or wrong hash
        W-->>C: error, prior outputs retained
    else parsed DTO
        W-->>V: owned DTO and canonical extent
        V->>V: bind root and check reachable closure
        alt incomplete or conflicting evidence
            V-->>C: Indeterminate or explicit error
        else verified Complete and import requested
            V-->>N: immutable root-scoped evidence
            N-->>C: new TypeRef on semantic success
        else verified Minimal
            V-->>C: verified identity and scope
        end
    end
```

Hash는 canonical 본문을 증명한다. SCC 공급 순서와 FQN 원본 정렬 증거, member index 1..N과 group query index 0을 구분한다. Minimal default branch는 **확정 없음 / 확정 분기 / 정보 없음**을 저장한다. profile에서 default bit가 손실되면 관계를 Indeterminate로 반환하거나 Complete를 요구한다. identity가 일치해도 unknown provenance를 복원하지 않는다. 잘못된 extent, root, 누락 catalog, budget 및 지원 범위 밖 의미는 이전 snapshot을 보존한다. 이 경계에서 외부 IO·등록을 수행하지 않는다.

첫 구현 후보는 ordinary root를 소유하는 구조적 증거다. S04 정책 및 S09 SCC 광고 크기, TypeInformation codec, SCC 확장에 필요한 근거는 따로 닫는다. 이 문서의 취급 범위는 설계이며 G2·G4·G6·G7 검증은 남는다.
