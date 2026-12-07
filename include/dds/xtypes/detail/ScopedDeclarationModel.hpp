#pragma once
#include "ScopeArena.hpp"
#include "DeclarationMetadata.hpp"

namespace dds::xtypes::detail {
// Final composition only. Scope and annotation layers have no reverse
// dependency on this facade. Both snapshots retain the same immutable arena.
class ScopedDeclarationModel final {
public:
    using Ref = std::shared_ptr<const ScopedDeclarationModel>;
    ScopedDeclarationModel(ScopedTypeModel::Ref types, DeclarationMetadata::Ref metadata)
        : types_(std::move(types)), metadata_(std::move(metadata)) {
        if (!types_ || !metadata_ || types_->arena_ref().get() != metadata_->arena().get())
            throw std::invalid_argument("scoped declaration snapshot mismatch");
    }
    const ScopedTypeModel& types() const noexcept { return *types_; }
    const DeclarationMetadata& metadata() const noexcept { return *metadata_; }
    // Source handles are checked for ownership and snapshot bounds before
    // constructing local declaration sites. These are not wire MemberIds.
    AnnotationSite annotation_site(const SourceTypeRef& type, AnnotationSiteKind kind,
                                   std::size_t index = 0) const {
        const AnnotationSite site{types_->local_id(type), kind, index};
        validate_annotation_site(types_->arena(), site);
        return site;
    }
    MemberDefaultSite member_site(const SourceTypeRef& type, std::size_t index) const {
        const MemberDefaultSite site{types_->local_id(type), index};
        (void)member_default_target(types_->arena(), site);
        return site;
    }
private:
    const ScopedTypeModel::Ref types_;
    const DeclarationMetadata::Ref metadata_;
};
} // namespace dds::xtypes::detail
