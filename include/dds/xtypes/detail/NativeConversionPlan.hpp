// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "NativeSchema.hpp"
#include "WireAssignability.hpp"
#include <array>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class NativeConversionPlan final {
public:
    enum class Action {Copy,CheckStringLength,CheckEnumDomain,DefaultMissing,RejectIfPresent,Structure,Collection,Union,Bitset};
    struct Step {
        std::optional<MemberId> member;
        std::optional<LayoutAddress> target,source;
        Kind kind;
        Action action;
        std::optional<std::uint32_t> target_bound;
        TryConstruct on_failure;
        bool key;
        bool optional=false;
        bool guarded=false; // subtree contains a writer-only optional MU check
        std::uint32_t target_node=0,source_node=0;
        std::vector<Step> children{};
        std::vector<std::uint32_t> bit_positions{};
        std::vector<std::int32_t> enum_values{};
        std::size_t ancestor_distance=0;
        std::optional<MemberId> writer_member{};
        TryConstruct discriminator_policy=TryConstruct::Discard;
    };

    explicit operator bool() const noexcept {return bool(state_);}
    struct Context {std::uint32_t target_root,source_root;std::optional<RepresentationId> writer_encoding;};
    std::uint32_t root() const noexcept {return target().root();}
    Context context() const noexcept {
        return {root(),source().root(),state_?state_->writer_encoding:std::nullopt};
    }
    ValueLayout target() const noexcept {return state_?state_->target:ValueLayout{};}
    ValueLayout source() const noexcept {return state_?state_->source:ValueLayout{};}
    const std::vector<Step>* steps() const & noexcept {return state_?&state_->steps:nullptr;}
    const std::vector<Step>* steps() const && =delete;

    // Native의 정확한 두 layout을 고정한다. copy 동작과 대상 owner의 실패
    // 정책은 분리하며 wire/evidence의 불확정 verdict는 실행 계획이 될 수 없다.
    static Status make(const ValueLayout& target,const ValueLayout& source,
                       OperationBudget& budget,NativeConversionPlan& out,
                       std::optional<RepresentationId> writer_encoding={}) noexcept;

private:
    friend class NativeConversion;
    struct State {bool graph=false;ValueLayout target,source;std::vector<Step> steps;std::optional<RepresentationId> writer_encoding;};

    struct Path {
        std::array<std::pair<std::uint32_t,std::uint32_t>,64> pairs{};
        std::optional<RepresentationId> encoding;
        bool has_guards=false;
    };
    static Status structure_steps(const ValueLayout& target,const ValueLayout& source,
                                  const WireSchema& to,const WireSchema& from,
                                  std::uint32_t r,std::uint32_t w,std::size_t level,bool writer_receive,
                                  OperationBudget& budget,std::vector<Step>& out,Path& path,std::size_t& distance,bool key_context=false);

    static Status compound_step(const ValueLayout& target,const ValueLayout& source,
                                const WireSchema& to,const WireSchema& from,Step& item,
                                std::size_t level,bool writer_receive,OperationBudget& budget,Path& path);

    static Status leaf_step(const WireSchemaNode& reader,const WireSchemaNode& writer,
                            Step& item,OperationBudget& budget,bool require_fit=false);
    static Step step(const WireSchemaNode& leaf,std::optional<MemberId> member,
                     std::optional<LayoutAddress> to,std::optional<LayoutAddress> from,
                     TryConstruct failure,bool key) noexcept;

    static Status resolve(const WireSchema& schema,std::uint32_t& index,OperationBudget& budget) noexcept;

    std::shared_ptr<const State> state_;
};

} // namespace dds::xtypes::detail
