// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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
        return primitive_width(primitive->kind);
    }
    static std::size_t primitive_width(Kind kind) noexcept {
        switch (kind) {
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
     *       해소된 TypeRef는 불변 enum 인덱스를 쓰며 독립 TypeSpec은 선언 전체를 검사한다.
     */
    static Status prepare_resolved(const TypeRef& resolved,Kind input_kind,const ScalarValue& input,
                                   OperationBudget& budget,FixedScalarValue& out) noexcept;
    static Status prepare(const TypeSpec& spec,Kind input_kind,const ScalarValue& input,
                          OperationBudget& budget,FixedScalarValue& out) noexcept;

    /**
     * @brief 선언 alias 기본값 또는 타입 자체 기본값으로 후보를 초기화한다.
     * @param declared 원래 alias/metadata를 보유한 TypeRef
     * @param resolved 같은 snapshot의 해소된 실제 선언
     * @note 원본 default가 Unknown이면 임의로 0을 대입하지 않는다.
     */
    static Status default_value(const TypeRef& declared,const TypeSpec& resolved,
                                OperationBudget& budget,FixedScalarValue& out,
                                const MemberDefaultSelection* member_default=nullptr) noexcept;

    // Called after exact kind admission. Char16 still uses Unicode validation.
    static Status prepare_primitive(Kind input_kind,const ScalarValue& input,
                                    OperationBudget& budget,FixedScalarValue& out) noexcept {
        const auto bytes=primitive_width(input_kind);
        if(!bytes)return Status::Unsupported;
        if(input.valueless_by_exception())return Status::InvalidArgument;
        const auto charged=budget.charge(1,1,bytes);
        if(charged!=Status::Ok)return charged;
        // Keep Char16 on the common Unicode path and retain enum/bitmask rules.
        switch(input_kind) {
        case Kind::Boolean:return store_scalar<bool>(input,out);
        case Kind::Int8:return store_scalar<std::int8_t,std::int64_t>(input,out);
        case Kind::Int16:return store_scalar<std::int16_t,std::int64_t>(input,out);
        case Kind::Int32:return store_scalar<std::int32_t,std::int64_t>(input,out);
        case Kind::Int64:return store_scalar<std::int64_t>(input,out);
        case Kind::Byte: case Kind::Char8:
        case Kind::UInt8:return store_scalar<std::uint8_t,std::uint64_t>(input,out);
        case Kind::UInt16:return store_scalar<std::uint16_t,std::uint64_t>(input,out);
        case Kind::UInt32:return store_scalar<std::uint32_t,std::uint64_t>(input,out);
        case Kind::UInt64:return store_scalar<std::uint64_t>(input,out);
        case Kind::Float32:return store_scalar<float>(input,out);
        case Kind::Float64:return store_scalar<double>(input,out);
        case Kind::Float128:return store_scalar<Binary128>(input,out);
        default:break;
        }
        return Status::Unsupported;
    }

    // Clear의 enum 규칙은 생성용 @default literal과 구분한다.
    static Status clear_value(const TypeRef& declared,const TypeSpec& spec,
                              OperationBudget& budget,FixedScalarValue& out) noexcept;

    // 고정 값만 반환한다. owning 문자열 대안으로의 복사는 발생하지 않는다.
    static ScalarValue export_value(const FixedScalarValue& value) noexcept;

private:
    friend class TypedBlock;
    // ScalarValue widens integers. Only narrower destinations need a range check.
    template<class T,class Stored=T>
    static Status store_scalar(const ScalarValue& input,FixedScalarValue& out) noexcept {
        const auto* value=std::get_if<Stored>(&input);
        if(!value)return Status::InvalidArgument;
        if constexpr(!std::is_same_v<T,Stored>) {
            if(*value<(std::numeric_limits<T>::lowest)() || *value>(std::numeric_limits<T>::max)())
                return Status::InvalidArgument;
        }
        out=*value;
        return Status::Ok;
    }
    // Native single value와 typed block의 동일 bit_bound 도메인.
    // 미명명 bit 허용 및 64-bit shift 회피 정책은 기존 의미 그대로 유지한다.
    static constexpr bool bitmask_value_fits(std::uint32_t bound,std::uint64_t bits) noexcept {
        return bound!=0 && bound<=64 && (bound==64 || (bits>>bound)==0);
    }
    static bool from_annotation(const AnnotationValue& value,FixedScalarValue& out) noexcept;

    static Status validate(const TypeSpec& spec,const FixedScalarValue& value,OperationBudget& budget) noexcept;
};

} // namespace dds::xtypes::detail
