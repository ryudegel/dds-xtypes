// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "OperationBudget.hpp"
#include "TypeObjectDto.hpp"
#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace dds::xtypes::type_object_preview {
template<class Hash,class Object> class OrdinaryWireEvidence;
class ClosedSccPairEvidence;
class MixedSccLookupAdmission;
class OrdinarySnapshotVerifier;
}

namespace dds::xtypes::detail {

using type_object_preview::TypeIdentifier;

// 응답 DTO에서 직접 만들 수 없는 검증된 ordinary root 또는 closed SCC group 본문.
class VerifiedLookupObject final {
private:
    template<class Hash,class Object> friend class type_object_preview::OrdinaryWireEvidence;
    friend class TypeLookupStore;
    friend class type_object_preview::ClosedSccPairEvidence;
    friend class type_object_preview::MixedSccLookupAdmission;
    friend class type_object_preview::OrdinarySnapshotVerifier;
    VerifiedLookupObject(TypeIdentifier id,std::vector<std::uint8_t> body)
        :id_(std::move(id)),body_(std::move(body)) {}
    TypeIdentifier id_;
    std::vector<std::uint8_t> body_;
};

// 저장소가 소유하는 단조 시계. 콜백은 차단·재진입·할당 없이 tick만 공급한다.
struct LookupClock {
    std::shared_ptr<const void> context;
    std::uint64_t (*read_ticks)(const void*) noexcept=nullptr;
};

class LookupDeadline final {
public:
    LookupDeadline()=default;
private:
    friend class TypeLookupStore;
    LookupDeadline(std::uint64_t incarnation,std::uint64_t at) noexcept:incarnation_(incarnation),at_(at) {}
    std::uint64_t incarnation_=0,at_=0;
};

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

// 내부 SCC 조회의 body는 resolved 전체 sequence. RTPS TypeObjectReply와 구별한다.
struct SccGroupReply {std::vector<ObjectRecord> groups;};
// ordinary body와 SCC 전체 sequence를 한 시점에 소유 복사한 내부 조회 결과.
// 각 id의 variant가 본문 종류를 구분한다. RTPS RPC reply가 아니다.
struct MixedLookupReply {std::vector<ObjectRecord> records;};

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
