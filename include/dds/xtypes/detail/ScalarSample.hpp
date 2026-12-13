#pragma once
#include "TypeView.hpp"
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

namespace dds::xtypes::detail {
class StructureScalarSample;
class NativeData;
class Int32DiscriminatedUnionSample;
using ScalarSampleValue=std::variant<bool,std::int32_t>;

// 기존 불변 선언을 소유하는 독립 Boolean/Int32 표본이다.
class ScalarSample final {
public:
    explicit ScalarSample(TypeRef type,std::optional<ScalarSampleValue> initial={},
                          std::size_t steps=1000000)
        : ScalarSample(std::move(type),initial,steps,SharedSteps{}) {}

    TypeRef model_type() const { return type_; }
    ScalarSampleValue read() const noexcept { return value_; }
    void write(ScalarSampleValue value) { value_=validated(kind_,value); }
    void clear() { value_=require_default(default_); }

private:
    friend class StructureScalarSample;
    friend class Int32DiscriminatedUnionSample;
    friend class NativeData;

    // 기존 검증과 기본값 처리를 공통 저장소에서도 재사용한다.
    // 실패 시에도 상위 호출자가 실제 소비한 steps를 확인할 수 있다.
    struct SharedSteps {};
    ScalarSample(TypeRef type,std::optional<ScalarSampleValue> initial,
                 std::size_t& steps,SharedSteps)
        : type_(std::move(type)),
          kind_(value_kind(type_,steps)),
          default_(find_default(type_,kind_,steps)),
          value_(initial?validated(kind_,*initial):require_default(default_)) {}

    static Kind value_kind(const TypeRef& type,std::size_t& steps) {
        const auto arena=type.arena();
        const auto id=resolve_alias_node(type.node(),[&](NodeId node)->const TypeSpec& { return arena->at(node); },steps);
        const auto kind=binding_kind(arena->at(id));
        if (kind!=Kind::Boolean && kind!=Kind::Int32)
            throw std::domain_error("scalar sample type is unsupported");
        return kind;
    }

    static ScalarSampleValue validated(Kind kind,ScalarSampleValue value) {
        if ((kind==Kind::Boolean)!=std::holds_alternative<bool>(value))
            throw std::invalid_argument("scalar sample value kind");
        return value;
    }

    static ScalarSampleValue require_default(const std::optional<ScalarSampleValue>& value) {
        if (!value) throw std::domain_error("scalar sample default is unknown");
        return *value;
    }

    static std::optional<ScalarSampleValue> declared_default(Kind kind,const MemberDefaultSelection& selected) {
        switch (selected.kind) {
        case MemberDefaultKind::Absent:
        case MemberDefaultKind::Unknown:
            return std::nullopt;
        case MemberDefaultKind::Explicit:
        case MemberDefaultKind::AliasDefault:
            if (kind==Kind::Boolean) return std::get<bool>(*selected.value);
            return static_cast<std::int32_t>(std::get<std::int64_t>(*selected.value));
        case MemberDefaultKind::TypeDefault:
            if (kind==Kind::Boolean) return false;
            return std::int32_t{0};
        }
        throw std::logic_error("unknown member default policy");
    }

    static std::optional<ScalarSampleValue> find_default(const TypeRef& type,Kind kind,std::size_t& steps) {
        const auto metadata=type.metadata();
        if (metadata && metadata->parts().defaults && TypeView(type).get_kind()==Kind::Alias)
            return declared_default(kind,metadata->parts().defaults->lookup_alias_with_budget(type.node(),steps));
        return declared_default(kind,{MemberDefaultKind::TypeDefault,type.node(),nullptr});
    }

    TypeRef type_;
    Kind kind_;
    std::optional<ScalarSampleValue> default_;
    ScalarSampleValue value_;
};
} // namespace dds::xtypes::detail
