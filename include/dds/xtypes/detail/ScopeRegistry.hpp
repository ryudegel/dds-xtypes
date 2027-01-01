// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeGraph.hpp"
#include "ScopeDefaults.hpp"
#include "NameValidation.hpp"
#include "OperationBudget.hpp"
#include <map>
#include <string>
#include <string_view>

namespace dds::xtypes::detail {
// IDL source identities only. Do not hash the escaped token or the folded key.
inline bool idl_alpha(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
inline std::string idl_fold(std::string_view s) {
    return ascii_fold(s);
}
inline bool idl_keyword(std::string_view token) {
    constexpr std::string_view keywords = " abstract any alias attribute bitfield bitmask bitset boolean case char component connector const consumes context custom default double exception emits enum eventtype factory false finder fixed float getraises home import in inout interface local long manages map mirrorport module multiple native object octet oneway out primarykey private port porttype provides public publishes raises readonly setraises sequence short string struct supports switch true truncatable typedef typeid typename typeprefix unsigned union uses valuebase valuetype void wchar wstring int8 uint8 int16 int32 int64 uint16 uint32 uint64 ";
    return keywords.find(" " + idl_fold(token) + " ") != std::string_view::npos;
}
inline std::string idl_identifier(std::string_view token) {
    const bool escaped = !token.empty() && token.front() == '_';
    if (escaped) token.remove_prefix(1);
    if (token.empty() || !idl_alpha(token.front())) throw std::invalid_argument("IDL identifier");
    for (auto c : token)
        if (!idl_alpha(c) && !(c >= '0' && c <= '9') && c != '_')
            throw std::invalid_argument("IDL identifier");
    if (!escaped && idl_keyword(token))
        throw std::invalid_argument("IDL keyword");
    return std::string(token);
}
using ScopeSymbolId = std::size_t;
enum class ScopeSymbolKind { Module, Structure, Union, Type, Other, Constant, Alias, Enumeration, Bitmask, Bitset, Enumerator, Member, Annotation };
enum class AnnotationNameCase { Insensitive, Exact };
enum class DeclarationState { Forward, Open, Complete };
struct ScopeLimits { std::size_t entries, name_bytes, input_bytes, lookup_steps; };
struct EnumLiteralSite { ScopeSymbolId enumeration; std::size_t index; };
struct AnnotationDefinitionSite { ScopeSymbolId annotation; std::size_t ordinal; };
struct ScopeSymbol {
    ScopeSymbolId parent;
    std::string name;
    ScopeSymbolKind kind;
    std::optional<NodeId> node;
    DeclarationState state;
    std::optional<EnumLiteralSite> enumerator = {};
    std::optional<std::size_t> member_index = {};
    std::size_t member_count = 0;
    bool members_bound = false;
    std::size_t annotation_definitions = 0;
};
// Translation-unit registry; the caller owns source order and arena reservation.
// Scope and symbol indices share a space; only modules and aggregates are scopes.
class ScopeRegistry final {
    using Key = std::pair<ScopeSymbolId, std::string>;
public:
    explicit ScopeRegistry(ScopeLimits limits, ScopeDefaults root = {}) : limits_(limits) {
        symbols_.push_back({0, "", ScopeSymbolKind::Module, {}, DeclarationState::Complete});
        module_defaults_.emplace(0, ModuleDefaultsRecord{{}, resolve_module_defaults(root), root.representations});
    }
    const ScopeSymbol& at(ScopeSymbolId id) const { return symbols_.at(id); }
    std::size_t size() const noexcept { return symbols_.size(); }
    std::size_t annotation_count() const noexcept { return annotations_.size(); }
    // 전방 선언의 정의는 같은 lexical scope에서만 기존 노드를 다시 연다.
    std::optional<ScopeSymbolId> find_local_declaration(ScopeSymbolId parent,std::string_view token) const {
        check_scope(parent,true);check_input(token);
        const auto name=idl_identifier(token);
        const auto entry=names_.find({parent,idl_fold(name)});
        if(entry==names_.end())return std::nullopt;
        if(at(entry->second).name!=name)throw std::invalid_argument("inconsistent declaration spelling");
        return entry->second;
    }
    std::optional<ScopeSymbolId> symbol_for(NodeId node) const {
        auto it = nodes_.find(node);
        return it == nodes_.end() ? std::nullopt : std::optional<ScopeSymbolId>(it->second);
    }
    ScopeSymbolId declare(ScopeSymbolId parent, std::string_view token, ScopeSymbolKind kind,
                          std::optional<NodeId> node = {}, bool forward = false) {
        if (kind == ScopeSymbolKind::Enumeration || kind == ScopeSymbolKind::Enumerator ||
            kind == ScopeSymbolKind::Member || kind == ScopeSymbolKind::Annotation)
            throw std::invalid_argument("use specialized declaration API");
        return declare_impl(parent, token, kind, node, forward);
    }
    ScopeSymbolId declare_module(ScopeSymbolId parent, std::string_view token,
                                 const ModuleDefaultSettings& settings = {}) {
        return declare_impl(parent, token, ScopeSymbolKind::Module, {}, false, settings);
    }
    // Annotation identity lives in its own namespace, but shares actual
    // lexical scope IDs, symbol storage and resource limits. No data NodeId.
    // This registers a resolved declaration name only; semantic equivalence
    // of repeated definitions is a higher-layer responsibility.
    ScopeSymbolId declare_annotation(ScopeSymbolId parent, std::string_view token) {
        return declare_annotation_impl(parent, token, false).annotation;
    }
    // Register an occurrence, not an accepted semantic redefinition. Each
    // repeated occurrence must later be checked by the declaration model.
    AnnotationDefinitionSite declare_annotation_definition(ScopeSymbolId parent, std::string_view token) {
        return declare_annotation_impl(parent, token, true);
    }
    std::size_t annotation_definition_count(ScopeSymbolId id) const {
        const auto& symbol = at(id);
        if (symbol.kind != ScopeSymbolKind::Annotation) throw std::invalid_argument("not an annotation");
        return symbol.annotation_definitions;
    }
private:
    AnnotationDefinitionSite declare_annotation_impl(ScopeSymbolId parent, std::string_view token, bool repeated) {
        check_scope(parent, true);
        check_input(token);
        auto name = idl_identifier(token);
        if (!valid_complete_name(name)) throw std::invalid_argument("annotation name limit");
        const Key key{parent, idl_fold(name)};
        if (const auto existing = annotations_.find(key); existing != annotations_.end()) {
            auto& symbol = symbols_.at(existing->second);
            if (!repeated || symbol.name != name) throw std::invalid_argument("duplicate annotation declaration");
            check_budget(0); // charge a logical occurrence, not a duplicate stored name
            const auto ordinal = symbol.annotation_definitions++;
            ++annotation_redefinitions_;
            return {existing->second, ordinal};
        }
        check_budget(name.size());
        const auto id = symbols_.size();
        symbols_.push_back({parent, std::move(name), ScopeSymbolKind::Annotation, {}, DeclarationState::Complete});
        symbols_.back().annotation_definitions = 1;
        try { annotations_.emplace(key, id); }
        catch (...) { symbols_.pop_back(); throw; }
        bytes_ += symbols_.back().name.size();
        return {id, 0};
    }
public:
    // No ordinary introduced-name or potential-scope side effects.
    // The terminal annotation name uses the requested case rule; qualifying
    // scope names retain the ordinary IDL lexical spelling rules.
    ScopeSymbolId lookup_annotation(ScopeSymbolId scope, std::string_view path,
        AnnotationNameCase spelling = AnnotationNameCase::Insensitive) const {
        if (spelling != AnnotationNameCase::Insensitive && spelling != AnnotationNameCase::Exact)
            throw std::invalid_argument("annotation name case policy");
        auto budget = limits_.lookup_steps;
        return lookup_path(scope, path, budget, true, spelling).found;
    }
    ScopeSymbolId lookup_annotation(ScopeSymbolId scope,std::string_view path,
        AnnotationNameCase spelling,std::size_t& remaining) const {
        if (spelling != AnnotationNameCase::Insensitive && spelling != AnnotationNameCase::Exact)
            throw std::invalid_argument("annotation name case policy");
        auto local=limits_.lookup_steps;
        return with_validation_step_limit(local,&remaining,[&](std::size_t& active){
            return lookup_path(scope,path,active,true,spelling).found;
        });
    }
    const ModuleDefaultsRecord& module_defaults(ScopeSymbolId module) const {
        if (at(module).kind != ScopeSymbolKind::Module)
            throw std::invalid_argument("not a module");
        return module_defaults_.at(module);
    }
    // Nearest lexical module, not the enclosing aggregate's type annotations.
    // The root record is the configurable initial compiler policy.
    ScopeDefaults enclosing_defaults(ScopeSymbolId scope) const {
        auto remaining = limits_.lookup_steps;
        return enclosing_defaults(scope, remaining);
    }
    // Retain the per-query bound and additionally debit a caller's scan budget.
    ScopeDefaults enclosing_defaults(ScopeSymbolId scope, std::size_t& remaining) const {
        auto budget = limits_.lookup_steps;
        for (;;) {
            debit_local(budget);
            debit_local(remaining);
            const auto& symbol = at(scope);
            if (symbol.kind == ScopeSymbolKind::Module) return module_defaults(scope).effective;
            scope = symbol.parent;
        }
    }
    // Enumeration and all literals enter the enclosing scope as one transaction.
    // Finalize may validate/define an external descriptor but must not mutate this registry.
    template<class Finalize>
    ScopeSymbolId declare_enumeration(ScopeSymbolId parent, std::string_view token, NodeId node,
                                      const std::vector<std::string_view>& literals, Finalize finalize) {
        check_scope(parent, true);
        if (literals.empty()) throw std::invalid_argument("empty enumeration");
        if (literals.size() >= limits_.entries) throw std::length_error("enumeration scope budget");
        check_budget(0, literals.size() + 1);
        std::vector<Key> keys;
        keys.reserve(literals.size() + 1);
        auto remaining = limits_.name_bytes - bytes_;
        const auto prepare = [&](std::string_view value) {
            check_input(value);
            auto name = idl_identifier(value);
            if (name.size() > remaining) throw std::length_error("enumeration name budget");
            remaining -= name.size();
            keys.emplace_back(parent, idl_fold(name));
        };
        prepare(token);
        for (auto literal : literals) prepare(literal);
        const auto old_size = symbols_.size();
        const auto old_bytes = bytes_;
        try {
            const auto id = declare_impl(parent, token, ScopeSymbolKind::Enumeration, node, false);
            for (std::size_t i = 0; i < literals.size(); ++i) {
                const auto literal = declare_impl(parent, literals[i], ScopeSymbolKind::Enumerator, {}, false);
                symbols_[literal].enumerator = EnumLiteralSite{id, i};
            }
            finalize(static_cast<const ScopeRegistry&>(*this), id);
            return id;
        } catch (...) {
            const auto appended = symbols_.size() - old_size;
            if (appended) nodes_.erase(node);
            for (std::size_t i = 0; i < appended; ++i) names_.erase(keys[i]);
            while (symbols_.size() > old_size) symbols_.pop_back();
            bytes_ = old_bytes;
            throw;
        }
    }
    // A parser declares each local member after resolving its type and
    // declarator. Names become visible immediately, in source order.
    // A later descriptor failure does not undo these prior declarations.
    ScopeSymbolId declare_member(ScopeSymbolId parent, std::string_view token) {
        check_member_scope(parent);
        const auto index = at(parent).member_count;
        const auto id = declare_impl(parent, token, ScopeSymbolKind::Member, {}, false);
        symbols_[id].member_index = index;
        ++symbols_[parent].member_count;
        return id;
    }
    // Register all local member/branch names and finalize the descriptor as
    // one transaction. Finalize must not mutate the registry; it must either
    // publish its external descriptor without further failure, or throw.
    // Keys are prepared before mutation so rollback never allocates.
    // All borrowed token views are consumed before finalize; neither the
    // success nor rollback path may access them after that callback starts.
    template<class Finalize>
    void declare_members(ScopeSymbolId parent, const std::vector<std::string_view>& tokens, Finalize finalize) {
        check_member_scope(parent);
        const auto count = at(parent).member_count;
        const auto token_count = tokens.size();
        if (count) {
            // Ordered registration and batch registration are distinct paths.
            // The complete descriptor must match every prior declaration.
            if (tokens.size() != count) throw std::invalid_argument("member declaration count mismatch");
            for (std::size_t i = 0; i < tokens.size(); ++i) {
                check_input(tokens[i]);
                const auto name = idl_identifier(tokens[i]);
                const auto it = names_.find({parent, idl_fold(name)});
                if (it == names_.end()) throw std::invalid_argument("member declaration missing");
                const auto& member = at(it->second);
                if (member.kind != ScopeSymbolKind::Member || member.name != name || member.member_index != i)
                    throw std::invalid_argument("member declaration order/name mismatch");
            }
            finalize();
            symbols_[parent].members_bound = true;
            return;
        }
        check_budget(0, tokens.size());
        std::vector<Key> keys;
        keys.reserve(tokens.size());
        auto remaining = limits_.name_bytes - bytes_;
        for (auto token : tokens) {
            check_input(token);
            auto name = idl_identifier(token);
            if (name.size() > remaining) throw std::length_error("member name budget");
            remaining -= name.size();
            keys.emplace_back(parent, idl_fold(name));
        }
        const auto old_size = symbols_.size();
        const auto old_bytes = bytes_;
        try {
            for (std::size_t i = 0; i < tokens.size(); ++i) {
                const auto id = declare_impl(parent, tokens[i], ScopeSymbolKind::Member, {}, false);
                symbols_[id].member_index = i;
            }
            finalize();
            symbols_[parent].member_count = token_count;
            symbols_[parent].members_bound = true;
        } catch (...) {
            const auto appended = symbols_.size() - old_size;
            for (std::size_t i = 0; i < appended; ++i) names_.erase(keys[i]);
            while (symbols_.size() > old_size) symbols_.pop_back();
            bytes_ = old_bytes;
            throw;
        }
    }
private:
    void check_member_scope(ScopeSymbolId parent) const {
        check_scope(parent, true);
        const auto& symbol = at(parent);
        if (!is_aggregate(symbol.kind)) throw std::invalid_argument("not an aggregate scope");
        if (symbol.members_bound) throw std::logic_error("aggregate members already bound");
    }
    ScopeSymbolId declare_impl(ScopeSymbolId parent, std::string_view token, ScopeSymbolKind kind,
                               std::optional<NodeId> node, bool forward,
                               const ModuleDefaultSettings& settings = {}) {
        check_scope(parent, true);
        check_input(token);
        const auto name = idl_identifier(token);
        const auto folded = idl_fold(name);
        const bool aggregate = is_aggregate(kind);
        if (kind == ScopeSymbolKind::Member && at(parent).kind == ScopeSymbolKind::Union &&
            ascii_iequals(name, "discriminator"))
            throw std::invalid_argument("reserved union name");
        if (kind != ScopeSymbolKind::Module && !is_type(kind) && kind != ScopeSymbolKind::Other &&
            kind != ScopeSymbolKind::Constant && kind != ScopeSymbolKind::Enumerator && kind != ScopeSymbolKind::Member)
            throw std::invalid_argument("symbol kind");
        if (node.has_value() != is_type(kind) || (forward && !aggregate))
            throw std::invalid_argument("symbol node/state");
        if (parent && idl_fold(at(parent).name) == folded) throw std::invalid_argument("scope name collision");
        const Key key{parent, folded};
        if (introduced_.count(key)) throw std::invalid_argument("introduced name collision");
        if (is_type(kind) && potential_.count(key)) throw std::invalid_argument("potential scope collision");
        if (auto it = names_.find(key); it != names_.end()) {
            auto& old = symbols_.at(it->second);
            if (old.name != name || old.kind != kind || old.node != node)
                throw std::invalid_argument("declaration collision");
            if (kind == ScopeSymbolKind::Module) {
                validate_module_reopen(module_defaults(it->second), settings);
                return it->second;
            }
            if (!aggregate || old.state != DeclarationState::Forward)
                throw std::invalid_argument("duplicate declaration");
            if (!forward) old.state = DeclarationState::Open;
            return it->second;
        }
        if (node && nodes_.count(*node)) throw std::invalid_argument("duplicate node binding");
        check_budget(name.size());
        const auto id = symbols_.size();
        std::optional<ModuleDefaultsRecord> defaults;
        if (kind == ScopeSymbolKind::Module) {
            const auto enclosing = enclosing_defaults(parent);
            defaults = ModuleDefaultsRecord{settings, resolve_module_defaults(enclosing,
                settings.autoid, settings.default_nested, settings.representations), enclosing.representations};
        }
        symbols_.push_back({parent, name, kind, node, forward ? DeclarationState::Forward :
                            aggregate ? DeclarationState::Open : DeclarationState::Complete});
        try {
            names_.emplace(key, id);
            if (node) nodes_.emplace(*node, id);
            if (defaults) module_defaults_.emplace(id, *defaults);
        } catch (...) {
            if (node) nodes_.erase(*node);
            module_defaults_.erase(id);
            names_.erase(key);
            symbols_.pop_back();
            throw;
        }
        bytes_ += name.size();
        return id;
    }
public:
    void finish(ScopeSymbolId id) {
        auto& s = symbols_.at(id);
        if (!is_aggregate(s.kind) || s.state != DeclarationState::Open)
            throw std::logic_error("not open aggregate");
        if (s.member_count && !s.members_bound) throw std::logic_error("unbound source members");
        s.state = DeclarationState::Complete;
    }
    // Lookup follows source order; a failed lookup does not introduce a name.
    ScopeSymbolId resolve(ScopeSymbolId scope, std::string_view path, bool introduce = true) {
        auto budget = limits_.lookup_steps;
        try{return resolve_impl(scope,path,introduce,budget);}
        catch(const ValidationStepsExceeded& e){throw std::length_error(e.what());}
    }
    ScopeSymbolId resolve(ScopeSymbolId scope,std::string_view path,std::size_t& remaining,bool introduce=true) {
        auto local=limits_.lookup_steps;
        return with_validation_step_limit(local,&remaining,[&](std::size_t& active){
            return resolve_impl(scope,path,introduce,active);
        });
    }
private:
    ScopeSymbolId resolve_impl(ScopeSymbolId scope,std::string_view path,bool introduce,std::size_t& budget) {
        const auto result = lookup_path(scope, path, budget);
        const auto& folded = result.folded;
        const auto first_id = result.first;
        const auto owner = result.owner;
        const auto absolute = result.absolute;
        if (introduce && !absolute && owner != scope) {
            const Key key{scope, folded};
            // IDL 4.2 7.5.3: a type/constant introduced in an aggregate
            // can prevent later type declarations in enclosing non-module scopes.
            // Potential names are collision guards, never lookup candidates.
            std::vector<Key> pending;
            const auto kind = at(first_id).kind;
            if (is_type(kind) || kind == ScopeSymbolKind::Constant || kind == ScopeSymbolKind::Enumerator) {
                for (auto p = at(scope).parent; scope && is_aggregate(at(scope).kind) &&
                     p && is_aggregate(at(p).kind); p = at(p).parent) {
                    debit(budget);
                    if (p == owner) break;
                    Key guard{p, folded};
                    auto old = potential_.find(guard);
                    if (old != potential_.end()) {
                        if (old->second != first_id) throw std::invalid_argument("potential name conflict");
                    } else pending.push_back(std::move(guard));
                }
            }
            // Preflight total quota; publish atomically with rollback on allocation failure.
            const auto count = pending.size() + 1;
            check_budget(folded.size(), count);
            std::size_t inserted = 0;
            try {
                introduced_.emplace(key, first_id);
                for (const auto& guard : pending) {
                    potential_.emplace(guard, first_id);
                    ++inserted;
                }
            } catch (...) {
                introduced_.erase(key);
                for (std::size_t i = 0; i < inserted; ++i) potential_.erase(pending[i]);
                throw;
            }
            bytes_ += folded.size() * count;
        }
        return result.found;
    }
public:
    // Observation only: never introduces a name or a potential-scope guard.
    ScopeSymbolId lookup(ScopeSymbolId scope, std::string_view path) const {
        auto budget = limits_.lookup_steps;
        try{return lookup_path(scope,path,budget).found;}
        catch(const ValidationStepsExceeded& e){throw std::length_error(e.what());}
    }
    ScopeSymbolId lookup(ScopeSymbolId scope,std::string_view path,std::size_t& remaining) const {
        auto local=limits_.lookup_steps;
        return with_validation_step_limit(local,&remaining,[&](std::size_t& active){
            return lookup_path(scope,path,active).found;
        });
    }
    std::string qualified_name(ScopeSymbolId id) const {
        if (!id) throw std::invalid_argument("root has no name");
        std::vector<ScopeSymbolId> chain;
        auto budget = limits_.lookup_steps;
        std::size_t bytes = 0;
        for (auto p = id; p; p = at(p).parent) {
            debit_local(budget);
            const auto n = at(p).name.size();
            if (n > limits_.input_bytes - bytes || limits_.input_bytes - bytes - n < 2)
                throw std::length_error("qualified name budget");
            bytes += n + 2;
            chain.push_back(p);
        }
        std::string result;
        result.reserve(bytes);
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) { result += "::"; result += at(*it).name; }
        return result;
    }
    void validate_complete() const { validate_complete_impl(nullptr); }
    // NodeId is the existing graph identity, not a new type descriptor.
    // Caller must supply the graph of the same translation unit.
    void validate_complete(const TypeGraph& graph) const { validate_complete_impl(&graph); }
private:
    void validate_complete_impl(const TypeGraph* graph) const {
        for (const auto& s : symbols_) {
            if (s.state != DeclarationState::Complete) throw std::logic_error("unfinished declaration");
            if (graph && s.node && *s.node >= graph->size()) throw std::out_of_range("type node");
        }
    }
    struct LookupResult {
        ScopeSymbolId found, first, owner;
        std::string folded;
        bool absolute;
    };
    LookupResult lookup_path(ScopeSymbolId scope, std::string_view path, std::size_t& budget,
                             bool annotation = false, AnnotationNameCase spelling = AnnotationNameCase::Exact) const {
        check_scope(scope, false);
        check_input(path);
        const bool absolute = path.substr(0, 2) == "::";
        if (absolute) path.remove_prefix(2);
        auto next = [&]() {
            debit(budget);
            const auto pos = path.find("::");
            auto name = idl_identifier(path.substr(0, pos));
            if (pos == std::string_view::npos) path = {};
            else { path.remove_prefix(pos + 2); if (path.empty()) throw std::invalid_argument("trailing scope separator"); }
            return name;
        };
        const auto first = next();
        const bool terminal_annotation = annotation && path.empty();
        const auto& first_names = terminal_annotation ? annotations_ : names_;
        const auto folded = idl_fold(first);
        auto owner = absolute ? 0 : scope;
        ScopeSymbolId found;
        for (;;) {
            debit(budget);
            const Key key{owner, folded};
            auto it = first_names.find(key);
            if (it != first_names.end()) { found = it->second; break; }
            if (!terminal_annotation && !absolute) {
                const auto intro = introduced_.find(key);
                if (intro != introduced_.end()) { found = intro->second; break; }
            }
            if (absolute || owner == 0) throw std::out_of_range("unknown name");
            owner = at(owner).parent;
        }
        if ((!terminal_annotation || spelling == AnnotationNameCase::Exact) && at(found).name != first)
            throw std::invalid_argument("reference case mismatch");
        const auto first_id = found;
        while (!path.empty()) {
            check_scope(found, false);
            const auto name = next();
            debit(budget);
            const bool last_annotation = annotation && path.empty();
            const auto& table = last_annotation ? annotations_ : names_;
            auto it = table.find({found, idl_fold(name)});
            if (it == table.end()) throw std::out_of_range("unknown qualified name");
            found = it->second;
            if ((!last_annotation || spelling == AnnotationNameCase::Exact) && at(found).name != name)
                throw std::invalid_argument("reference case mismatch");
        }
        return {found, first_id, owner, folded, absolute};
    }
    static bool is_aggregate(ScopeSymbolKind k) noexcept { return k == ScopeSymbolKind::Structure || k == ScopeSymbolKind::Union; }
    static bool is_type(ScopeSymbolKind k) noexcept {
        return is_aggregate(k) || k == ScopeSymbolKind::Type || k == ScopeSymbolKind::Alias ||
               k == ScopeSymbolKind::Enumeration || k == ScopeSymbolKind::Bitmask || k == ScopeSymbolKind::Bitset;
    }
    void check_scope(ScopeSymbolId id, bool declaring) const {
        const auto& s = at(id);
        if (s.kind == ScopeSymbolKind::Module) return;
        if (!is_aggregate(s.kind) || s.state == DeclarationState::Forward || (declaring && s.state != DeclarationState::Open))
            throw std::invalid_argument("not an available scope");
    }
    void check_input(std::string_view s) const { if (s.size() > limits_.input_bytes) throw std::length_error("name input budget"); }
    void check_budget(std::size_t n, std::size_t count = 1) const {
        auto remaining = limits_.entries;
        for (const auto used : {names_.size(), introduced_.size(), potential_.size(), annotations_.size(), annotation_redefinitions_}) {
            if (used > remaining) throw std::length_error("scope metadata budget");
            remaining -= used;
        }
        if (bytes_ > limits_.name_bytes || count > remaining ||
            (n && count > (limits_.name_bytes - bytes_) / n))
            throw std::length_error("scope metadata budget");
    }
    static void debit(std::size_t& n) {debit_validation_steps(n,1,"scope lookup budget");}
    static void debit_local(std::size_t& n) {if(!n)throw std::length_error("scope lookup budget");--n;}
    ScopeLimits limits_;
    std::size_t bytes_ = 0;
    std::size_t annotation_redefinitions_ = 0;
    std::vector<ScopeSymbol> symbols_;
    std::map<Key, ScopeSymbolId> names_, introduced_, potential_, annotations_;
    std::map<NodeId, ScopeSymbolId> nodes_;
    // One record per actual module symbol (plus root), bounded by scope entries.
    std::map<ScopeSymbolId, ModuleDefaultsRecord> module_defaults_;
};
} // namespace dds::xtypes::detail
