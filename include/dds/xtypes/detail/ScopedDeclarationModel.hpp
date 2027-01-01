// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopedTypeUsage.hpp"
#include "DeclarationMetadata.hpp"
#include "ScopedModuleAnnotations.hpp"
#include "TypeRef.hpp"

namespace dds::xtypes::detail {
// Final composition only. Scope and annotation layers have no reverse
// dependency on this facade. Both snapshots retain the same immutable arena.
class ScopedDeclarationModel final {
public:
    using Ref = std::shared_ptr<const ScopedDeclarationModel>;
    ScopedDeclarationModel(ScopedTypeModel::Ref types, DeclarationMetadata::Ref metadata,
                           std::size_t usage_steps = 1000000,
                           ScopedAnnotationDeclarations::Ref annotations = {},
                           std::size_t annotation_steps = 1000000,
                           ScopedModuleAnnotations::Ref modules = {})
        : types_(std::move(types)), metadata_(std::move(metadata)), annotations_(std::move(annotations)),
          modules_(std::move(modules)) {
        if (!types_ || !metadata_ || types_->arena_ref().get() != metadata_->arena().get())
            throw std::invalid_argument("scoped declaration snapshot mismatch");
        validate_scoped_type_usage(*types_, metadata_->parts().usage, usage_steps);
        if (annotations_) {
            if (annotations_->types().get() != types_.get())
                throw std::invalid_argument("scoped annotation model mismatch");
            annotations_->validate_applications(metadata_->parts().custom, annotation_steps);
        } else {
            if (types_->scopes().annotation_count())
                throw std::invalid_argument("missing scoped annotation declarations");
            // An omitted catalog is equivalent to an empty one, not a bypass
            // of canonical source binding. Reject the first unbound use.
            if (metadata_->parts().custom)
                metadata_->parts().custom->visit_applications([](AnnotationSite, const AppliedAnnotation&) {
                    throw std::invalid_argument("unbound source annotation application");
                });
        }
        if (modules_ && modules_->catalog().get()!=annotations_.get())
            throw std::invalid_argument("module annotation catalog mismatch");
    }
    // Prefer this factory for source-built types. Preserve supplied sidecars;
    // never repair inconsistent caller data by silently replacing it.
    static Ref create(ScopedTypeModel::Ref types, DeclarationMetadataParts parts = {},
                      TypeUsageLimits limits = {}, std::size_t usage_steps = 1000000,
                      std::size_t consistency_steps = 1000000,
                      ScopedAnnotationDeclarations::Ref annotations = {},
                      std::size_t annotation_steps = 1000000,
                      ScopedModuleAnnotations::Ref modules = {}) {
        if (!types) throw std::invalid_argument("null scoped types");
        if (!parts.usage) parts.usage = build_scoped_type_usage(*types, limits, usage_steps);
        auto metadata = std::make_shared<const DeclarationMetadata>(types->arena_ref(), std::move(parts), consistency_steps);
        return std::make_shared<const ScopedDeclarationModel>(std::move(types), std::move(metadata), usage_steps,
            std::move(annotations), annotation_steps, std::move(modules));
    }
    const ScopedTypeModel& types() const noexcept { return *types_; }
    const DeclarationMetadata& metadata() const noexcept { return *metadata_; }
    // Return owning handles by value: callers can outlive this facade.
    DeclarationMetadata::Ref metadata_ref() const noexcept { return metadata_; }
    TypeRef type_ref(const SourceTypeRef& type) const {
        return TypeRef(types_->arena_ref(), types_->local_id(type), metadata_);
    }
    TypeRef type_ref(const SourceAnnotationRef& annotation) const {
        const auto node=types_->annotation_node(annotation);
        if (!node || !annotations_) throw std::logic_error("source annotation type unavailable");
        const auto& declaration=annotations_->at(annotation);
        if (declaration->annotation_node()!=node) throw std::logic_error("source annotation catalog mismatch");
        return TypeRef(types_->arena_ref(),*node,metadata_);
    }
    const ScopedAnnotationDeclarations::Ref& annotations() const noexcept { return annotations_; }
    const ScopedModuleAnnotations::Ref& module_annotations() const noexcept { return modules_; }
    // Source handles are checked for ownership and snapshot bounds before
    // constructing local declaration sites. These are not wire MemberIds.
    AnnotationSite annotation_site(const SourceTypeRef& type, AnnotationSiteKind kind,
                                   std::size_t index = 0) const {
        const AnnotationSite site{types_->local_id(type), kind, index};
        validate_annotation_site(types_->arena(), site);
        return site;
    }
    AnnotationSite annotation_site(const SourceAnnotationRef& annotation, AnnotationSiteKind kind,
                                   std::size_t index = 0) const {
        const auto ref=type_ref(annotation);
        const AnnotationSite site{ref.node(),kind,index};
        validate_annotation_site(*ref.arena(),site);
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
    const ScopedAnnotationDeclarations::Ref annotations_;
    const ScopedModuleAnnotations::Ref modules_;
};
} // namespace dds::xtypes::detail
