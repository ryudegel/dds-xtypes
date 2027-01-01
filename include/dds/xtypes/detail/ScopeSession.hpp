// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopeRegistry.hpp"

namespace dds::xtypes::detail {
// Source-order facade: the parser cannot declare into or finish an inactive scope.
// NodeIds are provisional until a separate arena-binding validation succeeds.
class ScopeSession final {
public:
    using Snapshot = std::shared_ptr<const ScopeRegistry>;
    ScopeSession(ScopeLimits limits, std::size_t max_depth, ScopeDefaults root = {})
        : registry_(limits, root), max_depth_(max_depth), active_{0} {}
    ScopeSession(const ScopeSession&) = delete;
    ScopeSession& operator=(const ScopeSession&) = delete;
    ScopeSymbolId current() const noexcept { return active_.back(); }
    std::size_t depth() const noexcept { return active_.size() - 1; }
    std::size_t symbol_count() const noexcept { return registry_.size(); }
    const ScopeSymbol& at(ScopeSymbolId id) const { return registry_.at(id); }
    std::optional<ScopeSymbolId> symbol_for(NodeId id) const { return registry_.symbol_for(id); }
    std::string qualified_name(ScopeSymbolId id) const { return registry_.qualified_name(id); }
    ScopeDefaults current_defaults() const { return registry_.enclosing_defaults(current()); }
    ScopeSymbolId enter_module(std::string_view name, const ModuleDefaultSettings& settings = {}) {
        return enter(name, ScopeSymbolKind::Module, {}, settings);
    }
    ScopeSymbolId begin_aggregate(std::string_view name, ScopeSymbolKind kind, NodeId node) {
        require_aggregate(kind);
        return enter(name, kind, node);
    }
    ScopeSymbolId forward(std::string_view name, ScopeSymbolKind kind, NodeId node) {
        require_aggregate(kind);
        return registry_.declare(current(), name, kind, node, true);
    }
    ScopeSymbolId declare(std::string_view name, ScopeSymbolKind kind, std::optional<NodeId> node = {}) {
        if (kind != ScopeSymbolKind::Type && kind != ScopeSymbolKind::Other && kind != ScopeSymbolKind::Constant &&
            kind != ScopeSymbolKind::Alias && kind != ScopeSymbolKind::Bitmask && kind != ScopeSymbolKind::Bitset)
            throw std::invalid_argument("use scope entry or forward API");
        return registry_.declare(current(), name, kind, node);
    }
    template<class Finalize>
    ScopeSymbolId declare_enumeration(std::string_view name, NodeId node,
                                      const std::vector<std::string_view>& literals, Finalize finalize) {
        return registry_.declare_enumeration(current(), name, node, literals, std::move(finalize));
    }
    ScopeSymbolId declare_member(std::string_view token) { return registry_.declare_member(current(), token); }
    template<class Finalize>
    void declare_members(const std::vector<std::string_view>& tokens, Finalize finalize) {
        registry_.declare_members(current(), tokens, std::move(finalize));
    }
    void leave(ScopeSymbolId expected) {
        if (!depth() || current() != expected) throw std::logic_error("scope close order");
        if (registry_.at(expected).kind != ScopeSymbolKind::Module) registry_.finish(expected);
        active_.pop_back();
    }
    ScopeSymbolId declare_annotation(std::string_view token) {
        return registry_.declare_annotation(current(), token);
    }
    AnnotationDefinitionSite declare_annotation_definition(std::string_view token) {
        return registry_.declare_annotation_definition(current(), token);
    }
    ScopeSymbolId lookup_annotation(std::string_view name,
        AnnotationNameCase spelling = AnnotationNameCase::Insensitive) const {
        return registry_.lookup_annotation(current(), name, spelling);
    }
    ScopeSymbolId lookup_annotation(std::string_view name,AnnotationNameCase spelling,std::size_t& remaining) const {
        return registry_.lookup_annotation(current(),name,spelling,remaining);
    }
    ScopeSymbolId resolve(std::string_view name) { return registry_.resolve(current(), name); }
    ScopeSymbolId resolve(std::string_view name,std::size_t& remaining) {return registry_.resolve(current(),name,remaining);}
    ScopeSymbolId lookup(std::string_view name) const { return registry_.lookup(current(), name); }
    ScopeSymbolId lookup(std::string_view name,std::size_t& remaining) const {return registry_.lookup(current(),name,remaining);}
    std::optional<ScopeSymbolId> find_local_declaration(std::string_view name) const {
        return registry_.find_local_declaration(current(),name);
    }
    // Point-in-time source snapshot, not an arena-validated semantic model.
    // Immutable copies remain valid after subsequent declarations or session destruction.
    Snapshot snapshot() const {
        if (depth()) throw std::logic_error("active scope at publication");
        registry_.validate_complete();
        return std::make_shared<const ScopeRegistry>(registry_);
    }
private:
    static void require_aggregate(ScopeSymbolKind kind) {
        if (kind != ScopeSymbolKind::Structure && kind != ScopeSymbolKind::Union)
            throw std::invalid_argument("not an aggregate kind");
    }
    ScopeSymbolId enter(std::string_view name, ScopeSymbolKind kind, std::optional<NodeId> node,
                        const ModuleDefaultSettings& settings = {}) {
        if (depth() >= max_depth_) throw std::length_error("active scope depth budget");
        const auto parent = current();
        // Allocate the stack slot first, so a successful declaration cannot be
        // orphaned by a subsequent stack allocation failure.
        active_.push_back(0);
        try {
            active_.back() = kind == ScopeSymbolKind::Module ? registry_.declare_module(parent, name, settings)
                                                            : registry_.declare(parent, name, kind, node);
        }
        catch (...) { active_.pop_back(); throw; }
        return current();
    }
    ScopeRegistry registry_;
    const std::size_t max_depth_;
    std::vector<ScopeSymbolId> active_;
};
} // namespace dds::xtypes::detail
