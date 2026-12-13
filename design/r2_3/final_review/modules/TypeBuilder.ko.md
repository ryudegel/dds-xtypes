# TypeBuilder — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## BLD_CORE

Direct includes: VIEW, MDL

```cpp
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
// Explicit owner-bound roots; preserve input order (duplicates share identity). Empty roots invalid.
// Validate all roots, build one reachable union, freeze and copy metadata once; publish vector only on success.
Status publish_draft(detail::TypeGraphDraft&, const std::vector<detail::TypeGraphDraft::Id>& roots, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const detail::TypeGraphDraft::Id&, const std::optional<std::string>& declared_name, CollectionIdentityRequirement, OperationBudget&) noexcept;
```

~~~mermaid
classDiagram
namespace BLD_CORE {

}
~~~

## BLD_SCOPE

Direct includes: BLD_CORE

```cpp
using detail::ScopeRegistry;
```

~~~mermaid
classDiagram
namespace BLD_SCOPE {

}
~~~

