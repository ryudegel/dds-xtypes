// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeLookupStore.hpp>
#include <cstdlib>
#include <memory>
#include <type_traits>

namespace {
using namespace dds::xtypes::detail;
namespace w=dds::xtypes::type_object_preview;
void check(bool value) {if(!value)std::abort();}
struct Clock {std::uint64_t now;};
std::uint64_t read_tick(const void* context) noexcept {
    return static_cast<const Clock*>(context)->now;
}
}

int main() {
    using namespace dds::xtypes::detail;
    // DTO만으로 검증된 body 증거를 위조할 수 없어야 한다.
    static_assert(!std::is_constructible_v<VerifiedLookupObject,TypeIdentifier,std::vector<std::uint8_t>>);
    auto clock=std::make_shared<Clock>(Clock{10});
    TypeLookupStore store(2,64,2,1,{clock,read_tick});
    TypeLookupStore foreign(2,64,2,2,{clock,read_tick});
    LookupDeadline deadline;
    check(store.deadline_after(5,deadline)==Status::Ok);
    OperationBudget budget({100,100,8,4096});
    const TypeIdentifier ordinary{w::CompleteHash{}};
    const TypeIdentifier primitive{Kind::Int32};
    w::EquivalenceHash hash{};hash[0]=1;
    const TypeIdentifier group{w::CompleteComponentMemberId{w::CompleteHash{hash},2,0}};
    TypeObjectReply reply{{{ordinary,{42}}},{{ordinary,TypeIdentifier{w::MinimalHash{}}}}};
    SccGroupReply groups{{{group,{43}}}};
    MixedLookupReply mixed{{{ordinary,{44}}}};
    // 미등록 body, 잘못된 domain, 한도, 예산 부족 모두 기존 응답 보존.
    check(store.get_types_before({{ordinary}},deadline,budget,reply)==Status::NotFound);
    check(store.get_types_before({{primitive}},deadline,budget,reply)==Status::Unsupported);
    check(store.get_types({{ordinary,ordinary,ordinary}},budget,reply)==Status::LimitExceeded);
    check(store.get_components_before({{group}},deadline,budget,groups)==Status::NotFound);
    check(store.get_mixed_before({{group}},deadline,budget,mixed)==Status::NotFound);
    OperationBudget denied({0,0,8,0});
    check(store.get_types_before({{ordinary}},deadline,denied,reply)==Status::BudgetExceeded);
    check(foreign.get_types_before({{ordinary}},deadline,budget,reply)==Status::Precondition);
    clock->now=15;
    check(store.get_types_before({{ordinary}},deadline,budget,reply)==Status::Precondition);
    check(store.get_components_before({{group}},deadline,budget,groups)==Status::Precondition);
    check(store.get_mixed_before({{ordinary}},deadline,budget,mixed)==Status::Precondition);
    clock->now=14;
    check(store.check_deadline(deadline)==Status::Precondition);
    check(reply.objects.size()==1 && reply.objects.front().body==std::vector<std::uint8_t>{42});
    check(reply.mappings.size()==1);
    check(groups.groups.size()==1 && groups.groups.front().body==std::vector<std::uint8_t>{43});
    check(mixed.records.size()==1 && mixed.records.front().body==std::vector<std::uint8_t>{44});
    std::optional<WireContinuation> continuation;
    check(WireContinuation::from_wire("abc",continuation)==Status::Ok && continuation->wire_bytes()=="abc");
    check(WireContinuation::from_wire("012345678901234567890123456789012",continuation)==Status::Malformed);
    check(continuation->wire_bytes()=="abc");
    check(WireContinuation::from_wire("",continuation)==Status::Ok && !continuation);
}
