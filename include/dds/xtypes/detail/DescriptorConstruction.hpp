// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DescriptorContext.hpp"
#include "TypeBuilderCore.hpp"

namespace dds::xtypes::detail {
// Internal construction options for Annex C fields absent from Tables 50/53.
// Not a public C++ mapping; collection names follow the explicit local policy.
struct DescriptorConstructionOptions {
    AggregateExt extensibility=AggregateExt::Appendable;
    bool nested=false;
};
struct MemberConstructionOptions {
    bool key=false,optional=false,must_understand=false,shared=false;
    TryConstruct try_construct=TryConstruct::Discard;
};
inline DescriptorPropertyCheck check_type_descriptor_options(Kind kind,DescriptorConstructionOptions options) noexcept {
    using C=DescriptorPropertyCheck;
    if (options.extensibility!=AggregateExt::Final && options.extensibility!=AggregateExt::Appendable &&
        options.extensibility!=AggregateExt::Mutable) return C::Invalid;
    if (kind==Kind::Structure || kind==Kind::Union) return C::ValidSubset;
    if (kind==Kind::Enum || kind==Kind::Bitmask) {
        if (options.extensibility==AggregateExt::Mutable) return C::Invalid;
        return options.nested?C::Unsupported:C::ValidSubset;
    }
    // No storage for these options on other kinds; report the gap.
    return options.nested || options.extensibility!=AggregateExt::Appendable?C::Unsupported:C::ValidSubset;
}
inline DescriptorPropertyCheck check_member_descriptor_options(Kind owner,MemberConstructionOptions options) noexcept {
    using C=DescriptorPropertyCheck;
    if (options.try_construct!=TryConstruct::Discard && options.try_construct!=TryConstruct::UseDefault &&
        options.try_construct!=TryConstruct::Trim) return C::Invalid;
    if (owner==Kind::Structure) return options.key && options.optional?C::Invalid:C::ValidSubset;
    if (owner==Kind::Union) return options.key || options.optional || options.must_understand?C::Invalid:C::ValidSubset;
    if (owner==Kind::Annotation) return options.key || options.optional || options.must_understand || options.shared ||
        options.try_construct!=TryConstruct::Discard?C::Invalid:C::ValidSubset;
    return options.key || options.optional || options.must_understand || options.shared ||
        options.try_construct!=TryConstruct::Discard?C::Unsupported:C::ValidSubset;
}
// 상속된 구조체의 새 멤버는 자체 key를 선언할 수 없다. 조회와 편집에서 같은 판정을 사용한다.
inline bool permits_member_key(const TypeSpec& owner,MemberConstructionOptions options) noexcept {
    const auto* structure=std::get_if<StructSpec>(&owner);
    return !options.key || !structure || !structure->base;
}
// A single local assessment for status/out, exception, and construction paths.
// This does not validate all contextual sibling or owner identity constraints.
DescriptorPropertyCheck check_member_descriptor_properties(const MemberDescriptorProperties& d,
        MemberConstructionOptions options,Kind owner,bool adding,std::size_t steps=3000000);
// Table 12 requires a derived structure to match its base extensibility.
// Share the contextual check between construction and both bindings.
DescriptorPropertyCheck check_type_descriptor_context_with_name(const TypeDescriptorProperties& d,
        DescriptorConstructionOptions options,std::string_view effective_name,std::size_t steps);
inline DescriptorPropertyCheck check_type_descriptor_context(const TypeDescriptorProperties& d,
        DescriptorConstructionOptions options,std::size_t steps=1000000) {
    return check_type_descriptor_context_with_name(d,options,d.name,steps);
}
class UnsupportedDescriptorConstruction : public std::logic_error {
public:
    UnsupportedDescriptorConstruction():std::logic_error("descriptor construction not supported") {}
};
inline TypeRef materialize_descriptor_link(const DescriptorTypeLink& link,ArenaLimits limits) {
    if (!link.valid() || !link.present()) throw std::invalid_argument("descriptor type link");
    return link.type?link.type:TypeBuilderFactoryCore::get_primitive_type(*link.implicit,limits);
}
std::unique_ptr<TypeBuilderCore> create_descriptor_builder(const TypeDescriptorProperties& d,ArenaLimits limits,
        DescriptorConstructionOptions options={});
void add_descriptor_member(TypeBuilderCore& builder,const MemberDescriptorProperties& d,ArenaLimits limits,
        MemberConstructionOptions options={});
} // namespace dds::xtypes::detail
