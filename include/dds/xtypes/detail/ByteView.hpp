#pragma once
#include <cstddef>
#include <cstdint>

namespace dds::xtypes::detail {
// 빌린 바이트 범위. 호출자는 동기 호출 전체에 걸쳐 실제 유효한 메모리를 제공한다.
// size=0은 nullptr 허용. native block과 CDR의 의미는 각 호출 계약에서 구분한다.
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
} // namespace dds::xtypes::detail
