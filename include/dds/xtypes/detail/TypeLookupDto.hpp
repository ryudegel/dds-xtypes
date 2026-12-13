#pragma once
#include "OperationBudget.hpp"
#include "TypeObjectDto.hpp"
#include <array>
#include <optional>
#include <string_view>
#include <vector>

namespace dds::xtypes::detail {

using type_object_preview::TypeIdentifier;

// Annex B의 opaque continuation point. 비어 있는 wire 값은 absent로 변환한다.
class WireContinuation final {
public:
    static constexpr std::size_t max_size=32;
    static Status from_wire(std::string_view bytes,std::optional<WireContinuation>& out) noexcept {
        if(bytes.size()>max_size) return Status::Malformed;
        if(bytes.empty()) {
            out.reset();
            return Status::Ok;
        }
        WireContinuation next;
        std::copy(bytes.begin(),bytes.end(),next.bytes_.begin());
        next.size_=bytes.size();
        out=next;
        return Status::Ok;
    }
    std::string_view wire_bytes() const & noexcept {return {bytes_.data(),size_};}
    std::string_view wire_bytes() const && = delete;
private:
    WireContinuation()=default;
    std::array<char,max_size> bytes_{};
    std::size_t size_=0;
};

struct LookupPeer {std::array<std::uint8_t,16> participant_guid;std::uint64_t incarnation;};
struct DependencyQuery {std::vector<TypeIdentifier> roots;std::optional<WireContinuation> continuation;};
struct TypeIdentifierWithSize {TypeIdentifier id;std::uint32_t serialized_body_size;};
struct DependencyPage {std::vector<TypeIdentifierWithSize> ids;std::optional<WireContinuation> continuation;};
struct TypeObjectQuery {std::vector<TypeIdentifier> roots;};

// 응답 DTO의 payload와 완전/최소 매핑은 검증 전의 입력이며 등록 증거가 아니다.
struct ObjectRecord {TypeIdentifier id;std::vector<std::uint8_t> body;};
struct IdentifierMapping {TypeIdentifier complete;TypeIdentifier minimal;};
struct TypeObjectReply {std::vector<ObjectRecord> objects;std::vector<IdentifierMapping> mappings;};

inline Status validate_ordinary_lookup_roots(const std::vector<TypeIdentifier>& roots,std::size_t max_roots,
                                            OperationBudget& budget) noexcept {
    if(roots.empty()) return Status::InvalidArgument;
    if(roots.size()>max_roots) return Status::LimitExceeded;
    const auto work=budget.charge(roots.size(),roots.size(),0);
    if(work!=Status::Ok) return work;
    for(const auto& root:roots) {
        if(!std::holds_alternative<type_object_preview::CompleteHash>(root.value) &&
           !std::holds_alternative<type_object_preview::MinimalHash>(root.value)) return Status::Unsupported;
    }
    return Status::Ok;
}
} // namespace dds::xtypes::detail
