#pragma once

#include "DynamicExecutionTypeSupport.hpp"
#include "StaticTypeSupport.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace dds::xtypes::detail {

// 지원 profile의 동일 native holder 값만 전달한다. wire/endianness 변환이나 임의 view를 노출하지 않는다.
class CollectionTypeSupportConversion final {
public:
    // 두 sample을 각 지원 객체에 pin하고 실제 dynamic root의 rank, extent, element Kind를 검증한다.
    template<class Element,std::size_t N>
    static Status to_dynamic(const StaticTypeSupport<std::array<Element,N>>& source_support,
                             const ConstSampleRef& source,const DynamicExecutionTypeSupport& target_support,
                             const SampleRef& target,OperationBudget& budget) noexcept {
        using Array=std::array<Element,N>;
        constexpr auto kind=array_kind<Element,N>();
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const Array*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto st=check_array(target_support.state_->execution.layout(),kind,N,budget);
        if(st!=Status::Ok)return st;
        // Boolean canonical scan과 전체 원소/byte 검사는 기존 DAT block publication이 소유한다.
        return output->write_collection_block({},BulkRequest{0,N,kind},
            {reinterpret_cast<const std::uint8_t*>(input->data()),N*sizeof(Element)},budget);
    }

    // 정확히 같은 rank-1 배열만 복사한다. DAT의 원자 bulk read가 사전 검사 후 목적지 native 값을 쓴다.
    template<class Element,std::size_t N>
    static Status from_dynamic(const DynamicExecutionTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<std::array<Element,N>>& target_support,
                               const SampleRef& target,OperationBudget& budget) noexcept {
        using Array=std::array<Element,N>;
        constexpr auto kind=array_kind<Element,N>();
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<Array*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto st=check_array(source_support.state_->execution.layout(),kind,N,budget);
        if(st!=Status::Ok)return st;
        BulkResult result{};
        return input->read_collection_block({},BulkRequest{0,N,kind},
            {reinterpret_cast<std::uint8_t*>(output->data()),N*sizeof(Element)},result,budget);
    }

private:
    template<class Element,std::size_t N>
    static constexpr Kind array_kind() noexcept {
        static_assert(N>0 && (std::is_same_v<Element,std::int32_t> || std::is_same_v<Element,std::uint8_t>));
        return std::is_same_v<Element,std::int32_t>?Kind::Int32:Kind::Boolean;
    }

    static Status resolve(const ValueLayout& layout,std::uint32_t& index,OperationBudget& budget) noexcept {
        const auto& nodes=*layout.nodes();
        while(nodes[index].related){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            index=*nodes[index].related;
        }
        return Status::Ok;
    }

    static Status check_array(const ValueLayout& layout,Kind kind,std::size_t extent,
                              OperationBudget& budget) noexcept {
        auto root=layout.root();
        auto st=resolve(layout,root,budget);if(st!=Status::Ok)return st;
        const auto& nodes=*layout.nodes();
        const auto& array=nodes[root];
        if(array.kind!=Kind::Array || !array.element || array.dimensions.size()!=1 ||
           array.dimensions.front()!=extent)return Status::InvalidArgument;
        auto element=*array.element;
        st=resolve(layout,element,budget);if(st!=Status::Ok)return st;
        return nodes[element].kind==kind?Status::Ok:Status::InvalidArgument;
    }
};

} // namespace dds::xtypes::detail
