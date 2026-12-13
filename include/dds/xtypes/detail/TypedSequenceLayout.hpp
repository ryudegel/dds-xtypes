#pragma once

#include "TypeView.hpp"
#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>

namespace dds::xtypes::detail {

struct TypedSequenceLimits {
    std::size_t elements=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
    // 활성화하면 제어 블록과 원소 벡터의 요청 바이트를 같은 유한 한도에 포함한다.
    // 기본값은 기존 원소 저장 한도이며, layout·CDR 임시 메모리는 포함하지 않는다.
    bool account_control_block=false;
};

class TypedSequenceLayout final {
public:
    TypedSequenceLayout(TypeRef type,Kind element_kind,TypedSequenceLimits limits)
        : type_(std::move(type)) {
        const VariableCollectionIndexLayout layout(type_,0,limits.elements,limits.type_steps);
        const auto descriptor=layout.descriptor();
        if (descriptor.kind()!=Kind::Sequence)
            throw std::invalid_argument("typed sample requires a sequence");
        element_=descriptor.element_type();
        if (TypeView(element_.resolve_alias(limits.type_steps)).get_kind()!=element_kind)
            throw std::invalid_argument("typed sequence element kind");
        limit_=static_cast<std::size_t>(layout.element_limit());
    }

    TypeRef model_type() const { return type_; }
    TypeRef element_type() const { return element_; }
    std::size_t element_limit() const noexcept { return limit_; }

    static std::size_t range(SampleIndex first,std::size_t count,std::size_t current) {
        if (first.value>current) throw std::out_of_range("typed sequence index");
        const auto pos=static_cast<std::size_t>(first.value);
        if (count>current-pos) throw std::out_of_range("typed sequence range");
        return pos;
    }

    void check_size(std::size_t size,std::size_t capacity_limit) const {
        if (size>(std::min)(limit_,capacity_limit)) throw std::length_error("typed sequence element limit");
    }

    std::size_t grown_size(std::size_t current,std::size_t addition,std::size_t capacity_limit) const {
        const auto allowed=(std::min)(limit_,capacity_limit);
        if (current>allowed || addition>allowed-current) throw std::length_error("typed sequence element limit");
        return current+addition;
    }

private:
    TypeRef type_,element_;
    std::size_t limit_;
};

} // namespace dds::xtypes::detail
