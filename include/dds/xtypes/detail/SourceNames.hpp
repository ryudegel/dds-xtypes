#pragma once
#include "ScopeRegistry.hpp"
#include "TypeArena.hpp"

namespace dds::xtypes::detail {
// Source-only IDL lexical checks. Imported/wire descriptors retain the
// TypeArena's independent name policy. All returned views borrow the spec
// or explicit token vector and must be consumed before either is mutated.
inline void source_name_debit(std::size_t& steps) {
    if (!steps) throw std::length_error("source member name budget");
    --steps;
}
template<class Spec>
inline const auto& source_local_members(const Spec& spec) {
    if constexpr (std::is_same_v<Spec, StructSpec>) return spec.members;
    else if constexpr (std::is_same_v<Spec, UnionSpec>) return spec.branches;
    else if constexpr (std::is_same_v<Spec, BitsetSpec>) return spec.fields;
    else return spec.flags;
}
template<class Spec>
inline void validate_inherited_source_names(const TypeArenaBuilder& arena, const Spec& spec,
    const std::unordered_set<std::string>& local, std::size_t& steps) {
    if constexpr (!std::is_same_v<Spec, BitmaskSpec>) {
        // Compare local names with all ancestor members. Ancestor descriptors
        // are already defined; do not copy their name sets or walk recursively.
        auto base = spec.base;
        std::unordered_set<NodeId> seen;
        while (base) {
            source_name_debit(steps);
            if (!seen.insert(*base).second) throw std::invalid_argument("source base cycle");
            const auto& type = arena.defined_at(*base);
            if (const auto* a = std::get_if<AliasSpec>(&type)) { base = a->base; continue; }
            const auto* parent = std::get_if<Spec>(&type);
            if (!parent) throw std::invalid_argument("incompatible source base kind");
            for (const auto& m : source_local_members(*parent)) {
                source_name_debit(steps);
                if (local.count(idl_fold(m.name))) throw std::invalid_argument("inherited source member name collision");
            }
            base = parent->base;
        }
    }
}
inline std::vector<std::string_view> source_member_tokens(const TypeArenaBuilder& arena,
    const TypeSpec& type, const std::vector<std::string>& explicit_tokens, std::size_t steps) {
    return std::visit([&](const auto& spec) -> std::vector<std::string_view> {
        using S = std::decay_t<decltype(spec)>;
        if constexpr (std::is_same_v<S, StructSpec> || std::is_same_v<S, UnionSpec> ||
                      std::is_same_v<S, BitsetSpec> || std::is_same_v<S, BitmaskSpec>) {
            const auto& members = source_local_members(spec);
            if (members.size() > steps) throw std::length_error("source member name budget");
            if (!explicit_tokens.empty() && explicit_tokens.size() != members.size())
                throw std::invalid_argument("source member token count");
            if constexpr (std::is_same_v<S, BitmaskSpec>)
                if (members.empty()) throw std::invalid_argument("empty source bitmask");
            std::vector<std::string_view> tokens;
            tokens.reserve(members.size());
            std::unordered_set<std::string> local;
            for (std::size_t i = 0; i < members.size(); ++i) {
                source_name_debit(steps);
                const auto& name = members[i].name;
                const std::string_view token = explicit_tokens.empty() ? name : explicit_tokens[i];
                // Existing resolved-name byte profile; one extra lexical escape
                // is allowed. Reject before allocating a folded/token copy.
                if (!valid_complete_name(name) || token.size() > max_name_bytes + 1 ||
                    idl_identifier(token) != name || !local.insert(idl_fold(name)).second)
                    throw std::invalid_argument("invalid or duplicate source member name");
                tokens.push_back(token);
            }
            validate_inherited_source_names(arena, spec, local, steps);
            return tokens;
        } else {
            if (!explicit_tokens.empty()) throw std::invalid_argument("member tokens on non-member type");
            return {};
        }
    }, type);
}
} // namespace dds::xtypes::detail
