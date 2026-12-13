# Claude C — TypeArena 발행 / TypeObject 증거 경계

## 제한형 독립 리뷰 요청

기준: ryudegel/dds-xtypes, xtypes-redesign-r2-1-impl-wire, commit `fbb717b409a18e82e2a1084d59729aac79108b22`. dds-cdr pin `f9363e7a68124da5746da2ca1a2cc6383116c353`. C++17, Windows/Linux, DDS-XTypes 1.3. 이 파일 하나의 설계·기존 코드 대조만 수행. 전체 저장소/ZIP/컴파일/시험/수정 불필요. 선정 함수와 선언만 포함하며 생략된 의존 코드가 있음. 근거 부족은 명시하고 필요한 파일/함수만 추가 요청.

1. 단일 TypeArenaBuilder 발행을 유지하면서 multi-root publish를 확장할 때 기존 owner-bound Id 및 metadata remap과 양립하는지 검토.
2. ordinary TypeObject canonical bytes/hash/closure 검증과 Complete native import의 의미 검증 분리. decoded preview를 verified evidence로 잘못 승격할 수 있는 seam 식별.
3. 기존 local steps/byte caps와 목표 공통 OperationBudget 연결의 제한. hash 일치만으로 source witness/SCC/FQN/order를 입증한다고 주장하지 않는지 확인.
4. DTO/TypeArena 재구현 없이 기존 wire와 importer를 재사용할 수 있는 최소 분리. SCC 상세, 규범, 전체 metadata 검증은 제공 범위 밖.

결과는 중요한 5~8건 중심으로 P0~P3, 실제 파일/함수, 증거와 발생 조건, 최소 수정, 검증 방법, 판정(GO/CONDITIONAL GO/NO-GO). 확정 기존 결함 / 기존 preview와 목표 차이 / 신규 구현 위험 / 근거 부족을 구분. 전체 표준·ABI·성능 및 D1 통과 판정 금지.

## 1. 목표 설계 원문

### design/r2/contracts/TYPEID.hpp — L19–36 (발췌)

Blob `35b0fdd6224d578d9ee72467f006c21ead0017a3`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept = default;
    explicit operator bool() const noexcept;
    EvidenceScope scope() const noexcept;
    Status contains_root(const TypeIdentifier&, bool&) const noexcept;
    const ObjectGraph& graph() const &;
    const ObjectGraph& graph() const && = delete;
    // Root-scoped ordinary graph; no SCC size inference, no copied DTO catalog.
    Status ordinary_closure(const TypeIdentifier&, OperationBudget&, std::vector<OrdinaryRecordExtent>&, std::vector<OrdinaryReferenceEdge>&) const noexcept;
    // Whole verified group only; no selection of arbitrary member as the topic root.
    // Until the group measurement proof exists, return Unsupported/InsufficientInformation.
    Status scc_extents(const TypeIdentifier& group, OperationBudget&, SccExtentEvidence&) const noexcept;
private:
    struct State { ObjectGraph graph; EvidenceScope scope; std::vector<IdentifierMapping> verified_mappings; std::vector<std::vector<std::uint32_t>> scc_groups; std::vector<OrdinaryReferenceEdge> verified_ordinary_edges; std::vector<OrdinaryRecordExtent> ordinary_extents; std::vector<SccExtentEvidence> scc_extent_evidence; };
    std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
};
````

### design/r2/contracts/TYPEID.hpp — L40–52 (발췌)

Blob `35b0fdd6224d578d9ee72467f006c21ead0017a3`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class VerifiedOrdinaryMapping final {
public:
    VerifiedOrdinaryMapping() noexcept = default;
    explicit operator bool() const noexcept;
    Status roots(IdentifierMapping&) const noexcept; // legacy design seam
    Status roots(OperationBudget&, IdentifierMapping&) const noexcept;
    Status evidence(VerifiedTypeEvidence& complete, VerifiedTypeEvidence& minimal) const noexcept; // immutable shared handles, not new evidence
    Status find_minimal(const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) const noexcept;
private:
    struct State { VerifiedTypeEvidence complete, minimal; IdentifierMapping roots; std::vector<IdentifierMapping> mappings; };
    std::shared_ptr<const State> state_;
    friend Status verify_ordinary_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, VerifiedOrdinaryMapping&) noexcept;
};
````

### design/r2_1/implementation/TYPEOBJECT_EVIDENCE.ko.md — L1–90 (전체)

Blob `33680b2c4e870479b8d5070f0d13f3e76b4adbc3`. 설계 후보 원문. 제품 구현이 아님.

````text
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

````

## 2. 실제 기존 소스 원문 (선정 함수)

### include/dds/xtypes/detail/TypeGraphDraft.hpp — L11–39 (발췌)

Blob `b136bd345a621946d4b35102b81f0f9c2b501044`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
class TypeGraphDraft final {
    struct State;
public:
    class Id final {
    public:
        Id() noexcept = default;
    private:
        friend class TypeGraphDraft;
        Id(std::shared_ptr<const int> owner,NodeId slot):owner_(std::move(owner)),slot_(slot) {}
        std::shared_ptr<const int> owner_;
        NodeId slot_=0;
    };
    explicit TypeGraphDraft(ArenaLimits limits):limits_(limits) {
        TypeArenaBuilder validate_limits(limits);
    }
    TypeGraphDraft(const TypeGraphDraft&)=delete;
    TypeGraphDraft& operator=(const TypeGraphDraft&)=delete;
    std::size_t size() const noexcept { return state_.slots.size(); }
    NodeId local_id(const Id& id) const {
        if (id.owner_!=owner_ || id.slot_>=size()) throw std::invalid_argument("foreign draft reference");
        return id.slot_;
    }
    Id reserve_type() { return Id(owner_,reserve(state_)); }
    // Own a draft descriptor independently of subsequent edits. References
    // inside it remain local to this graph; it is not a published TypeRef.
    std::shared_ptr<const TypeSpec> descriptor(const Id& id) const {
        const auto slot=local_id(id); (void)defined(state_,slot);
        return state_.slots[slot].spec;
    }
````

### include/dds/xtypes/detail/TypeGraphDraft.hpp — L933–960 (발췌)

Blob `b136bd345a621946d4b35102b81f0f9c2b501044`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
    TypeRef build(const Id& root) const {return build_filtered(root,{});}
private:
    TypeRef build_filtered(const Id& root,const std::optional<AnnotationSite>& removed,const BuiltinOccurrence* removed_annotation=nullptr) const {
        auto steps=limits_.validation_steps;
        const auto old_root=local_id(root);
        std::map<NodeId,NodeId> mapping;
        std::vector<NodeId> order;
        TypeArenaBuilder arena(limits_);
        const auto ensure=[&](NodeId old) {
            debit(steps,1);
            const auto it=mapping.find(old);
            if (it!=mapping.end()) return it->second;
            (void)defined(state_,old);
            const auto id=arena.reserve_node();mapping.emplace(old,id);order.push_back(old);
            return id;
        };
        const auto new_root=ensure(old_root);
        for (std::size_t i=0;i<order.size();++i) {
            const auto old=order[i];
            auto spec=copy_spec(defined(state_,old));
            refs(spec,[&](NodeId& dep){dep=ensure(dep);});
            for (auto dep:state_.slots[old].annotation_deps) (void)ensure(dep);
            arena.define_node(mapping.at(old),std::move(spec));
        }
        auto frozen=arena.freeze();
        auto metadata=copy_metadata(frozen,mapping,steps,removed,old_root,removed_annotation);
        return TypeRef(std::move(frozen),new_root,std::move(metadata));
    }
````

### include/dds/xtypes/detail/TypeObjectImport.hpp — L10–64 (발췌)

Blob `cca1328c0252c0b052e6aff5d599a3162a4fed65`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
namespace dds::xtypes::type_object_preview {
// 내부 디코딩 계약이며 OMG 수신 형식 또는 해시 검증을 보증하지 않는다.
enum class SccReferenceForm { DecodedPreview, HashInput, Resolved };
struct ImportPolicy {
    SccReferenceForm scc_references=SccReferenceForm::DecodedPreview;
    bool require_canonical_string_bounds=false;
    bool require_known_scc_order=false;
    bool accept_named_collections=false;
};

} // namespace dds::xtypes::type_object_preview

namespace dds::xtypes::detail {
class CompleteObjectImport final {
    using Identifier=type_object_preview::TypeIdentifier;
    using Hash=type_object_preview::CompleteHash;
    using HashKey=decltype(Hash::bytes);
    using Object=type_object_preview::CompleteTypeObject;
    using Collection=Identifier::PlainCollection;

public:
    static TypeRef import(const Object& root,const type_object_preview::CompleteDependencies& dependencies,
                          ArenaLimits limits,const type_object_preview::CompleteComponents& components={},
                          type_object_preview::ImportPolicy policy={}) {
        CompleteObjectImport session(dependencies,components,limits,policy);
        return session.finish(session.define_object(root,0,nullptr));
    }

    static TypeRef import_component(const type_object_preview::CompleteComponentMemberId& root,
            const type_object_preview::CompleteComponents& components,
            const type_object_preview::CompleteDependencies& dependencies,ArenaLimits limits,
            type_object_preview::ImportPolicy policy={}) {
        CompleteObjectImport session(dependencies,components,limits,policy);
        return session.finish(session.component(root,0,nullptr));
    }

private:
    CompleteObjectImport(const type_object_preview::CompleteDependencies& dependencies,
            const type_object_preview::CompleteComponents& components,ArenaLimits limits,
            type_object_preview::ImportPolicy policy)
        :dependencies_(dependencies),components_(components),policy_(policy),arena_(limits),
         steps_(limits.validation_steps),
         sidecar_entries_((std::min)(limits.metadata_items,MemberDefaultLimits{}.entries)),
         collection_name_limit_(limits.name_bytes),remaining_collection_name_bytes_(limits.name_bytes) {}

    TypeRef finish(NodeId root) {
        auto arena=arena_.freeze();
        if (!component_nodes_.empty()) validate_components(*arena);
        DeclarationMetadataParts parts{};
        publish_unknown_defaults(arena,parts);
        if (!collection_names_.empty())
            parts.collections=std::make_shared<const CollectionDeclarationIdentity>(
                arena,std::move(collection_names_),sidecar_entries_,collection_name_limit_);
        if (!parts.defaults && !parts.collections && pending_.empty() && builtin_types_.empty() && builtin_members_.empty())
            return TypeRef(std::move(arena),root);
````

### adapters/dds_cdr/OrdinaryWireEvidence.hpp — L1–41 (전체)

Blob `5f48ebd3b80aef85f15b6e361e7ba7b3d4006988`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
#pragma once

#include <dds/xtypes/detail/TypeObjectDto.hpp>
#include <cstddef>
#include <utility>
#include <vector>

namespace dds::xtypes::type_object_preview {

// Identity and canonical byte evidence for one ordinary root in the specified
// hash domain. This value does not carry source witnesses or native semantics.
template<class Hash,class Object>
class OrdinaryWireEvidence final {
public:
    struct Dependency { Hash id; std::size_t serialized_body_size; };

    Hash root_id() const noexcept { return id_; }
    std::size_t root_serialized_body_size() const noexcept { return root_size_; }
    const Object& root() const & noexcept { return object_; }
    const Object& root() const && = delete;
    const std::vector<Dependency>& dependencies() const & noexcept { return dependencies_; }
    const std::vector<Dependency>& dependencies() const && = delete;

private:
    friend class CompleteXcdr2Wire;
    friend class MinimalXcdr2Wire;

    OrdinaryWireEvidence(Hash id,std::size_t root_size,Object object,std::vector<Dependency> dependencies)
        : id_(id),root_size_(root_size),object_(std::move(object)),dependencies_(std::move(dependencies)) {}

    Hash id_;
    std::size_t root_size_;
    Object object_;
    std::vector<Dependency> dependencies_;
};

using CompleteOrdinaryWireEvidence=OrdinaryWireEvidence<CompleteHash,CompleteTypeObject>;
using MinimalOrdinaryWireEvidence=OrdinaryWireEvidence<MinimalHash,MinimalTypeObject>;

} // namespace dds::xtypes::type_object_preview

````

### adapters/dds_cdr/MinimalXcdr2Wire.hpp — L15–74 (발췌)

Blob `cedf2f5a10e0ab1e5b421a17883b84d367b1e8fb`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
class MinimalXcdr2Wire {
    using Kind=detail::Kind;
    using Result=MinimalEquivalenceResult;
    using Validator=MinimalDependencyValidator;
public:
    static std::vector<std::uint8_t> encode_object(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(object,0,nullptr);
        return encode_validated(object,max_bytes);
    }

    // Minimal 도메인의 TypeIdentifier 한 개를 바이트 범위 전체에서 읽는다.
    // 참조 대상의 도달성 및 hash 검증은 객체 수신 후 수행한다.
    static TypeIdentifier decode_identifier(std::string_view received,std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        if (received.size()>max_bytes) throw std::length_error("Minimal TypeIdentifier received byte limit");
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        auto decoded=reader.read_identifier(0,steps);
        require_valid_wire(reader.buffer_.remaining()==0);
        MinimalXcdr2Wire writer(max_bytes);
        writer.identifier(decoded.id);
        require_valid_wire(matches_received(writer.output(),received));
        return std::move(decoded.id);
    }

    static DecodedTypeIdentifierPrefix decode_identifier_prefix(std::string_view received,std::size_t extent,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        const auto prefix=type_identifier_prefix(received,extent);
        return {decode_identifier(prefix,max_bytes,steps),extent};
    }

    // 지원하는 ordinary TypeObject는 검증된 본문과 identity만 게시한다.
    static MinimalTypeObject decode_object(const MinimalHash& id,std::string_view received,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        return decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,nullptr);
    }

    static MinimalOrdinaryWireEvidence decode_ordinary_evidence(const MinimalHash& id,
            std::string_view received,const MinimalDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        std::vector<MinimalOrdinaryWireEvidence::Dependency> extents;
        auto object=decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,&extents);
        for (const auto& dep:extents)
            if (dep.id.bytes==id.bytes) throw std::invalid_argument("recursive direct Minimal hash");
        return MinimalOrdinaryWireEvidence(id,received.size(),std::move(object),std::move(extents));
    }

    // 별도 수신기에서 해석한 ordinary TypeObject와 수신 본문을 대조한다.
    // hash는 본문 전체에 적용하며, 도달 가능한 ordinary 의존성도 검증한다.
    static void verify_object_bytes(const MinimalHash& id,const MinimalTypeObject& decoded,std::string_view received,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        verify_ordinary_bytes(id,decoded,received,dependencies,max_bytes,steps,nullptr);
    }
````

### adapters/dds_cdr/MinimalXcdr2Wire.hpp — L183–210 (발췌)

Blob `cedf2f5a10e0ab1e5b421a17883b84d367b1e8fb`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
    static MinimalTypeObject decode_and_verify_ordinary(const MinimalHash& id,std::string_view received,
            const MinimalDependencies& dependencies,std::size_t max_bytes,std::size_t steps,
            std::vector<MinimalOrdinaryWireEvidence::Dependency>* extents) {
        if (received.size()>max_bytes) throw std::length_error("Minimal TypeObject received byte limit");
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        require_valid_wire(reader.buffer_.set_string_validation(cdr::StringValidation::Strict));
        auto read_steps=steps;
        auto object=reader.read_type_object(read_steps);
        require_valid_wire(reader.buffer_.remaining()==0);
        verify_ordinary_bytes(id,object,received,dependencies,max_bytes,steps,extents);
        return object;
    }
    static void verify_ordinary_bytes(const MinimalHash& id,const MinimalTypeObject& decoded,
            std::string_view received,const MinimalDependencies& dependencies,std::size_t max_bytes,std::size_t steps,
            std::vector<MinimalOrdinaryWireEvidence::Dependency>* extents) {
        if (received.size()>max_bytes) throw std::length_error("Minimal TypeObject received byte limit");
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(decoded,0,nullptr);
        const auto canonical=encode_validated(decoded,max_bytes);
        if (!matches_received(canonical,received))
            throw std::invalid_argument("received Minimal TypeObject differs from its canonical XCDR2 value");
        verify_hash(id.bytes,canonical);
        max_bytes-=canonical.size();
        verify_objects(validator,max_bytes,extents);
    }
````

