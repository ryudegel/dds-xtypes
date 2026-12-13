# TypeModel — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## FND_GRAPH

Direct includes: COMMON

```cpp
using detail::TypeGraph; using detail::TypeGraphBuilder;
```

~~~mermaid
classDiagram
namespace FND_GRAPH {

}
~~~

## MDL

Direct includes: FND_GRAPH, COMMON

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

~~~mermaid
classDiagram
namespace MDL {
 class MDL_CollectionIdentityRequirement
 class MDL_CollectionIdentityEntry
}
~~~

## VIEW

Direct includes: MDL

```cpp
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
Status collection_identity(const TypeRef&, OperationBudget&, std::optional<CollectionIdentityEntry>&) noexcept;
// Bare arena TypeRef remains supported; metadata-bearing TypeRef must share the same arena.
```

~~~mermaid
classDiagram
namespace VIEW {

}
~~~

