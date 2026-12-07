#pragma once
#include "ScopedTypeUsage.hpp"
#include "DeclarationMetadata.hpp"

namespace dds::xtypes::detail {
// Final composition only. Scope and annotation layers have no reverse
// dependency on this facade. Both snapshots retain the same immutable arena.
class ScopedDeclarationModel final {
public:
    using Ref = std::shared_ptr<const ScopedDeclarationModel>;
    ScopedDeclarationModel(ScopedTypeModel::Ref types, DeclarationMetadata::Ref metadata,
                           std::size_t usage_steps = 1000000)
        : types_(std::move(types)), metadata_(std::move(metadata)) {
        if (!types_ || !metadata_ || types_->arena_ref().get() != metadata_->arena().get())
            throw std::invalid_argument("scoped declaration snapshot mismatch");
        validate_scoped_type_usage(*types_, metadata_->parts().usage, usage_steps);
    }
    // Prefer this factory for source-built types. Preserve supplied sidecars;
    // never repair inconsistent caller data by silently replacing it.
    static Ref create(ScopedTypeModel::Ref types, DeclarationMetadataParts parts = {},
                      TypeUsageLimits limits = {}, std::size_t usage_steps = 1000000,
                      std::size_t consistency_steps = 1000000) {
        if (!types) throw std::invalid_argument("null scoped types");
        if (!parts.usage) parts.usage = build_scoped_type_usage(*types, limits, usage_steps);
        auto metadata = std::make_shared<const DeclarationMetadata>(types->arena_ref(), std::move(parts), consistency_steps);
        return std::make_shared<const ScopedDeclarationModel>(std::move(types), std::move(metadata), usage_steps);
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
