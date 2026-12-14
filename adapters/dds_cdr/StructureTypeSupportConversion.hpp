#pragma once

#include "DynamicExecutionTypeSupport.hpp"
#include "StaticTypeSupport.hpp"

#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// 검토된 field pack과 직접 native 구조체의 field 집합을 MemberId로 대조한다.
// CDR 바이트나 이름 기반 추정, generic TryConstruct, 새 arena 생성은 이 경로에서 사용하지 않는다.
class StructureTypeSupportConversion final {
public:
    template<class T,class... Fields>
    static Status to_dynamic(const StaticTypeSupport<T,Fields...>& source_support,const ConstSampleRef& source,
                             const DynamicExecutionTypeSupport& target_support,const SampleRef& target,
                             OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const T*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto layout=target_support.state_->execution.layout();
        std::vector<LayoutAddress> mapping;
        auto st=map_fields<T,Fields...>(layout,source_support.state_->framing,budget,mapping);
        if(st!=Status::Ok)return st;
        std::size_t measured=0;
        using Codec=StaticFinalStructCodec<T,Fields...>;
        st=Codec::size(*input,source_support.state_->profile,budget,measured,source_support.state_->framing);
        if(st!=Status::Ok)return st;
        // 모든 필드의 도메인/위치 검증 뒤 같은 target owner에 후보를 준비한다.
        StagedWrite candidate;
        st=output->begin_write(layout,candidate,budget);if(st!=Status::Ok)return st;
        std::uint64_t root=0;
        st=candidate.root_instance(root);if(st!=Status::Ok)return st;
        std::size_t index=0;
        if(!((st=write_field<T,Fields>(*input,candidate,root,mapping[index++],budget),st==Status::Ok) && ...))
            return st;
        return candidate.commit_checked(budget);
    }

    // 읽는 동안 하나의 bound DAT revision을 사용한다. 기존 static 값을 seed로 한 후보만 채운다.
    template<class T,class... Fields>
    static Status from_dynamic(const DynamicExecutionTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<T,Fields...>& target_support,const SampleRef& target,
                               OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<T*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto layout=source_support.state_->execution.layout();
        std::vector<LayoutAddress> mapping;
        auto st=map_fields<T,Fields...>(layout,target_support.state_->framing,budget,mapping);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::uint64_t root=0;
        st=access.root_instance(root);if(st!=Status::Ok)return st;
        st=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));
        if(st!=Status::Ok)return st;
        try{
            auto candidate=std::make_unique<T>(*output);
            std::size_t index=0;
            if(!((st=read_field<T,Fields>(*candidate,access,root,mapping[index++],budget),st==Status::Ok) && ...))
                return st;
            // 대상 profile의 wire cap과 no-throw assignment는 기존 FINAL 값 교체가 관리한다.
            return target_support.replace_final(*candidate,*output,budget);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

private:
    template<class T,class F>
    using FieldType=std::remove_reference_t<decltype(std::declval<T&>().*F::pointer)>;
    template<class T,class F>
    using FieldTraits=StaticFinalFieldTraits<FieldType<T,F>>;

    template<class V>
    static constexpr Kind value_kind() noexcept {
        if constexpr(std::is_same_v<V,bool>)return Kind::Boolean;
        else if constexpr(std::is_same_v<V,std::int32_t>)return Kind::Int32;
        else return Kind::None;
    }

    template<class T,class... Fields>
    static Status map_fields(const ValueLayout& layout,StaticAggregateFraming framing,
                             OperationBudget& budget,std::vector<LayoutAddress>& out) noexcept {
        static_assert(sizeof...(Fields)>0 && StaticFinalStructCodec<T,Fields...>::reviewed);
        const auto type=layout.model_type();
        const auto* definition=std::get_if<StructSpec>(&type.spec());
        if(!definition || definition->ext!=AggregateExt::Final || definition->base ||
           framing!=StaticAggregateFraming::Bare)return Status::Unsupported;
        if(definition->members.size()!=sizeof...(Fields))return Status::InvalidArgument;
        constexpr auto count=sizeof...(Fields);
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(LayoutAddress))return Status::LimitExceeded;
        auto st=budget.charge(count,count,count*sizeof(LayoutAddress));if(st!=Status::Ok)return st;
        try{
            std::vector<LayoutAddress> candidate;
            candidate.reserve(count);
            if(!((st=map_field<Fields>(layout,*definition,value_kind<typename FieldTraits<T,Fields>::Value>(),
                                      FieldTraits<T,Fields>::optional,budget,candidate),
                  st==Status::Ok) && ...))return st;
            out.swap(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    template<class F>
    static Status map_field(const ValueLayout& layout,const StructSpec& definition,Kind kind,bool optional,
                            OperationBudget& budget,std::vector<LayoutAddress>& target) {
        if(kind==Kind::None)return Status::Unsupported;
        auto st=budget.charge(definition.members.size(),0,0);if(st!=Status::Ok)return st;
        LayoutAddress address{};
        st=layout.resolve_declared(F::id,address);
        if(st==Status::NotFound)return Status::InvalidArgument;
        if(st!=Status::Ok)return st;
        const auto& slot=(*layout.nodes())[address.node].slots[address.slot];
        if(slot.declaration_index>=definition.members.size())return Status::Error;
        const auto& member=definition.members[slot.declaration_index];
        if(member.id!=F::id)return Status::Error;
        if(member.optional!=optional)return Status::InvalidArgument;
        if(member.key || member.external || member.non_serialized)return Status::Unsupported;
        auto child=slot.child;
        const auto& nodes=*layout.nodes();
        while(nodes[child].related){
            st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            child=*nodes[child].related;
        }
        if(nodes[child].kind!=kind)return Status::InvalidArgument;
        target.push_back(address);
        return Status::Ok;
    }

    template<class T,class F>
    static Status read_field(T& candidate,const ConstBoundAccess& access,std::uint64_t root,LayoutAddress address,
                             OperationBudget& budget) noexcept {
        using Traits=FieldTraits<T,F>;
        using V=typename Traits::Value;
        constexpr auto kind=value_kind<V>();
        auto& field=candidate.*F::pointer;
        // optional 부재는 값 default와 구분하고 typed 후보만 변경한다.
        if constexpr(Traits::optional){
            bool present=false;
            const auto presence=access.slot_present(root,address,present,budget);
            if(presence!=Status::Ok)return presence;
            if(!present){field.reset();return Status::Ok;}
        }
        ValueInput value{};
        const auto st=access.read_slot(root,address,value,budget);
        if(st!=Status::Ok)return st;
        if(value.kind!=kind)return Status::Error;
        if constexpr(kind==Kind::Boolean){
            const auto* boolean=std::get_if<bool>(&value.scalar);
            if(!boolean)return Status::Error;
            field=*boolean;
        }else if constexpr(kind==Kind::Int32){
            // 기존 typed DAT는 Int32의 checked 값을 int64 대안으로 읽는다.
            const auto* number=std::get_if<std::int64_t>(&value.scalar);
            if(!number || *number<(std::numeric_limits<std::int32_t>::min)() ||
               *number>(std::numeric_limits<std::int32_t>::max)())return Status::Error;
            field=static_cast<V>(*number);
        }else return Status::Unsupported;
        return Status::Ok;
    }

    template<class T,class F>
    static Status write_field(const T& sample,StagedWrite& candidate,std::uint64_t root,LayoutAddress address,
                              OperationBudget& budget) noexcept {
        using Traits=FieldTraits<T,F>;
        using V=typename Traits::Value;
        constexpr auto kind=value_kind<V>();
        const auto& field=sample.*F::pointer;
        if constexpr(Traits::optional){
            if(!field)return candidate.clear_optional(root,address,budget);
        }
        const V& value=[&]() -> const V& {
            if constexpr(Traits::optional)return *field;
            else return field;
        }();
        // stage.write_slot은 원소 검증 성공 후에만 optional presence를 만든다.
        if constexpr(kind==Kind::Boolean)
            return candidate.write_slot(root,address,ValueInput{kind,value},budget);
        else if constexpr(kind==Kind::Int32)
            return candidate.write_slot(root,address,ValueInput{kind,std::int64_t{value}},budget);
        else return Status::Unsupported;
    }
};

} // namespace dds::xtypes::detail
