// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>

namespace dds::xtypes::detail {

// R2.3 COMMON 내부 오류 분류. 공개 PSM ReturnCode나 예외와 동일한
// 열거형이 아니다. 기존 binding_candidate::Status는 이행 기간에만 유지한다.
enum class [[nodiscard]] Status {
    Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded,
    LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error
};

using MemberId = std::uint32_t;

// Existing exception-based semantic validators share this typed failure.
// Still a length_error for legacy callers; storage/entry limits remain distinct.
class ValidationStepsExceeded final : public std::length_error {
public:
    using std::length_error::length_error;
};
inline void debit_validation_steps(std::size_t& remaining,std::size_t amount,
                                   const char* message="validation work budget") {
    if (amount>remaining) throw ValidationStepsExceeded(message);
    remaining-=amount;
}

// Opt-in bridge for a legacy sidecar's local validation limit. Only the
// actually consumed steps are settled, even on exceptions. The local
// counter is a candidate when the enclosing builder is transactional.
template<class Fn>
auto with_validation_step_limit(std::size_t& local,std::size_t* shared,Fn&& fn) {
    if (!shared || shared==&local) return std::forward<Fn>(fn)(local);
    const bool local_limiting=local<*shared;
    auto active=local_limiting?local:*shared;
    struct Settle {
        std::size_t& local;
        std::size_t& shared;
        const std::size_t& active;
        std::size_t initial;
        ~Settle() noexcept {
            const auto used=initial-active;
            local-=used;
            shared-=used;
        }
    } settle{local,*shared,active,active};
    try {return std::forward<Fn>(fn)(active);}
    catch (const ValidationStepsExceeded& e) {
        if (local_limiting) throw std::length_error(e.what());
        throw;
    }
}

// 정렬 범위 lower_bound 비교와 최종 일치 확인의 보수적 논리 작업량.
// empty 범위도 1 step으로 계상한다. 카운터 자체를 변경하지 않는다.
inline constexpr auto lookup_step_table=[]{
    std::array<std::uint8_t,256> table{};
    table[0]=1;
    for(std::size_t i=1;i<table.size();++i)
        table[i]=static_cast<std::uint8_t>(1+table[i/2]);
    return table;
}();

inline constexpr std::size_t binary_lookup_steps(std::size_t count) noexcept {
    // The cost is one plus the bit length. Consume larger counts a byte at
    // a time and preserve the previous logical charge even for SIZE_MAX.
    std::size_t steps=0;
    while(count>=lookup_step_table.size()){
        count>>=8;
        steps+=8;
    }
    return steps+lookup_step_table[count];
}

// steps/items/bytes는 한 호출에서 누적 소비하는 작업량이다.
// depth는 동시에 활성 상태인 의미적 중첩의 한도이며 실제 메모리 점유량과 별개다.
struct Limits {
    std::size_t steps, items, depth, bytes;
};

enum class ErrorStage { Validation, Binding, Encoding, Decoding, Publication };

// 실패를 기록하는 동안 추가 메모리를 할당하지 않는 고정 진단 구조이다.
// 경로가 32개를 넘으면 표현 가능한 앞부분과 잘림 여부를 전달한다.
struct ErrorContext {
    Status code;
    ErrorStage stage;
    std::optional<std::size_t> offset;
    std::array<MemberId,32> path;
    std::size_t path_size;
    bool path_truncated;
};

// 호출자가 소유하는 진단 저장소. OperationBudget보다 오래 살아 있어야 한다.
// nullptr이면 진단 저장을 생략하며 오류 상태 반환 방식은 동일하다.
struct DiagnosticSink { ErrorContext* output; };

/**
 * @brief 하나의 최상위 연산에서 여러 처리 단계의 작업량을 누적 제한한다.
 * @note 외부 동기화 하에 하나의 연산이 독점 사용한다. 복사/이동/초기화로
 *       이미 소비된 작업량을 우회하지 않으며 CDR 및 데이터 rollback과 독립적이다.
 *       메모리 점유 상한은 SampleStorageAllocator의 소유자 장부에서 별도 관리한다.
 */
class OperationBudget final {
public:
    explicit OperationBudget(Limits limits,DiagnosticSink diagnostic={nullptr}) noexcept
        : remaining_(limits),diagnostic_(diagnostic) {}

    OperationBudget(const OperationBudget&)=delete;
    OperationBudget& operator=(const OperationBudget&)=delete;

    /**
     * @brief 세 누적 카운터를 한 번에 검사하고 차감한다.
     * @param steps 논리 작업 수
     * @param items 방문한 원소/레코드 위치 수
     * @param bytes 바이트 단위 처리/할당 작업량
     * @return 성공 시 Ok, 하나라도 부족하면 BudgetExceeded
     * @note 실패 시 세 카운터 모두 변경하지 않는다. 성공한 차감은 환불하지 않는다.
     */
    Status charge(std::size_t steps,std::size_t items,std::size_t bytes) noexcept {
        if (steps>remaining_.steps || items>remaining_.items || bytes>remaining_.bytes)
            return Status::BudgetExceeded;
        remaining_.steps-=steps;
        remaining_.items-=items;
        remaining_.bytes-=bytes;
        return Status::Ok;
    }

    // 의미적 중첩 진입. 남은 깊이가 0이면 상태를 바꾸지 않는다.
    // 가능한 활성 깊이의 합은 생성 시 limits.depth 이하이므로 덧셈이 넘치지 않는다.
    Status enter() noexcept {
        if (remaining_.depth==0) return Status::BudgetExceeded;
        --remaining_.depth;
        ++active_depth_;
        return Status::Ok;
    }

    // 성공한 enter와 짝을 이룬 경우에만 깊이를 복원한다.
    // 깊이 이외의 누적 카운터는 절대 복원하지 않는다.
    // 빈 상태에서 잘못 호출해도 초기 깊이보다 늘어나지 않는다.
    void leave() noexcept {
        if (active_depth_==0) return;
        --active_depth_;
        ++remaining_.depth;
    }

    // 값 복사본이므로 호출자는 실제 잔여량을 수정할 수 없다.
    Limits remaining() const noexcept { return remaining_; }
    Status admit_print_list(std::size_t count,bool depth_entered) const noexcept {
        if(!print_list_cap_)return Status::Ok;
        if(!depth_entered && !remaining_.depth)return Status::BudgetExceeded;
        return count>*print_list_cap_?Status::LimitExceeded:Status::Ok;
    }

    /**
     * @brief 최종 실패의 최초 원인만 고정 진단 저장소에 기록한다.
     * @param error 호출자가 최종 실패로 확정한 오류 (복구된 대안은 전달하지 않는다).
     * @note Ok는 기록하지 않는다. 기존 출력은 최초 실패 때만 교체하며
     *       잘못 큰 path_size는 배열 범위를 넘지 않도록 제한한다.
     */
    void record_failure(const ErrorContext& error) noexcept {
        if (failure_recorded_ || error.code==Status::Ok) return;
        failure_recorded_=true;
        if (!diagnostic_.output) return;
        // 진단 입력과 출력이 같은 객체인 경우에도 완성된 값만 반영한다.
        ErrorContext next{};
        next.code=error.code;
        next.stage=error.stage;
        next.offset=error.offset;
        next.path_size=error.path_size>next.path.size()?next.path.size():error.path_size;
        next.path_truncated=error.path_truncated || error.path_size>next.path.size();
        for (std::size_t i=0;i<next.path_size;++i) next.path[i]=error.path[i];
        *diagnostic_.output=next;
    }

private:
    friend class TypeSupport;
    friend class FullBindingContext;
    friend class ParserSemanticWork;
    // Temporarily withhold allowance beyond an admitted factory's per-call
    // limit. Only the withheld portion is restored, never consumed work.
    // Synchronous, exclusive use; all inner DepthGuards must end first.
    class LimitScope final {
    public:
        LimitScope(OperationBudget& owner,Limits cap) noexcept:owner_(owner) {
            auto& r=owner_.remaining_;
            withheld_={excess(r.steps,cap.steps),excess(r.items,cap.items),
                       excess(r.depth,cap.depth),excess(r.bytes,cap.bytes)};
            r.steps-=withheld_.steps;r.items-=withheld_.items;
            r.depth-=withheld_.depth;r.bytes-=withheld_.bytes;
        }
        LimitScope(OperationBudget& owner,Limits cap,std::size_t list_cap) noexcept
            :LimitScope(owner,cap) {
            prior_=owner.print_list_cap_;
            list_cap_=prior_ && *prior_<list_cap?*prior_:list_cap;
            owner.print_list_cap_=&list_cap_;
        }
        ~LimitScope() noexcept {
            if(owner_.print_list_cap_==&list_cap_)owner_.print_list_cap_=prior_;
            auto& r=owner_.remaining_;
            r.steps+=withheld_.steps;r.items+=withheld_.items;
            r.depth+=withheld_.depth;r.bytes+=withheld_.bytes;
        }
        LimitScope(const LimitScope&)=delete;
        LimitScope& operator=(const LimitScope&)=delete;
    private:
        static std::size_t excess(std::size_t available,std::size_t cap) noexcept {
            return available>cap?available-cap:0;
        }
        OperationBudget& owner_;
        Limits withheld_{};
        std::size_t list_cap_=0;
        const std::size_t* prior_=nullptr;
    };
    const std::size_t* print_list_cap_=nullptr;
    Limits remaining_;
    DiagnosticSink diagnostic_;
    bool failure_recorded_=false;
    std::size_t active_depth_=0;
};

/**
 * @brief 의미적 중첩의 성공한 진입만 수명 종료 시 복원한다.
 * @note guard와 예산은 같은 호출 스코프에서 사용하며 예산이 더 오래 살아야 한다.
 *       진입 실패는 status()로 확인하고 더 이상 중첩 작업을 수행하지 않는다.
 */
class DepthGuard final {
public:
    explicit DepthGuard(OperationBudget& budget) noexcept
        : status_(budget.enter()) {
        if (status_==Status::Ok) entered_=&budget;
    }
    ~DepthGuard() noexcept { if (entered_) entered_->leave(); }
    DepthGuard(const DepthGuard&)=delete;
    DepthGuard& operator=(const DepthGuard&)=delete;
    Status status() const noexcept { return status_; }

private:
    OperationBudget* entered_=nullptr;
    Status status_;
};

// 고정 dds-cdr configure_decode_budgets의 독립 callback/bulk/guard 한도.
// guard_depth는 CDR 트랜잭션 및 limit stack 한도로 의미적 IDL 깊이와 다르다.
struct CoreDecodeAllowance {
    std::size_t callback_elements, bulk_bytes, guard_depth;
};

/**
 * @brief CDR 디코딩 시도에 사용할 작업량을 상위 예산에서 사전 예약한다.
 * @param budget 최상위 누적 예산
 * @param allowance 이번 시도에 사용할 CDR 내부 split 예산
 * @param input_bytes 실제 허용된 입력 extent (버퍼 전체 capacity가 아님)
 * @return 범위 오류 InvalidArgument, 산술/예산 초과 BudgetExceeded, 성공 Ok
 * @note 정책 후보: dispatch 1 + callback allowance를 steps에, callback allowance를
 *       items에, 입력 extent + bulk allowance를 bytes에 차감한다. 별개 처리 단계의
 *       보수적 예약이며 실제 CPU 시간, 총 heap 사용량을 의미하지 않는다.
 *       호출자는 각 시도 직전 한 번 예약하고 같은 allowance로 Core를 구성해야 한다.
 *       Core rollback 또는 재시도에 예약분을 돌려주지 않는다.
 */
inline Status reserve_core_decode(OperationBudget& budget,CoreDecodeAllowance allowance,
                                  std::size_t input_bytes) noexcept {
    // pinned Core의 guard_depth 유효 범위만 확인하며 semantic depth는 소비하지 않는다.
    if (allowance.guard_depth==0 || allowance.guard_depth>128)
        return Status::InvalidArgument;
    const auto maximum=(std::numeric_limits<std::size_t>::max)();
    // 합산 전 검사하여 wraparound로 작은 차감량이 만들어지지 않도록 한다.
    if (allowance.callback_elements==maximum || allowance.bulk_bytes>maximum-input_bytes)
        return Status::BudgetExceeded;
    return budget.charge(1+allowance.callback_elements,allowance.callback_elements,
                         input_bytes+allowance.bulk_bytes);
}

} // namespace dds::xtypes::detail
