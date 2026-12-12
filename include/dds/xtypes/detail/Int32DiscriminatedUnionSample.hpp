#pragma once

#include "ScalarSample.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>

namespace dds::xtypes::detail {

// Native union value with one Int32 discriminator and a scalar active branch.
class Int32DiscriminatedUnionSample final {
public:
    struct BranchId { std::uint32_t value; };

    explicit Int32DiscriminatedUnionSample(TypeRef type,std::int32_t discriminator,
            std::optional<ScalarSampleValue> initial={},std::size_t steps=1000000)
        : type_(std::move(type)) {
        const auto member=TypeView(type_).get_discriminator(steps);
        if (!member || TypeView(member->get_type().resolve_alias(steps)).get_kind()!=Kind::Int32)
            throw std::invalid_argument("Int32 union discriminator required");
        select(discriminator,initial,steps);
    }

    TypeRef model_type() const { return type_; }
    std::int32_t discriminator() const noexcept { return discriminator_; }
    std::size_t item_count() const noexcept { return branch_?2u:1u; }

    std::optional<BranchId> active_branch() const noexcept {
        return branch_?std::optional<BranchId>{branch_->id}:std::nullopt;
    }
    std::optional<ScalarSampleValue> read_branch() const noexcept {
        return branch_?std::optional<ScalarSampleValue>{branch_->value}:std::nullopt;
    }

    void select(std::int32_t discriminator,std::optional<ScalarSampleValue> supplied={},
                std::size_t steps=1000000) {
        const auto member=TypeView(type_).select_union_member(std::int64_t{discriminator},steps);
        if (!member) {
            if (supplied) throw std::invalid_argument("union discriminator selects no branch");
            branch_.reset();
        } else {
            const BranchId id{member->get_id().value()};
            if (supplied || !branch_ || branch_->id.value!=id.value) {
                const auto kind=ScalarSample::value_kind(member->get_type(),steps);
                const auto value=supplied?ScalarSample::validated(kind,*supplied):
                    ScalarSample::require_default(ScalarSample::declared_default(kind,member->default_selection_with_budget(steps)));
                branch_=Branch{id,kind,value};
            }
        }
        discriminator_=discriminator;
    }

    void write_branch(BranchId id,ScalarSampleValue value) {
        if (!branch_ || branch_->id.value!=id.value)
            throw std::invalid_argument("union branch is not active");
        branch_->value=ScalarSample::validated(branch_->kind,value);
    }

private:
    struct Branch { BranchId id; Kind kind; ScalarSampleValue value; };

    TypeRef type_;
    std::int32_t discriminator_=0;
    std::optional<Branch> branch_;
};

} // namespace dds::xtypes::detail
