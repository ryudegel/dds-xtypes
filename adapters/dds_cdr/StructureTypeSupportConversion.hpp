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
        auto st=map_fields<T,Fields...>(layout,source_support.state_->framing,
                                        target_support.state_->options.graph,budget,mapping);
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
        auto st=map_fields<T,Fields...>(layout,target_support.state_->framing,
                                        source_support.state_->options.graph,budget,mapping);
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

    template<class T,class... Fields>
    static Status map_fields(const ValueLayout& layout,StaticAggregateFraming framing,bool native_graph,
                             OperationBudget& budget,std::vector<LayoutAddress>& out) noexcept {
        static_assert(sizeof...(Fields)>0 && StaticFinalStructCodec<T,Fields...>::reviewed);
        auto type=layout.model_type();
        const auto& nodes=*layout.nodes();
        auto resolved=layout.root();
        // alias는 이미 pin한 layout과 같은 Arena에서만 따라간다. 새 타입 또는 임시 선언은 만들지 않는다.
        while(const auto* alias=std::get_if<AliasSpec>(&type.spec())){
            const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok)return debit;
            if(!nodes[resolved].related)return Status::Error;
            resolved=*nodes[resolved].related;
            type=type.related(alias->base);
        }
        const auto* definition=std::get_if<StructSpec>(&type.spec());
        if(!definition || !matching_profile(definition->ext,framing,native_graph) ||
           (definition->base && definition->ext!=AggregateExt::Final))return Status::Unsupported;
        // FINAL 상속은 기존 base-first layout의 전체 effective field 집합만 대조한다.
        const auto member_count=nodes[resolved].slots.size();
        if(member_count!=sizeof...(Fields))return Status::InvalidArgument;
        constexpr auto count=sizeof...(Fields);
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(LayoutAddress))return Status::LimitExceeded;
        auto st=budget.charge(count,count,count*sizeof(LayoutAddress));if(st!=Status::Ok)return st;
        try{
            std::vector<LayoutAddress> candidate;
            candidate.reserve(count);
            if(!((st=map_field<Fields>(layout,definition->ext,member_count,
                                      value_kind<typename FieldTraits<T,Fields>::Value>(),FieldTraits<T,Fields>::optional,
                                      budget,candidate),
                  st==Status::Ok) && ...))return st;
            out.swap(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    // DDS-XTypes 1.3 Table 35의 이미 지원되는 profile만 사용한다.
    // APPENDABLE은 양쪽 exact field 집합과 실제 native graph 실행 증거가 있을 때만 열린다.
    static bool matching_profile(AggregateExt ext,StaticAggregateFraming framing,bool native_graph) noexcept {
        switch(framing){
        case StaticAggregateFraming::Bare:return ext==AggregateExt::Final;
        case StaticAggregateFraming::PlainAppendableExact:
        case StaticAggregateFraming::DelimitedExact:return ext==AggregateExt::Appendable && native_graph;
        }
        return false;
    }

    template<class F>
    static Status map_field(const ValueLayout& layout,AggregateExt ext,std::size_t member_count,Kind kind,
                            bool optional,OperationBudget& budget,std::vector<LayoutAddress>& target) {
        if(kind==Kind::None)return Status::Unsupported;
        auto st=budget.charge(member_count,0,0);if(st!=Status::Ok)return st;
        LayoutAddress address{};
        st=layout.resolve_declared(F::id,address);
        if(st==Status::NotFound)return Status::InvalidArgument;
        if(st!=Status::Ok)return st;
        LayoutMemberDeclaration declaration;
        st=layout.structure_member_declaration(address,budget,declaration);
        if(st!=Status::Ok)return st;
        const auto* owner=std::get_if<StructSpec>(&declaration.owner.spec());
        if(!owner || owner->ext!=ext || declaration.index>=owner->members.size())return Status::Error;
        const auto& member=owner->members[declaration.index];
        if(member.id!=F::id)return Status::Error;
        if(member.optional!=optional)return Status::InvalidArgument;
        if(member.key || member.external || member.non_serialized)return Status::Unsupported;
        auto child=(*layout.nodes())[address.node].slots[address.slot].child;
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
        if constexpr(kind==Kind::None)return Status::Unsupported;
        else{
            using Holder=ScalarHolder<V>;
            const auto* stored=std::get_if<Holder>(&value.scalar);
            if(!stored)return Status::Error;
            if constexpr(!std::is_same_v<Holder,V>){
                if(*stored<static_cast<Holder>((std::numeric_limits<V>::min)()) ||
                   *stored>static_cast<Holder>((std::numeric_limits<V>::max)()))return Status::Error;
            }
            field=static_cast<V>(*stored);
            return Status::Ok;
        }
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
        if constexpr(kind==Kind::None)return Status::Unsupported;
        else return candidate.write_slot(root,address,ValueInput{kind,ScalarHolder<V>{value}},budget);
    }
};

} // namespace dds::xtypes::detail
