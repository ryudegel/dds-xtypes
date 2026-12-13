# TypeBuilder — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/TypeBuilder.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## BLD_CORE — Existing transactional type construction and publication

Direct dependencies: VIEW,MDL; [header](../../../r2/contracts/BLD_CORE.hpp) blob df420797ad7aad17f3c5c74a3408709991766e70

```cpp
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
// Explicit owner-bound roots; preserve input order (duplicates share identity). Empty roots invalid.
// Validate all roots, build one reachable union, freeze and copy metadata once; publish vector only on success.
Status publish_draft(detail::TypeGraphDraft&, const std::vector<detail::TypeGraphDraft::Id>& roots, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const detail::TypeGraphDraft::Id&, const std::optional<std::string>& declared_name, CollectionIdentityRequirement, OperationBudget&) noexcept;
```

## BLD_SCOPE — Existing namespace, declarations, source-site metadata

Direct dependencies: BLD_CORE; [header](../../../r2/contracts/BLD_SCOPE.hpp) blob 6e325d781d91743ac6074fd6b4ce0e89051e70c8

```cpp
using detail::ScopeRegistry;
```
