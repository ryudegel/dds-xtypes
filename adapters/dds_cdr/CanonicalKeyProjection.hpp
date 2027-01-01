// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicCodec.hpp"
#include <dds/xtypes/detail/KeyHash.hpp>
#include <array>

namespace dds::xtypes::detail {
// §7.6.8의 canonical KeyHash projection. 원본 immutable layout의 slot만 참조한다.
class CanonicalKeyProjection final {
public:
    // 선택된 원본 slot과 실제 해소 child node를 함께 보존한다.
    struct Entry {MemberId id;LayoutAddress address;PrimitiveWirePlan leaf;std::size_t depth,max_units;std::uint32_t child_node;};
    // canonical PLAIN_CDR2 BE + MemberId 오름차순. root keyless는 별도 상태.
    static Status lower(const ValueLayout& layout,std::size_t byte_limit,OperationBudget& budget,
                        CanonicalKeyProjection& out) noexcept;
    // 이미 TX/RX에서 lowering한 동일 native IR을 재사용한다. schema-only
    // 의미 projection은 별도 bind 계약 확정 전 주소를 발행하지 않는다.
    static Status lower(const SerializationIR& ir,std::size_t byte_limit,OperationBudget& budget,
                        CanonicalKeyProjection& out) noexcept;
    explicit operator bool()const noexcept{return bool(state_);}
    bool keyless()const noexcept{return state_ && !state_->graph && state_->entries.empty();}
    std::size_t maximum_size()const noexcept{return state_?state_->maximum:0;}
    bool unbounded()const noexcept{return state_ && state_->unbounded;}
    SerializationIR ir()const noexcept{return state_?state_->source_ir:SerializationIR{};}
    ValueLayout layout()const noexcept{return state_?state_->layout:ValueLayout{};}
private:
    friend class BoundKeyHash;
    struct State {
        ValueLayout layout;
        SerializationIR source_ir;
        std::vector<Entry> entries;
        std::size_t maximum=0,byte_limit=0;
        bool variable=false,unbounded=false;
        WirePlan graph;
    };
    static constexpr std::size_t max_depth=graph_stack_limit;
    struct BudgetFailure{};
    static Status lower_graph(const SerializationIR&,OperationBudget&,State&);
    static Status append_structure(const SerializationIR& ir,std::uint32_t node,std::size_t depth,
                                   OperationBudget& budget,State& state);
    std::shared_ptr<const State> state_;
};
// projection과 size proof는 immutable snapshot으로 함께 보유한다.
// caller가 hash mode/maximum을 임의 전달하는 경로를 제공하지 않는다.
class BoundKeyHash final {
public:
    BoundKeyHash() noexcept=default;
    static Status bind(const CanonicalKeyProjection& projection,const ValueLayout& layout,
                       OperationBudget& budget,BoundKeyHash& out) noexcept {
        if(!projection || !layout || projection.layout().identity()!=layout.identity())return Status::InvalidArgument;
        if(projection.keyless())return Status::Precondition;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        BoundKeyHash next;next.projection_=projection;out=std::move(next);return Status::Ok;
    }
    explicit operator bool()const noexcept{return bool(projection_);}
    std::size_t maximum_size()const noexcept{return projection_.maximum_size();}
    bool unbounded()const noexcept{return projection_.unbounded();}
    // A valid binding never contains an unknown proof. The legacy numeric
    // accessor returns zero for an unbounded declaration, never a byte cap.
    std::optional<std::size_t> declared_maximum()const noexcept {
        return unbounded()?std::nullopt:std::optional<std::size_t>{maximum_size()};
    }
    bool uses_md5()const noexcept{return projection_ && key_hash_uses_md5(declared_maximum());}
    // 원래 불변 layout과 같은 실행 binding인지 확인한다. 타입 이름/hash만으로 대체하지 않는다.
    bool matches_layout(const ValueLayout& layout)const noexcept {
        return projection_ && layout && projection_.layout().identity()==layout.identity();
    }
    Status calculate(const NativeData& sample,OperationBudget& budget,KeyHash& out)const noexcept;
private:
    template<class Visitor>
    static Status visit(const CanonicalKeyProjection::State& projection,const ConstBoundAccess& access,
                        OperationBudget& budget,Visitor&& visitor);
    CanonicalKeyProjection projection_;
};
}
