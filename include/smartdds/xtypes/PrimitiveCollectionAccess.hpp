#pragma once

#include "DynamicData.hpp"

namespace smartdds::xtypes {

// Optional implementation extension. Exact primitive type only, no numeric
// conversions, enum/bitmask, complex values or borrowed storage. The caller
// owns the input vector and must not modify it concurrently. The collection
// retains its existing ValueVariant representation, so this is not zero-copy.
class PrimitiveCollectionAccess {
public:
    template<class T>
    static ReturnCode_t set_values(DynamicData& data, const std::vector<T>& input) {
        static_assert(std::is_same_v<T,bool> || std::is_same_v<T,uint8_t> ||
            std::is_same_v<T,int8_t> || std::is_same_v<T,int16_t> ||
            std::is_same_v<T,uint16_t> || std::is_same_v<T,int32_t> ||
            std::is_same_v<T,uint32_t> || std::is_same_v<T,int64_t> ||
            std::is_same_v<T,uint64_t> || std::is_same_v<T,float> ||
            std::is_same_v<T,double> || std::is_same_v<T,long double> ||
            std::is_same_v<T,char> || std::is_same_v<T,char16_t>,
            "set_values requires an exact supported primitive storage type");
        if (!data.type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        const auto kind = data.type_->get_kind();
        if (kind != TK_ARRAY && kind != TK_SEQUENCE) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        const auto& desc = data.type_->descriptor();
        const auto elem = desc.element_type ? desc.element_type->resolve_alias() : nullptr;
        if (!elem || !is_primitive_kind(elem->get_kind()) ||
            !DynamicData::valid_raw_value(elem, DynamicData::ValueVariant(T{}))) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        const auto count = input.size();
        if (count > UINT32_MAX) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        if (kind == TK_ARRAY) {
            if (count != data.elements_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        } else {
            if (!desc.bound.empty() && desc.bound[0] != BOUND_UNLIMITED && count > desc.bound[0]) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
            // vector resize has strong allocation-failure guarantee for the
            // existing nothrow-movable variant. Remaining operations use only
            // trivial scalar construction/destruction and cannot allocate.
            static_assert(std::is_nothrow_move_constructible_v<DynamicData::ValueVariant>);
            data.elements_.resize(count);
        }
        for (size_t i = 0; i < count; ++i) data.elements_[i].template emplace<T>(static_cast<T>(input[i]));
        return ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes
