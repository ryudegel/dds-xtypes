// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MetadataContracts.hpp"
#include "AnnotationAttachments.hpp"
#include "NumericRanges.hpp"
#include "TypeUsage.hpp"
#include "BuiltinSiteDetails.hpp"
#include "CollectionDeclarationIdentity.hpp"

namespace dds::xtypes::detail {
struct DeclarationMetadataParts {
    AnnotationAttachments::Ref custom;
    MemberDefaults::Ref defaults;
    NumericRanges::Ref ranges;
    TypeUsage::Ref usage;
    BuiltinSiteDetails::Ref builtin = {};
    CollectionDeclarationIdentity::Ref collections = {};
};

// Immutable composition root over one frozen semantic arena. Sparse sidecars
// remain the sole owners of their data. No per-member changes to TypeArena.
// Built-in text and enum source settings use the same arena-bound contract.
class DeclarationMetadata final {
public:
    using Ref = std::shared_ptr<const DeclarationMetadata>;
    explicit DeclarationMetadata(TypeArena::Ref arena, DeclarationMetadataParts parts = {},
                                 std::size_t consistency_steps = 1000000)
        : arena_(std::move(arena)), parts_(std::move(parts)) {
        validate_consistency(consistency_steps);
    }
    // Explicit opt-in: the caller owns the remaining logical work counter.
    // The legacy constructor retains its by-value budget semantics.
    struct CumulativeBudgetTag {};
    DeclarationMetadata(TypeArena::Ref arena,DeclarationMetadataParts parts,
                        std::size_t& consistency_steps,CumulativeBudgetTag)
        : arena_(std::move(arena)),parts_(std::move(parts)) {
        validate_consistency(consistency_steps);
    }
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    const DeclarationMetadataParts& parts() const noexcept { return parts_; }
private:
    void validate_consistency(std::size_t& consistency_steps) const {
        require_metadata_arena(arena_, parts_.custom, parts_.defaults, parts_.ranges, parts_.usage, parts_.builtin, parts_.collections);
        if (parts_.custom && parts_.builtin) {
            parts_.builtin->visit_occurrence_sites([&](AnnotationSite site,const BuiltinOccurrences& builtins) {
                debit_validation_steps(consistency_steps,1,"metadata consistency work budget");
                const auto& custom=parts_.custom->at(site);
                validate_annotation_order_disjoint(custom.size(),builtins.size(),
                    [&](std::size_t i){return custom[i].order;},[&](std::size_t i){return builtins[i]->order;},consistency_steps);
            });
        }
        if (parts_.defaults && parts_.ranges) {
            parts_.defaults->visit_alias_explicit([&](NodeId id,const AnnotationValue& value) {
                debit_validation_steps(consistency_steps,1,"metadata consistency work budget");
                parts_.ranges->validate_alias_default(id,value,consistency_steps);
            });
            validate_explicit_default_ranges_with_budget(*parts_.defaults,*parts_.ranges,consistency_steps);
        }
    }
    const TypeArena::Ref arena_;
    const DeclarationMetadataParts parts_;
};
} // namespace dds::xtypes::detail
