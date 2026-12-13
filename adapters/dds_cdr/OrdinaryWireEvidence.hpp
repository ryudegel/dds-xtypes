#pragma once

#include <dds/xtypes/detail/TypeObjectDto.hpp>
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

    Hash root_id() const noexcept { return id_; }
    std::size_t root_serialized_body_size() const noexcept { return root_bytes_.size(); }
    // 캐시에 넘길 수 있는 소유 정규 본문. 호출자의 수신 버퍼를 참조하지 않는다.
    const std::vector<std::uint8_t>& root_bytes() const & noexcept { return root_bytes_; }
    const std::vector<std::uint8_t>& root_bytes() const && = delete;
    const Object& root() const & noexcept { return object_; }
    const Object& root() const && = delete;
    const std::vector<Dependency>& dependencies() const & noexcept { return dependencies_; }
    const std::vector<Dependency>& dependencies() const && = delete;

private:
    friend class CompleteXcdr2Wire;
    friend class MinimalXcdr2Wire;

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
