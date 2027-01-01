// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "OperationBudget.hpp"
#include "TypeView.hpp"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// 표본 안의 현재 노출 순서. 선언 순서 및 저장 슬롯 주소와 독립적이다.
struct SampleIndex { std::uint64_t value; };

class StructureSampleIndexView final {
public:
    using SlotIndex=StructureSlotLayout::SlotIndex;

    // 현재 표본의 노출 여부와 정렬 순서를 저장소가 제공한다. 뷰는 원본
    // 표본에서 값을 읽거나 존재 여부를 추론하지 않으며 schema snapshot만 보유한다.
    StructureSampleIndexView(const StructureSlotLayout& schema,
            const std::vector<SlotIndex>& visible,std::size_t max_items=100000,std::size_t steps=1000000)
        : type_(schema.model_type()) {
        if (visible.size()>max_items || visible.size()>steps)
            throw std::length_error("structure sample index budget");
        if (visible.size()>schema.slot_count())
            throw std::invalid_argument("structure sample item count");
        // 임의 순서 스냅샷만 역방향 map을 생성한다.
        by_slot_.emplace();
        for (std::size_t i=0;i<visible.size();++i) {
            const auto slot=visible[i].value;
            if (slot>=schema.slot_count()) throw std::out_of_range("structure sample slot");
            if (!by_slot_->emplace(slot,i).second)
                throw std::invalid_argument("duplicate structure sample slot");
        }
        slots_=visible;
    }

    // 선언 슬롯 순서로 정렬된 목록은 단일 vector의 소유권만 인수한다.
    // 범위·중복·순서 검사 후에만 스냅샷을 발행하며 역방향 map을 생성하지 않는다.
    static StructureSampleIndexView from_ordered_slots(const StructureSlotLayout& schema,
            std::vector<SlotIndex>&& visible,std::size_t max_items=100000,std::size_t steps=1000000) {
        if (visible.size()>max_items || visible.size()>steps)
            throw std::length_error("structure sample index budget");
        if (visible.size()>schema.slot_count())
            throw std::invalid_argument("structure sample item count");
        for (std::size_t i=0;i<visible.size();++i) {
            if (visible[i].value>=schema.slot_count()) throw std::out_of_range("structure sample slot");
            if (i && visible[i-1].value>=visible[i].value)
                throw std::invalid_argument("structure sample slot order");
        }
        return StructureSampleIndexView(schema.model_type(),std::move(visible),OrderedSlots{});
    }

    bool matches_schema(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    std::size_t size() const noexcept { return slots_.size(); }
    SlotIndex slot_at(SampleIndex index) const {
        if (index.value>=slots_.size()) throw std::out_of_range("structure sample index");
        return slots_[static_cast<std::size_t>(index.value)];
    }
    std::optional<SampleIndex> find_index(SlotIndex slot) const {
        // 정렬 스냅샷은 이진 탐색하고 임의 순서 스냅샷은 기존 map을 사용한다.
        if (!by_slot_) {
            const auto found=std::lower_bound(slots_.begin(),slots_.end(),slot,
                [](SlotIndex left,SlotIndex right) { return left.value<right.value; });
            if (found==slots_.end() || found->value!=slot.value) return {};
            return SampleIndex{static_cast<std::uint64_t>(found-slots_.begin())};
        }
        const auto found=by_slot_->find(slot.value);
        if (found==by_slot_->end()) return {};
        return SampleIndex{static_cast<std::uint64_t>(found->second)};
    }
private:
    struct OrderedSlots {};
    StructureSampleIndexView(TypeRef type,std::vector<SlotIndex>&& slots,OrderedSlots)
        : type_(std::move(type)),slots_(std::move(slots)) {}
    TypeRef type_;
    std::vector<SlotIndex> slots_;
    // MSVC의 빈 map 제어 노드 할당도 피하도록 정렬 경로에서는 생성 자체를 생략한다.
    std::optional<std::map<std::size_t,std::size_t>> by_slot_;
};

// 가변 컬렉션에서 현재 표본의 순서 위치와 성장 한계를 계산한다.
// 값 저장소가 현재 크기 및 순서를 제공하며, 이 뷰는 표본 수명이나 epoch를 소유하지 않는다.
class VariableCollectionIndexLayout final {
public:
    using SampleIndex=dds::xtypes::detail::SampleIndex;

    explicit VariableCollectionIndexLayout(TypeRef type,std::uint64_t sample_size,
            std::uint64_t max_elements=(std::numeric_limits<std::uint64_t>::max)(),
            std::size_t steps=1000000)
        : type_(std::move(type)),resolved_(type_.resolve_alias(steps)),size_(sample_size),
          limit_(variable_collection_element_limit(resolved_.spec(),max_elements)) {
        if (size_>limit_) throw std::length_error("variable collection item limit");
    }

    TypeRef model_type() const { return type_; }
    TypeDescriptorView descriptor() const { return TypeDescriptorView(resolved_); }
    bool belongs_to(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    std::uint64_t size() const noexcept { return size_; }
    std::uint64_t element_limit() const noexcept { return limit_; }
    bool contains(SampleIndex index) const noexcept { return index.value<size_; }
    bool can_grow() const noexcept { return size_<limit_; }

    // 문자열과 시퀀스의 내부 0-based 자리만 계산한다. Map 삽입 위치는 키가 결정한다.
    std::optional<SampleIndex> append_index() const {
        if (!can_grow() || std::holds_alternative<MapSpec>(resolved_.spec())) return {};
        return SampleIndex{size_};
    }
private:
    TypeRef type_,resolved_;
    std::uint64_t size_,limit_;
};

// Layout 주소는 특정 immutable layout 안에서만 유효하다.
// node/slot은 TypeArena NodeId 및 DDS MemberId와 동일한 번호 체계가 아니다.
struct LayoutAddress { std::uint64_t layout_id; std::uint32_t node; std::uint32_t slot; };
struct LayoutMemberDeclaration {TypeRef owner;std::size_t index=0;};
struct LayoutSlot {
    MemberId member;
    std::uint32_t declaration_index,slot,child;
    bool optional,key;
};
struct BitfieldSlot { MemberId member; std::uint32_t offset,width; Kind holder; };
struct LayoutNode {
    Kind kind=Kind::None;
    std::vector<LayoutSlot> slots;
    std::vector<BitfieldSlot> bitfields;
    std::vector<std::uint32_t> dimensions;
    std::uint64_t bound=0;
    std::optional<std::uint32_t> element,key,discriminator,related;
};

/**
 * @brief 하나의 기존 TypeRef로부터 접근용 불변 배치 그래프를 구성한다.
 * @note TypeArena의 선언/metadata가 원본 권한이며 Layout은 값 저장 계획만 보유한다.
 *       동일 Arena 노드를 한 번만 등록하며 재귀 참조는 인덱스로 연결한다.
 *       타입의 유효한 표현과 실제 NativeData 생성/와이어 지원은 별개다.
 */
class ValueLayout final {
public:
    ValueLayout() noexcept=default;

    /**
     * @brief 도달 가능한 값 타입의 배치 계획을 구성하고 성공 시에만 out을 교체한다.
     * @param type 검증되어 발행된 TypeRef
     * @param budget 전체 호출의 누적 작업량 (실패 시에도 성공 차감은 유지)
     * @param out 결과 layout; 실패하면 기존 handle을 보존
     * @return Ok, InvalidArgument, Unsupported, BudgetExceeded, LimitExceeded,
     *         NoMemory 또는 Error
     * @note 그래프는 반복 순회하므로 재귀 타입을 값 인스턴스로 전개하지 않는다.
     *       Bitset은 native 위치 접근용 extent만 기록하며 MemberId 및 annotation 값 타입은 미지원.
     */
    static Status compile(const TypeRef& type,OperationBudget& budget,ValueLayout& out) noexcept;

    /**
     * @brief root 선언의 멤버 ID를 해당 layout의 dense slot 주소로 변환한다.
     * @note alias는 해소하지만 ID 및 선언 순서는 변경하지 않는다.
     *       Union discriminator는 별도 selector이며 branch slot으로 만들지 않는다.
     *       실패 시 out은 변경하지 않는다.
     */
    Status resolve_declared(MemberId member,LayoutAddress& out) const noexcept;

    // 동일 불변 layout의 alias chain만 해소한다. 실패 시 index는 보존한다.
    // 선언 provenance가 필요한 호출은 원본 TypeRef도 별도로 대조한다.
    Status resolve_alias(std::uint32_t& index,OperationBudget& budget) const noexcept;

    // 어느 구조체 node에서 보는 MemberId인지 명시한다. alias가 있으면 동일 layout 안에서만 해소한다.
    // 결과는 layout slot이며, 해당 값 instance에 실제로 접근할 수 있는지는 DAT가 따로 검사한다.
    Status resolve_structure_member(std::uint32_t node,MemberId id,OperationBudget& budget,
                                    LayoutAddress& out) const noexcept;

    // 현재 layout의 구조체 slot에서 실제 선언 type과 local index를 조회한다.
    // 전달된 숫자 주소가 다른 layout을 가리키거나 slot이 없으면 출력을 유지한다.
    Status structure_member_declaration(LayoutAddress address,OperationBudget& budget,
                                        LayoutMemberDeclaration& out) const noexcept;

    // 복사된 handle은 동일 불변 layout과 TypeRef를 공유한다.
    TypeRef model_type() const noexcept { return state_?state_->model:TypeRef{}; }
    std::uint64_t identity() const noexcept { return state_?state_->layout_id:0; }
    bool root_keyed() const noexcept { return state_ && state_->root_keyed; }
    std::uint32_t root() const noexcept { return state_?state_->root:0; }
    // 동일 Kind만으로 선언 provenance를 판단하지 않는다.
    // 원래 arena/metadata snapshot 및 해당 layout node의 원본 NodeId가 모두 같아야 한다.
    bool matches_declared_node(std::uint32_t node,const TypeRef& declared) const noexcept {
        return state_ && declared && node<state_->model_nodes.size() &&
            state_->model.arena()==declared.arena() &&
            state_->model.metadata()==declared.metadata() &&
            state_->model_nodes[node]==declared.node();
    }
    // 임시 handle에서 raw vector를 빌릴 수 없다. lvalue의 snapshot 수명 내에서만 사용한다.
    const std::vector<LayoutNode>* nodes() const & noexcept { return state_?&state_->nodes:nullptr; }
    const std::vector<LayoutNode>* nodes() const && =delete;
    explicit operator bool() const noexcept {return bool(state_);}

private:
    friend class NativeData;
    friend class BindingDataReference;
    friend class FinalAggregatePlan;
    friend class WirePlan;
    friend class NativeSchema;
    friend class CanonicalKeyProjection;
    struct State {
        TypeRef model;
        std::uint64_t layout_id=0,revision=0;
        std::uint32_t root=0,resolved_root=0;
        bool root_keyed=false;
        std::vector<LayoutNode> nodes;
        // layout index -> 원래 Arena node. NativeData는 이후 이 provenance로
        // 선언 기본값/유효 범위를 조회한다. 독립적인 의미 모델을 만들지 않는다.
        std::vector<NodeId> model_nodes;
        // 동일 layout node/slot 순서의 원본 선언 위치. 기본값/범위 정보는 복제하지 않는다.
        std::vector<std::vector<MemberDefaultSite>> member_sites;
        std::vector<std::size_t> member_offsets;
        std::vector<std::pair<MemberId,std::uint32_t>> member_indices;
        std::vector<std::pair<NodeId,std::uint32_t>> model_index;
    };
    // resolved node의 MemberId 역색인 공통 경로. budget이 있는 호출은 비교 상한을 먼저 차감한다.
    Status find_member_slot(std::uint32_t node,MemberId id,std::size_t& out,
                            OperationBudget* budget=nullptr,std::size_t items=1) const noexcept;
    Status find_model_node(NodeId node,std::uint32_t& out,OperationBudget& budget) const noexcept;
    struct Failure { Status status; };
    static void require(Status status);
    static std::uint32_t checked_index(std::size_t value);

    // 임시 map/상속 chain은 실제 allocator 요청을 차감하고 deallocate 때
    // 작업량을 환불하지 않는다. resource는 compile 스코프 밖으로 나가지 않는다.
    class WorkResource;

    // std::vector 계약을 유지하되 명시 reserve 요청과 기존 원소 이동 작업을
    // 먼저 차감한다. stdlib 내부 over-allocation/RSS의 hard cap은 아니다.
    template<class T>
    static void reserve(std::vector<T>& values,std::size_t count,OperationBudget& budget);
    template<class T>
    static void prepare_append(std::vector<T>& values,OperationBudget& budget);

    // 한 제품 내부의 프로세스-local layout ID. wire ID/TypeIdentifier가 아니다.
    // 최종 단일 라이브러리 packaging에서 DSO별 중복 권한 방지 검증이 필요하다.
    static std::uint64_t next_identity();
    std::shared_ptr<const State> state_;
public:
    // Preserve the original declaration snapshot for named text representations.
    TypeRef model_type_at(std::uint32_t node) const {
        if(!state_ || node>=state_->model_nodes.size())return {};
        return state_->model.related(state_->model_nodes[node]);
    }
};

} // namespace dds::xtypes::detail
