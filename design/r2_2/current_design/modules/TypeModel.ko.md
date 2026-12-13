# TypeModel — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/TypeModel.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## FND_GRAPH — Existing graph and SCC algorithms; no parser or storage

Direct dependencies: COMMON; [header](../../../r2/contracts/FND_GRAPH.hpp) blob efdd1e31c3ed89da62faddf0d6f93afd0d40697d

```cpp
using detail::TypeGraph; using detail::TypeGraphBuilder;
```

## MDL — Existing immutable arena and declaration metadata

Direct dependencies: FND_GRAPH,COMMON; [header](../../../r2/contracts/MDL.hpp) blob 556ed34a6e8f1ddaab8e184ac36d5f537a5bca4a

```cpp
using detail::TypeArena; using detail::DeclarationMetadata;
enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Transient entry for validation/view only. Existing detail::CollectionDeclarationIdentity remains the immutable arena-bound sidecar authority; do not replace or duplicate it.
struct CollectionIdentityEntry {
    detail::NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};
Status validate_collection_identities(const TypeArena&, const std::vector<CollectionIdentityEntry>&, OperationBudget&) noexcept;
```

## VIEW — Existing read-only type handles; sample indices belong to DAT

Direct dependencies: MDL; [header](../../../r2/contracts/VIEW.hpp) blob be87791090cf31a32c181408f96b8284bf289a28

```cpp
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
Status collection_identity(const TypeRef&, OperationBudget&, std::optional<CollectionIdentityEntry>&) noexcept;
// Bare arena TypeRef remains supported; metadata-bearing TypeRef must share the same arena.
```
