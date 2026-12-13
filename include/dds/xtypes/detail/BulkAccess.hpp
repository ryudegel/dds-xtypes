#pragma once
#include "ByteView.hpp"
#include "OperationBudget.hpp"
#include "TypeMetadata.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>

namespace dds::xtypes::detail {
struct BulkRequest { std::uint64_t start; std::size_t count; Kind kind; };
struct BulkResult { std::size_t needed,actual; }; // 성공 시만 기록, 단위는 원소 수

// 내부 codec의 신뢰된 동기 호출 전용. pointer를 보존하거나 원본을 변경하지 않는다.
// 공개 PSM에서 임의 사용자 callback을 이 경계로 전달해서는 안 된다.
using ReadBlockFn=Status (*)(void* context,const void* typed_data,std::size_t count,OperationBudget&) noexcept;
// 미발행 candidate 전용. 실패/부분 변경 시 전체 stage를 poison한다.
using FillBlockFn=Status (*)(void* context,void* typed_candidate,std::size_t count,OperationBudget&) noexcept;

// available/capacity는 바이트가 아닌 원소 수. start+count를 직접 더하지 않는다.
// 실제 Kind/holder 및 바이트 범위는 TypedBlock에서 별도로 확인한다.
inline Status validate_bulk_request(BulkRequest request,std::size_t available,
                                    std::size_t capacity,OperationBudget& budget) noexcept {
    if (request.start>available ||
        request.count>available-static_cast<std::size_t>(request.start)) return Status::NotFound;
    if (request.count>capacity) return Status::LimitExceeded;
    return budget.charge(1,0,0);
}

// Windows/Linux의 flat address 공간에서 주소의 차이만 사용하여 wraparound를 방지한다.
// 임의 포인터의 실제 유효성은 증명하지 않으며, 유효한 호출자 범위가 선행조건이다.
inline bool byte_ranges_overlap(const void* a,std::size_t an,const void* b,std::size_t bn) noexcept {
    if (!an || !bn) return false;
    const auto x=reinterpret_cast<std::uintptr_t>(a);
    const auto y=reinterpret_cast<std::uintptr_t>(b);
    return x<=y?y-x<an:x-y<bn;
}
} // namespace dds::xtypes::detail
