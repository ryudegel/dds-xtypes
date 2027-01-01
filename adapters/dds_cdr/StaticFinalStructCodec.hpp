// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "StaticScalarCodec.hpp"
#include "AggregateSize.hpp"
#include <dds/xtypes/detail/ByteView.hpp>
#include <dds/cdr/Xcdr2Codec.h>
#include <dds/xtypes/detail/MemberId.hpp>
#include <dds/xtypes/detail/KeyHash.hpp>
#include <array>
#include <limits>

#include <optional>
#include <memory>
#include <utility>
#include <tuple>

namespace dds::xtypes::detail {

// Callers charge the same logical candidate bytes on both paths. No object
// escapes the callback. Large or over-aligned values stay off the stack.
template<class T,class Apply>
Status with_static_candidate(const T& source,Apply&& apply) {
    if constexpr(sizeof(T)<=1024 && alignof(T)<=alignof(std::max_align_t)){
        T candidate(source);
        return apply(candidate);
    }else{
        auto candidate=std::make_unique<T>(source);
        return apply(*candidate);
    }
}

// Prefix evolution requires a separately reviewed writer/reader contract.
enum class StaticAggregateFraming {Bare, DelimitedExact, PlainAppendableExact, Mutable};

// 선언 순서와 member ID는 사용자가 검토한 구체 타입의 descriptor에서 공급한다.
template<std::uint32_t MemberId, auto Pointer>
struct StaticField {
    static_assert(std::is_member_object_pointer_v<decltype(Pointer)>);
    static constexpr auto id=MemberId;
    static constexpr auto pointer=Pointer;
    static constexpr bool must_understand=false;
};

// 검토된 정적 키 선언을 값 변환과 canonical projection에 전달한다.
// 이 표시 자체만으로 DDS 등록/타입 동일성 근거가 생성되지는 않는다.
template<std::uint32_t MemberId, auto Pointer>
struct StaticKeyField : StaticField<MemberId,Pointer> {};

template<std::uint32_t Id,auto Pointer>
struct StaticMustUnderstandField : StaticField<Id,Pointer> {
    static constexpr bool must_understand=true;
};
template<class F> struct StaticFieldIsKey : std::false_type {};
template<std::uint32_t MemberId, auto Pointer>
struct StaticFieldIsKey<StaticKeyField<MemberId,Pointer>> : std::true_type {};

// Explicit storage mapping for @external. An empty required holder denotes
// the value-initialized object. An empty optional holder denotes absence.
// Copies share immutable objects. Decoding always allocates a detached value.
template<class V,bool Optional=false>
class StaticExternal final {
    static_assert(std::is_nothrow_default_constructible_v<V> &&
                  std::is_nothrow_copy_constructible_v<V> && std::is_nothrow_destructible_v<V>);
    template<class,class...> friend class StaticFinalStructCodec;
    friend class StructureTypeSupportConversion;
    std::shared_ptr<const V> value_;
public:
    StaticExternal() noexcept=default;
    explicit StaticExternal(const V& value):value_(std::make_shared<const V>(value)) {}
    bool has_value() const noexcept {return !Optional || bool(value_);}
    explicit operator bool() const noexcept {return has_value();}
    const V& operator*() const noexcept {return get();}
    void reset() noexcept {value_.reset();}
    const V& get() const noexcept {
        if(value_)return *value_;
        static const V initial{};
        return initial;
    }
};

template<class T> struct StaticFinalFieldTraits {
    using Value=T;
    static constexpr bool optional=false,external=false;
};
template<class T> struct StaticFinalFieldTraits<std::optional<T>> {
    using Value=T;
    static constexpr bool optional=true,external=false;
};
template<class T,bool Optional> struct StaticFinalFieldTraits<StaticExternal<T,Optional>> {
    using Value=T;
    static constexpr bool optional=Optional,external=true;
};

// 명시적인 FINAL 하위 구조체 field pack. 추론된 reflection이나 별도 wire frame은 아니다.
template<std::uint32_t MemberId, auto Pointer,class... ChildFields>
struct StaticStructField : StaticField<MemberId,Pointer> {};

// required FINAL child를 key projection에 명시적으로 포함한다.
template<std::uint32_t MemberId, auto Pointer,class... ChildFields>
struct StaticKeyStructField : StaticStructField<MemberId,Pointer,ChildFields...> {};

template<std::uint32_t Id,auto Pointer,class... Children>
struct StaticFieldIsKey<StaticKeyStructField<Id,Pointer,Children...>> : std::true_type {};

// 고정 길이 primitive 배열의 명시 descriptor. std::array의 extent는 IDL 선언과
// 일치한다고 생성자/호출자가 검토해야 하며 암시적인 native object 복사는 하지 않는다.
template<std::uint32_t MemberId, auto Pointer>
struct StaticArrayField : StaticField<MemberId,Pointer> {};

template<class F> struct StaticFieldIsArray : std::false_type {};
template<std::uint32_t Id,auto Pointer>
struct StaticFieldIsArray<StaticArrayField<Id,Pointer>> : std::true_type {};

template<std::uint32_t Id,auto Pointer>
struct StaticKeyArrayField : StaticArrayField<Id,Pointer> {};
template<std::uint32_t Id,auto Pointer>
struct StaticFieldIsArray<StaticKeyArrayField<Id,Pointer>> : std::true_type {};
template<std::uint32_t Id,auto Pointer>
struct StaticFieldIsKey<StaticKeyArrayField<Id,Pointer>> : std::true_type {};

template<class V> struct StaticFixedArray {
    static constexpr bool supported=false;
};
template<class E,std::size_t N> struct StaticFixedArray<std::array<E,N>> {
    using Scalar=ReviewedStaticScalar<E>;
    static constexpr bool supported=Scalar::supported && !std::is_enum_v<E> && N!=0 &&
        N<=(std::numeric_limits<std::uint32_t>::max)();

    // primitive 배열에는 별도 count/DHEADER가 없다. 부모와 같은 CDR 원점을
    // 사용하며 원소 반복 전에 전체 작업량을 차감한다.
    static Status layout(cdr::CdrSizeCalculator& size,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(N,N,0);if(st!=Status::Ok)return st;
        return size.array(N,Scalar::width)?Status::Ok:Status::LimitExceeded;
    }
    static Status write(cdr::CdrBuffer& buffer,const std::array<E,N>& field,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(N,N,0);if(st!=Status::Ok)return st;
        if constexpr(!std::is_same_v<E,bool> && !std::is_enum_v<E>)
            return cdr::ValueCodec::write_primitive_array(buffer,field.data(),N,sizeof(E))?Status::Ok:Status::Error;
        else {
            for(const auto& element:field)
                if(!Scalar::write(buffer,element))return Status::Error;
            return Status::Ok;
        }
    }
    // 상위 typed candidate의 inline 배열에만 기록한다. 실패한 후보는 발행하지 않는다.
    static Status read(cdr::CdrBuffer& buffer,std::array<E,N>& field,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(N,N,0);if(st!=Status::Ok)return st;
        if constexpr(!std::is_same_v<E,bool> && !std::is_enum_v<E>)
            return cdr::ValueCodec::read_primitive_array(buffer,field.data(),N,sizeof(E))?Status::Ok:Status::Malformed;
        else {
            for(auto& element:field)
                if(!Scalar::read(buffer,element))return Status::Malformed;
            return Status::Ok;
        }
    }
};

template<class T,class... Fields> class StaticFinalStructCodec;

template<class... Fields> struct StaticFieldPack {};

template<class V,class F> struct StaticNestedCodec {
    static constexpr bool nested=false;
};
template<class V,std::uint32_t Id,auto Pointer,class... ChildFields>
struct StaticNestedCodec<V,StaticStructField<Id,Pointer,ChildFields...>> {
    static constexpr bool nested=true;
    using Codec=StaticFinalStructCodec<V,ChildFields...>;
    using Fields=StaticFieldPack<ChildFields...>;
};
template<class V,std::uint32_t Id,auto Pointer,class... Children>
struct StaticNestedCodec<V,StaticKeyStructField<Id,Pointer,Children...>>
    : StaticNestedCodec<V,StaticStructField<Id,Pointer,Children...>> {};

template<class T,class... Fields>
class StaticFinalStructCodec final {
    template<class F>
    using Field=std::remove_reference_t<decltype(std::declval<T&>().*F::pointer)>;
    template<class V> using Traits=ReviewedStaticScalar<typename StaticFinalFieldTraits<V>::Value>;
    template<class F> using Value=typename StaticFinalFieldTraits<Field<F>>::Value;
    template<class F> using Nested=StaticNestedCodec<Value<F>,F>;
    template<class F> static constexpr bool external=StaticFinalFieldTraits<Field<F>>::external;
    template<class F> static constexpr bool owns_external() noexcept {
        if constexpr(external<F>)return true;
        else if constexpr(Nested<F>::nested)return Nested<F>::Codec::has_external_fields;
        else return false;
    }
    template<class F> static const Value<F>& required_value(const T& sample) noexcept {
        if constexpr(external<F>)return (sample.*F::pointer).get();
        else return sample.*F::pointer;
    }
    template<class F> static constexpr bool field_supported() noexcept {
        if constexpr(StaticFieldIsArray<F>::value)
            return (external<F> || !StaticFinalFieldTraits<Field<F>>::optional) &&
                StaticFixedArray<Value<F>>::supported;
        else if constexpr(Nested<F>::nested)
            return Nested<F>::Codec::reviewed &&
                (!StaticFinalFieldTraits<Field<F>>::optional || std::is_nothrow_default_constructible_v<Value<F>>);
        else return Traits<Field<F>>::supported;
    }
    template<class F> static constexpr bool field_has_optional() noexcept {
        if constexpr(StaticFinalFieldTraits<Field<F>>::optional)return true;
        else if constexpr(Nested<F>::nested)return Nested<F>::Codec::has_optional_fields;
        else return false;
    }
    // required child 안의 optional도 상위 representation admission에 반영한다.
    static constexpr bool optional=(field_has_optional<Fields>() || ...);
    // 선택된 부분 표본 API는 하위의 실제 key 표시도 놓치지 않아야 한다.
    template<class F> static constexpr bool field_has_key() noexcept {
        if constexpr(StaticFieldIsKey<F>::value)return true;
        else if constexpr(Nested<F>::nested)return Nested<F>::Codec::has_key_fields;
        else return false;
    }
    template<class F> static constexpr bool field_printable() noexcept {
        if constexpr(StaticFieldIsArray<F>::value)return StaticFixedArray<Value<F>>::supported;
        else if constexpr(Nested<F>::nested)return Nested<F>::Codec::diagnostic_supported;
        else return StaticEnumTraits<Value<F>>::enabled || std::is_integral_v<Value<F>> || std::is_same_v<Value<F>,float> ||
                    std::is_same_v<Value<F>,double>;
    }
    static constexpr std::size_t key_count=(std::size_t{0}+...+
        (StaticFieldIsKey<Fields>::value?std::size_t{1}:std::size_t{0}));
     // 선택된 child에 명시 key가 없는 경우 전체 field가 effective key다.
    // Arrays use the same Core alignment and element codec as sample fields.
    template<class F> static constexpr bool key_field_supported() noexcept {
        if constexpr(StaticFinalFieldTraits<Field<F>>::optional)return false;
        else if constexpr(StaticFieldIsArray<F>::value)return StaticFixedArray<Value<F>>::supported;
        else if constexpr(Nested<F>::nested)return Nested<F>::Codec::canonical_nested_key_supported;
        else return Traits<Field<F>>::supported && field_printable<F>();
    }
    template<bool All> static constexpr bool key_projection_supported() noexcept {
        return (((!All && !StaticFieldIsKey<Fields>::value) || key_field_supported<Fields>()) && ...);
    }
    struct KeyEntry {std::uint32_t id;};

    // IDL 선언 순서와 무관하게 각 구조체 scope에서 MemberId 오름차순으로 정렬한다.
    // All=true는 이미 key로 선택된 child에 explicit key가 없는 경우에만 사용한다.
    template<bool All=false>
    static constexpr std::array<KeyEntry,All?sizeof...(Fields):key_count> key_entries() noexcept {
        std::array<KeyEntry,All?sizeof...(Fields):key_count> entries{};
        std::size_t index=0;
        const auto add=[&](auto id,bool key) constexpr {
            if(key)entries[index++]={id};
        };
        (add(Fields::id,All || StaticFieldIsKey<Fields>::value),...);
        for(std::size_t i=1;i<entries.size();++i){
            const auto next=entries[i];
            auto j=i;
            while(j && entries[j-1].id>next.id){entries[j]=entries[j-1];--j;}
            entries[j]=next;
        }
        return entries;
    }

    // 현재 내부 descriptor는 직접 member pointer와 strict XTypes 1.3 ID만 허용한다.
    // 필드 목록이 IDL 전체와 일치하는지까지 자동 reflection으로 증명하지는 않는다.
    // Only generated (or explicitly opted-in) public, unambiguous base chains
    // may contribute inherited fields. An arbitrary base member remains rejected.
    template<class U,class Owner,class=void> struct DeclaredBase : std::false_type {};
    template<class U,class Owner>
    struct DeclaredBase<U,Owner,std::void_t<typename U::XTypesDirectBase>> {
        static constexpr bool accepts() noexcept {
            using B=typename U::XTypesDirectBase;
            if constexpr(std::is_same_v<U,B> || !std::is_base_of_v<B,U> ||
                         !std::is_convertible_v<U*,B*>)return false;
            else if constexpr(std::is_same_v<B,Owner>)return true;
            else return DeclaredBase<B,Owner>::value;
        }
        static constexpr bool value=accepts();
    };
    template<class V,class Owner>
    static constexpr bool direct_member(V Owner::* pointer) noexcept {
        if constexpr(std::is_same_v<T,Owner>)return pointer!=nullptr;
        else return DeclaredBase<T,Owner>::value && std::is_convertible_v<T*,Owner*> && pointer!=nullptr;
    }
    template<class A,class B>
    static constexpr bool distinct_fields() noexcept {
        if constexpr(A::id==B::id)return false;
        else if constexpr(std::is_same_v<decltype(A::pointer),decltype(B::pointer)>)
            return A::pointer!=B::pointer;
        else return true;
    }
    template<class First,class... Rest>
    static constexpr bool unique_fields() noexcept {
        if constexpr(sizeof...(Rest)==0)return true;
        else return (distinct_fields<First,Rest>() && ...) && unique_fields<Rest...>();
    }
    static constexpr bool valid_fields() noexcept {
        if constexpr(sizeof...(Fields)==0)return false;
        else return (direct_member(Fields::pointer) && ...) &&
            (valid_member_id(Fields::id,MemberIdRange::StrictV13) && ...) &&
            ((!StaticFieldIsKey<Fields>::value || !StaticFinalFieldTraits<Field<Fields>>::optional) && ...) &&
            unique_fields<Fields...>();
    }
    static constexpr bool supported=valid_fields() && std::is_aggregate_v<T> && !std::is_union_v<T> &&
        std::is_nothrow_copy_constructible_v<T> &&
        (std::is_trivially_destructible_v<T> ||
         ((owns_external<Fields>() || ...) && std::is_nothrow_destructible_v<T>)) &&
        std::is_nothrow_copy_assignable_v<T> && (field_supported<Fields>() && ...);

public:
    // 내부 TypeSupport는 이미 검토된 field pack의 codec 조건만 재사용한다.
    static constexpr bool reviewed=supported;
    static constexpr bool has_external_fields=(owns_external<Fields>() || ...);
    static constexpr bool has_optional_fields=optional;
    static constexpr bool root_keyed=key_count!=0;
    static constexpr bool has_key_fields=(field_has_key<Fields>() || ...);
    static constexpr bool canonical_nested_key_supported=supported && key_projection_supported<key_count==0>();
    static constexpr bool diagnostic_supported=supported && (field_printable<Fields>() && ...);
    // 이 순서는 wire의 선언 순서이며 ID 정렬 결과가 아니다.
    static constexpr std::array<std::uint32_t,sizeof...(Fields)> member_ids{{Fields::id...}};
    static Status size(const T& sample,StaticScalarProfile p,OperationBudget& budget,std::size_t& out,
                       StaticAggregateFraming framing=StaticAggregateFraming::Bare) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            const auto profile=validate_framing(p,framing);
            if(profile!=Status::Ok)return profile;
            const bool delimited=framing==StaticAggregateFraming::DelimitedExact;
            if(framing==StaticAggregateFraming::Mutable)return mutable_size(&sample,p,budget,out);
            if constexpr(flat_scalars){
                if(!delimited)return scalar_extent(p,budget,out);
            }
            cdr::CdrSizeCalculator s(p.version,p.max_bytes);
            // DHEADER와 필드를 동일한 CDR 정렬 원점에서 센다.
            if(delimited && !s.dheader())return Status::LimitExceeded;
            const auto st=size_body(s,sample,budget);if(st!=Status::Ok)return st;
            if(!header_extent(s.size(),delimited))return Status::LimitExceeded;
            out=s.size();return Status::Ok;
        }
    }

    // bare FINAL body의 타입 최대 크기. 호출별 wire cap이나 외부 framing은 포함하지 않는다.
    // fixed-width 정렬 후의 끝 위치는 시작 위치에 대해 단조이며 optional present는
    // 같은 presence byte 이후 payload만 추가한다. 따라서 모두 present인 배치가 최대다.
    static Status max_bare_size(StaticScalarProfile p,OperationBudget& budget,std::size_t& out) noexcept {
        return max_size(p,budget,out,StaticAggregateFraming::Bare);
    }
    static Status max_size(StaticScalarProfile p,OperationBudget& budget,std::size_t& out,
                           StaticAggregateFraming framing) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            const auto profile=validate_framing(p,framing);
            if(profile!=Status::Ok)return profile;
            const bool delimited=framing==StaticAggregateFraming::DelimitedExact;
            if(framing==StaticAggregateFraming::Mutable)return mutable_size(nullptr,p,budget,out);
            cdr::CdrSizeCalculator maximum(p.version,(std::numeric_limits<std::size_t>::max)());
            if(delimited && !maximum.dheader())return Status::LimitExceeded;
            const auto st=layout_body(maximum,true,budget);if(st!=Status::Ok)return st;
            if(!header_extent(maximum.size(),delimited))return Status::LimitExceeded;
            out=maximum.size();
            return Status::Ok;
        }
    }

    // DDS-XTypes 1.3 §7.6.8의 정적 고정 key 최대는 canonical PLAIN_CDR2 기준이다.
    // sample profile, 현재 값 및 실행 scratch cap과 독립적으로 산정한다.
    static Status key_maximum_size(OperationBudget& budget,std::size_t& out) noexcept {
        if constexpr(!supported || !key_projection_supported<false>())return Status::Unsupported;
        else if constexpr(!key_count)return Status::Precondition;
        else{
            try{
                cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,(std::numeric_limits<std::size_t>::max)());
                const auto st=key_layout_body<false>(size,budget);if(st!=Status::Ok)return st;
                out=size.size();return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
    }

    // 고정 scalar/array key의 canonical bytes를 기존 Core에 직접 기록한다.
    // 현재 표본의 wire profile이나 길이로 hash 모드를 결정하지 않는다.
    static Status calculate_key_hash(const T& sample,std::size_t byte_limit,OperationBudget& budget,
                                     KeyHash& out) noexcept {
        if constexpr(!supported || !key_projection_supported<false>())return Status::Unsupported;
        else if constexpr(!key_count)return Status::Precondition;
        else{
            if(!byte_limit)return Status::InvalidArgument;
            std::size_t maximum=0;
            auto st=key_maximum_size(budget,maximum);if(st!=Status::Ok)return st;
            if(maximum>byte_limit)return Status::LimitExceeded;
            st=budget.charge(1,0,maximum);if(st!=Status::Ok)return st;
            try{
                cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,cdr::Endianness::BIG,maximum);
                if(!buffer.reserve_output(maximum))return Status::LimitExceeded;
                st=key_write_body<false>(buffer,sample,budget);if(st!=Status::Ok)return st;
                const auto actual=buffer.input_size();
                if(actual!=maximum)return Status::Error;
                st=budget.charge(1,0,actual);if(st!=Status::Ok)return st;
                const auto bytes=std::string_view(reinterpret_cast<const char*>(buffer.input_data()),actual);
                const auto candidate=finish_key_hash(bytes,maximum,byte_limit);
                out=candidate;return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(const std::length_error&){return Status::LimitExceeded;}
             catch(...){return Status::Error;}
        }
    }

    static Status encode_atomic(const T& sample,StaticScalarProfile p,OperationBudget& budget,
                                std::vector<std::uint8_t>& out,
                                StaticAggregateFraming framing=StaticAggregateFraming::Bare) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            const bool delimited=framing==StaticAggregateFraming::DelimitedExact;
            std::size_t measured=0;auto st=size(sample,p,budget,measured,framing);if(st!=Status::Ok)return st;
            st=budget.charge(0,0,measured);if(st!=Status::Ok)return st;
            try{
                if constexpr(native_scalars){
                    if(framing==StaticAggregateFraming::Bare && cdr::ValueCodec::native_order(p.endian)){
                        std::vector<std::uint8_t> next;
                        st=write_native_root(sample,p,budget,next);
                        if(st==Status::Ok)out.swap(next);
                        return st;
                    }
                }
                cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                return emit_sample(b,sample,budget,out,framing,delimited,measured);
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
    }

    // Native scalar writes reuse the destination after all fallible checks.
    // Other formats retain the two-buffer stream exchange.
    class ReusableEncoder final {
    public:
        explicit ReusableEncoder(StaticScalarProfile p)
            :profile_(p),buffer_(p.version,p.endian,p.max_bytes) {}
        Status encode_atomic(const T& sample,OperationBudget& budget,std::vector<std::uint8_t>& out) noexcept {
            if constexpr(!supported || !flat_scalars)return Status::Unsupported;
            else {
                std::size_t measured=0;
                auto st=size(sample,profile_,budget,measured);
                if(st!=Status::Ok)return st;
                st=budget.charge(0,0,measured);
                if(st!=Status::Ok)return st;
                try {
                    if constexpr(native_scalars){
                        if(cdr::ValueCodec::native_order(profile_.endian))
                            return write_native_root(sample,profile_,budget,out);
                    }
                    st=emit_sample(buffer_,sample,budget,out,StaticAggregateFraming::Bare,false,measured);
                }catch(const std::bad_alloc&){st=Status::NoMemory;}
                 catch(...){st=Status::Error;}
                if(st!=Status::Ok && !buffer_.reset_output())return Status::Error;
                return st;
            }
        }
    private:
        StaticScalarProfile profile_;
        cdr::CdrBuffer buffer_;
    };

private:
    static Status emit_sample(cdr::CdrBuffer& b,const T& sample,OperationBudget& budget,
                       std::vector<std::uint8_t>& out,StaticAggregateFraming framing,
                       bool delimited,std::size_t measured) {
        Status st=Status::Ok;
        std::size_t marker=0;
        if(!b.reserve_output(measured) ||
           (delimited && !cdr::Xcdr2Codec::begin_delimited(b,marker)))return Status::Error;
        if(framing==StaticAggregateFraming::Mutable){
            Writer writer{sample,budget};
            if(!cdr::AggregateCodec::write(b,cdr::Extensibility::MUTABLE,send_parameters,&writer))
                return writer.status==Status::Ok?Status::Error:writer.status;
        }else{
            st=write_body(b,sample,budget);if(st!=Status::Ok)return st;
        }
        if((delimited && !cdr::Xcdr2Codec::end_delimited(b,marker)) ||
           b.input_size()!=measured)return Status::Error;
        // Core publishes only after checking the completed append state.
        return b.exchange_output(out)?Status::Ok:Status::Error;
    }

public:
    // 이름 reflection이 없는 검토 field pack은 선언 순서의 member ID를 진단 label로 사용한다.
    // scalar/array leaf 및 이를 포함하는 명시적 구조체를 공통 formatter로 출력한다.
    static Status print_data(const T& sample,std::size_t max_chars,OperationBudget& budget,
                             std::string& out) noexcept {
        if constexpr(!diagnostic_supported)return Status::Unsupported;
        else{
            std::string candidate;
            const auto status=append_structure(sample,candidate,max_chars,budget);
            if(status==Status::Ok)out.swap(candidate);
            return status;
        }
    }

    static Status decode_bare_exact(ByteView input,StaticScalarProfile p,T& target,
                                    OperationBudget& budget) noexcept {
        return decode_exact(input,p,target,budget,StaticAggregateFraming::Bare);
    }
    static Status decode_exact(ByteView input,StaticScalarProfile p,T& target,OperationBudget& budget,
                               StaticAggregateFraming framing) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            const auto profile=validate_framing(p,framing);
            if(profile!=Status::Ok)return profile;
            const bool delimited=framing==StaticAggregateFraming::DelimitedExact;
            if(input.size>p.max_bytes)return Status::LimitExceeded;
            if(!input.data)return Status::Malformed;
            // budget 차감 자체도 입력을 손상시킬 수 있으므로 세 범위의 비중첩을 확인한다.
            if(byte_ranges_overlap(&target,sizeof(T),input.data,input.size) ||
               byte_ranges_overlap(&target,sizeof(T),&budget,sizeof(budget)) ||
               byte_ranges_overlap(input.data,input.size,&budget,sizeof(budget)))return Status::InvalidArgument;
            Status st=Status::Ok;
            const bool mut=framing==StaticAggregateFraming::Mutable;
            if(!mut){
            if constexpr(optional){
                // 모든 optional이 absent인 경우가 최소 크기다. 그보다 짧은 frame은
                // Core 후보 할당 이전에 거부하고 현재 target의 presence에 의존하지 않는다.
                cdr::CdrSizeCalculator minimum(p.version,p.max_bytes);
                if(delimited && !minimum.dheader())return Status::LimitExceeded;
                st=layout_body(minimum,false,budget);if(st!=Status::Ok)return st;
                if(input.size<minimum.size())return Status::Malformed;
            }else{
                std::size_t measured=0;st=size(target,p,budget,measured,framing);if(st!=Status::Ok)return st;
                if(input.size!=measured)return Status::Malformed;
            }
            }
            const std::size_t callbacks=mut?input.size/4+1:0;
            st=reserve_core_decode(budget,{callbacks,input.size,8},input.size);if(st!=Status::Ok)return st;
            // 후보 생성/최종 복사 비용을 선예약하고 큰 aggregate의 stack 후보를 피한다.
            st=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));if(st!=Status::Ok)return st;
            st=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));if(st!=Status::Ok)return st;
            try{
                // The exact extent, disjoint ranges and logical charges were checked above.
                if constexpr(native_scalars){
                    if(!mut && !delimited && cdr::ValueCodec::native_order(p.endian))
                        return read_native_root(input,p,target,budget);
                }
                cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                if(!b.configure_decode_budgets(callbacks,input.size,8) ||
                   !b.borrow_input(input.data,input.size))return Status::Error;
                // 같은 schema exact 경로는 DHEADER가 입력 전체를 정확히 감쌀 때만 진행한다.
                // suffix 생략/skip 및 version evolution은 별도 계약이 필요하다.
                std::size_t end=0;
                if(delimited && (!cdr::Xcdr2Codec::read_delimited(b,end) || end!=input.size))
                    return Status::Malformed;
                // 기존 대상의 비직렬화 상태를 보존하며 독립 typed 후보에만 읽는다.
                return with_static_candidate(target,[&](T& candidate){
                    st=mut?read_parameters(b,candidate,budget):read_body(b,candidate,budget);
                    if(st!=Status::Ok)return st;
                    if(b.remaining())return Status::Malformed;
                    target=candidate;return Status::Ok;
                });
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
    }

private:
    // body helper는 새 CDR origin을 만들지 않으며 framing을 처리하지 않는다.
    // 모든 하위 처리 단계는 호출자의 누적 예산 및 활성 중첩 깊이를 공유한다.
    template<class,class...> friend class StaticFinalStructCodec;
    template<class,auto,class,class...> friend class StaticUnionCodec;
    template<class,class...> friend struct StaticKeyRecord;
    template<class,class> friend struct StaticAppendableReader;

    // Only top-level fixed scalar bodies start at origin zero and have a
    // value-independent extent with no nested budget charges. Let Core derive
    // each version's layout once. Never retain a caller's cap or budget.
    static constexpr bool flat_scalars=!optional && !has_external_fields &&
        ((!StaticFieldIsArray<Fields>::value && !Nested<Fields>::nested) && ...);
    static constexpr bool native_scalars=flat_scalars && sizeof...(Fields)>0 &&
        (!std::is_enum_v<Value<Fields>> && ...);
    template<cdr::CdrVersion V>
    static const auto& scalar_layout() noexcept {
        static const cdr::ValueCodec::NativeLayout<Traits<Field<Fields>>::width...> layout(V);
        return layout;
    }
    static Status write_native_root(const T& sample,StaticScalarProfile profile,OperationBudget& budget,
                                    std::vector<std::uint8_t>& out) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);
        if(st!=Status::Ok)return st;
        const auto& layout=profile.version==cdr::CdrVersion::XCDR1?
            scalar_layout<cdr::CdrVersion::XCDR1>():scalar_layout<cdr::CdrVersion::XCDR2>();
        return layout.write(out,profile.max_bytes,sample.*Fields::pointer...)?Status::Ok:Status::Error;
    }
    template<class F>
    static bool read_native_field(ByteView input,std::size_t offset,T& candidate) noexcept {
        const auto value=cdr::ValueCodec::read_native_at<Value<F>>(input.data,input.size,offset);
        if(!value)return false;
        candidate.*F::pointer=*value;
        return true;
    }
    static Status read_native_root(ByteView input,StaticScalarProfile profile,T& target,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);
        if(st!=Status::Ok)return st;
        const auto& layout=profile.version==cdr::CdrVersion::XCDR1?
            scalar_layout<cdr::CdrVersion::XCDR1>():scalar_layout<cdr::CdrVersion::XCDR2>();
        return with_static_candidate(target,[&](T& candidate){
            std::size_t i=0;
            if(!(read_native_field<Fields>(input,layout.offsets()[i++],candidate) && ...))
                return Status::Malformed;
            target=candidate;
            return Status::Ok;
        });
    }
    static Status scalar_extent(StaticScalarProfile p,OperationBudget& budget,std::size_t& out) noexcept {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);
        if(st!=Status::Ok)return st;
        const auto bytes=p.version==cdr::CdrVersion::XCDR1?
            scalar_layout<cdr::CdrVersion::XCDR1>().size():scalar_layout<cdr::CdrVersion::XCDR2>().size();
        if(!bytes || bytes>p.max_bytes)return Status::LimitExceeded;
        out=bytes;
        return Status::Ok;
    }

    static Status size_body(cdr::CdrSizeCalculator& size,const T& sample,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        Status next=Status::Ok;
        if(!((next=size_member<Fields>(size,sample,budget),next==Status::Ok) && ...))return next;
        return Status::Ok;
    }
    static Status layout_body(cdr::CdrSizeCalculator& size,bool present,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        Status next=Status::Ok;
        if(!((next=layout_member<Fields>(size,present,budget),next==Status::Ok) && ...))return next;
        return Status::Ok;
    }
    static Status write_body(cdr::CdrBuffer& buffer,const T& sample,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        Status next=Status::Ok;
        if(!((next=write_member<Fields>(buffer,sample,budget),next==Status::Ok) && ...))return next;
        return Status::Ok;
    }
    static Status read_body(cdr::CdrBuffer& buffer,T& sample,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        Status next=Status::Ok;
        if(!((next=read_member<Fields>(buffer,sample,budget),next==Status::Ok) && ...))return next;
        return Status::Ok;
    }

    // 하위 FINAL은 부모 calculator/buffer를 사용한다. 별도 encapsulation/DHEADER는 없다.
    template<class F>
    static Status size_member(cdr::CdrSizeCalculator& size,const T& sample,OperationBudget& budget,bool parameter=false) {
        if constexpr(external<F>){
            const auto& field=sample.*F::pointer;
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(!parameter && !size.optional_xcdr2())return Status::LimitExceeded;
                if(!field.has_value())return Status::Ok;
            }
            if constexpr(StaticFieldIsArray<F>::value)return StaticFixedArray<Value<F>>::layout(size,budget);
            else if constexpr(Nested<F>::nested)return Nested<F>::Codec::size_body(size,field.get(),budget);
            else return size.scalar(Traits<Field<F>>::width)?Status::Ok:Status::LimitExceeded;
        }else if constexpr(StaticFieldIsArray<F>::value)
            return StaticFixedArray<Value<F>>::layout(size,budget);
        else if constexpr(Nested<F>::nested){
            const auto& field=sample.*F::pointer;
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(!parameter && !size.optional_xcdr2())return Status::LimitExceeded;
                if(!field)return Status::Ok;
                return Nested<F>::Codec::size_body(size,*field,budget);
            }else return Nested<F>::Codec::size_body(size,field,budget);
        }else if(parameter)return size.scalar(Traits<Field<F>>::width)?Status::Ok:Status::LimitExceeded;
        else return size_field(size,sample.*F::pointer)?Status::Ok:Status::LimitExceeded;
    }
    template<class F>
    static Status layout_member(cdr::CdrSizeCalculator& size,bool present,OperationBudget& budget,bool parameter=false) {
        if constexpr(StaticFieldIsArray<F>::value){
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(!parameter && !size.optional_xcdr2())return Status::LimitExceeded;
                if(!present)return Status::Ok;
            }
            return StaticFixedArray<Value<F>>::layout(size,budget);
        }else if constexpr(Nested<F>::nested){
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(!parameter && !size.optional_xcdr2())return Status::LimitExceeded;
                if(!present)return Status::Ok;
            }
            return Nested<F>::Codec::layout_body(size,present,budget);
        }else if(parameter)return size.scalar(Traits<Field<F>>::width)?Status::Ok:Status::LimitExceeded;
        else return size_field_layout<Field<F>>(size,present)?Status::Ok:Status::LimitExceeded;
    }
    template<class F>
    static Status write_member(cdr::CdrBuffer& buffer,const T& sample,OperationBudget& budget,bool parameter=false) {
        if constexpr(external<F>){
            const auto& field=sample.*F::pointer;
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(!parameter && !cdr::ValueCodec::write_bool(buffer,field.has_value()))return Status::Error;
                if(!field.has_value())return Status::Ok;
            }
            if constexpr(StaticFieldIsArray<F>::value)return StaticFixedArray<Value<F>>::write(buffer,field.get(),budget);
            else if constexpr(Nested<F>::nested)return Nested<F>::Codec::write_body(buffer,field.get(),budget);
            else return Traits<Field<F>>::write(buffer,field.get())?Status::Ok:Status::Error;
        }else if constexpr(StaticFieldIsArray<F>::value)
            return StaticFixedArray<Value<F>>::write(buffer,sample.*F::pointer,budget);
        else if constexpr(Nested<F>::nested){
            const auto& field=sample.*F::pointer;
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(!parameter && !cdr::ValueCodec::write_bool(buffer,field.has_value()))return Status::Error;
                if(!field)return Status::Ok;
                return Nested<F>::Codec::write_body(buffer,*field,budget);
            }else return Nested<F>::Codec::write_body(buffer,field,budget);
         }else{
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional)
                if(parameter)return Traits<Field<F>>::write(buffer,*(sample.*F::pointer))?Status::Ok:Status::Error;
            return write_field(buffer,sample.*F::pointer)?Status::Ok:Status::Error;
        }
    }
    template<class F>
    static Status read_member(cdr::CdrBuffer& buffer,T& sample,OperationBudget& budget,bool parameter=false) {
        if constexpr(external<F>){
            auto& field=sample.*F::pointer;
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                bool present=parameter;
                if(!parameter && !cdr::ValueCodec::read_bool(buffer,present))return Status::Malformed;
                if(!present){field.value_.reset();return Status::Ok;}
            }
            auto st=budget.charge(1,1,sizeof(Value<F>));if(st!=Status::Ok)return st;
            auto next=std::make_shared<Value<F>>(field.get());
            if constexpr(StaticFieldIsArray<F>::value)st=StaticFixedArray<Value<F>>::read(buffer,*next,budget);
            else if constexpr(Nested<F>::nested)st=Nested<F>::Codec::read_body(buffer,*next,budget);
            else if(!Traits<Field<F>>::read(buffer,*next))return Status::Malformed;
            if(st==Status::Ok)field.value_=std::move(next);
            return st;
        }else if constexpr(StaticFieldIsArray<F>::value)
            return StaticFixedArray<Value<F>>::read(buffer,sample.*F::pointer,budget);
        else if constexpr(Nested<F>::nested){
            auto& field=sample.*F::pointer;
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                bool present=parameter;
                if(!parameter && !cdr::ValueCodec::read_bool(buffer,present))return Status::Malformed;
                // target이 아닌 상위 typed candidate 내부에서만 생성/제거한다.
                if(!present){field.reset();return Status::Ok;}
                if(!field)field.emplace();
                return Nested<F>::Codec::read_body(buffer,*field,budget);
            }else return Nested<F>::Codec::read_body(buffer,field,budget);
         }else{
            if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
                if(parameter){
                    Value<F> value{};
                    if(!Traits<Field<F>>::read(buffer,value))return Status::Malformed;
                    sample.*F::pointer=value;return Status::Ok;
                }
            }
            return read_field(buffer,sample.*F::pointer)?Status::Ok:Status::Malformed;
        }
    }

    template<class F> static constexpr bool is_optional=StaticFinalFieldTraits<Field<F>>::optional;
    template<class F> static constexpr bool compound=Nested<F>::nested || StaticFieldIsArray<F>::value;
    template<class F> static bool parameter_present(const T& sample) {
        if constexpr(is_optional<F>)return (sample.*F::pointer).has_value();
        else return true;
    }
    template<class F> static Status parameter_size(cdr::CdrSizeCalculator& size,cdr::CdrVersion version,
                                                    const T* sample,OperationBudget& budget) {
        if(sample && !parameter_present<F>(*sample))return Status::Ok;
        return size_parameter(size,version,true,F::id,Traits<Field<F>>::width,
            compound<F>?MutableForm::Sized:MutableForm::Compact,[&](auto& cursor){
                return sample?size_member<F>(cursor,*sample,budget,true):layout_member<F>(cursor,true,budget,true);
            });
    }
    static Status mutable_size(const T* sample,StaticScalarProfile p,OperationBudget& budget,std::size_t& out) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        cdr::CdrSizeCalculator size(p.version,sample?p.max_bytes:(std::numeric_limits<std::size_t>::max)());
        AggregateFrame frame(p.version,cdr::Extensibility::MUTABLE);
        if(!frame.begin(size))return Status::LimitExceeded;
        if(!((st=parameter_size<Fields>(size,p.version,sample,budget),st==Status::Ok) && ...))return st;
        st=frame.finish(size);
        if(st==Status::Ok)out=size.size();
        return st;
    }
    struct Writer {const T& sample;OperationBudget& budget;Status status=Status::Ok;};
    template<class F> static bool parameter_body(cdr::CdrBuffer& b,void* opaque) {
        auto& w=*static_cast<Writer*>(opaque);
        w.status=write_member<F>(b,w.sample,w.budget,true);
        return w.status==Status::Ok;
    }
    template<class F> static bool send_parameter(cdr::CdrBuffer& b,Writer& w) {
        if(!parameter_present<F>(w.sample))return true;
        constexpr bool mu=F::must_understand || StaticFieldIsKey<F>::value;
        if constexpr(compound<F>)
            return cdr::AggregateCodec::write_mutable_member_sized(b,F::id,mu,parameter_body<F>,&w);
        else return cdr::AggregateCodec::write_mutable_member_compact(b,F::id,mu,
            static_cast<std::uint32_t>(Traits<Field<F>>::width),parameter_body<F>,&w);
    }
    static bool send_parameters(cdr::CdrBuffer& b,void* opaque) {
        auto& w=*static_cast<Writer*>(opaque);
        DepthGuard depth(w.budget);w.status=depth.status();
        if(w.status!=Status::Ok)return false;
        w.status=w.budget.charge(sizeof...(Fields),sizeof...(Fields),0);
        if(w.status!=Status::Ok || !(send_parameter<Fields>(b,w) && ...))return false;
        return b.version()!=cdr::CdrVersion::XCDR1 || cdr::Xcdr1Codec::write_sentinel(b);
    }
    struct Reader {T& sample;OperationBudget& budget;Status status=Status::Ok;};
    static cdr::MemberResult receive_parameter(cdr::CdrBuffer& b,std::uint32_t id,void* opaque) {
        auto& r=*static_cast<Reader*>(opaque);
        r.status=r.budget.charge(sizeof...(Fields),1,0);
        if(r.status!=Status::Ok)return cdr::MemberResult::ERROR;
        if(!((id==Fields::id && (r.status=read_member<Fields>(b,r.sample,r.budget,true),true)) || ...))
            return cdr::MemberResult::UNKNOWN;
        return r.status==Status::Ok?cdr::MemberResult::HANDLED:cdr::MemberResult::ERROR;
    }
    template<class F> static void prepare_parameter(T& sample,std::uint32_t* required,std::size_t& count) {
        if constexpr(is_optional<F>)(sample.*F::pointer).reset();
        else required[count++]=F::id;
    }
    static Status read_parameters(cdr::CdrBuffer& b,T& sample,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        std::array<std::uint32_t,sizeof...(Fields)> required{};
        std::size_t count=0;
        (prepare_parameter<Fields>(sample,required.data(),count),...);
        Reader r{sample,budget};
        if(!cdr::AggregateCodec::read_mutable(b,receive_parameter,&r,required.data(),count))
            return r.status==Status::Ok?Status::Malformed:r.status;
        return Status::Ok;
    }
    // DDS-XTypes 1.3 §7.4.3.1 Table 35. APPENDABLE XCDR1은 PLAIN_CDR이다.
    // 현재 검토된 XCDR1 profile에 optional member가 있으면 기존과 같이 거부한다.
    static Status validate_framing(StaticScalarProfile p,StaticAggregateFraming framing) noexcept {
        if(!valid(p))return Status::InvalidArgument;
        switch(framing){
        case StaticAggregateFraming::Mutable:return Status::Ok;
        case StaticAggregateFraming::Bare:
            return optional && p.version!=cdr::CdrVersion::XCDR2?Status::Unsupported:Status::Ok;
        case StaticAggregateFraming::DelimitedExact:
            return p.version==cdr::CdrVersion::XCDR2?Status::Ok:Status::Unsupported;
        case StaticAggregateFraming::PlainAppendableExact:
            return !optional && p.version==cdr::CdrVersion::XCDR1?Status::Ok:Status::Unsupported;
        }
        return Status::InvalidArgument;
    }

    static bool header_extent(std::size_t size,bool delimited) noexcept {
        return !delimited || (size>=4 && size-4<=(std::numeric_limits<std::uint32_t>::max)());
    }

    // canonical key는 이미 열린 동일 Core calculator에서 하위 projection을 이어간다.
    // nested FINAL 자체의 sample wire framing이나 별도 정렬 원점을 도입하지 않는다.
    template<bool All>
    static Status key_layout_body(cdr::CdrSizeCalculator& size,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        constexpr auto entries=key_entries<All>();
        for(const auto& entry:entries){
            auto st=budget.charge(sizeof...(Fields),1,0);if(st!=Status::Ok)return st;
            if(!((entry.id==Fields::id && (st=key_layout_member<Fields>(size,budget),true)) || ...))
                return Status::Error;
            if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
    static Status nested_key_layout(cdr::CdrSizeCalculator& size,OperationBudget& budget) {
        return key_layout_body<key_count==0>(size,budget);
    }
    template<class F>
    static Status key_layout_member(cdr::CdrSizeCalculator& size,OperationBudget& budget) {
        if constexpr(!key_field_supported<F>())return Status::Unsupported;
        else if constexpr(StaticFieldIsArray<F>::value)return StaticFixedArray<Value<F>>::layout(size,budget);
        else if constexpr(Nested<F>::nested)return Nested<F>::Codec::nested_key_layout(size,budget);
        else return size.scalar(Traits<Field<F>>::width)?Status::Ok:Status::LimitExceeded;
    }

    // 크기 산정과 동일한 scope별 정렬 및 effective key 선택을 사용한다.
    // child의 sample framing이나 별도 CDR origin을 만들지 않는다.
    template<bool All>
    static Status key_write_body(cdr::CdrBuffer& buffer,const T& sample,OperationBudget& budget) {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        constexpr auto entries=key_entries<All>();
        for(const auto& entry:entries){
            auto st=budget.charge(sizeof...(Fields),1,0);if(st!=Status::Ok)return st;
            if(!((entry.id==Fields::id && (st=key_write_member<Fields>(buffer,sample,budget),true)) || ...))
                return Status::Error;
            if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
    static Status nested_key_write(cdr::CdrBuffer& buffer,const T& sample,OperationBudget& budget) {
        return key_write_body<key_count==0>(buffer,sample,budget);
    }
    template<class F>
    static Status key_write_member(cdr::CdrBuffer& buffer,const T& sample,OperationBudget& budget) {
        if constexpr(!key_field_supported<F>())return Status::Unsupported;
        else if constexpr(StaticFieldIsArray<F>::value)return StaticFixedArray<Value<F>>::write(buffer,required_value<F>(sample),budget);
        else if constexpr(Nested<F>::nested)
            return Nested<F>::Codec::nested_key_write(buffer,required_value<F>(sample),budget);
        else return Traits<Field<F>>::write(buffer,required_value<F>(sample))?Status::Ok:Status::Error;
    }

    // 중첩 출력도 하나의 임시 문자열에 추가한다. 중간에 완성된 child 문자열을 발행하지 않는다.
    static Status append_structure(const T& sample,std::string& candidate,std::size_t max_chars,
                                   OperationBudget& budget) noexcept {
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        auto status=append_diagnostic_text(candidate,"{",max_chars,budget);
        if(status!=Status::Ok)return status;
        bool first=true;
        if(!(append_field<Fields>(sample,candidate,max_chars,budget,first,status) && ...))return status;
        return append_diagnostic_text(candidate,"}",max_chars,budget);
    }

    template<class F>
    static bool append_field(const T& sample,std::string& candidate,std::size_t max_chars,
                             OperationBudget& budget,bool& first,Status& status) noexcept {
        status=append_member_label(candidate,F::id,first,max_chars,budget);
        if(status!=Status::Ok)return false;
        first=false;
        const auto& value=sample.*F::pointer;
        if constexpr(StaticFieldIsArray<F>::value){
            if constexpr(external<F>){
                if(!value.has_value()){
                    status=append_diagnostic_text(candidate,"null",max_chars,budget,1);
                    return status==Status::Ok;
                }
            }
            const auto& items=required_value<F>(sample);
            status=append_list_tokens(items.size(),max_chars,budget,candidate,
                [&](std::size_t i,std::string& out) noexcept {
                    return append_diagnostic_scalar(items[i],out,max_chars,budget);
                });
        }else if constexpr(external<F>){
            if(!value.has_value())status=append_diagnostic_text(candidate,"null",max_chars,budget,1);
            else if constexpr(Nested<F>::nested)
                status=Nested<F>::Codec::append_structure(value.get(),candidate,max_chars,budget);
            else status=append_diagnostic_scalar(value.get(),candidate,max_chars,budget);
        }else if constexpr(StaticFinalFieldTraits<Field<F>>::optional){
            if(!value)status=append_diagnostic_text(candidate,"null",max_chars,budget,1);
            else if constexpr(Nested<F>::nested)
                status=Nested<F>::Codec::append_structure(*value,candidate,max_chars,budget);
            else status=append_diagnostic_scalar(*value,candidate,max_chars,budget);
        }else if constexpr(Nested<F>::nested)
            status=Nested<F>::Codec::append_structure(value,candidate,max_chars,budget);
        else status=append_diagnostic_scalar(value,candidate,max_chars,budget);
        return status==Status::Ok;
    }
    template<class V>
    static bool size_field_layout(cdr::CdrSizeCalculator& size,bool present) {
        if constexpr(StaticFinalFieldTraits<V>::optional)
            return size.optional_xcdr2() && (!present || size.scalar(Traits<V>::width));
        else return size.scalar(Traits<V>::width);
    }

    template<class V>
    static bool size_field(cdr::CdrSizeCalculator& size,const V& field) {
        if constexpr(StaticFinalFieldTraits<V>::optional)return size_field_layout<V>(size,field.has_value());
        else return size_field_layout<V>(size,true);
    }

    template<class V>
    static bool write_field(cdr::CdrBuffer& buffer,const V& field) {
        // XCDR2 PLAIN optional은 동일 Core Boolean presence 뒤에 field를 이어간다.
        if constexpr(StaticFinalFieldTraits<V>::optional)
            return cdr::ValueCodec::write_bool(buffer,field.has_value()) &&
                (!field || Traits<V>::write(buffer,*field));
        else return Traits<V>::write(buffer,field);
    }

    template<class V>
    static bool read_field(cdr::CdrBuffer& buffer,V& field) {
        if constexpr(StaticFinalFieldTraits<V>::optional){
            bool present=false;
            if(!cdr::ValueCodec::read_bool(buffer,present))return false;
            if(!present){field.reset();return true;}
            typename StaticFinalFieldTraits<V>::Value value{};
            if(!Traits<V>::read(buffer,value))return false;
            field=value;return true;
        }else return Traits<V>::read(buffer,field);
    }

    static bool valid(StaticScalarProfile p) noexcept {
        return p.max_bytes && (p.version==cdr::CdrVersion::XCDR1 || p.version==cdr::CdrVersion::XCDR2) &&
            (p.endian==cdr::Endianness::LITTLE || p.endian==cdr::Endianness::BIG);
    }


};

// Writer schema is mandatory. Decode its complete frame before publishing
// the compatible prefix, including validation of any unconsumed writer fields.
template<class Reader,class Writer> struct StaticAppendableReader;
template<class R,class... RF,class W,class... WF>
struct StaticAppendableReader<StaticFinalStructCodec<R,RF...>,StaticFinalStructCodec<W,WF...>> {
    using Reader=StaticFinalStructCodec<R,RF...>;
    using Writer=StaticFinalStructCodec<W,WF...>;
    template<std::size_t I> using Dest=std::tuple_element_t<I,std::tuple<RF...>>;
    template<std::size_t I> using Source=std::tuple_element_t<I,std::tuple<WF...>>;
    static constexpr auto common=sizeof...(RF)<sizeof...(WF)?sizeof...(RF):sizeof...(WF);
    template<class A,class B> static constexpr bool compatible_nested(){
        using X=typename Reader::template Nested<A>;using Y=typename Writer::template Nested<B>;
        if constexpr(X::nested && Y::nested)return std::is_same_v<typename X::Codec,typename Y::Codec>;
        else return !X::nested && !Y::nested;
    }
    template<std::size_t I> static constexpr bool compatible_field(){
        if constexpr(I>=sizeof...(RF))return !Source<I>::must_understand && !StaticFieldIsKey<Source<I>>::value;
        else if constexpr(I>=sizeof...(WF))return !StaticFieldIsKey<Dest<I>>::value;
        else {
            using A=Dest<I>;using B=Source<I>;
            using X=typename Reader::template Field<A>;using Y=typename Writer::template Field<B>;
            return A::id==B::id && StaticFieldIsKey<A>::value==StaticFieldIsKey<B>::value &&
                std::is_same_v<X,Y> && std::is_nothrow_copy_assignable_v<X> &&
                compatible_nested<A,B>();
        }
    }
    template<std::size_t... I> static constexpr bool compatible(std::index_sequence<I...>){
        return (compatible_field<I>() && ...);
    }
    template<std::size_t... I> static void copy(R& r,const W& w,std::index_sequence<I...>) noexcept {
        ((r.*Dest<I>::pointer=w.*Source<I>::pointer),...);
    }
    static Status decode_exact(ByteView bytes,StaticScalarProfile p,R& target,OperationBudget& budget) noexcept {
        constexpr auto count=sizeof...(RF)>sizeof...(WF)?sizeof...(RF):sizeof...(WF);
        if constexpr(!Reader::reviewed || !Writer::reviewed || !std::is_nothrow_default_constructible_v<W> ||
                     !std::is_nothrow_default_constructible_v<R> ||
                     !(std::is_nothrow_copy_assignable_v<typename Reader::template Field<RF>> && ...) || !compatible(std::make_index_sequence<count>{}))
            return Status::Unsupported;
        else {
            if(!Reader::valid(p))return Status::InvalidArgument;
            if(!bytes.data || !bytes.size)return Status::Malformed;
            if(bytes.size>p.max_bytes)return Status::LimitExceeded;
            if(byte_ranges_overlap(&target,sizeof(R),bytes.data,bytes.size) ||
               byte_ranges_overlap(&target,sizeof(R),&budget,sizeof(budget)) ||
               byte_ranges_overlap(bytes.data,bytes.size,&budget,sizeof(budget)))return Status::InvalidArgument;
            const auto framing=p.version==cdr::CdrVersion::XCDR2?StaticAggregateFraming::DelimitedExact:
                StaticAggregateFraming::PlainAppendableExact;
            auto st=budget.charge(count,count,sizeof(W)+sizeof(R));if(st!=Status::Ok)return st;
            try{
                auto source=std::make_unique<W>();
                st=Writer::decode_exact(bytes,p,*source,budget,framing);
                if(st!=Status::Ok)return st;
                // Generated defaults apply to the missing suffix only.
                if constexpr(sizeof...(RF)>common){
                    auto next=std::make_unique<R>();
                    copy(*next,*source,std::make_index_sequence<common>{});
                    ((target.*RF::pointer=(*next).*RF::pointer),...);
                }else copy(target,*source,std::make_index_sequence<common>{});
                return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
    }
};
} // namespace dds::xtypes::detail
