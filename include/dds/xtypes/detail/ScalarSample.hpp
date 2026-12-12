#pragma once
#include "TypeView.hpp"
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

namespace dds::xtypes::detail {
using ScalarSampleValue=std::variant<bool,std::int32_t>;

// 기존 불변 선언을 소유하는 독립 Boolean/Int32 표본이다.
class ScalarSample final {
public:
    explicit ScalarSample(TypeRef type,std::optional<ScalarSampleValue> initial={},
                          std::size_t steps=1000000)
        : type_(std::move(type)),
          kind_(TypeView(type_.resolve_alias(steps)).get_kind()),
          default_(find_default(type_,kind_,steps)),
          value_(initial?validated(kind_,*initial):require_default(default_)) {}

    TypeRef model_type() const { return type_; }
    ScalarSampleValue read() const noexcept { return value_; }
    void write(ScalarSampleValue value) { value_=validated(kind_,value); }
    void clear() { value_=require_default(default_); }

private:
    static ScalarSampleValue validated(Kind kind,ScalarSampleValue value) {
        if ((kind==Kind::Boolean)!=std::holds_alternative<bool>(value))
            throw std::invalid_argument("scalar sample value kind");
        return value;
    }

    static ScalarSampleValue require_default(const std::optional<ScalarSampleValue>& value) {
        if (!value) throw std::domain_error("scalar sample default is unknown");
        return *value;
    }

    static std::optional<ScalarSampleValue> find_default(const TypeRef& type,Kind kind,std::size_t steps) {
        if (kind!=Kind::Boolean && kind!=Kind::Int32)
            throw std::domain_error("scalar sample type is unsupported");
        const auto metadata=type.metadata();
        if (metadata && metadata->parts().defaults && TypeView(type).get_kind()==Kind::Alias) {
            const auto selected=metadata->parts().defaults->lookup_alias(type.node(),steps);
            if (selected.kind==MemberDefaultKind::Unknown) return std::nullopt;
            if (selected.kind==MemberDefaultKind::AliasDefault) {
                if (kind==Kind::Boolean) return std::get<bool>(*selected.value);
                return static_cast<std::int32_t>(std::get<std::int64_t>(*selected.value));
            }
        }
        if (kind==Kind::Boolean) return false;
        return std::int32_t{0};
    }

    TypeRef type_;
    Kind kind_;
    std::optional<ScalarSampleValue> default_;
    ScalarSampleValue value_;
};
} // namespace dds::xtypes::detail
