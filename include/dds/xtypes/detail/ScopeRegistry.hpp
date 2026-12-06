#pragma once
#include "TypeGraph.hpp"
#include <map>
#include <string>
#include <string_view>

namespace dds::xtypes::detail {
// IDL source identities only. Do not hash the escaped token or the folded key.
inline bool idl_alpha(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
inline std::string idl_fold(std::string_view s) {
    std::string result(s);
    for (auto& c : result) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
    return result;
}
inline std::string idl_identifier(std::string_view token) {
    const bool escaped = !token.empty() && token.front() == '_';
    if (escaped) token.remove_prefix(1);
    if (token.empty() || !idl_alpha(token.front())) throw std::invalid_argument("IDL identifier");
    for (auto c : token)
        if (!idl_alpha(c) && !(c >= '0' && c <= '9') && c != '_')
            throw std::invalid_argument("IDL identifier");
    constexpr std::string_view keywords = " abstract any alias attribute bitfield bitmask bitset boolean case char component connector const consumes context custom default double exception emits enum eventtype factory false finder fixed float getraises home import in inout interface local long manages map mirrorport module multiple native object octet oneway out primarykey private port porttype provides public publishes raises readonly setraises sequence short string struct supports switch true truncatable typedef typeid typename typeprefix unsigned union uses valuebase valuetype void wchar wstring int8 uint8 int16 int32 int64 uint16 uint32 uint64 ";
    if (!escaped && keywords.find(" " + idl_fold(token) + " ") != std::string_view::npos)
        throw std::invalid_argument("IDL keyword");
    return std::string(token);
}
using ScopeSymbolId = std::size_t;
enum class ScopeSymbolKind { Module, Structure, Union, Type, Other, Constant };
enum class DeclarationState { Forward, Open, Complete };
struct ScopeLimits { std::size_t entries, name_bytes, input_bytes, lookup_steps; };
struct ScopeSymbol {
    ScopeSymbolId parent;
    std::string name;
    ScopeSymbolKind kind;
    std::optional<NodeId> node;
    DeclarationState state;
};
// Translation-unit registry; the caller owns source order and arena reservation.
// Scope and symbol indices share a space; only modules and aggregates are scopes.
class ScopeRegistry final {
    using Key = std::pair<ScopeSymbolId, std::string>;
public:
    explicit ScopeRegistry(ScopeLimits limits) : limits_(limits) {
        symbols_.push_back({0, "", ScopeSymbolKind::Module, {}, DeclarationState::Complete});
    }
    const ScopeSymbol& at(ScopeSymbolId id) const { return symbols_.at(id); }
    std::size_t size() const noexcept { return symbols_.size(); }
    std::optional<ScopeSymbolId> symbol_for(NodeId node) const {
        auto it = nodes_.find(node);
        return it == nodes_.end() ? std::nullopt : std::optional<ScopeSymbolId>(it->second);
    }
    ScopeSymbolId declare(ScopeSymbolId parent, std::string_view token, ScopeSymbolKind kind,
                          std::optional<NodeId> node = {}, bool forward = false) {
        check_scope(parent, true);
        check_input(token);
        const auto name = idl_identifier(token);
        const auto folded = idl_fold(name);
        const bool aggregate = is_aggregate(kind);
        if (kind != ScopeSymbolKind::Module && !aggregate && kind != ScopeSymbolKind::Type && kind != ScopeSymbolKind::Other && kind != ScopeSymbolKind::Constant)
            throw std::invalid_argument("symbol kind");
        if (node.has_value() != (aggregate || kind == ScopeSymbolKind::Type) || (forward && !aggregate))
            throw std::invalid_argument("symbol node/state");
        if (parent && idl_fold(at(parent).name) == folded) throw std::invalid_argument("scope name collision");
        const Key key{parent, folded};
        if (introduced_.count(key)) throw std::invalid_argument("introduced name collision");
        if (is_type(kind) && potential_.count(key)) throw std::invalid_argument("potential scope collision");
        if (auto it = names_.find(key); it != names_.end()) {
            auto& old = symbols_.at(it->second);
            if (old.name != name || old.kind != kind || old.node != node)
                throw std::invalid_argument("declaration collision");
            if (kind == ScopeSymbolKind::Module) return it->second;
            if (!aggregate || old.state != DeclarationState::Forward)
                throw std::invalid_argument("duplicate declaration");
            if (!forward) old.state = DeclarationState::Open;
            return it->second;
        }
        if (node && nodes_.count(*node)) throw std::invalid_argument("duplicate node binding");
        check_budget(name.size());
        const auto id = symbols_.size();
        symbols_.push_back({parent, name, kind, node, forward ? DeclarationState::Forward :
                            aggregate ? DeclarationState::Open : DeclarationState::Complete});
        try {
            names_.emplace(key, id);
            if (node) nodes_.emplace(*node, id);
        } catch (...) { names_.erase(key); symbols_.pop_back(); throw; }
        bytes_ += name.size();
        return id;
    }
    void finish(ScopeSymbolId id) {
        auto& s = symbols_.at(id);
        if (!is_aggregate(s.kind) || s.state != DeclarationState::Open)
            throw std::logic_error("not open aggregate");
        s.state = DeclarationState::Complete;
    }
    // Lookup follows source order; a failed lookup does not introduce a name.
    ScopeSymbolId resolve(ScopeSymbolId scope, std::string_view path, bool introduce = true) {
        auto budget = limits_.lookup_steps;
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
            if (is_type(kind) || kind == ScopeSymbolKind::Constant) {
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
    // Observation only: never introduces a name or a potential-scope guard.
    ScopeSymbolId lookup(ScopeSymbolId scope, std::string_view path) const {
        auto budget = limits_.lookup_steps;
        return lookup_path(scope, path, budget).found;
    }
    std::string qualified_name(ScopeSymbolId id) const {
        if (!id) throw std::invalid_argument("root has no name");
        std::vector<ScopeSymbolId> chain;
        auto budget = limits_.lookup_steps;
        std::size_t bytes = 0;
        for (auto p = id; p; p = at(p).parent) {
            debit(budget);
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
    void validate_complete() const {
        for (const auto& s : symbols_)
            if (s.state != DeclarationState::Complete) throw std::logic_error("unfinished declaration");
    }
    // NodeId is the existing graph identity, not a new type descriptor.
    // Caller must supply the graph of the same translation unit.
    void validate_complete(const TypeGraph& graph) const {
        for (const auto& s : symbols_) {
            if (s.state != DeclarationState::Complete) throw std::logic_error("unfinished declaration");
            if (s.node && *s.node >= graph.size()) throw std::out_of_range("type node");
        }
    }
private:
    struct LookupResult {
        ScopeSymbolId found, first, owner;
        std::string folded;
        bool absolute;
    };
    LookupResult lookup_path(ScopeSymbolId scope, std::string_view path, std::size_t& budget) const {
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
        const auto folded = idl_fold(first);
        auto owner = absolute ? 0 : scope;
        ScopeSymbolId found;
        for (;;) {
            debit(budget);
            const Key key{owner, folded};
            auto it = names_.find(key);
            auto intro = introduced_.find(key);
            if (it != names_.end()) { found = it->second; break; }
            if (!absolute && intro != introduced_.end()) { found = intro->second; break; }
            if (absolute || owner == 0) throw std::out_of_range("unknown name");
            owner = at(owner).parent;
        }
        if (at(found).name != first) throw std::invalid_argument("reference case mismatch");
        const auto first_id = found;
        while (!path.empty()) {
            check_scope(found, false);
            const auto name = next();
            debit(budget);
            auto it = names_.find({found, idl_fold(name)});
            if (it == names_.end()) throw std::out_of_range("unknown qualified name");
            found = it->second;
            if (at(found).name != name) throw std::invalid_argument("reference case mismatch");
        }
        return {found, first_id, owner, folded, absolute};
    }
    static bool is_aggregate(ScopeSymbolKind k) noexcept { return k == ScopeSymbolKind::Structure || k == ScopeSymbolKind::Union; }
    static bool is_type(ScopeSymbolKind k) noexcept { return is_aggregate(k) || k == ScopeSymbolKind::Type; }
    void check_scope(ScopeSymbolId id, bool declaring) const {
        const auto& s = at(id);
        if (s.kind == ScopeSymbolKind::Module) return;
        if (!is_aggregate(s.kind) || s.state == DeclarationState::Forward || (declaring && s.state != DeclarationState::Open))
            throw std::invalid_argument("not an available scope");
    }
    void check_input(std::string_view s) const { if (s.size() > limits_.input_bytes) throw std::length_error("name input budget"); }
    void check_budget(std::size_t n, std::size_t count = 1) const {
        const auto remaining = limits_.entries - names_.size() - introduced_.size() - potential_.size();
        if (count > remaining || (n && count > (limits_.name_bytes - bytes_) / n))
            throw std::length_error("scope metadata budget");
    }
    static void debit(std::size_t& n) { if (!n) throw std::length_error("scope lookup budget"); --n; }
    ScopeLimits limits_;
    std::size_t bytes_ = 0;
    std::vector<ScopeSymbol> symbols_;
    std::map<Key, ScopeSymbolId> names_, introduced_, potential_;
    std::map<NodeId, ScopeSymbolId> nodes_;
};
} // namespace dds::xtypes::detail
