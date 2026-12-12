#pragma once
// R2 DESIGN ONLY: Annex B decoded records; extract existing DTO declarations from importer
#include "COMMON.hpp"
#include <dds/xtypes/detail/MinimalTypeObject.hpp>
namespace dds::xtypes::design_r2 {
// Current preview DTO include still transitively reaches model: migration gate, not isolation proof.
using type_object_preview::TypeIdentifier; using type_object_preview::MinimalTypeObject; using type_object_preview::CompleteTypeObject;
using TypeObject = std::variant<MinimalTypeObject,CompleteTypeObject>;
struct ObjectRecord { TypeIdentifier id; TypeObject object; Bytes canonical; };
struct ObjectGraph { std::vector<ObjectRecord> records; std::vector<TypeIdentifier> roots; };
struct TypeIdentifierWithSize { TypeIdentifier id; std::uint32_t serialized_size; };
struct TypeIdentifierWithDependencies { TypeIdentifierWithSize root; std::int32_t dependent_count; std::vector<TypeIdentifierWithSize> dependencies; };
struct TypeInformation { TypeIdentifierWithDependencies minimal, complete; };
struct ParsedTypeObjectSet { ObjectGraph graph; std::vector<std::vector<std::uint32_t>> scc_groups; };
enum class EquivalenceSelection { Minimal, Complete, Both };
struct IdentityName { std::uint32_t record; std::string canonical_name; };
struct IdentityPlan { std::vector<std::vector<std::uint32_t>> groups; std::vector<IdentityName> source_names; EquivalenceSelection selection; };
}
