#pragma once
#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include <limits>
#include <memory>
#include <vector>

namespace dds::xtypes::detail {
struct StructureSampleLimits {
    std::size_t slots=100000;
    std::size_t layout_steps=1000000;
    std::size_t value_steps=1000000;
    std::optional<std::size_t> field_storage_bytes={};
    // 명시 선택 시 제어 상태와 필드·교체 후보를 한 유한 장부에 청구한다.
    // 별도 불변 layout 및 allocator 장부 객체 자체의 할당은 이 필드 한도 범위 밖이다.
    bool account_control_block=false;
    // 선택형 Layout 전용 한도. Layout/resource 제어 블록, 슬롯·ID 테이블,
    // 생성 중 상속 chain을 청구한다. TypeArena와 장부 자체는 제외한다.
    // clone은 불변 Layout과 이 장부를 공유하고 필드 장부만 새로 만든다.
    std::optional<std::size_t> layout_storage_bytes={};
};

// 고정 구조체의 Boolean/Int32 필드와 optional 존재 상태를 보관한다.
// 동기화는 호출자 책임이며, 대여 중에도 독립 고정 슬롯은 변경할 수 있다.
class StructureScalarSample final {
    struct Field {
        Kind kind;
        bool optional;
        std::optional<ScalarSampleValue> initial;
        std::optional<ScalarSampleValue> value;
    };
    using FieldAllocator=SampleStorageAllocator<Field>;
    struct State {
        State(const FieldAllocator& owner,bool account_control)
            : fields(owner),account_control_block(account_control) {}

        std::shared_ptr<const StructureSlotLayout> layout;
        std::vector<Field,FieldAllocator> fields;
        const bool account_control_block;
        std::optional<std::size_t> loan_slot;
        std::uint64_t epoch=0;
    };
public:
    using MemberId=StructureSlotLayout::MemberId;
    struct InitialValue { MemberId member; ScalarSampleValue value; };

    // 내부 이동 전용 RAII 대여. State를 소유하여 표본 소멸 후에도 값 수명을 유지한다.
    class Loan final {
    public:
        Loan() noexcept=default;
        Loan(const Loan&)=delete;
        Loan& operator=(const Loan&)=delete;
        Loan(Loan&&) noexcept=default;
        Loan& operator=(Loan&& other) noexcept {
            if (this!=&other) { release(); state_=std::move(other.state_); epoch_=other.epoch_; slot_=other.slot_; }
            return *this;
        }
        ~Loan() { release(); }
        explicit operator bool() const noexcept {
            return state_ && state_->epoch==epoch_ && state_->loan_slot==slot_;
        }
        TypeRef model_type() const { require_active(); return state_->layout->member_at({slot_}).get_type(); }
        ScalarSampleValue read() const { require_active(); return state_->fields[slot_].value.value(); }
        void write(ScalarSampleValue value) {
            require_active();
            auto& field=state_->fields[slot_];
            field.value=ScalarSample::validated(field.kind,value);
        }
    private:
        friend class StructureScalarSample;
        Loan(std::shared_ptr<State> state,std::size_t slot) noexcept
            : state_(std::move(state)),epoch_(state_->epoch),slot_(slot) {}
        void require_active() const { if (!*this) throw std::logic_error("inactive structure loan"); }
        void release() noexcept {
            if (*this) state_->loan_slot.reset();
            state_.reset();
        }
        std::shared_ptr<State> state_;
        std::uint64_t epoch_=0;
        std::size_t slot_=0;
    };

    explicit StructureScalarSample(TypeRef type,const std::vector<InitialValue>& initial={},
                                   StructureSampleLimits limits={})
        : state_(make_state(limits.field_storage_bytes,limits.account_control_block)) {
        auto& state=*state_;
        state.layout=make_layout(std::move(type),limits);
        state.fields.reserve(state.layout->slot_count());
        auto steps=limits.value_steps;
        for (std::size_t slot=0; slot<state.layout->slot_count(); ++slot) {
            const auto member=state.layout->member_at({slot});
            const auto kind=ScalarSample::value_kind(member.get_type(),steps);
            const auto selected=member.default_selection_with_budget(steps);
            state.fields.push_back({kind,selected.kind==MemberDefaultKind::Absent,
                               ScalarSample::declared_default(kind,selected),std::nullopt});
        }
        if (initial.size()>state.fields.size()) throw std::invalid_argument("too many initial field values");
        for (const auto& item:initial) {
            auto& field=state.fields[slot_of(item.member)];
            if (field.value) throw std::invalid_argument("duplicate initial field value");
            field.value=ScalarSample::validated(field.kind,item.value);
        }
        for (auto& field:state.fields)
            if (!field.value) set_default(field);
    }
    StructureScalarSample(const StructureScalarSample&)=delete;
    StructureScalarSample& operator=(const StructureScalarSample&)=delete;
    StructureScalarSample(StructureScalarSample&&) noexcept=default;
    StructureScalarSample& operator=(StructureScalarSample&&) noexcept=default;

    TypeRef model_type() const { return state().layout->model_type(); }
    std::optional<ScalarSampleValue> read(MemberId id) const { return state().fields[slot_of(id)].value; }
    // 동일 불변 schema에 바인딩된 dense slot 읽기. 이름/MemberId 검색 없음.
    // snapshot 일치 및 범위는 매 호출 검사한다. 임의 slot을 다른 schema에 사용하지 않는다.
    std::optional<ScalarSampleValue> read_slot(const TypeRef& schema,StructureSlotLayout::SlotIndex slot) const {
        const auto& s=state();
        if (!s.layout->belongs_to(schema)) throw std::invalid_argument("structure sample slot schema mismatch");
        return s.fields.at(slot.value).value;
    }
    void write(MemberId id,ScalarSampleValue value) {
        auto& field=editable_field(id);
        field.value=ScalarSample::validated(field.kind,value);
    }
    void clear(MemberId id) { set_default(editable_field(id)); }

    Loan loan(MemberId id) {
        auto& s=state();
        if (s.loan_slot) return {};
        const auto slot=s.layout->find_slot(id);
        if (!slot || !s.fields[slot->value].value) return {};
        if (s.epoch==(std::numeric_limits<std::uint64_t>::max)())
            throw std::length_error("structure loan epoch exhausted");
        ++s.epoch;
        s.loan_slot=slot->value;
        return Loan(state_,slot->value);
    }
    void return_loan(Loan& value) {
        if (!state_ || value.state_!=state_ || !value)
            throw std::logic_error("structure loan owner or epoch mismatch");
        value.release();
    }
    // 값과 한도 설정을 복제하되 원본과 다른 allocator 장부를 만든다.
    // 불변 layout과 별도 layout 장부는 공유하며 대여 상태는 복제하지 않는다.
    StructureScalarSample clone() const {
        const auto& source=state();
        auto copy=make_state(source.fields.get_allocator().limit(),source.account_control_block);
        copy->layout=source.layout;
        copy->fields=source.fields;
        return StructureScalarSample(std::move(copy));
    }

    // 같은 schema snapshot의 표본에서 값과 optional 존재 상태를 복제한다.
    // 자신 또는 다른 snapshot은 거부한다. 대상의 활성 대여도 전체 교체를
    // 막는다. 호출자 동기화 하에서 원본 대여는 읽기 원본으로 쓸 수 있다.
    void replace_values_from(const StructureScalarSample& source) {
        auto& target=state();
        const auto& incoming=source.state();
        if (&target==&incoming || !target.layout->belongs_to(incoming.layout->model_type()))
            throw std::invalid_argument("structure replacement source or schema mismatch");
        if (target.loan_slot) throw std::logic_error("structure replacement with active loan");
        const auto count=target.fields.size();
        auto candidate=prepare_sample_storage(target.fields,count,[&](Field* fields) {
            for (std::size_t i=0;i<count;++i) {
                const auto& definition=target.fields[i];
                // 대상의 선언 기본값을 유지하며 현재 값만 복사한다.
                // 없는 optional 값은 없는 상태로 남고 기본값을 재적용하지 않는다.
                fields[i]=Field{definition.kind,definition.optional,definition.initial,incoming.fields[i].value};
            }
        });
        // 같은 allocator로 준비를 마친 뒤 교체한다. 준비 실패 시 이전 값과
        // 양쪽 대여 상태가 유지되며 이전 저장은 교체 후 후보 소멸 때 해제된다.
        target.fields.swap(candidate);
    }

    // 호출자 소유의 현재 노출 순서 스냅샷. 원본 수정/소멸 후에도 유효하다.
    // 외부 결과 저장은 field/layout owner 한도와 별개이며 슬롯 수로 제한한다.
    // 외부 동기화 조건에서 존재 필드 수를 먼저 계산해 vector 성장/복사를 줄인다.
    StructureSampleIndexView sample_indices() const {
        const auto& s=state();
        std::size_t count=0;
        for (const auto& field:s.fields) if (field.value) ++count;
        std::vector<StructureSlotLayout::SlotIndex> visible;
        visible.reserve(count);
        for (std::size_t slot=0; slot<s.fields.size(); ++slot)
            if (s.fields[slot].value) visible.push_back({slot});
        return StructureSampleIndexView::from_ordered_slots(
            *s.layout,std::move(visible),s.fields.size(),s.fields.size());
    }

    // 단일 SampleIndex 조회는 전체 인덱스 스냅샷을 만들지 않는다.
    // Optional 부재를 건너뛰며 성공 경로는 별도 동적 할당 없이 O(슬롯 수) 이내이다.
    // uint64_t 인덱스를 size_t로 축소하지 않고 범위 밖이면 기존 예외를 반환한다.
    MemberId member_at(SampleIndex index) const {
        const auto& s=state();
        auto remaining=index.value;
        for (std::size_t slot=0;slot<s.fields.size();++slot) {
            if (!s.fields[slot].value) continue;
            if (remaining==0)
                return MemberId{s.layout->member_at({slot}).get_id().value()};
            --remaining;
        }
        throw std::out_of_range("structure sample index");
    }

private:
    // Layout의 수명은 표본/clone/loan이 보유한 shared_ptr로 관리한다.
    // 선택 모드에서는 두 제어 블록과 PMR 요청을 한 Layout 전용 장부에 청구한다.
    static std::shared_ptr<const StructureSlotLayout> make_layout(TypeRef type,
            const StructureSampleLimits& limits) {
        if (!limits.layout_storage_bytes)
            return std::make_shared<const StructureSlotLayout>(
                std::move(type),limits.slots,limits.layout_steps);
        const SampleStorageAllocator<StructureSlotLayout> owner(limits.layout_storage_bytes);
        auto resource=std::allocate_shared<SampleStorageMemoryResource>(
            SampleStorageAllocator<SampleStorageMemoryResource>(owner),owner);
        return std::allocate_shared<StructureSlotLayout>(owner,
            std::move(type),limits.slots,limits.layout_steps,std::move(resource));
    }
    static std::shared_ptr<State> make_state(std::optional<std::size_t> byte_limit,bool account_control_block) {
        if (account_control_block && !byte_limit)
            throw std::invalid_argument("structure owner budget required");
        const FieldAllocator owner(byte_limit);
        if (!account_control_block) return std::make_shared<State>(owner,false);
        // 배열·시퀀스와 같은 rebind 경로를 써서 State와 shared_ptr
        // 제어 블록의 요청을 필드 장부에 함께 청구한다.
        return std::allocate_shared<State>(SampleStorageAllocator<State>(owner),owner,true);
    }
    explicit StructureScalarSample(std::shared_ptr<State> state) noexcept : state_(std::move(state)) {}
    State& state() { if (!state_) throw std::logic_error("moved structure sample"); return *state_; }
    const State& state() const { if (!state_) throw std::logic_error("moved structure sample"); return *state_; }
    std::size_t slot_of(MemberId id) const {
        const auto slot=state().layout->find_slot(id);
        if (!slot) throw std::out_of_range("structure sample member");
        return slot->value;
    }
    Field& editable_field(MemberId id) {
        const auto slot=slot_of(id);
        auto& s=state();
        if (s.loan_slot==slot) throw std::logic_error("structure field is loaned");
        return s.fields[slot];
    }
    static void set_default(Field& field) {
        if (field.optional) field.value.reset();
        else field.value=ScalarSample::require_default(field.initial);
    }

    std::shared_ptr<State> state_;
};
} // namespace dds::xtypes::detail
