# TypeInformation의 evidence와 광고

DDS-XTypes 1.3 §7.6.3.2.1과 Annex B의 TypeIdentifierWithSize, TypeIdentifierWithDependencies, TypeInformation을 기준으로 한다. [ordinary evidence](TYPEOBJECT_EVIDENCE.ko.md)는 실제로 검증한 canonical 크기와 root/hash closure를 제공한다. 여기서 advertisement, wire codec, participant lookup은 별도 책임이다.

| 경계 | 입력과 소유권 | 조건 |
| --- | --- | --- |
| SIZE evidence | OrdinaryWireEvidence의 root와 각 도달 ordinary ID/실측 본문 크기 | count와 extent를 wire 필드에 옮기기 전에 int32/uint32 범위 확인 |
| identity mapping | 두 불변 evidence와 canonical profile, 선택한 root의 Complete↔Minimal 검증 매핑 | 각 digest 검증은 두 root의 같은 타입 증거가 아니다. 관계를 검증하기 전 쌍을 발행하지 않는다. |
| advertisement | known total 또는 -1, 별도로 제공되는 bounded partial 목록 | 목록 길이가 known total을 넘을 수 없다. 누락 목록 때문에 기존 전체 개수를 변경하지 않는다. |
| TW | 선택한 ordinary profile의 TypeInformation wire decode/encode | §7.6.3.2.1 및 Annex B의 mutable field IDs 0x1001, 0x1002와 bounded exact extent. 독립 표준 바이트를 기록한 뒤 codec 작성. |
| LOOK/DDS | peer, request/session, continuation, TTL, registry pin | 제품·S05 및 lookup scope 판정 후에만 연결. |

```mermaid
classDiagram
    class MinimalOrdinaryWireEvidence
    class CompleteOrdinaryWireEvidence
    class VerifiedIdentifierMapping
    class TypeInformationDescription
    class TypeInformationWire
    VerifiedIdentifierMapping ..> MinimalOrdinaryWireEvidence : verified root scope
    VerifiedIdentifierMapping ..> CompleteOrdinaryWireEvidence : verified root scope
    TypeInformationDescription --> VerifiedIdentifierMapping : same type evidence
    TypeInformationWire ..> TypeInformationDescription : bounded DTO
```

```mermaid
sequenceDiagram
    participant U as Advertiser
    participant V as TYPEID
    participant D as Description
    participant W as TW
    U->>V: two evidence values, roots and explicit profile
    alt mapping or required evidence missing
        V-->>U: Indeterminate, no paired advertisement
    else mapping verified
        V->>D: same type roots and extents
        D->>D: apply caps and preserve total versus partial list
        D-->>W: typed description
        W-->>U: canonical bytes or explicit format error
    end
```

Ordinary 크기 증거는 로컬 구현에 있고 시험 대기다. 해시가 같거나 같은 순서로 수신했다는 이유로 cross-domain mapping을 합성하지 않는다. SCC member index 1..N과 group query index 0, 개별 body와 group sequence의 크기는 S09의 별도 판단이다. 이 설계는 S09나 Lookup/제품 등록을 닫지 않는다. 첫 신규 코드 후보는 ordinary Complete→Minimal mapping을 기존 MinimalProjection과 canonical re-encode로 제한적으로 검증하는 경로다.
