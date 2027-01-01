// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticTextCodec.hpp"
#include "SampleProfile.hpp"
#include "PrimitiveSequenceXcdr2.hpp"
#include "PrimitiveArrayXcdr2.hpp"
#include "StaticUnionCodec.hpp"
#include "StaticKeyProjection.hpp"
#include <array>
#include <dds/xtypes/detail/TypeSupport.hpp>

namespace dds::xtypes::detail {

class DynamicTypeSupport;
using DynamicExecutionTypeSupport=DynamicTypeSupport;
struct StaticTextSupportProfile {StaticScalarProfile wire;std::size_t max_units;};
// bare primitive collection의 representation을 명시한다. 기존 3/2 인자 초기화는 XCDR2 유지.
struct StaticPrimitiveSequenceSupportProfile {
    cdr::Endianness endian;std::size_t max_elements,max_bytes;
    cdr::CdrVersion version=cdr::CdrVersion::XCDR2;
};
struct StaticPrimitiveArraySupportProfile {
    cdr::Endianness endian;std::size_t max_bytes;
    cdr::CdrVersion version=cdr::CdrVersion::XCDR2;
};
// uint8_t collection은 일반 Octet이 아닌 canonical Boolean임을 별도 profile로 구분한다.
struct StaticBooleanSequenceSupportProfile {
    cdr::Endianness endian;std::size_t max_elements,max_bytes;
    cdr::CdrVersion version=cdr::CdrVersion::XCDR2;
};
struct StaticBooleanArraySupportProfile {
    cdr::Endianness endian;std::size_t max_bytes;
    cdr::CdrVersion version=cdr::CdrVersion::XCDR2;
};
// 내부 기존 소스 이름의 호환 alias. 신규 코드는 명시 version을 가진 위 이름을 사용한다.
using StaticXcdr2SequenceSupportProfile=StaticPrimitiveSequenceSupportProfile;
using StaticXcdr2ArraySupportProfile=StaticPrimitiveArraySupportProfile;
using StaticXcdr2BooleanSequenceSupportProfile=StaticBooleanSequenceSupportProfile;
using StaticXcdr2BooleanArraySupportProfile=StaticBooleanArraySupportProfile;
// uint8_t keeps the historical Boolean domain. std::byte maps unrestricted octets.
template<class T> struct StaticCollectionShape {
    using Element=std::int32_t;
    static constexpr bool sequence=false;
    static constexpr std::size_t extent=0;
};
template<class E> struct StaticCollectionShape<std::vector<E>> {
    using Element=E;
    static constexpr bool sequence=(ReviewedStaticScalar<E>::supported && !std::is_same_v<E,bool> && !std::is_enum_v<E>) ||
                                    std::is_same_v<E,std::byte>;
    static constexpr std::size_t extent=0;
};
template<class E,std::size_t N> struct StaticCollectionShape<std::array<E,N>> {
    using Element=E;
    static constexpr bool sequence=false;
    static constexpr std::size_t extent=StaticCollectionShape<std::vector<E>>::sequence?N:0;
};

// 명시적인 검토 field pack을 가진 FINAL aggregate만 같은 owner에 연결한다.
// 이 내부 템플릿은 IDL 생성기나 자동 reflection/필드 완전성 증명을 대체하지 않는다.
template<class T,class... Fields> class StaticTypeSupport final : public TypeSupport {
    static constexpr bool final_struct=sizeof...(Fields)!=0;
    using FinalCodec=StaticFinalStructCodec<T,Fields...>;
    static constexpr bool text=std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>;
    using Shape=StaticCollectionShape<T>;
    using SequenceElement=typename Shape::Element;
    using ArrayElement=typename Shape::Element;
    static constexpr bool sequence=Shape::sequence;
    static constexpr auto array_extent=Shape::extent;
    static constexpr bool array=array_extent!=0;
    static constexpr bool boolean_sequence=sequence && std::is_same_v<SequenceElement,std::uint8_t>;
    static constexpr bool boolean_array=array && std::is_same_v<ArrayElement,std::uint8_t>;
    static_assert(ReviewedStaticScalar<T>::supported || text || sequence || array || final_struct,
        "reviewed static value required");
    static_assert(!final_struct || (!text && !sequence && !array && !ReviewedStaticScalar<T>::supported &&
        FinalCodec::reviewed && std::is_nothrow_default_constructible_v<T>),
        "reviewed FINAL aggregate field pack and default construction required");
    using Profile=std::conditional_t<text,StaticTextSupportProfile,
        std::conditional_t<sequence,std::conditional_t<boolean_sequence,StaticBooleanSequenceSupportProfile,StaticPrimitiveSequenceSupportProfile>,
            std::conditional_t<array,std::conditional_t<boolean_array,StaticBooleanArraySupportProfile,StaticPrimitiveArraySupportProfile>,StaticScalarProfile>>>;
    struct State {std::string name;Profile profile;StaticAggregateFraming framing;};
public:
    static Status create(std::string_view name,Profile profile,OperationBudget& budget,
                         std::shared_ptr<const StaticTypeSupport>& out) noexcept {
        return create_profile(name,profile,StaticAggregateFraming::Bare,budget,out);
    }

    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    static Status create_mutable(std::string_view name,Profile profile,OperationBudget& budget,
                                 std::shared_ptr<const StaticTypeSupport>& out) noexcept {
        return create_profile(name,profile,StaticAggregateFraming::Mutable,budget,out);
    }
    // 내부 exact XCDR2 APPENDABLE profile. caller가 동일 검토 schema를 선택해야 한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    static Status create_delimited_exact(std::string_view name,Profile profile,OperationBudget& budget,
                                        std::shared_ptr<const StaticTypeSupport>& out) noexcept {
        return create_profile(name,profile,StaticAggregateFraming::DelimitedExact,budget,out);
    }

    // XCDR1 APPENDABLE의 동일 schema exact PLAIN_CDR 경로. optional/evolution은 지원하지 않는다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    static Status create_plain_appendable_exact(std::string_view name,Profile profile,OperationBudget& budget,
                                               std::shared_ptr<const StaticTypeSupport>& out) noexcept {
        return create_profile(name,profile,StaticAggregateFraming::PlainAppendableExact,budget,out);
    }

private:
    static Status create_profile(std::string_view name,Profile profile,StaticAggregateFraming framing,
                                 OperationBudget& budget,std::shared_ptr<const StaticTypeSupport>& out) noexcept {
        if(name.empty()) return Status::InvalidArgument;
        std::size_t size=0;
        // 큰 고정 배열을 크기 검증 목적으로 stack에 생성하지 않는다.
        Status status;
        if constexpr(array)status=array_size(profile,budget,size);
        else if constexpr(final_struct){
            // field pack의 최소/default sample을 stack에 만들지 않는다.
            status=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));
            if(status!=Status::Ok)return status;
            try{
                const auto candidate=std::make_unique<T>();
                status=FinalCodec::size(*candidate,profile,budget,size,framing);
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }else status=size_value(T{},profile,budget,size);
        if(status!=Status::Ok) return status;
        status=budget.charge(1,1,name.size());
        if(status!=Status::Ok) return status;
        try {
            auto state=std::make_shared<const State>(State{std::string(name),profile,framing});
            auto candidate=std::shared_ptr<const StaticTypeSupport>(new StaticTypeSupport(std::move(state)));
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
public:
    explicit operator bool() const noexcept {return bool(state_);}
    // Store only a weak reference. A call pins the caller's shared object.
    Status borrow_sample(const std::shared_ptr<const T>& sample,ConstSampleRef& out) const noexcept {
        return borrow_shared(sample,out);
    }
    Status borrow_sample(const std::shared_ptr<T>& sample,SampleRef& out) const noexcept {
        return borrow_shared(sample,out);
    }
    Status borrow_sample(const std::shared_ptr<T>& sample,ConstSampleRef& out) const noexcept {
        const std::shared_ptr<const T> owner=sample;
        return borrow_sample(owner,out);
    }
    Status borrow_sample(std::shared_ptr<T>&&,ConstSampleRef&) const=delete;
    Status borrow_sample(const T&&,ConstSampleRef&) const=delete;
    Status borrow_sample(T&&,SampleRef&) const=delete;
    Status borrow_sample(const std::shared_ptr<const T>&&,ConstSampleRef&) const=delete;
    Status borrow_sample(std::shared_ptr<T>&&,SampleRef&) const=delete;

    Status get_profile(ValidatedProfile& out) const noexcept override {
        if(!state_)return Status::Precondition;
        ValidatedProfile next;
        next.static_binding_=state_;
        const auto& p=state_->profile;
        if constexpr(text)next.body_={p.wire.endian,p.wire.max_bytes,p.max_units,p.wire.version};
        else if constexpr(sequence)next.body_={p.endian,p.max_bytes,p.max_elements,p.version};
        else next.body_={p.endian,p.max_bytes,array_extent,p.version};
        if(state_->framing==StaticAggregateFraming::Mutable)next.encoding_=cdr::Encoding::PARAMETER_LIST;
        if(state_->framing==StaticAggregateFraming::DelimitedExact)next.encoding_=cdr::Encoding::DELIMITED;
        if(!next.body_.valid())return Status::InvalidArgument;
        out=std::move(next);
        return Status::Ok;
    }
    std::string_view get_type_name() const noexcept override {return state_->name;}
    Status is_keyed(bool& out) const noexcept override {
        if(!state_)return Status::Precondition;
        if constexpr(final_struct)out=FinalCodec::root_keyed;
        else out=false;
        return Status::Ok;
    }
    Status create_data(OperationBudget& budget,OwnedSample& out) const noexcept override {
        constexpr auto items=array?array_extent:final_struct?sizeof...(Fields):1;
        const auto work=budget.charge(items,items,sizeof(T));
        if(work!=Status::Ok) return work;
        try {return adopt_owned(std::make_shared<T>(),out);}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && ReviewedStaticScalar<U>::supported,int> =0>
    Status get(const ConstSampleRef& sample,OperationBudget& budget,T& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value) return Status::Precondition;
        const auto status=budget.charge(1,1,sizeof(T));
        if(status==Status::Ok) out=*value;
        return status;
    }
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && ReviewedStaticScalar<U>::supported,int> =0>
    Status set(const SampleRef& sample,T input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value) return Status::Precondition;
        const auto status=budget.charge(1,1,sizeof(T));
        // 검토된 scalar 대입에는 별도 실패 단계가 없으며 예산 실패 전 원본을 유지한다.
        if(status==Status::Ok) *value=input;
        return status;
    }
    // String8/16 값은 owner를 확인하고 독립 사본으로만 교환한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && text,int> =0>
    Status get_text(const ConstSampleRef& sample,OperationBudget& budget,T& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&out)return Status::InvalidArgument;
        return replace_text(*value,out,budget);
    }
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && text,int> =0>
    Status set_text(const SampleRef& sample,const T& input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&input)return Status::InvalidArgument;
        return replace_text(input,*value,budget);
    }
    // std::allocator의 독립 문자열 후보를 검증한 뒤 이동 발행한다.
    // 실패 시 후보와 대상은 그대로다. 성공 시 후보는 이전 대상 데이터를 비우고 반환한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && text,int> =0>
    Status set_text_candidate(const SampleRef& sample,T&& input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&input)return Status::InvalidArgument;
        const auto st=validate_text_profile(input,budget);
        if(st!=Status::Ok)return st;
        static_assert(noexcept(value->swap(input)) && noexcept(input.clear()));
        value->swap(input);
        input.clear();
        return Status::Ok;
    }
    // sequence 전체 값 접근: 내부 소유 저장소를 노출하지 않고 독립 후보만 발행한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && sequence,int> =0>
    Status get_sequence(const ConstSampleRef& sample,OperationBudget& budget,T& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&out)return Status::InvalidArgument;
        return replace_sequence(*value,out,budget);
    }
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && sequence,int> =0>
    Status set_sequence(const SampleRef& sample,const T& input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&input)return Status::InvalidArgument;
        return replace_sequence(input,*value,budget);
    }
    // 고정 배열 전체 값 접근: extent는 C++ 타입이 결정하며 외부 주소를 저장하지 않는다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && array,int> =0>
    Status get_array(const ConstSampleRef& sample,OperationBudget& budget,T& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&out)return Status::InvalidArgument;
        return replace_array(*value,out,budget);
    }
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && array,int> =0>
    Status set_array(const SampleRef& sample,const T& input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&input)return Status::InvalidArgument;
        return replace_array(input,*value,budget);
    }
    // 검토된 FINAL field pack의 전체 값만 복제한다. 지원 instance의 sample owner를 확인한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status get_final(const ConstSampleRef& sample,OperationBudget& budget,T& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&out)return Status::InvalidArgument;
        return replace_final(*value,out,budget);
    }
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status set_final(const SampleRef& sample,const T& input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        if(value==&input)return Status::InvalidArgument;
        return replace_final(input,*value,budget);
    }
    // 검토된 구조체의 고정 key 선언 최대는 sample wire profile과 독립이다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status key_maximum_size(OperationBudget& budget,std::size_t& out) const noexcept {
        return FinalCodec::key_maximum_size(budget,out);
    }
    // 같은 support가 소유한 표본에서만 canonical key를 읽는다.
    // byte_limit은 실행 scratch cap이며 실패 시 hash 출력은 유지한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status calculate_key_hash(const ConstSampleRef& sample,std::size_t byte_limit,
                              OperationBudget& budget,KeyHash& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        return FinalCodec::calculate_key_hash(*value,byte_limit,budget,out);
    }

    Status get_key_hash(const ConstSampleRef& sample,OperationBudget& budget,KeyHash& out) const noexcept override {
        if constexpr(final_struct && FinalCodec::root_keyed){
            const auto byteLimit=budget.remaining().bytes;
            if(!byteLimit)return Status::BudgetExceeded;
            return calculate_key_hash(sample,byteLimit,budget,out);
        }else return Status::Precondition;
    }

    // FINAL에서는 이전과 동일하게 bare body 타입 상한을 반환한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status max_final_serialized_size(OperationBudget& budget,std::size_t& out) const noexcept {
        if(state_->framing!=StaticAggregateFraming::Bare)return Status::Unsupported;
        return FinalCodec::max_bare_size(state_->profile,budget,out);
    }
    // 선택된 XCDR2 APPENDABLE profile의 선언 상한은 DHEADER를 포함한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status max_delimited_serialized_size(OperationBudget& budget,std::size_t& out) const noexcept {
        if(state_->framing!=StaticAggregateFraming::DelimitedExact)return Status::Unsupported;
        return FinalCodec::max_size(state_->profile,budget,out,state_->framing);
    }
    // PLAIN_CDR body 또는 DELIMITED_CDR frame을 선택 profile의 규칙으로 계산한다.
    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && final_struct,int> =0>
    Status max_appendable_serialized_size(OperationBudget& budget,std::size_t& out) const noexcept {
        if(state_->framing!=StaticAggregateFraming::DelimitedExact &&
           state_->framing!=StaticAggregateFraming::PlainAppendableExact)return Status::Unsupported;
        return FinalCodec::max_size(state_->profile,budget,out,state_->framing);
    }
    // 타입의 정확한 선언 최대가 있는 profile만 질의한다. 문자열/sequence의 실행 cap은 증거가 아니다.
    Status get_serialized_sample_max_size(OperationBudget& budget,SampleSizeBound& out) const noexcept override {
        if(!state_)return Status::Precondition;
        SampleSizeBound next;
        if constexpr(!text && !sequence){
            const auto st=maximum_serialized_size(budget,next.bytes);
            if(st!=Status::Ok)return st;
            next.knowledge=SampleSizeBound::Knowledge::Exact;
        }
        out=next;
        return Status::Ok;
    }
    Status maximum_serialized_size(OperationBudget& budget,std::size_t& out) const noexcept {
        if constexpr(text || sequence)return Status::Unsupported;
        else if constexpr(final_struct)return FinalCodec::max_size(state_->profile,budget,out,state_->framing);
        else{
            auto profile=state_->profile;
            profile.max_bytes=(std::numeric_limits<std::size_t>::max)();
            if constexpr(array)return array_size(profile,budget,out);
            else return StaticScalarCodec<T>::size(T{},profile,budget,out);
        }
    }
    Status serialized_size(const ConstSampleRef& sample,OperationBudget& budget,std::size_t& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        if constexpr(final_struct)return FinalCodec::size(*value,state_->profile,budget,out,state_->framing);
        else return size_value(*value,state_->profile,budget,out);
    }
    Status serialize(const ConstSampleRef& sample,OperationBudget& budget,
                     std::vector<std::uint8_t>& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        return encode_value(*value,budget,out);
    }
    Status encode_direct(const T& sample,MutableByteView output,OperationBudget& budget,
                         std::size_t& written) const noexcept {
        return serialize_into_checked(sample,output,budget,written,
            [this](const T& value,OperationBudget& work,std::size_t& bytes) noexcept {
                if constexpr(final_struct)return FinalCodec::size(value,state_->profile,work,bytes,state_->framing);
                else return size_value(value,state_->profile,work,bytes);
            },
            [this](const T& value,OperationBudget& work,std::vector<std::uint8_t>& bytes) noexcept {
                return encode_value(value,work,bytes);
            });
    }
private:
    Status encode_value(const T& input,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        const auto* value=std::addressof(input);
        if constexpr(text)return StaticTextCodec<typename T::value_type>::encode_atomic(*value,
            state_->profile.max_units,state_->profile.wire,budget,out);
        else if constexpr(sequence)return sequence_codec(state_->profile).encode_atomic(*value,budget,out);
        else if constexpr(array){
            try{return array_codec(state_->profile).encode_atomic(value->data(),array_extent,budget,out);}
            catch(const std::length_error&){return Status::LimitExceeded;}
            catch(...){return Status::Error;}
        }
        else if constexpr(final_struct)return FinalCodec::encode_atomic(*value,state_->profile,budget,out,state_->framing);
        else return StaticScalarCodec<T>::encode_atomic(*value,state_->profile,budget,out);
    }
public:
    Status copy_data(const ConstSampleRef& source,const SampleRef& target,OperationBudget& budget) const noexcept override {
        const auto source_pin=lock_sample(source);
        const auto target_pin=lock_sample(target);
        const auto* from=static_cast<const T*>(source_pin.get());
        auto* to=static_cast<T*>(target_pin.get());
        if(!from || !to)return Status::Precondition;
        if(from==to)return Status::InvalidArgument;
        if constexpr(sequence){
            // typed set/get과 같은 cap/Boolean 후보 검증을 copy에도 적용한다.
            return replace_sequence(*from,*to,budget);
        }else if constexpr(text) {
            return replace_text(*from,*to,budget);
        } else if constexpr(array) {
            return replace_array(*from,*to,budget);
        } else if constexpr(final_struct) {
            return replace_final(*from,*to,budget);
        } else {
            const auto st=budget.charge(1,1,sizeof(T));
            if(st==Status::Ok)*to=*from;
            return st;
        }
    }

    Status data_to_string(const ConstSampleRef& sample,std::size_t max_chars,OperationBudget& budget,
                          std::string& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value)return Status::Precondition;
        if constexpr(text)return StaticTextCodec<typename T::value_type>::print_data(*value,max_chars,budget,out);
        else if constexpr(sequence || array)return print_collection(*value,max_chars,budget,out);
        else if constexpr(final_struct)return FinalCodec::print_data(*value,max_chars,budget,out);
        else return StaticScalarCodec<T>::print_data(*value,max_chars,budget,out);
    }
    template<class WriterCodec,class U=T,std::enable_if_t<std::is_same_v<U,T> && final_struct,int> =0>
    Status deserialize_appendable_from(ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept {
        if(state_->framing!=StaticAggregateFraming::DelimitedExact &&
           state_->framing!=StaticAggregateFraming::PlainAppendableExact)return Status::Precondition;
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        return StaticAppendableReader<FinalCodec,WriterCodec>::decode_exact(bytes,state_->profile,*value,budget);
    }
    Status deserialize(ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept override {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value)return Status::Precondition;
        return deserialize_bare(bytes,*value,budget);
    }

    Status validate_decode_policy(const ValidatedProfile& candidate) const noexcept {
        if(!candidate || !state_)return Status::Precondition;
        if(!owner_matches(state_,candidate.static_binding_) || candidate.framing())return Status::Unsupported;
        return validate_core_profile_support(candidate);
    }
    Status deserialize_bare(ByteView bytes,const ValidatedProfile& candidate,T& target,
                            OperationBudget& budget) const noexcept {
        const auto st=validate_decode_policy(candidate);
        return st==Status::Ok?deserialize_bare(bytes,target,budget):st;
    }
    Status deserialize_bare(ByteView bytes,T& target,OperationBudget& budget) const noexcept {
        auto* value=&target;
        // 기존 문자열 codec이 strict UTF 및 exact frame을 검증한 뒤에만 대상에 발행한다.
        if constexpr(text)return StaticTextCodec<typename T::value_type>::decode_bare_exact(bytes,
            state_->profile.max_units,state_->profile.wire,*value,budget);
        else if constexpr(sequence)return sequence_codec(state_->profile).decode_exact_atomic(bytes,*value,budget);
        else if constexpr(array){
            try{return array_codec(state_->profile).decode_exact_atomic(bytes,value->data(),array_extent,budget);}
            catch(const std::length_error&){return Status::LimitExceeded;}
            catch(...){return Status::Error;}
        }
        else if constexpr(final_struct)return FinalCodec::decode_exact(bytes,state_->profile,*value,budget,state_->framing);
        else return StaticScalarCodec<T>::decode_bare_exact(bytes,state_->profile,*value,budget);
    }

    // A transport extent delimits variable-size bodies without trial decoding.
    Status deserialize_bare_prefix(ByteView bytes,std::size_t extent,T& target,OperationBudget& budget,
                                   std::size_t& consumed) const noexcept {
        if(extent>bytes.size || (extent && !bytes.data))return Status::Malformed;
        const auto st=deserialize_bare({bytes.data,extent},target,budget);
        if(st==Status::Ok)consumed=extent;
        return st;
    }

    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && ReviewedStaticScalar<U>::supported,int> =0>
    Status deserialize_bare_prefix(ByteView bytes,T& target,OperationBudget& budget,
                                   std::size_t& consumed) const noexcept {
        return StaticScalarCodec<T>::decode_bare_prefix(bytes,state_->profile,target,budget,consumed);
    }

    Status deserialize_framed_prefix(ByteView bytes,std::size_t extent,SampleFraming framing,T& target,
                                     OperationBudget& budget,std::size_t& consumed) const noexcept {
        const auto context=sample_frame_context(framing);
        if(!context)return Status::Unsupported;
        if(extent>bytes.size)return Status::Malformed;
        ValidatedProfile bound;
        auto st=get_profile(bound);if(st!=Status::Ok)return st;
        ByteView body{};
        st=inspect_sample_frame({bytes.data,extent},*context,bound.body(),bound.encoding(),budget,body);
        if(st!=Status::Ok)return st;
        st=deserialize_bare(body,target,budget);
        if(st==Status::Ok)consumed=extent;
        return st;
    }

    template<class U=T,std::enable_if_t<std::is_same_v<T,U> && std::is_nothrow_swappable_v<U>,int> =0>
    Status decode_with_staging(ByteView bytes,T& target,T& staging,OperationBudget& budget) const noexcept {
        if(std::addressof(target)==std::addressof(staging))return Status::InvalidArgument;
        const auto st=deserialize_bare(bytes,staging,budget);
        if(st!=Status::Ok)return st;
        using std::swap;
        swap(target,staging);
        return Status::Ok;
    }
private:
    friend class TextTypeSupportConversion;
    friend class CollectionTypeSupportConversion;
    friend class StructureTypeSupportConversion;
    // SUP_CONVERT만 동기 source text view를 얻는다. 임의 callback이나 caller view 반환은 없다.
    template<class Char>
    friend Status copy_text_to_dynamic(const StaticTypeSupport<std::basic_string<Char>>&,
                                       const ConstSampleRef&,const DynamicExecutionTypeSupport&,
                                       const SampleRef&,OperationBudget&) noexcept;

    // Primitive collection의 진단은 wire 포맷과 분리된다.
    // 문자열 한도 초과 시 잘린 결과를 발행하지 않는다.
    static Status print_collection(const T& value,std::size_t max_chars,OperationBudget& budget,
                                   std::string& out) noexcept {
        if constexpr(!(sequence || array))return Status::Unsupported;
        else{
            return print_list_tokens(value.size(),max_chars,budget,out,
                [&](std::size_t i,std::string& candidate) noexcept {
                    if constexpr(boolean_sequence || boolean_array){
                        if(value[i]>1)return Status::InvalidArgument;
                        return append_diagnostic_scalar(value[i]!=0,candidate,max_chars,budget);
                    }else if constexpr(std::is_same_v<SequenceElement,std::byte>)
                        return append_diagnostic_scalar(std::to_integer<unsigned>(value[i]),candidate,max_chars,budget);
                    else return append_diagnostic_scalar(value[i],candidate,max_chars,budget);
                });
        }
    }
    Status replace_array(const T& source,T& target,OperationBudget& budget) const noexcept {
        if constexpr(!array)return Status::Unsupported;
        else{
            // 검증과 복사 비용을 모두 차감한 다음 noexcept 대입으로 발행한다.
            const auto work=budget.charge(array_extent,array_extent,sizeof(T));
            if(work!=Status::Ok)return work;
            if constexpr(boolean_array){
                const auto validate=budget.charge(array_extent,0,0);
                if(validate!=Status::Ok)return validate;
                try{require_boolean_octets(source.data(),array_extent);}
                catch(const std::invalid_argument&){return Status::InvalidArgument;}
                catch(...){return Status::Error;}
            }
            static_assert(std::is_nothrow_copy_assignable_v<T>);
            target=source;return Status::Ok;
        }
    }
    Status replace_final(const T& source,T& target,OperationBudget& budget) const noexcept {
        if constexpr(!final_struct)return Status::Unsupported;
        else{
            // optional presence를 포함한 실제 wire 크기와 후보 복사 비용을 발행 전에 검사한다.
            std::size_t measured=0;
            const auto st=FinalCodec::size(source,state_->profile,budget,measured,state_->framing);
            if(st!=Status::Ok)return st;
            const auto copy=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));
            if(copy!=Status::Ok)return copy;
            static_assert(std::is_nothrow_copy_assignable_v<T>);
            target=source;
            return Status::Ok;
        }
    }
    Status validate_text_profile(const T& value,OperationBudget& budget) const noexcept {
        // wire cap과 code-unit 한도를 기존 size 경로로 확인한다. 검증에 CDR 후보는 필요 없다.
        std::size_t measured=0;
        const auto st=size_value(value,state_->profile,budget,measured);
        if(st!=Status::Ok)return st;
        return StaticTextCodec<typename T::value_type>::validate_text(value,budget);
    }

    Status replace_text(const T& source,T& target,OperationBudget& budget) const noexcept {
        if constexpr(!text)return Status::Unsupported;
        else{
            const auto st=validate_text_profile(source,budget);
            if(st!=Status::Ok)return st;
            constexpr auto unit=sizeof(typename T::value_type);
            if(source.size()>=(std::numeric_limits<std::size_t>::max)()/unit)return Status::LimitExceeded;
            // 종결 unit을 포함한 논리 사본을 예약하고 swap까지 기존 값을 유지한다.
            const auto copy=budget.charge(source.size(),source.size(),(source.size()+1)*unit);
            if(copy!=Status::Ok)return copy;
            try{
                T candidate(source);
                static_assert(noexcept(target.swap(candidate)));
                target.swap(candidate);
                return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(const std::length_error&){return Status::LimitExceeded;}
             catch(...){return Status::Error;}
        }
    }
    Status replace_sequence(const T& source,T& target,OperationBudget& budget) const noexcept {
        if constexpr(!sequence)return Status::Unsupported;
        else{
            // wire bound 및 cap을 후보 생성 전 확인하고 Boolean domain도 검증한다.
            std::size_t size=0;
            const auto st=size_value(source,state_->profile,budget,size);
            if(st!=Status::Ok)return st;
            constexpr auto unit=sizeof(SequenceElement);
            if(source.size()>(std::numeric_limits<std::size_t>::max)()/unit)return Status::LimitExceeded;
            const auto work=budget.charge(source.size(),source.size(),source.size()*unit);
            if(work!=Status::Ok)return work;
            try{
                if constexpr(boolean_sequence){
                    const auto validate=budget.charge(source.size(),0,0);
                    if(validate!=Status::Ok)return validate;
                    require_boolean_octets(source.data(),source.size());
                }
                T candidate(source);
                static_assert(noexcept(target.swap(candidate)));
                target.swap(candidate);return Status::Ok;
            }catch(const std::invalid_argument&){return Status::InvalidArgument;}
             catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(const std::length_error&){return Status::LimitExceeded;}
             catch(...){return Status::Error;}
        }
    }
    static Status size_value(const T& value,Profile profile,OperationBudget& budget,std::size_t& out) noexcept {
        if constexpr(text)return StaticTextCodec<typename T::value_type>::size(value,profile.max_units,profile.wire,budget,out);
        else if constexpr(sequence)return sequence_size(value.size(),profile,budget,out);
        else if constexpr(array)return array_size(profile,budget,out);
        else if constexpr(final_struct)return FinalCodec::size(value,profile,budget,out);
        else return StaticScalarCodec<T>::size(value,profile,budget,out);
    }
    // create에서 endian 및 빈 frame 크기를 검증한 immutable profile만 실행에서 재사용한다.
    template<class P> static PrimitiveArrayCodec<ArrayElement> array_codec(P p){
        return PrimitiveArrayCodec<ArrayElement>(p.endian,array_extent,p.max_bytes,p.version);
    }
    template<class P> static Status array_size(P p,OperationBudget& budget,std::size_t& out) noexcept {
        try{return array_codec(p).size_checked(budget,out);}
        catch(const std::invalid_argument&){return Status::InvalidArgument;}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(...){return Status::Error;}
    }
    // 원소를 할당하기 전에 같은 wire size/실행 cap을 검증한다.
    static Status sequence_size(std::size_t count,Profile profile,OperationBudget& budget,std::size_t& out) noexcept {
        try{return sequence_codec(profile).size_checked(count,budget,out);}
        catch(const std::invalid_argument&){return Status::InvalidArgument;}
        catch(...){return Status::Error;}
    }
    template<class P> static PrimitiveSequenceCodec<SequenceElement> sequence_codec(P p) {
        return PrimitiveSequenceCodec<SequenceElement>(p.endian,p.max_elements,p.max_bytes,p.version);
    }
    explicit StaticTypeSupport(std::shared_ptr<const State> state) noexcept:state_(std::move(state)) {}
    std::shared_ptr<const void> binding_identity() const noexcept override {return state_;}
    const std::shared_ptr<const State> state_;
};

// Only generated bare FINAL entry points use these restrictions. The
// underlying codecs continue to own validation, budgets and publication.
template<cdr::CdrVersion Version,cdr::Endianness Endian,std::size_t Bytes>
struct GeneratedWire final {
    static_assert(Bytes>0);
    static constexpr bool matches(StaticScalarProfile p) noexcept {
        return p.version==Version && p.endian==Endian && p.max_bytes==Bytes;
    }
};

template<class Support,class Wire>
struct GeneratedSupport final {
    using Instance=TypeSupport;
    static Status create(std::string_view name,StaticScalarProfile p,OperationBudget& budget,
                         std::shared_ptr<const Instance>& out) noexcept {
        if(!Wire::matches(p))return Status::Unsupported;
        std::shared_ptr<const Support> next;
        const auto status=Support::create(name,p,budget,next);
        if(status==Status::Ok)out=std::move(next);
        return status;
    }
};

template<class T,class Codec,class Wire>
struct GeneratedUnion final {
    using Ext=cdr::Extensibility;
    static Status size(const T& value,StaticScalarProfile p,OperationBudget& budget,
                       std::size_t& out,Ext ext) noexcept {
        if(ext!=Ext::FINAL || !Wire::matches(p))return Status::Unsupported;
        return Codec::size(value,p,budget,out,ext);
    }
    static Status encode_atomic(const T& value,StaticScalarProfile p,OperationBudget& budget,
                                std::vector<std::uint8_t>& out,Ext ext) noexcept {
        if(ext!=Ext::FINAL || !Wire::matches(p))return Status::Unsupported;
        return Codec::encode_atomic(value,p,budget,out,ext);
    }
    static Status decode_exact(ByteView input,StaticScalarProfile p,T& target,
                               OperationBudget& budget,Ext ext) noexcept {
        if(ext!=Ext::FINAL || !Wire::matches(p))return Status::Unsupported;
        return Codec::decode_exact(input,p,target,budget,ext);
    }
    static Status calculate_key_hash(const T& value,std::size_t limit,OperationBudget& budget,KeyHash& out) noexcept {
        return Codec::calculate_key_hash(value,limit,budget,out);
    }
};
} // namespace dds::xtypes::detail
