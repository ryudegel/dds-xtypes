#pragma once
// R2 DESIGN ONLY: DDS product wiring; optional built-in types registration
#include "SUP_STATIC.hpp"
#include "SUP_DYNAMIC.hpp"
#include "MATCH.hpp"
#include "REGISTRY.hpp"
#include "TOBJ_IMPORT.hpp"
#include "SUP_CONVERT.hpp"
namespace dds::xtypes::design_r2 {
// Compose owns the optional TypeObject/registration dependencies, not native codecs.
// A prepared value is not registration authority; registry revalidates native-root correspondence.
struct TypeAdvertisement {
    TypeRef native;
    TypeIdentifier complete_root, minimal_root;
    VerifiedTypeEvidence complete, minimal;
    VerifiedOrdinaryMapping ordinary_mapping;
    TypeInformation information;
};
Status prepare_type_advertisement(const TypeRef&, const IdentityPolicy&, std::size_t max_advertised_dependencies, OperationBudget&, TypeAdvertisement&) noexcept;
// Static codec correspondence is supplied by a reviewed local product adapter,
// not inferred from a hash, name, sizeof(T), or untrusted metadata.
// This is metadata preparation only; actual static registration ABI remains S05.
struct StaticTypeAdvertisement {
    VerifiedOrdinaryMapping mapping;
    TypeInformation information;
};
Status prepare_static_advertisement(const VerifiedOrdinaryMapping&, std::size_t max_advertised_dependencies, OperationBudget&, StaticTypeAdvertisement&) noexcept;
// Standard get_type() projection for a static type is explicit/lazy, never a codec prerequisite.
// Adapter must first validate correspondence with its local typed metadata.
Status project_static_type(const VerifiedOrdinaryMapping&, OperationBudget&, TypeRef&) noexcept;
enum class BuiltinTypeKind { String, KeyedString, Bytes, KeyedBytes };
struct BuiltinTypeDefinition { BuiltinTypeKind kind; std::string physical_name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct BuiltinTypeSet { std::array<BuiltinTypeDefinition,4> types; };
Status register_builtin_types(TypeRegistry&, const BuiltinTypeSet&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
// DDS participant enable is the owning lifecycle boundary; no partial publication.
}
