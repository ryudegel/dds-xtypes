#pragma once
#include "OperationBudget.hpp"
#include "ScalarValue.hpp"
#include "TypeRef.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace dds::xtypes::detail {

// 고정 크기 단일 값의 공통 저장형. signed/unsigned 전달 범위를 보존한다.
// 좁은 정수의 실제 배열 저장 폭과는 별개이며 TypedBlock에서 별도 처리한다.
// 문자열 대안이 없으므로 후보 복사/대입 자체는 할당하지 않는다.
using FixedScalarValue=std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128>;
static_assert(std::is_nothrow_copy_assignable_v<FixedScalarValue>);
static_assert(std::is_nothrow_move_assignable_v<FixedScalarValue>);

/**
 * @brief 발행된 선언을 기반으로 고정 스칼라 값의 기본값과 유효 범위를 처리한다.
 * @note 기존 AnnotationConstant/MemberDefaults의 의미 검증을 재사용한다.
 *       wire 크기나 XCDR profile 적합성을 보증하지 않는다.
 */
class FixedScalarStorage final {
public:
    // 논리적 값 처리 바이트 단위. sizeof(variant) 또는 wire size가 아니다.
    static std::size_t width(const TypeSpec& spec) noexcept {
        if (const auto* e=std::get_if<EnumSpec>(&spec))
            return e->bound<=8?1:e->bound<=16?2:4;
        if (const auto* m=std::get_if<BitmaskSpec>(&spec))
            return m->bound<=8?1:m->bound<=16?2:m->bound<=32?4:8;
        const auto* primitive=std::get_if<PrimitiveSpec>(&spec);
        if (!primitive) return 0;
        switch (primitive->kind) {
        case Kind::Boolean: case Kind::Byte: case Kind::Int8: case Kind::UInt8: case Kind::Char8: return 1;
        case Kind::Int16: case Kind::UInt16: case Kind::Char16: return 2;
        case Kind::Int32: case Kind::UInt32: return 4;
        case Kind::Int64: case Kind::UInt64: return 8;
        case Kind::Float32:
            return sizeof(float)==4 && std::numeric_limits<float>::is_iec559 &&
                std::numeric_limits<float>::digits==24?4:0;
        case Kind::Float64:
            return sizeof(double)==8 && std::numeric_limits<double>::is_iec559 &&
                std::numeric_limits<double>::digits==53?8:0;
        case Kind::Float128: return 16;
        default: return 0;
        }
    }

    /**
     * @brief 입력 Kind와 선언 도메인을 검사하여 고정 값 후보를 만든다.
     * @note 모든 실패 가능한 검증은 out 교체 전에 수행한다.
     *       Enum의 검사 작업량은 선언된 literal 수만큼 일괄 차감한다.
     */
    static Status prepare(const TypeSpec& spec,Kind input_kind,const ScalarValue& input,
                          OperationBudget& budget,FixedScalarValue& out) noexcept {
        const auto bytes=width(spec);
        if (!bytes) return Status::Unsupported;
        if (binding_kind(spec)!=input_kind || input.valueless_by_exception())
            return Status::InvalidArgument;
        const auto charged=budget.charge(1,1,bytes);
        if (charged!=Status::Ok) return charged;
        // 문자열 복사를 시도하지 않고 고정 대안만 지역 후보로 가져온다.
        FixedScalarValue candidate;
        const bool fixed=std::visit([&](const auto& value) {
            using T=std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) return false;
            else { candidate=value; return true; }
        },input);
        if (!fixed) return Status::InvalidArgument;
        const auto status=validate(spec,candidate,budget);
        if (status==Status::Ok) out=candidate;
        return status;
    }

    /**
     * @brief 선언 alias 기본값 또는 타입 자체 기본값으로 후보를 초기화한다.
     * @param declared 원래 alias/metadata를 보유한 TypeRef
     * @param resolved 같은 snapshot의 해소된 실제 선언
     * @note 원본 default가 Unknown이면 임의로 0을 대입하지 않는다.
     */
    static Status default_value(const TypeRef& declared,const TypeSpec& resolved,
                                OperationBudget& budget,FixedScalarValue& out,
                                const MemberDefaultSelection* member_default=nullptr) noexcept {
        const auto bytes=width(resolved);
        if (!bytes) return Status::Unsupported;
        const auto charged=budget.charge(1,1,bytes);
        if (charged!=Status::Ok) return charged;
        try {
            MemberDefaultSelection selection{MemberDefaultKind::TypeDefault,declared.node(),nullptr};
            const auto metadata=declared.metadata();
            // 구조체 멤버는 이미 원본 선언 위치에서 해석된 기본값을 전달한다.
            if (member_default) selection=*member_default;
            else if (metadata && metadata->parts().defaults && std::holds_alternative<AliasSpec>(declared.spec())) {
                const auto before=budget.remaining().steps;
                auto remaining=before;
                try {
                    selection=metadata->parts().defaults->lookup_alias_with_budget(declared.node(),remaining);
                } catch (...) {
                    const auto debit=budget.charge(before-remaining,0,0);
                    if (debit!=Status::Ok) return debit;
                    throw;
                }
                const auto debit=budget.charge(before-remaining,0,0);
                if (debit!=Status::Ok) return debit;
            }
            if (selection.kind==MemberDefaultKind::Unknown || selection.kind==MemberDefaultKind::Absent)
                return Status::InsufficientInformation;

            FixedScalarValue candidate;
            if (selection.kind==MemberDefaultKind::Explicit || selection.kind==MemberDefaultKind::AliasDefault) {
                if (!selection.value || !from_annotation(*selection.value,candidate))
                    return Status::InvalidArgument;
            } else if (std::holds_alternative<BitmaskSpec>(resolved)) {
                // 모든 플래그가 해제된 기본값. 실제 bit_bound 검사는 validate에서 수행.
                candidate=std::uint64_t{0};
            } else {
                const auto* enumeration=std::get_if<EnumSpec>(&resolved);
                auto steps=enumeration?enumeration->literals.size():std::size_t{0};
                const auto debit=budget.charge(steps,steps,0);
                if (debit!=Status::Ok) return debit;
                const auto initial=AnnotationConstant::implicit_default(resolved,steps);
                if (!from_annotation(initial,candidate)) return Status::Error;
            }
            const auto status=validate(resolved,candidate,budget);
            if (status==Status::Ok) out=candidate;
            return status;
        } catch (const std::length_error&) { return Status::BudgetExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (...) { return Status::Error; }
    }

    // Clear의 enum 규칙은 생성용 @default literal과 구분한다.
    static Status clear_value(const TypeRef& declared,const TypeSpec& spec,
                              OperationBudget& budget,FixedScalarValue& out) noexcept {
        if(const auto* enumeration=std::get_if<EnumSpec>(&spec)) {
            if(enumeration->literals.empty()) return Status::InsufficientInformation;
            return prepare(spec,Kind::Enum,ScalarValue{std::int64_t{enumeration->literals.front().value}},budget,out);
        }
        return default_value(declared,spec,budget,out);
    }

    // 고정 값만 반환한다. owning 문자열 대안으로의 복사는 발생하지 않는다.
    static ScalarValue export_value(const FixedScalarValue& value) noexcept {
        return std::visit([](const auto& item)->ScalarValue {
            return ScalarValue(std::in_place_type<std::decay_t<decltype(item)>>,item);
        },value);
    }

private:
    static bool from_annotation(const AnnotationValue& value,FixedScalarValue& out) noexcept {
        if (value.valueless_by_exception()) return false;
        return std::visit([&](const auto& item) {
            using T=std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) return false;
            else if constexpr (std::is_same_v<T,std::array<std::uint8_t,16>>) {
                out=Binary128{item}; return true;
            } else { out=item; return true; }
        },value);
    }

    static Status validate(const TypeSpec& spec,const FixedScalarValue& value,OperationBudget& budget) noexcept {
        try {
            if (const auto* mask=std::get_if<BitmaskSpec>(&spec)) {
                const auto* bits=std::get_if<std::uint64_t>(&value);
                if (!bits || mask->bound==0 || mask->bound>64) return Status::InvalidArgument;
                // bit_bound 내부의 미명명 비트는 보존한다. 공개 PSM/wire 정책은 DCR 검토 대상.
                if (mask->bound<64 && (*bits>>mask->bound)!=0) return Status::InvalidArgument;
                return Status::Ok;
            }
            // 기존 scalar/enum 검증의 표현으로 변환한다. binary128은 비트 그대로 전달한다.
            const auto constant=std::visit([](const auto& item)->AnnotationValue {
                using T=std::decay_t<decltype(item)>;
                if constexpr (std::is_same_v<T,Binary128>) return item.bits;
                else return AnnotationValue(std::in_place_type<T>,item);
            },value);
            const auto* enumeration=std::get_if<EnumSpec>(&spec);
            auto steps=enumeration?enumeration->literals.size():std::size_t{0};
            const auto debit=budget.charge(steps,steps,0);
            if (debit!=Status::Ok) return debit;
            AnnotationConstant::validate(spec,constant,steps);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::BudgetExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (...) { return Status::Error; }
    }
};

} // namespace dds::xtypes::detail
