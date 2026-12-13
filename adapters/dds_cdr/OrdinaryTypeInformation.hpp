#pragma once

#include "OrdinaryLeafIdentifierMapping.hpp"

#include <cstdint>
#include <limits>
#include <optional>

namespace dds::xtypes::type_object_preview {

// §7.6.3.2.1의 ordinary leaf TypeInformation을 구성할 수 있는 paired evidence.
// 정의 가능한 root 크기와 known dependency count만 보유한다. wire/registry와 독립적이다.
class OrdinaryTypeInformation final {
public:
    template<class Hash>
    struct Root {
        Hash id;
        std::uint32_t serialized_body_size;
        std::int32_t dependent_typeid_count;
    };

    static std::optional<OrdinaryTypeInformation> describe(const CompleteOrdinaryWireEvidence& complete,
            const MinimalOrdinaryWireEvidence& minimal,const OrdinaryLeafIdentifierMapping& mapping) noexcept {
        if(!complete.dependencies().empty() || !minimal.dependencies().empty() ||
            complete.root_id().bytes!=mapping.complete().bytes || minimal.root_id().bytes!=mapping.minimal().bytes)
            return std::nullopt;
        const auto complete_size=complete.root_serialized_body_size();
        const auto minimal_size=minimal.root_serialized_body_size();
        const auto limit=(std::numeric_limits<std::uint32_t>::max)();
        if(!complete_size || !minimal_size || complete_size>limit || minimal_size>limit)
            return std::nullopt;
        // 각 domain의 실제 canonical extent를 별도로 좁히며, leaf total=0은 증명된 값이다.
        return OrdinaryTypeInformation(
            {complete.root_id(),static_cast<std::uint32_t>(complete_size),0},
            {minimal.root_id(),static_cast<std::uint32_t>(minimal_size),0});
    }

    Root<CompleteHash> complete() const noexcept {return complete_;}
    Root<MinimalHash> minimal() const noexcept {return minimal_;}

private:
    OrdinaryTypeInformation(Root<CompleteHash> complete,Root<MinimalHash> minimal) noexcept
        :complete_(complete),minimal_(minimal){}
    Root<CompleteHash> complete_;
    Root<MinimalHash> minimal_;
};

} // namespace dds::xtypes::type_object_preview
