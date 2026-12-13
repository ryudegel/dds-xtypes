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

## 첫 동일 타입 증거 · ordinary leaf

사용 후보 두 root에서 도달한 hash dependency가 없어야 한다. 기존 MinimalProjection의 기본 RequireAgreement로 Complete DTO를 Minimal 표현에 내리고 양쪽의 canonical bytes를 기존 MinimalXcdr2Wire로 비교한다. 일치할 때만 두 hash 도메인의 scoped mapping 값을 생성한다. 불일치와 현재 정책으로 처리할 수 없는 경우에는 proof를 제공하지 않으며 일반 semantic incompatibility를 판정하지 않는다. 이 함수의 step 상한은 기존 각 검증 단계에 적용한다. canonical byte 상한은 비교 대상의 두 encoded body를 합산한다. 전체 그래프/정책/출처 order 및 TypeInformation codec의 증거와 구분한다.

## ordinary non-empty closure · 상세 설계 (2026-12-13)

현행 `OrdinaryWireEvidence<Hash,Object>`는 root DTO 및 dependency ID/실측 size만 소유한다. `OrdinaryLeafIdentifierMapping::verify`는 dependency가 하나라도 있으면 거부한다. 따라서 기존 evidence의 ID/size 목록만 가지고 두 도메인의 closure mapping을 만들 수 없다. 기존 wire 검증 및 MinimalProjection::project/CompleteToMinimalIds.objects를 재사용하고 새로운 hash/DTO visitor를 중복 구현하지 않는다. SCC 및 기존 S01/S04/S09 미결은 그대로 둔다.

```mermaid
classDiagram
 class OrdinaryWireEvidence
 class VerifiedOrdinaryCatalog
 class OrdinaryClosureMapper
 class CompleteToMinimalIds
 class VerifiedOrdinaryMapping
 class TypeInformationDescription
 class TypeInformationWire
 OrdinaryClosureMapper --> VerifiedOrdinaryCatalog : two immutable domains
 VerifiedOrdinaryCatalog --> OrdinaryWireEvidence : root and verified extents
 OrdinaryClosureMapper --> CompleteToMinimalIds : bottom-up private mapping
 OrdinaryClosureMapper ..> VerifiedOrdinaryMapping : mint after complete proof
 TypeInformationDescription --> VerifiedOrdinaryMapping : scoped paired roots
 TypeInformationWire ..> TypeInformationDescription : bounded DTO
```

| 클래스/계약 | 상세 책임 |
|---|---|
| VerifiedOrdinaryCatalog | 기존 exact wire 검증이 성공한 root + reachable objects의 immutable DTO/ID/canonical body extent와 reference edges. 호출자가 제출한 catalog를 그대로 신뢰하지 않는다. 기존 writer의 reference callback을 이용해 edge 수집, 전체 bytes를 계속 보관할 필요 없음. 동일 ID에 상충하는 body는 거부. |
| OrdinaryClosureMapper | explicit compatible canonical profile과 두 root에 대해 dependency-first topological order. SCC/cycle/미지원 policy는 positive proof 없음. 하나의 OperationBudget을 graph/encode/project/lookup 전체에 전달. |
| VerifiedOrdinaryMapping | 두 root, profile, verified complete→minimal mappings, projected reachable set을 immutable handle로 소유. 생성 권한은 mapper만. 서로 다른 Complete ID가 같은 Minimal ID로 사상될 수 있음; 역방향 uniqueness 강제 금지. |
| TypeInformationDescription | 한 root마다 actual extent 및 known total/unknown -1, bounded advertised partial list. domain 별로 dedup 및 count/size narrowing 검증; 전체 closure 수와 광고 수 구분. |
| TypeInformationWire | existing TW/고정 Core 호출 경계. Annex B mutable IDs 0x1001/0x1002, exact extent 및 독립 golden bytes는 별도 gate. |

```mermaid
sequenceDiagram
 participant A as Caller
 participant V as Existing wire verification
 participant M as OrdinaryClosureMapper
 participant P as MinimalProjection
 participant D as TypeInformationDescription
 A->>V: exact roots, supplied catalogs, explicit profile, shared budget
 V-->>M: verified ordinary graphs or error
 M->>M: checked dependency-first order
 loop each Complete reachable object, once
   M->>P: object and already verified child mappings
   P-->>M: projected Minimal DTO or unsupported
   M->>M: canonical encode + hash + corresponding verified Minimal bytes comparison
 end
 M->>M: compare root and projected reachable closure
 alt all required evidence agrees
   M-->>D: immutable scoped positive mapping
   D-->>A: two domain descriptions or explicit error
 else missing, mismatch, policy or resource failure
   M-->>A: no mapping or publication
 end
```

Algorithm: start with verified reachable Complete and Minimal graphs. Build topological order from captured writer reference edges, count shared nodes once. For each Complete node use existing projection with mapped ordinary child IDs only; encode with same canonical profile and derive Minimal ID using existing hash routine. Required Minimal counterpart must be present in verified catalog and canonical bytes equal (hash equality alone insufficient). Do not pair by order, names or equal dependency counts. If a Complete-only annotation/edge disappears in the projection, allow only a separately established normative projection rule; otherwise return InsufficientInformation. Initial supported subset conservatively requires all traversed complete nodes to have verified Minimal counterparts. Walk projected root graph and compare actual reachable Minimal set, not all supplied entries; unrelated catalog entries never grant proof. Root mapping must equal requested Minimal root. A many-to-one mapping may reduce counts; dedup by domain. Plain fully descriptive IDs do not generate fictitious TypeObject dependency records. Any missing source ordering or flags policy ambiguity yields no proof. No semantic incompatibility judgment from a failed proof. No partial mapping publication. Leaf path stays regression reference; same algorithm degenerates to one node.

Budget: precharge graph nodes/edges and checked extents, account simultaneously live DTO/canonical buffers; reuse scratch per node, not cumulative whole graph bytes by default. Legacy projection steps/max_bytes are local caps, not a shared debit interface; aggregate OperationBudget integration is a remaining implementation prerequisite. Count overflow before int32 conversion, size overflow before uint32; known total excludes root and deduplicates reachable required TypeObject IDs under supported profile. Unknown -1 remains distinct from 0, partial list length cannot define total. Canonical size convention must be confirmed against 1.3 Annex B/golden vendor bytes before wire emission; no SCC or fallback wire policy inferred. Deterministic partial advertisement order is an internal candidate (canonical ID order), not a normative ordering claim.

Deferred acceptance TI-R21-01 leaf parity; 02 chain/diamond and unrelated catalog; 03 many-to-one mapping; 04 altered child/size/root and wrong domain; 05 missing catalog/unsupported policy/cycle no output; 06 total -1/0/partial and integer caps; 07 global work/byte exhaustion/atomic output; 08 exact canonical bytes and independent interoperability (S01/S04/S09). No build or tests performed. Existing code untouched. Draft TYPEID/TOBJ_DTO/TW declaration synchronization, actual reference capture and shared-budget adapter, normative wire fixtures remain open.

## 기존 R2 계약과 동기화 (2026-12-13)

신규 클래스 설명의 VerifiedOrdinaryCatalog는 별도 제품 모델이 아니라 기존 VerifiedTypeEvidence의 root-scoped ordinary_closure 조회이며, OrdinaryClosureMapper는 TYPEID verify_ordinary_mapping 내부 알고리즘이다. TypeInformationDescription은 DTO 및 describe_information의 책임, TypeInformationWire는 TW 함수다. 중복 graph/catalog/TypeObject codec을 만들지 않는다. TOBJ_DTO의 ordinary_edges는 parsed 입력이며 기존 writer의 실제 reference traversal로 대조하기 전 신뢰 금지. VerifiedTypeEvidence만 verified extents/edges를 보유하고 record index는 그 graph에 한정한다. ordinary_closure는 지정 root 도달 그래프만 반환, 두 출력은 모두 준비 후 publish, SCC 미지원. 기존 ObjectRecord canonical bytes는 기존 계약에 남겨 두되 새 중복 byte cache는 추가하지 않는다. VerifiedOrdinaryMapping은 두 불변 evidence를 pin하고 root/graph/profile이 맞는 양의 증거만 발행한다. find_minimal은 해당 Complete root closure 안의 검증된 관계만 조회한다. roots 출력은 할당 가능하므로 noexcept 경계에서 오류를 변환하고 출력 보존. 기존 describe_information(VerifiedTypeEvidence) 역시 paired 광고 시 scope 내 mapping 증거가 없으면 InsufficientInformation; 단순 수신 DTO decode는 관계 증명으로 승격 금지. 현재는 설계 선언만 동기화. canonical body size/Annex B golden fixture, S01/S04/S09, 실제 wire traversal/shared budget은 미결이다.

## 2026-12-13 S07/S09 후속

[KeyHash/SCC 표준 검토](STANDARD_REVIEW_KEY_SCC.ko.md): §7.6.8 and SCC/TypeInformation original text, existing key/evidence source; Example3 bound discrepancy, preserve declared bound, canonical projection and typed threshold proof, SCC member/group extent separated without selecting ambiguous advertisement size. IR/SIZE/TYPEID sync; no SCC advertisement enabled. S07/S09 partial, A14 next, remaining S05/ABI/fixtures open. D1 NO-GO; no product/Core/compile/test.
