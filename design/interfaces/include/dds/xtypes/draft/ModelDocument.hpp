#pragma once
#include "Model.hpp"

namespace dds::xtypes::draft {
// Source document retains one validated declaration snapshot. No public raw arena access.
class ModelDocument final {
public:
    ModelDocument() noexcept = default;
    explicit operator bool() const noexcept;
    const std::vector<TypeRef>& roots() const noexcept { return roots_; }
private:
    friend class internal::ModelAccess;
    std::shared_ptr<const detail::ScopedDeclarationModel> declarations_;
    std::vector<TypeRef> roots_;
};
} // namespace dds::xtypes::draft
