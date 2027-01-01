// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace dds::xtypes::detail;
namespace {
void check(bool condition) { if (!condition) std::abort(); }
bool same_limits(Limits left,Limits right) {
    return left.steps==right.steps && left.items==right.items &&
        left.depth==right.depth && left.bytes==right.bytes;
}
}

int main() {
    static_assert(!std::is_copy_constructible_v<OperationBudget>);
    static_assert(!std::is_move_constructible_v<OperationBudget>);
    static_assert(!std::is_copy_constructible_v<DepthGuard>);
    static_assert(!std::is_move_constructible_v<DepthGuard>);

    // 동일 카운터를 연결하면 소비량을 한 번만 차감한다.
    std::size_t shared_alias=3;
    with_validation_step_limit(shared_alias,&shared_alias,[](std::size_t& steps) {
        debit_validation_steps(steps,2);
    });
    check(shared_alias==1);
    try {
        with_validation_step_limit(shared_alias,&shared_alias,[](std::size_t& steps) {
            debit_validation_steps(steps,1);
            debit_validation_steps(steps,1);
        });
        check(false);
    } catch (const ValidationStepsExceeded&) { check(shared_alias==0); }

    // 세 카운터 중 하나라도 부족하면 성공한 이전 차감만 유지한다.
    OperationBudget budget({10,6,2,40});
    check(budget.charge(2,1,5)==Status::Ok);
    const Limits retained{8,5,2,35};
    check(same_limits(budget.remaining(),retained));
    check(budget.charge(9,0,0)==Status::BudgetExceeded);
    check(budget.charge(1,6,1)==Status::BudgetExceeded);
    check(budget.charge(1,1,36)==Status::BudgetExceeded);
    check(same_limits(budget.remaining(),retained));

    // 중첩 실패는 활성 깊이를 추가하지 않으며 scope 해제는 깊이만 복원한다.
    {
        DepthGuard outer(budget);
        check(outer.status()==Status::Ok && budget.remaining().depth==1);
        {
            DepthGuard inner(budget);
            check(inner.status()==Status::Ok && budget.remaining().depth==0);
            {
                DepthGuard denied(budget);
                check(denied.status()==Status::BudgetExceeded);
            }
            check(budget.remaining().depth==0);
            check(budget.charge(1,1,3)==Status::Ok);
        }
        check(budget.remaining().depth==1);
    }
    check(same_limits(budget.remaining(),{7,4,2,32}));
    budget.leave();
    check(budget.remaining().depth==2);
    check(budget.charge(7,4,32)==Status::Ok);
    check(same_limits(budget.remaining(),{0,0,2,0}));
    check(budget.charge(0,0,0)==Status::Ok);
    check(budget.charge(0,0,1)==Status::BudgetExceeded);

    // 0 및 최대 카운터에서 underflow/overflow 없이 동작해야 한다.
    const auto maximum=(std::numeric_limits<std::size_t>::max)();
    OperationBudget zero({0,0,0,0});
    { DepthGuard denied(zero); check(denied.status()==Status::BudgetExceeded); }
    zero.leave();
    check(same_limits(zero.remaining(),{0,0,0,0}));
    OperationBudget huge({maximum,maximum,maximum,maximum});
    { DepthGuard guard(huge); check(guard.status()==Status::Ok); }
    check(huge.remaining().depth==maximum);
    check(huge.charge(maximum,maximum,maximum)==Status::Ok);
    check(same_limits(huge.remaining(),{0,0,maximum,0}));

    // 생성/성공 기록은 외부 진단 출력을 덮어쓰지 않는다.
    ErrorContext diagnostic{};
    diagnostic.code=Status::NotFound;
    OperationBudget diagnosed({0,0,0,0},{&diagnostic});
    check(diagnostic.code==Status::NotFound);
    diagnosed.record_failure(ErrorContext{});
    check(diagnostic.code==Status::NotFound);
    ErrorContext first{};
    first.code=Status::Malformed;
    first.stage=ErrorStage::Decoding;
    first.offset=17;
    first.path_size=maximum;
    first.path[0]=9;
    first.path[31]=11;
    diagnosed.record_failure(first);
    check(diagnostic.code==Status::Malformed && diagnostic.stage==ErrorStage::Decoding);
    check(diagnostic.offset==17u && diagnostic.path_size==32 && diagnostic.path_truncated);
    check(diagnostic.path[0]==9 && diagnostic.path[31]==11);
    first.code=Status::NoMemory;
    diagnosed.record_failure(first);
    check(diagnostic.code==Status::Malformed);
    zero.record_failure(first); // sink 없는 실패도 안전해야 한다.

    // 정상적인 짧은 path와 입력/출력 alias에서도 최초 진단을 보존한다.
    ErrorContext aliased{};
    aliased.code=Status::LimitExceeded;
    aliased.stage=ErrorStage::Validation;
    aliased.path_size=1;
    aliased.path[0]=4;
    aliased.path[1]=99;
    OperationBudget same_sink({0,0,0,0},{&aliased});
    same_sink.record_failure(aliased);
    check(aliased.code==Status::LimitExceeded && !aliased.offset && aliased.path_size==1);
    check(!aliased.path_truncated && aliased.path[0]==4 && aliased.path[1]==0);

    // Core 내부 rollback을 흉내 내더라도 외부 예산은 환불할 수 없다.
    OperationBudget decode({12,8,1,100});
    check(reserve_core_decode(decode,{3,20,128},10)==Status::Ok);
    check(same_limits(decode.remaining(),{8,5,1,70}));
    check(reserve_core_decode(decode,{3,20,1},10)==Status::Ok);
    const Limits after_retry{4,2,1,40};
    check(same_limits(decode.remaining(),after_retry));
    check(reserve_core_decode(decode,{3,20,1},10)==Status::BudgetExceeded);
    check(reserve_core_decode(decode,{0,0,0},0)==Status::InvalidArgument);
    check(reserve_core_decode(decode,{0,0,129},0)==Status::InvalidArgument);
    check(reserve_core_decode(decode,{maximum,0,1},0)==Status::BudgetExceeded);
    check(reserve_core_decode(decode,{0,maximum,1},1)==Status::BudgetExceeded);
    check(same_limits(decode.remaining(),after_retry));
    check(reserve_core_decode(decode,{0,0,1},0)==Status::Ok);
    check(same_limits(decode.remaining(),{3,2,1,40}));
}
