// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopeSession.hpp"
#include "TypeArena.hpp"
#include "SourceCompleteness.hpp"
#include "SourceNames.hpp"
#include "TopicPolicy.hpp"
#include <map>
#include <unordered_set>

namespace dds::xtypes::detail {
class ScopeArenaBuilder;
class ScopedTypeModel;
// Source handle is intentionally not a wire identifier or normative type equality.
// A private session token prevents accidental cross-builder index substitution.
class SourceTypeRef final {
    friend class ScopeArenaBuilder;
    friend class ScopedTypeModel;
    SourceTypeRef(std::shared_ptr<const int> owner, NodeId id)
        : owner_(std::move(owner)), id_(id) {}
    std::shared_ptr<const int> owner_;
    NodeId id_;
};
// Annotation identities use the scope symbol space, not the data NodeId space.
// Like SourceTypeRef, the handle carries its originating builder identity.
class SourceAnnotationRef final {
    friend class ScopeArenaBuilder;
    friend class ScopedTypeModel;
    SourceAnnotationRef(std::shared_ptr<const int> owner, ScopeSymbolId id)
        : owner_(std::move(owner)), id_(id) {}
    std::shared_ptr<const int> owner_;
    ScopeSymbolId id_;
};
// Distinct lexical definition occurrence. The ordinal is local to the
// canonical annotation symbol; it is not a data or wire member identity.
class SourceAnnotationDefinitionRef final {
    friend class ScopeArenaBuilder;
    SourceAnnotationDefinitionRef(SourceAnnotationRef annotation, std::size_t ordinal)
        : annotation_(std::move(annotation)), ordinal_(ordinal) {}
    SourceAnnotationRef annotation_;
    std::size_t ordinal_;
public:
    const SourceAnnotationRef& annotation() const noexcept { return annotation_; }
    std::size_t ordinal() const noexcept { return ordinal_; }
};
using SourceAnnotationNodes = std::map<ScopeSymbolId, NodeId>;
using SourceUsageEntries = std::map<NodeId, SourceUsageSettings>;
struct SourceEnumLiteralRef { SourceTypeRef enumeration; std::size_t index; };
struct SourceBitFlagRef { SourceTypeRef bitmask; std::size_t index; };
struct SourceBitfieldRef { SourceTypeRef bitset; std::size_t index; };

// Scope metadata is an index over the single authoritative arena, not another
// semantic type graph. The spelling below is an internal source-name profile;
// TypeObject wire-name projection remains a separate audited operation.
inline std::string source_model_name(std::string absolute) {
    if (absolute.size() <= 2 || absolute.compare(0, 2, "::") != 0)
        throw std::invalid_argument("absolute source name required");
    absolute.erase(0, 2);
    if (!valid_complete_name(absolute)) throw std::invalid_argument("source model name limit");
    return absolute;
}
inline std::optional<std::pair<ScopeSymbolKind, std::string_view>> named_source_type(const TypeSpec& spec) {
    return std::visit([](const auto& s) -> std::optional<std::pair<ScopeSymbolKind, std::string_view>> {
        using T = std::decay_t<decltype(s)>;
        if constexpr (std::is_same_v<T, StructSpec>) return {{ScopeSymbolKind::Structure, s.name}};
        else if constexpr (std::is_same_v<T, UnionSpec>) return {{ScopeSymbolKind::Union, s.name}};
        else if constexpr (std::is_same_v<T, AliasSpec>) return {{ScopeSymbolKind::Alias, s.name}};
        else if constexpr (std::is_same_v<T, EnumSpec>) return {{ScopeSymbolKind::Enumeration, s.name}};
        else if constexpr (std::is_same_v<T, BitmaskSpec>) return {{ScopeSymbolKind::Bitmask, s.name}};
        else if constexpr (std::is_same_v<T, BitsetSpec>) return {{ScopeSymbolKind::Bitset, s.name}};
        else return std::nullopt;
    }, spec);
}

template<class Scope>
inline void validate_source_binding(const Scope& scope, NodeId node, const TypeSpec& spec) {
    if (std::holds_alternative<AnnotationSpec>(spec))
        throw std::invalid_argument("annotation source binding requires declaration adapter");
    const auto symbol = scope.symbol_for(node);
    const auto named = named_source_type(spec);
    if (symbol.has_value() != named.has_value()) throw std::invalid_argument("named type binding required");
    if (!symbol) return;
    const auto& declaration = scope.at(*symbol);
    if (declaration.state == DeclarationState::Forward || declaration.kind != named->first ||
        named->second != source_model_name(scope.qualified_name(*symbol)))
        throw std::invalid_argument("source type name/kind/state mismatch");
}

class ScopedTypeModel final {
public:
    using Ref = std::shared_ptr<const ScopedTypeModel>;
    const TypeArena& arena() const noexcept { return *arena_; }
    // Shared immutable identity for metadata builders; no mutable arena escapes.
    const TypeArena::Ref& arena_ref() const noexcept { return arena_; }
    const ScopeRegistry& scopes() const noexcept { return *scopes_; }
    NodeId local_id(const SourceTypeRef& type) const {
        if (type.owner_ != owner_ || type.id_ >= arena_->size())
            throw std::invalid_argument("type outside model snapshot");
        return type.id_;
    }
    const TypeSpec& at(const SourceTypeRef& type) const { return arena_->at(local_id(type)); }
    // Derive the lexical declaration policy from the actual named binding.
    // Anonymous nodes have no declaration scope; do not guess one from a use site.
    ScopeDefaults declaration_defaults(const SourceTypeRef& type) const {
        const auto symbol = scopes_->symbol_for(local_id(type));
        if (!symbol) throw std::invalid_argument("type has no named source declaration");
        return scopes_->enclosing_defaults(scopes_->at(*symbol).parent);
    }
    // Iterate actual named bindings, without manufacturing an anonymous source site.
    std::optional<SourceTypeRef> named_type_at(NodeId id) const {
        (void)arena_->at(id);
        if (!scopes_->symbol_for(id)) return std::nullopt;
        return SourceTypeRef(owner_, id);
    }
    const SourceUsageSettings& declared_usage(const SourceTypeRef& type) const {
        const auto id = local_id(type);
        if (!scopes_->symbol_for(id)) throw std::invalid_argument("type has no named source declaration");
        const auto it = usage_.find(id);
        static const SourceUsageSettings empty{};
        return it == usage_.end() ? empty : it->second;
    }
    // One source binding lookup for a usage scan. Charge the node and every
    // lexical ancestor examined; anonymous descriptors have no source policy.
    std::optional<std::pair<ScopeDefaults, SourceUsageSettings>> declaration_usage_at(
        NodeId id, std::size_t& remaining) const {
        if (!remaining) throw std::length_error("source usage scan budget");
        --remaining;
        (void)arena_->at(id);
        const auto symbol = scopes_->symbol_for(id);
        if (!symbol) return std::nullopt;
        const auto defaults = scopes_->enclosing_defaults(scopes_->at(*symbol).parent, remaining);
        const auto it = usage_.find(id);
        return std::make_pair(defaults, it == usage_.end() ? SourceUsageSettings{} : it->second);
    }
    SourceAnnotationRef lookup_annotation(ScopeSymbolId scope, std::string_view name,
        AnnotationNameCase spelling = AnnotationNameCase::Insensitive) const {
        return SourceAnnotationRef(owner_, scopes_->lookup_annotation(scope, name, spelling));
    }
    ScopeSymbolId local_annotation_id(const SourceAnnotationRef& ref) const {
        if (ref.owner_ != owner_ || ref.id_ >= scopes_->size() ||
            scopes_->at(ref.id_).kind != ScopeSymbolKind::Annotation)
            throw std::invalid_argument("annotation outside model snapshot");
        return ref.id_;
    }
    std::string qualified_annotation_name(const SourceAnnotationRef& ref) const {
        return scopes_->qualified_name(local_annotation_id(ref));
    }
    // Annotation symbol and type node retain separate identities. The map is
    // an index into the same arena, never a second parameter schema.
    std::optional<NodeId> annotation_node(const SourceAnnotationRef& ref) const {
        const auto it=annotation_nodes_.find(local_annotation_id(ref));
        return it==annotation_nodes_.end()?std::nullopt:std::optional<NodeId>{it->second};
    }
    SourceTypeRef lookup_type(ScopeSymbolId scope, std::string_view name) const {
        const auto& symbol = scopes_->at(scopes_->lookup(scope, name));
        if (!symbol.node) throw std::invalid_argument("name is not a type");
        return SourceTypeRef(owner_, *symbol.node);
    }
    SourceEnumLiteralRef lookup_enumerator(ScopeSymbolId scope, std::string_view name) const {
        const auto& symbol = scopes_->at(scopes_->lookup(scope, name));
        if (!symbol.enumerator) throw std::invalid_argument("name is not an enumerator");
        const auto site = *symbol.enumerator;
        return {SourceTypeRef(owner_, *scopes_->at(site.enumeration).node), site.index};
    }
    // These operations address a type's members explicitly. They do not
    // introduce names into the lexical IDL registry or define a new scope.
    SourceBitFlagRef lookup_bitflag(const SourceTypeRef& type, std::string_view token,
                                   std::size_t steps = 1000000) const {
        const auto site = find_source_named_member<BitmaskSpec>(
            [&](NodeId id) -> const TypeSpec& { return arena_->at(id); }, local_id(type), token, steps);
        return {SourceTypeRef(owner_, site.owner), site.index};
    }
    SourceBitfieldRef lookup_bitfield(const SourceTypeRef& type, std::string_view token,
                                      std::size_t steps = 1000000) const {
        const auto site = find_source_named_member<BitsetSpec>(
            [&](NodeId id) -> const TypeSpec& { return arena_->at(id); }, local_id(type), token, steps);
        return {SourceTypeRef(owner_, site.owner), site.index};
    }
    const BitFlag& bitflag_at(const SourceBitFlagRef& ref) const {
        return std::get<BitmaskSpec>(at(ref.bitmask)).flags.at(ref.index);
    }
    std::uint64_t bitflag_value(const SourceBitFlagRef& ref) const {
        return std::uint64_t{1} << bitflag_at(ref).position;
    }
    const BitfieldSpec& bitfield_at(const SourceBitfieldRef& ref) const {
        return std::get<BitsetSpec>(at(ref.bitset)).fields.at(ref.index);
    }
    std::uint32_t bitfield_position(const SourceBitfieldRef& ref) const {
        return arena_->bitfield_position(local_id(ref.bitset), ref.index);
    }
    const EnumLiteral& enumerator_at(const SourceEnumLiteralRef& ref) const {
        return std::get<EnumSpec>(at(ref.enumeration)).literals.at(ref.index);
    }
private:
    friend class ScopeArenaBuilder;
    ScopedTypeModel(std::shared_ptr<const int> owner, TypeArena::Ref arena, ScopeSession::Snapshot scopes,
                    SourceUsageEntries usage, SourceAnnotationNodes annotation_nodes)
        : owner_(std::move(owner)), arena_(std::move(arena)), scopes_(std::move(scopes)), usage_(std::move(usage)),
          annotation_nodes_(std::move(annotation_nodes)) {}
    const std::shared_ptr<const int> owner_;
    const TypeArena::Ref arena_;
    const ScopeSession::Snapshot scopes_;
    const SourceUsageEntries usage_;
    const SourceAnnotationNodes annotation_nodes_;
};

// Owns both mutable components. Neither raw builder nor raw registry escapes.
// TypeSpec still contains local indices. Every actual dependency must match
// an owner-checked handle witness in validated dependency order.
class ScopeArenaBuilder final {
public:
    ScopeArenaBuilder(ArenaLimits arena, ScopeLimits scope, std::size_t depth,
                      std::size_t source_steps = 1000000, ScopeDefaults root = {}, TypeUsageLimits usage_limits = {})
        : arena_(arena), scope_(scope, depth, root), completeness_(arena_, scope_, source_steps), source_steps_(source_steps), usage_remaining_(usage_limits) {}
    ScopeArenaBuilder(const ScopeArenaBuilder&) = delete;
    ScopeArenaBuilder& operator=(const ScopeArenaBuilder&) = delete;
    SourceTypeRef reserve_node() { return SourceTypeRef(owner_, arena_.reserve_node()); }
    NodeId local_id(const SourceTypeRef& type) const {
        if (type.owner_ != owner_) throw std::invalid_argument("foreign source type");
        return type.id_;
    }
    ScopeSymbolId current() const noexcept { return scope_.current(); }
    ScopeSymbolId enter_module(std::string_view name, const ModuleDefaultSettings& settings = {}) {
        return scope_.enter_module(name, settings);
    }
    ScopeDefaults current_defaults() const { return scope_.current_defaults(); }
    // 선언 전에 기존 lexical scope가 보유한 정규 이름으로 native descriptor 이름을 만든다.
    std::string type_name_in_current_scope(std::string_view token) const {
        auto local = idl_identifier(token);
        const auto scope = current();
        return source_model_name((scope ? scope_.qualified_name(scope) + "::" : std::string("::")) + local);
    }
    // Narrow read-only lowering contract; indices refer only to this builder.
    // No mutable arena escapes. Borrowed descriptor references expire on mutation.
    const TypeSpec& defined_at(NodeId id) const { return arena_.defined_at(id); }
    MemberIdRange member_id_range() const noexcept { return arena_.member_id_range(); }
    std::string active_aggregate_name(const SourceTypeRef& type, ScopeSymbolKind kind) const {
        if (kind != ScopeSymbolKind::Structure && kind != ScopeSymbolKind::Union)
            throw std::invalid_argument("not an aggregate kind");
        const auto id = unbound_or_pending(type);
        const auto symbol = scope_.symbol_for(id);
        if (!symbol || scope_.at(*symbol).kind != kind)
            throw std::invalid_argument("aggregate source binding mismatch");
        if (scope_.current() != *symbol || scope_.at(*symbol).state != DeclarationState::Open)
            throw std::logic_error("aggregate definition outside active source scope");
        return source_model_name(scope_.qualified_name(*symbol));
    }
    void leave(ScopeSymbolId expected) {
        if (expected && scope_.current() == expected) {
            const auto& symbol = scope_.at(expected);
            if (symbol.node && !arena_.try_defined_at(*symbol.node))
                throw std::logic_error("aggregate descriptor not defined");
        }
        scope_.leave(expected);
    }
    SourceTypeRef reserve_aggregate(std::string_view token,ScopeSymbolKind kind) {
        if(kind!=ScopeSymbolKind::Structure && kind!=ScopeSymbolKind::Union)
            throw std::invalid_argument("not an aggregate kind");
        const auto known=scope_.find_local_declaration(token);
        if(!known)return reserve_node();
        const auto& symbol=scope_.at(*known);
        if(symbol.kind!=kind || symbol.state!=DeclarationState::Forward || !symbol.node)
            throw std::invalid_argument("aggregate declaration collision");
        // 기존 forward NodeId와 builder owner를 유지한다.
        return SourceTypeRef(owner_,*symbol.node);
    }
    ScopeSymbolId begin_aggregate(std::string_view name, ScopeSymbolKind kind, const SourceTypeRef& type) {
        return scope_.begin_aggregate(name, kind, unbound_or_pending(type));
    }
    ScopeSymbolId forward(std::string_view name, ScopeSymbolKind kind, const SourceTypeRef& type) {
        return scope_.forward(name, kind, unbound_or_pending(type));
    }
    ScopeSymbolId declare_type(std::string_view name, ScopeSymbolKind kind, const SourceTypeRef& type) {
        if (kind != ScopeSymbolKind::Alias && kind != ScopeSymbolKind::Bitmask && kind != ScopeSymbolKind::Bitset)
            throw std::invalid_argument("use specific named type declaration API");
        return scope_.declare(name, kind, unbound_or_pending(type));
    }
    // Resolved literals are in source order. Tokens retain escape spelling for lexical checks.
    ScopeSymbolId define_enumeration(std::string_view name, const SourceTypeRef& type, EnumSpec spec,
                                      const std::vector<std::string_view>& literal_tokens,
                                      const SourceUsageSettings& usage = {}) {
        const auto id = unbound_or_pending(type);
        if (literal_tokens.size() != spec.literals.size()) throw std::invalid_argument("enumerator count mismatch");
        if (usage.topic) throw std::invalid_argument("topic requires aggregate declaration");
        ScopeSymbolId result = 0;
        capture_usage(id, usage, [&] {
            result = scope_.declare_enumeration(name, id, literal_tokens, [&](const ScopeRegistry& registry, ScopeSymbolId) {
                validate_source_binding(registry, id, spec);
                for (std::size_t i = 0; i < literal_tokens.size(); ++i)
                    if (idl_identifier(literal_tokens[i]) != spec.literals[i].name)
                        throw std::invalid_argument("enumerator name mismatch");
                arena_.define_node_checked(id, std::move(spec), {});
            });
        });
        return result;
    }
    // Parser path: register a local name at its declaration point. The
    // completed descriptor must later match the entire ordered name list.
    ScopeSymbolId declare_member(const SourceTypeRef& owner, std::string_view token) {
        const auto id = unbound_or_pending(owner);
        const auto symbol = scope_.symbol_for(id);
        if (!symbol || (scope_.at(*symbol).kind != ScopeSymbolKind::Structure &&
                        scope_.at(*symbol).kind != ScopeSymbolKind::Union))
            throw std::invalid_argument("member owner is not an aggregate");
        if (scope_.current() != *symbol || scope_.at(*symbol).state != DeclarationState::Open)
            throw std::logic_error("member declaration outside active source scope");
        if (token.size() > max_name_bytes + 1 || !valid_complete_name(idl_identifier(token)))
            throw std::invalid_argument("source member name limit");
        return scope_.declare_member(token);
    }
    SourceAnnotationRef declare_annotation(std::string_view token) {
        return SourceAnnotationRef(owner_, scope_.declare_annotation(token));
    }
    SourceAnnotationDefinitionRef declare_annotation_definition(std::string_view token) {
        const auto site = scope_.declare_annotation_definition(token);
        return SourceAnnotationDefinitionRef(SourceAnnotationRef(owner_, site.annotation), site.ordinal);
    }
    // Publish the first resolved schema in a caller-reserved node. The
    // occurrence catalog still verifies every lexical redefinition separately.
    // Reserve/define follows the existing arena transaction contract: on failure
    // the reserved node remains available for retry, and no symbol is published.
    void define_annotation_node(const SourceAnnotationRef& ref,const SourceTypeRef& type,
            AnnotationSpec spec,const std::vector<SourceTypeRef>& dependencies={}) {
        const auto name=qualified_annotation_name(ref);
        const auto& symbol=scope_.at(ref.id_);
        if (scope_.current()!=symbol.parent) throw std::logic_error("annotation definition outside declaring scope");
        const auto id=unbound_or_pending(type);
        if (scope_.symbol_for(id) || annotation_nodes_.count(ref.id_) || spec.name!=source_model_name(name))
            throw std::invalid_argument("source annotation node binding");
        std::vector<NodeId> expected;expected.reserve(dependencies.size());
        for (const auto& dep:dependencies) expected.push_back(local_id(dep));
        // Validate resolved constants before committing the append-only node.
        // A malformed source default must not poison the builder until freeze.
        auto steps=source_steps_;
        const auto read=[&](NodeId n)->const TypeSpec& {return arena_.defined_at(n);};
        for (const auto& param:spec.parameters) {
            const auto& target=read(resolve_alias_node(param.type,read,steps));
            const bool representation=representation_mask_parameter(spec.name,spec.parameters.size(),param.name,target);
            if (representation && param.default_value) throw std::invalid_argument("fixed representation mask annotation signature");
            const auto implicit=AnnotationConstant::parameter_default(target,representation,steps);
            AnnotationConstant::validate_parameter(target,representation,param.default_value?*param.default_value:implicit,steps);
        }
        const auto inserted=annotation_nodes_.emplace(ref.id_,id);
        if (!inserted.second) throw std::logic_error("duplicate annotation binding");
        try {arena_.define_node_checked(id,std::move(spec),expected);}
        catch (...) {annotation_nodes_.erase(inserted.first);throw;}
    }
    SourceAnnotationRef resolve_annotation(std::string_view name,
        AnnotationNameCase spelling = AnnotationNameCase::Insensitive) const {
        return SourceAnnotationRef(owner_, scope_.lookup_annotation(name, spelling));
    }
    SourceAnnotationRef resolve_annotation(std::string_view name,AnnotationNameCase spelling,std::size_t& remaining) const {
        return SourceAnnotationRef(owner_,scope_.lookup_annotation(name,spelling,remaining));
    }
    std::string qualified_annotation_name(const SourceAnnotationRef& ref) const {
        if (ref.owner_ != owner_ || scope_.at(ref.id_).kind != ScopeSymbolKind::Annotation)
            throw std::invalid_argument("foreign source annotation");
        return scope_.qualified_name(ref.id_);
    }
    // 해석된 annotation symbol의 같은 builder 선언을 읽는다. 참조는 다음 arena 변경 전까지만 유효하다.
    const AnnotationSpec& annotation_spec(const SourceAnnotationRef& ref) const {
        return std::get<AnnotationSpec>(arena_.defined_at(annotation_node_id(ref)));
    }
    // 같은 builder의 canonical annotation node만 반환한다. 외부/미정의 symbol은 거부한다.
    NodeId annotation_node_id(const SourceAnnotationRef& ref) const {
        (void)qualified_annotation_name(ref);
        const auto it=annotation_nodes_.find(ref.id_);
        if(it==annotation_nodes_.end())throw std::invalid_argument("undefined annotation schema");
        return it->second;
    }
    ScopeSymbolId declare_other(std::string_view name, ScopeSymbolKind kind) {
        return scope_.declare(name, kind);
    }
    ScopeSymbolId resolve_constant(std::string_view name) {
        if (scope_.at(scope_.lookup(name)).kind != ScopeSymbolKind::Constant)
            throw std::invalid_argument("name is not a constant");
        return scope_.resolve(name);
    }
    ScopeSymbolId resolve_constant(std::string_view name,std::size_t& remaining) {
        if (scope_.at(scope_.lookup(name,remaining)).kind != ScopeSymbolKind::Constant)
            throw std::invalid_argument("name is not a constant");
        return scope_.resolve(name,remaining);
    }
    SourceTypeRef resolve_type(std::string_view name) {return resolve_type_impl(name,nullptr);}
    SourceTypeRef resolve_type(std::string_view name,std::size_t& remaining) {return resolve_type_impl(name,&remaining);}
    SourceEnumLiteralRef resolve_enumerator(std::string_view name) {return resolve_enumerator_impl(name,nullptr);}
    SourceEnumLiteralRef resolve_enumerator(std::string_view name,std::size_t& remaining) {return resolve_enumerator_impl(name,&remaining);}
private:
    SourceTypeRef resolve_type_impl(std::string_view name,std::size_t* remaining) {
        const auto node=scope_.at(remaining?scope_.lookup(name,*remaining):scope_.lookup(name)).node;
        if (!node) throw std::invalid_argument("name is not a type");
        if(remaining)scope_.resolve(name,*remaining);else scope_.resolve(name);
        return SourceTypeRef(owner_,*node);
    }
    SourceEnumLiteralRef resolve_enumerator_impl(std::string_view name,std::size_t* remaining) {
        const auto& symbol=scope_.at(remaining?scope_.lookup(name,*remaining):scope_.lookup(name));
        if (!symbol.enumerator) throw std::invalid_argument("name is not an enumerator");
        const auto site=*symbol.enumerator;
        const auto node=*scope_.at(site.enumeration).node;
        const auto& spec=std::get<EnumSpec>(arena_.defined_at(node));
        (void)spec.literals.at(site.index);
        if(remaining)scope_.resolve(name,*remaining);else scope_.resolve(name);
        return {SourceTypeRef(owner_,node),site.index};
    }
public:
    const EnumLiteral& enumerator_at(const SourceEnumLiteralRef& ref) const {
        return std::get<EnumSpec>(arena_.defined_at(local_id(ref.enumeration))).literals.at(ref.index);
    }
    SourceTypeStatus source_status(const SourceTypeRef& type) { return completeness_.status(local_id(type)); }
    void define_node(const SourceTypeRef& type, TypeSpec spec,
                     const std::vector<SourceTypeRef>& dependencies = {},
                     const SourceDefinitionOptions& options = {}) {
        const auto id = local_id(type);
        validate_source_binding(scope_, id, spec);
        if (!options.usage.empty() && !named_source_type(spec))
            throw std::invalid_argument("usage requires named source declaration");
        if (options.usage.topic) apply_topic_annotation(spec, *options.usage.topic);
        if (const auto symbol = scope_.symbol_for(id)) {
            const auto& s = scope_.at(*symbol);
            const bool aggregate = s.kind == ScopeSymbolKind::Structure || s.kind == ScopeSymbolKind::Union;
            if (aggregate ? (scope_.current() != *symbol || s.state != DeclarationState::Open)
                          : scope_.current() != s.parent)
                throw std::logic_error("definition outside active source scope");
        }
        std::vector<NodeId> expected;
        expected.reserve(dependencies.size());
        for (const auto& dependency : dependencies) expected.push_back(local_id(dependency));
        completeness_.validate(id, spec, options);
        const auto tokens = source_member_tokens(arena_, spec, options.member_tokens, source_steps_);
        capture_usage(id, options.usage, [&] {
            if (std::holds_alternative<StructSpec>(spec) || std::holds_alternative<UnionSpec>(spec)) {
                scope_.declare_members(tokens, [&] { arena_.define_node_checked(id, std::move(spec), expected); });
            } else arena_.define_node_checked(id, std::move(spec), expected);
        });
    }
    ScopedTypeModel::Ref freeze() const { return freeze_impl(nullptr); }
    // Parser가 남긴 누적 work를 semantic arena freeze 및 source 증거 확인에 연결한다.
    ScopedTypeModel::Ref freeze_with_budget(std::size_t& remaining) const {
        return freeze_impl(&remaining);
    }

private:
    static void debit_snapshot(std::size_t* remaining,std::size_t amount) {
        if(!remaining)return;
        debit_validation_steps(*remaining,amount,"scoped snapshot work limit");
    }
    ScopedTypeModel::Ref freeze_impl(std::size_t* remaining) const {
        debit_snapshot(remaining,scope_.symbol_count());
        auto scopes = scope_.snapshot();
        auto arena = remaining?arena_.freeze_with_budget(*remaining):arena_.freeze();
        debit_snapshot(remaining,arena->size());
        debit_snapshot(remaining,annotation_nodes_.size());
        scopes->validate_complete(arena->graph());
        // Revalidate both directions after all declarations and definitions.
        std::unordered_set<NodeId> annotation_ids;
        for (const auto& entry:annotation_nodes_) {
            const auto& symbol=scopes->at(entry.first);
            const auto* spec=std::get_if<AnnotationSpec>(&arena->at(entry.second));
            if (symbol.kind!=ScopeSymbolKind::Annotation || !spec || scopes->symbol_for(entry.second) ||
                    spec->name!=source_model_name(scopes->qualified_name(entry.first)) || !annotation_ids.insert(entry.second).second)
                throw std::logic_error("source annotation node mismatch");
        }
        for (std::size_t i = 0; i < arena->size(); ++i) {
            const auto id = static_cast<NodeId>(i);
            if (!annotation_ids.count(id)) validate_source_binding(*scopes, id, arena->at(id));
            if (std::holds_alternative<UnionSpec>(arena->at(id)))
                arena->require_idl_union_default_reachable(id);
        }
        return ScopedTypeModel::Ref(new ScopedTypeModel(owner_, std::move(arena), std::move(scopes), usage_, annotation_nodes_));
    }
    // Preallocate the sparse explicit record before publishing the descriptor.
    // Failure rolls back only this operation, including its usage budget.
    template<class Finalize>
    void capture_usage(NodeId id, const SourceUsageSettings& usage, Finalize finalize) {
        if (usage.empty()) { finalize(); return; }
        auto budget = usage_remaining_;
        if (!budget.entries) throw std::length_error("source usage entry budget");
        --budget.entries;
        if (usage.topic) {
            const auto debit = [&](std::size_t n) {
                if (n > budget.name_bytes) throw std::length_error("source topic name budget");
                budget.name_bytes -= n;
            };
            debit(usage.topic->name.size());
            debit(usage.topic->platform.size());
        }
        const auto inserted = usage_.emplace(id, usage);
        if (!inserted.second) throw std::invalid_argument("duplicate source usage");
        try { finalize(); }
        catch (...) { usage_.erase(inserted.first); throw; }
        usage_remaining_ = budget;
    }
    NodeId unbound_or_pending(const SourceTypeRef& type) const {
        const auto id = local_id(type);
        if (!arena_.try_defined_at(id)) return id;
        throw std::invalid_argument("source type already defined");
    }
    const std::shared_ptr<const int> owner_ = std::make_shared<const int>(0);
    TypeArenaBuilder arena_;
    ScopeSession scope_;
    SourceCompleteness completeness_;
    const std::size_t source_steps_;
    TypeUsageLimits usage_remaining_;
    SourceUsageEntries usage_;
    SourceAnnotationNodes annotation_nodes_;
};
} // namespace dds::xtypes::detail
