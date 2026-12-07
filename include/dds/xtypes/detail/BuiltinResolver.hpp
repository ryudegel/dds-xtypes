#pragma once
#include "TypeArena.hpp"
#include "ScopeDefaults.hpp"

namespace dds::xtypes::detail {
struct AggregateAnnotations {
    // Frontend normalizes shortcuts to this field and diagnoses duplicates.
    std::optional<AggregateExt> extensibility;
    AnnotationSetting<AutoId> autoid;
    AnnotationSetting<bool> nested;
};
struct ResolvedAggregateAnnotations {
    AggregateExt ext;
    AutoId autoid;
    bool nested;
};
inline ResolvedAggregateAnnotations resolve_aggregate_annotations(const AggregateAnnotations& a,
    ScopeDefaults scope = {}, AggregateExt default_ext = AggregateExt::Appendable) {
    const auto ext = a.extensibility.value_or(default_ext);
    if (ext != AggregateExt::Final && ext != AggregateExt::Appendable && ext != AggregateExt::Mutable)
        throw std::invalid_argument("invalid extensibility");
    return {ext, resolve_autoid(a.autoid, scope.autoid), a.nested.resolve(scope.nested, true)};
}
inline CollectionFlags resolve_collection_flags(const AnnotationSetting<TryConstruct>& action = {},
                                                const AnnotationSetting<bool>& external = {}) {
    const auto resolved = action.resolve(TryConstruct::Discard, TryConstruct::UseDefault);
    validate_try_construct(resolved);
    return {resolved, external.resolve(false, true)};
}
struct StructMemberDeclaration {
    std::string name;
    NodeId type;
    std::optional<std::uint32_t> id;
    AnnotationSetting<std::string> hashid;
    AnnotationSetting<bool> key, optional, must_understand, external, non_serialized;
    AnnotationSetting<TryConstruct> try_construct;
};
// Resolved source declarations only. Caller supplies actual base-chain IDs in
// declaration order. TypeArena independently validates references, inheritance,
// collisions and key shape at freeze. No parser or wire projection here.
inline StructSpec resolve_struct(std::string name, std::optional<NodeId> base,
    const std::vector<std::uint32_t>& inherited_ids,
    const std::vector<StructMemberDeclaration>& members,
    const AggregateAnnotations& annotations = {}, ScopeDefaults scope = {},
    MemberIdRange range = MemberIdRange::StrictV13,
    AggregateExt default_ext = AggregateExt::Appendable) {
    if (!valid_complete_name(name) || (!base && !inherited_ids.empty()))
        throw std::invalid_argument("invalid structure declaration");
    const auto a = resolve_aggregate_annotations(annotations, scope, default_ext);
    std::vector<MemberIdInput> inputs;
    inputs.reserve(members.size());
    for (const auto& m : members) {
        std::optional<std::string> hash;
        if (m.hashid.present()) hash = m.hashid.argument().value_or(std::string{});
        inputs.push_back({m.name, m.id, std::move(hash)});
    }
    const auto ids = assign_member_ids(a.autoid, inherited_ids, inputs, range);
    StructSpec result{std::move(name), a.ext, base, {}, a.nested, a.autoid};
    result.members.reserve(members.size());
    for (std::size_t i = 0; i < members.size(); ++i) {
        const auto& m = members[i];
        const bool key = m.key.resolve(false, true);
        const bool optional = m.optional.resolve(false, true);
        const bool non_serialized = m.non_serialized.resolve(false, true);
        const bool must_understand = m.must_understand.resolve(key, true);
        if (key && (optional || non_serialized || !must_understand || base))
            throw std::invalid_argument("conflicting key annotation");
        const auto flags = resolve_collection_flags(m.try_construct, m.external);
        result.members.push_back({ids[i], m.name, m.type, key, optional, must_understand,
                                  flags.external, flags.try_construct, non_serialized});
    }
    return result;
}
} // namespace dds::xtypes::detail
