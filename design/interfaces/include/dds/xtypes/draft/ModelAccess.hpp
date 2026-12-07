#pragma once
#include "Model.hpp"
#include "ModelDocument.hpp"

namespace dds::xtypes::draft::internal {
// Internal bridge only: verify exact snapshot/arena provenance before publication.
class ModelAccess final {
public:
    static Status bind(std::shared_ptr<const detail::TypeArena>,
        std::shared_ptr<const detail::DeclarationMetadata>, std::uint32_t node, TypeRef& out);
    static Status resolve_alias(const TypeRef&, TypeRef& out, Limits={});
    static Status bind_document(std::shared_ptr<const detail::ScopedDeclarationModel>,
        const std::vector<TypeRef>& roots, ModelDocument& out, Limits={});
};
} // namespace dds::xtypes::draft::internal
