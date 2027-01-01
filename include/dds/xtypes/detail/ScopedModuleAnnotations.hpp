// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopedAnnotationDeclarations.hpp"

namespace dds::xtypes::detail {
// Source-only metadata. Modules have no data NodeId and must not be inserted
// into the type arena merely to carry annotations.
class ModuleAnnotationSite final {
public:
    // The numeric scope id is local to the explicitly supplied snapshot.
    // Once constructed, the site cannot be substituted into another snapshot.
    static ModuleAnnotationSite create(ScopedTypeModel::Ref types,ScopeSymbolId id) {
        if (!types || !id || types->scopes().at(id).kind!=ScopeSymbolKind::Module)
            throw std::invalid_argument("annotation site is not a declared module");
        return ModuleAnnotationSite(std::move(types),id);
    }
    ScopeSymbolId local_id(const ScopedTypeModel::Ref& types) const {
        if (types_.get()!=types.get()) throw std::invalid_argument("foreign module annotation site");
        return id_;
    }
private:
    ModuleAnnotationSite(ScopedTypeModel::Ref types,ScopeSymbolId id):types_(std::move(types)),id_(id) {}
    ScopedTypeModel::Ref types_;
    ScopeSymbolId id_;
};
class ScopedModuleAnnotations final {
public:
    using Ref=std::shared_ptr<const ScopedModuleAnnotations>;
    using Storage=AnnotationApplicationStorage<ScopeSymbolId>;
    const ScopedAnnotationDeclarations::Ref& catalog() const noexcept { return catalog_; }
    const Storage::List& at(const ModuleAnnotationSite& site) const {
        const auto id=site.local_id(catalog_->types());
        const auto it=entries_.find(id);
        static const Storage::List empty;
        return it==entries_.end()?empty:it->second;
    }
private:
    friend class ScopedModuleAnnotationBuilder;
    ScopedModuleAnnotations(ScopedAnnotationDeclarations::Ref catalog,Storage::Entries entries)
        :catalog_(std::move(catalog)),entries_(std::move(entries)) {}
    const ScopedAnnotationDeclarations::Ref catalog_;
    const Storage::Entries entries_;
};
class ScopedModuleAnnotationBuilder final {
public:
    explicit ScopedModuleAnnotationBuilder(ScopedAnnotationDeclarations::Ref catalog,AttachmentLimits limits={})
        :catalog_(std::move(catalog)),storage_(limits) {
        if (!catalog_) throw std::invalid_argument("null module annotation catalog");
    }
    ScopedModuleAnnotationBuilder(const ScopedModuleAnnotationBuilder&)=delete;
    ScopedModuleAnnotationBuilder& operator=(const ScopedModuleAnnotationBuilder&)=delete;
    // The frontend resolves annotation references in lexical source order.
    // Every applied declaration comes from the bound canonical catalog.
    void add_custom(const ModuleAnnotationSite& site,const SourceAnnotationRef& ref,
        const std::vector<AnnotationArgument>& args={},AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add(site,ref,[&](const AnnotationDeclaration& d){return d.apply(args,policy);});
    }
    void add_custom_named(const ModuleAnnotationSite& site,const SourceAnnotationRef& ref,
        const std::vector<NamedAnnotationArgument>& args,AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add(site,ref,[&](const AnnotationDeclaration& d){return d.apply_named(args,policy);});
    }
    void add_custom_bare(const ModuleAnnotationSite& site,const SourceAnnotationRef& ref,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add(site,ref,[&](const AnnotationDeclaration& d){return d.apply_bare(policy);});
    }
    void add_custom_positional(const ModuleAnnotationSite& site,const SourceAnnotationRef& ref,
        const AnnotationValue& value,AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add(site,ref,[&](const AnnotationDeclaration& d){return d.apply_positional(value,policy);});
    }
    ScopedModuleAnnotations::Ref freeze() const {
        return ScopedModuleAnnotations::Ref(new ScopedModuleAnnotations(catalog_,storage_.snapshot()));
    }
private:
    template<class Apply>
    void add(const ModuleAnnotationSite& site,const SourceAnnotationRef& ref,Apply apply) {
        const auto id=site.local_id(catalog_->types());
        storage_.add(id,catalog_->at(ref),std::move(apply));
    }
    const ScopedAnnotationDeclarations::Ref catalog_;
    ScopedModuleAnnotations::Storage storage_;
};
} // namespace dds::xtypes::detail
