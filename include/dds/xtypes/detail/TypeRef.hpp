// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DeclarationMetadata.hpp"
#include "TypeArena.hpp"
#include "TypeMetadata.hpp"
#include <string_view>

namespace dds::xtypes::detail {
// Internal binding, not the final DDS language-mapping API. Every handle owns
// the same immutable arena and optional, provenance-checked metadata.
class TypeRef final {
public:
    TypeRef() noexcept = default;
    TypeRef(TypeArena::Ref arena, NodeId id, DeclarationMetadata::Ref metadata = {})
        : arena_(std::move(arena)), metadata_(std::move(metadata)), id_(id) {
        if (!arena_ || (metadata_ && metadata_->arena() != arena_))
            throw std::invalid_argument("type reference provenance");
        (void)arena_->at(id_);
    }
    explicit operator bool() const noexcept { return bool(arena_); }
    NodeId node() const { require(); return id_; }
    TypeArena::Ref arena() const { require(); return arena_; }
    DeclarationMetadata::Ref metadata() const { require(); return metadata_; }
    const TypeSpec& spec() const & { require(); return arena_->at(id_); }
    const TypeSpec& spec() const && = delete;
    // Borrow another declaration in this immutable arena while this handle lives.
    // Avoid a temporary owning shared_ptr on hot layout traversal paths.
    const TypeSpec& spec_at(NodeId id) const & { require(); return arena_->at(id); }
    const TypeSpec& spec_at(NodeId) const && = delete;
    std::optional<std::string_view> collection_identity_record() const & {
        require();
        return metadata_ && metadata_->parts().collections?metadata_->parts().collections->record(id_):std::nullopt;
    }
    std::optional<std::string_view> collection_identity_record() const && = delete;
    std::string_view collection_name() const & {
        return collection_identity_record().value_or(std::string_view{});
    }
    std::string_view collection_name() const && = delete;
    TypeRef related(NodeId id) const { require(); return TypeRef(arena_,id,metadata_); }
    TypeRef resolve_alias(std::size_t steps=1000000) const {
        require(); return related(arena_->resolve_alias(id_,steps));
    }
    // Snapshot provenance without requiring the same declaration/node.
    bool same_model(const TypeRef& other) const noexcept {
        return arena_ && arena_==other.arena_ && metadata_==other.metadata_;
    }
    bool same_node(const TypeRef& other) const noexcept {
        return arena_ && arena_ == other.arena_ && id_ == other.id_;
    }
    bool same_snapshot(const TypeRef& other) const noexcept {
        return same_node(other) && metadata_ == other.metadata_;
    }
    const AnnotationAttachments::List& custom_annotations(AnnotationSite site) const & {
        require();
        validate_annotation_site(*arena_,site);
        static const AnnotationAttachments::List empty;
        return metadata_ && metadata_->parts().custom ? metadata_->parts().custom->at(site) : empty;
    }
    const AnnotationAttachments::List& custom_annotations(AnnotationSite) const && = delete;
    const BuiltinOccurrences& builtin_occurrences(AnnotationSite site) const & {
        require();validate_annotation_site(*arena_,site);
        return metadata_ && metadata_->parts().builtin?metadata_->parts().builtin->occurrences_at(site):empty_builtin_occurrences();
    }
    const BuiltinOccurrences& builtin_occurrences(AnnotationSite) const && = delete;
private:
    void require() const { if (!arena_) throw std::logic_error("empty type reference"); }
    TypeArena::Ref arena_;
    DeclarationMetadata::Ref metadata_;
    NodeId id_=0;
};

// Owned, transient view of retained native collection identity only.
// No record is not evidence that a collection is eligible for a plain ID.
inline Status collection_identity(const TypeRef& type,OperationBudget& budget,
        std::optional<CollectionIdentityEntry>& out) noexcept {
    if (!type) return Status::InvalidArgument;
    try {
        const auto metadata=type.metadata();
        const auto* sidecar=metadata?metadata->parts().collections.get():nullptr;
        auto status=budget.charge(1+binary_lookup_steps(sidecar?sidecar->size():0),1,0);
        if (status!=Status::Ok) return status;
        const auto record=type.collection_identity_record();
        std::optional<CollectionIdentityEntry> candidate;
        if (record) {
            status=budget.charge(record->size(),0,record->size());
            if (status!=Status::Ok) return status;
            candidate.emplace(CollectionIdentityEntry{type.node(),std::nullopt,
                CollectionIdentityRequirement::RequireTypeObject});
            if (!record->empty()) candidate->declared_name.emplace(*record);
        }
        out.swap(candidate);
        return Status::Ok;
    } catch (const std::bad_alloc&) { return Status::NoMemory; }
      catch (const std::length_error&) { return Status::LimitExceeded; }
      catch (...) { return Status::Error; }
}

// Recover a canonical annotation root in the same owning snapshot, if known.
// Source-only declarations have no node yet and remain explicitly unavailable.
inline TypeRef annotation_type_ref(const AnnotationDeclaration& declaration,const TypeRef& owner={}) {
    const auto node=declaration.annotation_node();if (!node) return {};
    return owner && owner.arena()==declaration.arena()?owner.related(*node):TypeRef(declaration.arena(),*node);
}
// Exact declaration kind; no alias collapsing or graph duplication.
inline Kind binding_kind(const TypeSpec& spec) {
    return std::visit([](const auto& value)->Kind {
        using T=std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T,PrimitiveSpec> || std::is_same_v<T,StringSpec>)
            return value.kind;
        else if constexpr (std::is_same_v<T,SequenceSpec>) return Kind::Sequence;
        else if constexpr (std::is_same_v<T,ArraySpec>) return Kind::Array;
        else if constexpr (std::is_same_v<T,MapSpec>) return Kind::Map;
        else if constexpr (std::is_same_v<T,AliasSpec>) return Kind::Alias;
        else if constexpr (std::is_same_v<T,EnumSpec>) return Kind::Enum;
        else if constexpr (std::is_same_v<T,BitmaskSpec>) return Kind::Bitmask;
        else if constexpr (std::is_same_v<T,StructSpec>) return Kind::Structure;
        else if constexpr (std::is_same_v<T,UnionSpec>) return Kind::Union;
        else if constexpr (std::is_same_v<T,AnnotationSpec>) return Kind::Annotation;
        else { static_assert(std::is_same_v<T,BitsetSpec>); return Kind::Bitset; }
    },spec);
}
inline std::string_view binding_name(const TypeSpec& spec) {
    return std::visit([](const auto& value)->std::string_view {
        using T=std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T,PrimitiveSpec> || std::is_same_v<T,StringSpec> ||
            std::is_same_v<T,SequenceSpec> || std::is_same_v<T,ArraySpec> || std::is_same_v<T,MapSpec>) return {};
        else return value.name;
    },spec);
}
} // namespace dds::xtypes::detail
