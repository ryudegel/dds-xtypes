// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include <dds/xtypes/detail/OperationBudget.hpp>
#include <dds/xtypes/detail/TypeLookupDto.hpp>
#include <limits>
#include <cstddef>
#include <utility>
#include <vector>

namespace dds::xtypes::type_object_preview {

// Identity and canonical byte evidence for one ordinary root in the specified
// hash domain. This value does not carry source witnesses or native semantics.
template<class Hash,class Object>
class OrdinaryWireEvidence final {
public:
    struct Dependency { Hash id; std::size_t serialized_body_size; };
    struct DependencyWithSize {Hash id;std::uint32_t serialized_body_size;};
    struct DependencyPage {
        std::vector<DependencyWithSize> ids;
        std::optional<std::size_t> next;
    };
    // 기존 증거의 결정적 hash 순서에서 한 페이지를 만든다. next는 이 snapshot 내부 오프셋이다.
    detail::Status dependency_page(std::size_t offset,std::size_t page_size,
                                  detail::OperationBudget& budget,DependencyPage& out) const noexcept {
        using detail::Status;
        if(!page_size || offset>dependencies_.size()) return Status::InvalidArgument;
        const auto count=(std::min)(page_size,dependencies_.size()-offset);
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(DependencyWithSize))
            return Status::LimitExceeded;
        if(const auto status=budget.charge(count,count,count*sizeof(DependencyWithSize));status!=Status::Ok)
            return status;
        try {
            DependencyPage next;
            next.ids.reserve(count);
            const auto end=offset+count;
            for(auto i=offset;i<end;++i) {
                const auto& dependency=dependencies_[i];
                if(!dependency.serialized_body_size ||
                    dependency.serialized_body_size>(std::numeric_limits<std::uint32_t>::max)())
                    return Status::LimitExceeded;
                next.ids.push_back({dependency.id,static_cast<std::uint32_t>(dependency.serialized_body_size)});
            }
            if(end<dependencies_.size()) next.next=end;
            out=std::move(next);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

    Hash root_id() const noexcept { return id_; }
    std::size_t root_serialized_body_size() const noexcept { return root_bytes_.size(); }
    // 캐시에 넘길 수 있는 소유 정규 본문. 호출자의 수신 버퍼를 참조하지 않는다.
    const std::vector<std::uint8_t>& root_bytes() const & noexcept { return root_bytes_; }
    const std::vector<std::uint8_t>& root_bytes() const && = delete;
    // 정규 본문 소유권을 저장소 전용 증거로 이전한다. decode DTO만으로는 이 타입을 만들 수 없다.
    detail::VerifiedLookupObject take_lookup_object() && {
        return seal_lookup_object(id_,std::move(root_bytes_));
    }
    const Object& root() const & noexcept { return object_; }
    const Object& root() const && = delete;
    const std::vector<Dependency>& dependencies() const & noexcept { return dependencies_; }
    const std::vector<Dependency>& dependencies() const && = delete;

private:
    friend class CompleteXcdr2Wire;
    friend class MinimalXcdr2Wire;

    static detail::VerifiedLookupObject seal_lookup_object(Hash id,std::vector<std::uint8_t> canonical) {
        return detail::VerifiedLookupObject(TypeIdentifier{id},std::move(canonical));
    }

    OrdinaryWireEvidence(Hash id,std::vector<std::uint8_t> root_bytes,Object object,std::vector<Dependency> dependencies)
        : id_(id),root_bytes_(std::move(root_bytes)),object_(std::move(object)),dependencies_(std::move(dependencies)) {}

    Hash id_;
    std::vector<std::uint8_t> root_bytes_;
    Object object_;
    std::vector<Dependency> dependencies_;
};

using CompleteOrdinaryWireEvidence=OrdinaryWireEvidence<CompleteHash,CompleteTypeObject>;
using MinimalOrdinaryWireEvidence=OrdinaryWireEvidence<MinimalHash,MinimalTypeObject>;

} // namespace dds::xtypes::type_object_preview
