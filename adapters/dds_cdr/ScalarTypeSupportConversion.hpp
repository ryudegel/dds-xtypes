#pragma once

#include "DynamicExecutionTypeSupport.hpp"
#include "StaticTypeSupport.hpp"

#include <limits>
#include <type_traits>

namespace dds::xtypes::detail {

// 검토된 C++ fixed scalar와 DAT의 정확한 Kind/값 대안 대응을 root/field에서 공유한다.
class ScalarValueTransfer final {
public:
    template<class V>
    static constexpr Kind kind() noexcept {
        if constexpr(std::is_same_v<V,bool>)return Kind::Boolean;
        else if constexpr(std::is_same_v<V,std::int8_t>)return Kind::Int8;
        else if constexpr(std::is_same_v<V,std::int16_t>)return Kind::Int16;
        else if constexpr(std::is_same_v<V,std::int32_t>)return Kind::Int32;
        else if constexpr(std::is_same_v<V,std::int64_t>)return Kind::Int64;
        else if constexpr(std::is_same_v<V,std::uint8_t>)return Kind::UInt8;
        else if constexpr(std::is_same_v<V,std::uint16_t>)return Kind::UInt16;
        else if constexpr(std::is_same_v<V,std::uint32_t>)return Kind::UInt32;
        else if constexpr(std::is_same_v<V,std::uint64_t>)return Kind::UInt64;
        else if constexpr(std::is_same_v<V,float>)return Kind::Float32;
        else if constexpr(std::is_same_v<V,double>)return Kind::Float64;
        else return Kind::None;
    }

    // DAT는 좁은 정수도 canonical signed/unsigned 64비트 값으로 읽고 쓴다.
    template<class V>
    using ScalarHolder=std::conditional_t<std::is_integral_v<V> && !std::is_same_v<V,bool>,
        std::conditional_t<std::is_signed_v<V>,std::int64_t,std::uint64_t>,V>;

    template<class V>
    static ValueInput pack(V value) noexcept {
        static_assert(kind<V>()!=Kind::None);
        return {kind<V>(),ScalarHolder<V>{value}};
    }

    template<class V>
    static Status unpack(const ValueInput& input,V& out) noexcept {
        static_assert(kind<V>()!=Kind::None);
        if(input.kind!=kind<V>())return Status::Error;
        using Holder=ScalarHolder<V>;
        const auto* stored=std::get_if<Holder>(&input.scalar);
        if(!stored)return Status::Error;
        if constexpr(!std::is_same_v<Holder,V>){
            if(*stored<static_cast<Holder>((std::numeric_limits<V>::min)()) ||
               *stored>static_cast<Holder>((std::numeric_limits<V>::max)()))return Status::Error;
        }
        out=static_cast<V>(*stored);
        return Status::Ok;
    }
};

class ScalarTypeSupportConversion final {
public:
    // static binding의 값을 읽고 검증된 같은 Kind의 DAT root에만 전달한다.
    template<class T>
    static Status to_dynamic(const StaticTypeSupport<T>& source_support,const ConstSampleRef& source,
                             const DynamicExecutionTypeSupport& target_support,const SampleRef& target,
                             OperationBudget& budget) noexcept {
        static_assert(ReviewedStaticScalar<T>::supported);
        constexpr auto kind=ScalarValueTransfer::kind<T>();
        const auto st=check_root(target_support.state_->execution.layout(),kind,budget);
        if(st!=Status::Ok)return st;
        T value{};
        const auto read=source_support.get(source,budget,value);
        if(read!=Status::Ok)return read;
        return target_support.set(target,{},ScalarValueTransfer::pack(value),budget);
    }

    // bound native root의 canonical 값을 읽어 기존 static setter로만 완성 값을 발행한다.
    template<class T>
    static Status from_dynamic(const DynamicExecutionTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<T>& target_support,const SampleRef& target,
                               OperationBudget& budget) noexcept {
        static_assert(ReviewedStaticScalar<T>::supported);
        constexpr auto kind=ScalarValueTransfer::kind<T>();
        auto st=check_root(source_support.state_->execution.layout(),kind,budget);
        if(st!=Status::Ok)return st;
        ValueInput input{};
        st=source_support.get(source,{},budget,input);
        if(st!=Status::Ok)return st;
        T candidate{};
        st=ScalarValueTransfer::unpack(input,candidate);
        if(st!=Status::Ok)return st;
        return target_support.set(target,candidate,budget);
    }

private:
    static Status check_root(const ValueLayout& layout,Kind kind,OperationBudget& budget) noexcept {
        auto root=layout.root();
        const auto& nodes=*layout.nodes();
        while(nodes[root].related){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            root=*nodes[root].related;
        }
        return nodes[root].kind==kind?Status::Ok:Status::InvalidArgument;
    }
};

} // namespace dds::xtypes::detail
