# TypeModel — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeModel.tsv](../source/TypeModel.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeModel.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## FND_GRAPH

Existing graph and SCC algorithms; no parser or storage. Direct dependencies: COMMON. Design disposition: `REUSE`.

- 기존 재사용 근거: TypeGraph.hpp
- 잔여 구현 계약: SCC and graph algorithm retain; dependency audit
- 검토 차단: S01/S09
- [계약 헤더](../../../../r2/contracts/FND_GRAPH.hpp), blob `efdd1e31c3ed89da62faddf0d6f93afd0d40697d` (manifest body match).

```mermaid
classDiagram
  class C34["detail::TypeGraph"]
  class C34 {
    <<retained>>
  }
  class C35["detail::TypeGraphBuilder"]
  class C35 {
    <<retained>>
  }

```

### Exact contract declarations (design only)

```cpp
using detail::TypeGraph; using detail::TypeGraphBuilder;
```

## MDL

Existing immutable arena and declaration metadata. Direct dependencies: FND_GRAPH, COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeArena.hpp; DeclarationMetadata.hpp; CollectionDeclarationIdentity.hpp; AnnotationValue.hpp
- 잔여 구현 계약: Immutable arena/metadata validation and named collection semantics
- 검토 차단: S06/S08
- [계약 헤더](../../../../r2/contracts/MDL.hpp), blob `380e567b13dc550cf3e94ac966f0daadb6902122` (manifest body match).

```mermaid
classDiagram
  class C36["CollectionIdentityRequirement"]
  class C36 {
    <<enumeration>>
  }
  class C37["CollectionDeclarationIdentity"]
  class C37 {
    <<struct>>
  }
  class C38["detail::TypeArena"]
  class C38 {
    <<retained>>
  }
  class C39["detail::DeclarationMetadata"]
  class C39 {
    <<retained>>
  }

```

### Exact contract declarations (design only)

```cpp
using detail::TypeArena; using detail::DeclarationMetadata;
enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Sparse arena-bound declaration sidecar; no duplicate shape or annotation authority.
struct CollectionDeclarationIdentity {
    detail::NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};
Status validate_collection_identities(const TypeArena&, const std::vector<CollectionDeclarationIdentity>&, OperationBudget&) noexcept;
```

## VIEW

Existing read-only type handles; sample indices belong to DAT. Direct dependencies: MDL. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeRef.hpp; TypeView.hpp; TypeEquality.hpp
- 잔여 구현 계약: Read-only projection; separate DAT slot/layout ownership
- 검토 차단: G2
- [계약 헤더](../../../../r2/contracts/VIEW.hpp), blob `475bd0bf9d19d18a4375571e76a644d5fa75369b` (manifest body match).

```mermaid
classDiagram
  class C40["detail::TypeRef"]
  class C40 {
    <<retained>>
  }
  class C41["detail::TypeView"]
  class C41 {
    <<retained>>
  }
  class C42["detail::MemberView"]
  class C42 {
    <<retained>>
  }
  class C43["detail::Kind"]
  class C43 {
    <<retained>>
  }
  class C44["detail::NodeId"]
  class C44 {
    <<retained>>
  }

```

### Exact contract declarations (design only)

```cpp
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
Status collection_identity(const TypeRef&, OperationBudget&, std::optional<CollectionDeclarationIdentity>&) noexcept;
// Bare arena TypeRef remains supported; metadata-bearing TypeRef must share the same arena.
```

## Boundary links

0 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
