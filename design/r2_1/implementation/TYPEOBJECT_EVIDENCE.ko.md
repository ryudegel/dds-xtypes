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

## 첫 내부 증거 · ordinary Complete

CompleteOrdinaryWireEvidence는 검증한 root hash·decoded root DTO와 도달한 ordinary dependency hash들의 집합을 값으로 소유한다. Complete의 현행 XCDR2 LE exact 경로만 대상이다. 독립 객체 지원과 SCC wire 지원을 섞지 않는다. 이 값은 supplied catalog를 참조하거나 native snapshot/원본 순서 증거를 포함하지 않는다. 따라서 이 반환 자체로 native import를 승인하지 않는다.

기존 canonical identifier writer에서 발생한 Complete hash 참조를 옵션으로 기록한다. 구조/union/collection/annotation의 참조 탐색을 두 번째 DTO 방문자로 재구현하지 않는다. root bytes 확인 후 받은 catalog에서 도달한 ID만 canonical encode와 hash 대조를 한 번씩 수행한다. 이미 확인한 ID는 재사용하고, 현재 경로의 동일 hash는 direct cycle 오류다. 누락 catalog, depth·bytes·steps 한도 위반과 실패에서 새 evidence는 발행되지 않는다. 기존 wire-only 및 native 경로는 동일한 호출 계약을 유지한다. TypeInformation, SCC group size, semantic projection과 public PSM에는 연결하지 않는다.

### ordinary 본문 크기와 TypeInformation 작업 순서

CompleteOrdinaryWireEvidence는 실제 canonical body size를 검증할 때 같은 결과에 보존한다. root는 exact 입력 길이, dependency는 기존 writer가 생성하여 hash를 맞춘 body 길이다. 중복 참조는 한 ID·한 크기다. 이 값들은 C++ 내부 extent이며 TypeInformation의 uint32 필드에 쓰기 전에 범위가 확인되어야 한다. SCC member body·SCC 전체·광고 조회 단위는 별개다.

다음 TypeInformation 설계는 ordinary Minimal/Complete를 각각 같은 권위에서 입수한 뒤 진행한다. 명시한 count=-1과 known total 및 광고 partial 목록을 구분한다. partial 목록의 길이를 total로 합성하지 않는다. Mutable 필드 extent와 ID는 Annex B 및 고정 Core에 대조하고, S09의 SCC size 의미가 닫히기 전 SCC 광고와 TypeInformation wire codec은 보류한다.

### ordinary Minimal 증거를 같은 형식으로 발행

OrdinaryWireEvidence<Hash,Object>는 이미 있는 검증 결과의 공용 소유 표현이다. Minimal과 Complete는 서로 다른 Hash/Object를 사용한다. 두 writer는 root와 검증된 도달 ID의 canonical extent를 생성하지만 Minimal과 Complete의 확정 equivalence나 source order를 합성하지 않는다. Minimal은 기존 MinimalDependencyValidator 및 RequireAgreement를 그대로 사용하고 새로운 flag/order policy는 만들지 않는다. ordinary Minimal과 기존 SCC/assignability 진입점의 메시지 및 바이트를 분리한다. TypeInformation의 count 및 wire frame은 별도 계약이다.

### TW TypeIdentifier prefix의 명시 transport extent

기존 decode_identifier는 exact input을 유지한다. prefix는 호출자가 다음 데이터와 구분해 검증한 transport extent로만 허용한다. 0이나 입력 크기보다 큰 extent는 시작 전에 거부한다. 정확한 prefix 영역에 기존 canonical parser와 byte/work cap을 적용하고 성공 시 DTO와 소비 extent를 함께 반환한다. prefix 이후 바이트는 차기 transport의 소유이며 검증·복사하지 않는다. 첫 byte 또는 임의 trailing 구분으로 길이를 추정하지 않는다. 일반 TypeObject/TypeInformation prefix는 별도 범위다.

```mermaid
sequenceDiagram
    participant Transport
    participant TW
    Transport->>TW: bytes and explicit identifier extent
    TW->>TW: validate extent, call existing exact decoder on prefix
    alt failure
        TW-->>Transport: error with no DTO/consumed publication
    else success
        TW-->>Transport: identifier and confirmed consumed size
    end
```
