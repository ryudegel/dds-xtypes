#pragma once
#include "ValueLayout.hpp"
#include "ScalarValue.hpp"
#include "FixedScalarStorage.hpp"
#include "SampleStorageAllocator.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::detail {

enum class AddressKind { Root, MemberSlot, CollectionIndex, MapEntry, UnionBranch, Discriminator };
// 표본 내부 주소이며 DDS instance handle과 다르다. epoch는 root revision으로 검증한다.
struct ValueAddress { std::uint64_t storage_id,instance_id; AddressKind kind; std::uint64_t selector,epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; };
struct DiscriminatorSelector {};
using SelectorStep=std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues=std::vector<InitialValue>;
struct DataAccessLimits { std::size_t max_live_instances,max_lookup_tokens,max_live_loans,max_storage_bytes; };
struct DataStorageUsage { std::size_t live_instances,lookup_tokens,live_loans,charged_bytes; };

class ConstBoundAccess;
class LoanLease;
class StagedWrite;
class DynamicDecoder;

/**
 * @brief 불변 ValueLayout과 실제 표본 값 및 접근 권한을 연결하는 root.
 * @note 현재 실행 가능한 저장 shape는 고정 스칼라 root(typedef 포함)이다.
 *       복합 instance, typed collection, loan 및 stage 실행은 후속 구현 대상이다.
 *       동일 authority의 읽기/쓰기/이동/소멸은 외부에서 직렬화해야 한다.
 */
class NativeData final {
public:
    NativeData() noexcept=default;
    NativeData(const NativeData&)=delete;
    NativeData& operator=(const NativeData&)=delete;
    // root 이동은 권한을 이전한다. 대상의 이전 권한은 회수한다.
    NativeData(NativeData&& other) noexcept : state_(std::move(other.state_)) {}
    NativeData& operator=(NativeData&& other) noexcept {
        if (this!=&other) { revoke(); state_=std::move(other.state_); }
        return *this;
    }
    ~NativeData() noexcept { revoke(); }

    /**
     * @brief 기본값 또는 명시 초기값으로 표본을 생성한다.
     * @param layout 검증된 불변 layout
     * @param initial 빈 목록 또는 빈 selector의 단일 초기값
     * @param limits 소유자 자원 제한
     * @param budget 누적 작업량
     * @param out 성공 시에만 교체되는 root
     * @return 실패 시 기존 root와 접근 권한을 보존한다.
     */
    static Status create(const ValueLayout& layout,const InitialValues& initial,
                         DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept {
        if (!layout || initial.size()>1) return Status::InvalidArgument;
        if (!initial.empty() && !initial.front().selector.path.empty()) return Status::Unsupported;
        return create_scalar(layout,initial.empty()?nullptr:&initial.front().value,limits,budget,out);
    }

    // 빈 selector는 scalar 자체이며 합성 MemberId를 만들지 않는다.
    Status read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        if (!selector.path.empty()) return Status::NotFound;
        return read_scalar(*state_,out,budget);
    }

    // 검증된 trivial 값만 대입하며 실패 시 값과 revision을 변경하지 않는다.
    Status write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        if (!selector.path.empty()) return Status::NotFound;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        FixedScalarValue value;
        const auto validated=FixedScalarStorage::prepare(
            state_->payload->resolved_type.spec(),input.kind,input.scalar,budget,value);
        if (validated!=Status::Ok) return validated;
        // 모든 실패 가능한 검증이 끝났으며 고정 값의 대입은 예외가 없다.
        state_->payload->scalar=value;
        ++state_->revision;
        return Status::Ok;
    }

    // scalar root에는 compound instance ID가 없으므로 0을 예약한다.
    Status resolve_existing(const ValueSelector& selector,ValueAddress& out,
                            OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        if (!selector.path.empty()) return Status::NotFound;
        const auto charged=budget.charge(1,1,0);
        if (charged!=Status::Ok) return charged;
        out={state_->storage_id,0,AddressKind::Root,0,state_->revision};
        return Status::Ok;
    }

    // 복제는 layout을 공유하지만 독립된 값/owner 장부/storage ID를 갖는다.
    Status clone(OperationBudget& budget,NativeData& out) const noexcept {
        if (!available(state_)) return Status::Precondition;
        ValueInput initial{};
        const auto status=read_scalar(*state_,initial,budget);
        if (status!=Status::Ok) return status;
        const auto layout_copy=state_->payload->layout;
        const auto limits=state_->limits;
        return create_scalar(layout_copy,&initial,limits,budget,out);
    }

    Status bind_read(const ValueLayout&,ConstBoundAccess&) const noexcept;

    // 실제 allocator 요청 바이트의 순간값. scalar에는 compound instance가 없다.
    Status storage_usage(DataStorageUsage& out) const noexcept {
        if (!live(state_)) return Status::Precondition;
        out={0,0,0,state_->account.requested_bytes().value_or(0)};
        return Status::Ok;
    }
    ValueLayout layout() const noexcept { return live(state_)?state_->payload->layout:ValueLayout{}; }
    explicit operator bool() const noexcept { return live(state_); }

private:
    friend class ConstBoundAccess;
    friend class LoanLease;
    friend class StagedWrite;
    friend class DynamicDecoder;

    // 하나의 고정 값만 보유하며 원본 선언을 참조한다. 별도 타입 모델을 만들지 않는다.
    struct PayloadState {
        PayloadState(ValueLayout layout_value,TypeRef resolved,Kind scalar_kind,FixedScalarValue sample)
            : layout(std::move(layout_value)),resolved_type(std::move(resolved)),
              kind(scalar_kind),scalar(std::move(sample)) {}
        ValueLayout layout;
        TypeRef resolved_type;
        Kind kind;
        FixedScalarValue scalar;
    };
    // control은 root 소멸 이후 남을 수 있지만 payload를 보유하지 않는다.
    // 대여/단계/콜백의 실행 경계는 이후에도 동일 authority를 사용한다.
    struct StorageState {
        StorageState(DataAccessLimits configured,SampleStorageAllocator<std::byte> owner,
                     std::shared_ptr<PayloadState> value)
            : limits(configured),account(std::move(owner)),payload(std::move(value)) {}
        std::uint64_t storage_id=0,revision=1,next_serial=1;
        bool root_alive=true;
        std::optional<std::uint64_t> active_leaf_serial,active_stage_serial;
        std::size_t scoped_access_count=0;
        bool callback_active=false;
        DataAccessLimits limits;
        SampleStorageAllocator<std::byte> account;
        std::shared_ptr<PayloadState> payload;
    };

    static bool live(const std::shared_ptr<StorageState>& state) noexcept {
        return state && state->root_alive && state->payload;
    }
    static bool available(const std::shared_ptr<StorageState>& state) noexcept {
        return live(state) && !state->active_leaf_serial && !state->active_stage_serial &&
            !state->callback_active && state->scoped_access_count==0;
    }
    // 원본 파기 시 접근 권한을 먼저 회수하고 실제 payload를 반환한다.
    void revoke() noexcept {
        if (!state_) return;
        state_->root_alive=false;
        state_->active_leaf_serial.reset();
        state_->active_stage_serial.reset();
        state_->payload.reset();
        state_.reset();
    }
    static Status read_scalar(const StorageState& state,ValueInput& out,
                              OperationBudget& budget) noexcept {
        const auto& payload=*state.payload;
        const auto charged=budget.charge(1,1,FixedScalarStorage::width(payload.resolved_type.spec()));
        if (charged!=Status::Ok) return charged;
        ValueInput next{payload.kind,FixedScalarStorage::export_value(payload.scalar)};
        static_assert(std::is_nothrow_move_assignable_v<ValueInput>);
        out=std::move(next);
        return Status::Ok;
    }
    // 단일 제품의 process-local root ID. wire ID가 아니며 overflow 시 재사용하지 않는다.
    static std::optional<std::uint64_t> next_storage_id() noexcept {
        static std::atomic<std::uint64_t> next{1};
        auto current=next.load(std::memory_order_relaxed);
        for (;;) {
            if (current==(std::numeric_limits<std::uint64_t>::max)()) return {};
            if (next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))
                return current;
        }
    }

    static Status create_scalar(const ValueLayout& layout_value,const ValueInput* initial,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept {
        if (!layout_value) return Status::InvalidArgument;
        // compile에서 확정한 provenance로 실제 선언을 조회한다.
        // TypeRef는 layout과 동일한 Arena/metadata를 보유한다.
        TypeRef resolved;
        try {
            resolved=layout_value.model_type().related(
                layout_value.state_->model_nodes[layout_value.state_->resolved_root]);
        } catch (...) { return Status::Error; }
        const auto& spec=resolved.spec();
        const auto kind=binding_kind(spec);
        if (!FixedScalarStorage::width(spec)) return Status::Unsupported;
        FixedScalarValue sample;
        const auto prepared=initial?FixedScalarStorage::prepare(spec,initial->kind,initial->scalar,budget,sample):
            FixedScalarStorage::default_value(layout_value.model_type(),spec,budget,sample);
        if (prepared!=Status::Ok) return prepared;

        // logical work와 실제 owner quota를 분리한다.
        // allocate_shared rebind는 제어 블록을 포함한 실제 allocator 요청을 같은 장부에 청구한다.
        // 장부 자체와 공유 ValueLayout은 owner cap에서 제외한다.
        const auto charged=budget.charge(2,0,sizeof(PayloadState)+sizeof(StorageState));
        if (charged!=Status::Ok) return charged;
        try {
            const SampleStorageAllocator<std::byte> account(limits.max_storage_bytes);
            auto payload=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
                layout_value,std::move(resolved),kind,std::move(sample));
            auto candidate=std::allocate_shared<StorageState>(SampleStorageAllocator<StorageState>(account),
                limits,account,std::move(payload));
            const auto id=next_storage_id();
            if (!id) return Status::LimitExceeded;
            candidate->storage_id=*id;
            // 모든 실패 가능한 준비가 끝난 후 이전 root의 권한을 회수한다.
            NativeData next;
            next.state_=std::move(candidate);
            out=std::move(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }
    std::shared_ptr<StorageState> state_;
};

/**
 * @brief 동일 root revision에 묶인 내부 읽기 접근자.
 * @note payload를 직접 소유하지 않는다. root 파기/교체/변경 시 무효화된다.
 *       현재 scalar 읽기만 구현하며 raw pointer 및 사용자 콜백은 노출하지 않는다.
 */
class ConstBoundAccess final {
public:
    Status read_root_value(ValueInput& out,OperationBudget& budget) const noexcept {
        if (!NativeData::available(control_) || control_->revision!=revision_ ||
            control_->payload->layout.identity()!=layout_id_) return Status::Precondition;
        return NativeData::read_scalar(*control_,out,budget);
    }
private:
    friend class NativeData;
    std::shared_ptr<NativeData::StorageState> control_;
    std::uint64_t layout_id_=0,revision_=0;
};

inline Status NativeData::bind_read(const ValueLayout& expected,ConstBoundAccess& out) const noexcept {
    if (!available(state_)) return Status::Precondition;
    if (!expected || expected.state_!=state_->payload->layout.state_) return Status::InvalidArgument;
    ConstBoundAccess next;
    next.control_=state_;
    next.layout_id_=expected.identity();
    next.revision_=state_->revision;
    out=std::move(next);
    return Status::Ok;
}
} // namespace dds::xtypes::detail
