# TypeBuilder — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeBuilder.tsv](../source/TypeBuilder.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeBuilder.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## BLD_CORE

Existing transactional type construction and publication. Direct dependencies: VIEW, MDL. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeGraphDraft.hpp; TypeBuilderCore.hpp; TypeArena.hpp
- 잔여 구현 계약: Extract builder without behavior rewrite; owner validation
- 검토 차단: G2
- [계약 헤더](../../../../r2/contracts/BLD_CORE.hpp), blob `e0b50526b4dea8c41fd007f636e8338875553c56` (manifest body match).

```mermaid
classDiagram
  class C45["detail::TypeArenaBuilder"]
  class C45 {
    <<retained>>
  }
  class C46["detail::TypeGraphDraft"]
  class C46 {
    <<retained>>
  }
  class C47["detail::TypeBuilderCore"]
  class C47 {
    <<retained>>
  }

```

### Exact contract declarations (design only)

```cpp
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
Status publish_draft(detail::TypeGraphDraft&, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const CollectionDeclarationIdentity&, OperationBudget&) noexcept;
```

## BLD_SCOPE

Existing namespace, declarations, source-site metadata. Direct dependencies: BLD_CORE. Design disposition: `REUSE`.

- 기존 재사용 근거: ScopeRegistry.hpp; ScopeSession.hpp; ScopeArena.hpp
- 잔여 구현 계약: Scope/source declaration retain; bounded provider integration
- 검토 차단: G2
- [계약 헤더](../../../../r2/contracts/BLD_SCOPE.hpp), blob `6e325d781d91743ac6074fd6b4ce0e89051e70c8` (manifest body match).

```mermaid
classDiagram
  class C48["detail::ScopeRegistry"]
  class C48 {
    <<retained>>
  }

```

### Exact contract declarations (design only)

```cpp
using detail::ScopeRegistry;
```

## Boundary links

0 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
