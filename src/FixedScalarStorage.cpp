#include <dds/xtypes/detail/FixedScalarStorage.hpp>
#include <algorithm>

namespace dds::xtypes::detail {

Status FixedScalarStorage::prepare_resolved(const TypeRef& resolved,Kind input_kind,const ScalarValue& input,
                                   OperationBudget& budget,FixedScalarValue& out) noexcept {
    try {
        const auto& spec=resolved.spec();
        if(!std::holds_alternative<EnumSpec>(spec))return prepare(spec,input_kind,input,budget,out);
        const auto* raw=std::get_if<std::int64_t>(&input);
        if(input_kind!=Kind::Enum || !raw || *raw<(std::numeric_limits<std::int32_t>::min)() ||
           *raw>(std::numeric_limits<std::int32_t>::max)())return Status::InvalidArgument;
        const auto& values=resolved.arena()->enum_values(resolved.node());
        std::size_t cost=2;
        for(auto n=values.size();n;n>>=1)++cost;
        const auto st=budget.charge(cost,1,width(spec));if(st!=Status::Ok)return st;
        if(!std::binary_search(values.begin(),values.end(),static_cast<std::int32_t>(*raw)))
            return Status::InvalidArgument;
        out=*raw;return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}

namespace {
// ScalarValue widens integers. Only narrower destinations need a range check.
template<class T,class Stored=T>
Status store_scalar(const ScalarValue& input,FixedScalarValue& out) noexcept {
    const auto* value=std::get_if<Stored>(&input);
    if(!value)return Status::InvalidArgument;
    if constexpr(!std::is_same_v<T,Stored>) {
        if(*value<(std::numeric_limits<T>::lowest)() || *value>(std::numeric_limits<T>::max)())
            return Status::InvalidArgument;
    }
    out=*value;
    return Status::Ok;
}
}

Status FixedScalarStorage::prepare(const TypeSpec& spec,Kind input_kind,const ScalarValue& input,
                          OperationBudget& budget,FixedScalarValue& out) noexcept {
        const auto bytes=width(spec);
        if (!bytes) return Status::Unsupported;
        // The common primitive case already carries its exact declaration
        // kind. Keep the generic binding visitor for enum and bitmask.
        const auto* primitive=std::get_if<PrimitiveSpec>(&spec);
        if ((primitive?primitive->kind:binding_kind(spec))!=input_kind || input.valueless_by_exception())
            return Status::InvalidArgument;
        const auto charged=budget.charge(1,1,bytes);
        if (charged!=Status::Ok) return charged;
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

Status FixedScalarStorage::default_value(const TypeRef& declared,const TypeSpec& resolved,
                                OperationBudget& budget,FixedScalarValue& out,
                                const MemberDefaultSelection* member_default) noexcept {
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

Status FixedScalarStorage::clear_value(const TypeRef& declared,const TypeSpec& spec,
                              OperationBudget& budget,FixedScalarValue& out) noexcept {
        if(const auto* enumeration=std::get_if<EnumSpec>(&spec)) {
            if(enumeration->literals.empty()) return Status::InsufficientInformation;
            return prepare(spec,Kind::Enum,ScalarValue{std::int64_t{enumeration->literals.front().value}},budget,out);
        }
        return default_value(declared,spec,budget,out);
    }

ScalarValue FixedScalarStorage::export_value(const FixedScalarValue& value) noexcept {
        return std::visit([](const auto& item)->ScalarValue {
            return ScalarValue(std::in_place_type<std::decay_t<decltype(item)>>,item);
        },value);
    }

bool FixedScalarStorage::from_annotation(const AnnotationValue& value,FixedScalarValue& out) noexcept {
        if (value.valueless_by_exception()) return false;
        return std::visit([&](const auto& item) {
            using T=std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) return false;
            else if constexpr (std::is_same_v<T,std::array<std::uint8_t,16>>) {
                out=Binary128{item}; return true;
            } else { out=item; return true; }
        },value);
    }

Status FixedScalarStorage::validate(const TypeSpec& spec,const FixedScalarValue& value,OperationBudget& budget) noexcept {
        try {
            if (const auto* mask=std::get_if<BitmaskSpec>(&spec)) {
                const auto* bits=std::get_if<std::uint64_t>(&value);
                // bit_bound 내부의 미명명 비트는 보존한다. 공개 PSM/wire 정책은 DCR 검토 대상.
                if (!bits || !bitmask_value_fits(mask->bound,*bits)) return Status::InvalidArgument;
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

} // namespace dds::xtypes::detail
