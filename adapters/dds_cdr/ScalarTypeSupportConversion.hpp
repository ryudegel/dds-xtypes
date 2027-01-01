// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "DynamicTypeSupport.hpp"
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
    template<class T>
    static Status create_sample(const NativeData& source,OperationBudget& budget,T& out) noexcept {
        static_assert(ScalarValueTransfer::kind<T>()!=Kind::None);
        if(!source)return Status::Precondition;
        auto st=check_root(source.layout(),ScalarValueTransfer::kind<T>(),budget);
        if(st!=Status::Ok)return st;
        ValueInput value{};
        st=source.read({},value,budget);if(st!=Status::Ok)return st;
        return ScalarValueTransfer::unpack(value,out);
    }
    template<class T>
    static Status create_dynamic_sample(const DynamicTypeSupport& support,const T& source,
                                        OperationBudget& budget,NativeData& out) noexcept {
        static_assert(ScalarValueTransfer::kind<T>()!=Kind::None);
        if(!support || out)return Status::Precondition;
        auto st=check_root(support.layout(),ScalarValueTransfer::kind<T>(),budget);
        if(st!=Status::Ok)return st;
        NativeData next;
        st=support.create_sample(budget,next);if(st!=Status::Ok)return st;
        st=next.write({},ScalarValueTransfer::pack(source),budget);if(st!=Status::Ok)return st;
        out=std::move(next);
        return Status::Ok;
    }
    // static binding의 값을 읽고 검증된 같은 Kind의 DAT root에만 전달한다.
    template<class T>
    static Status to_dynamic(const StaticTypeSupport<T>& source_support,const ConstSampleRef& source,
                             const DynamicTypeSupport& target_support,const SampleRef& target,
                             OperationBudget& budget) noexcept {
        static_assert(ReviewedStaticScalar<T>::supported);
        constexpr auto kind=ScalarValueTransfer::kind<T>();
        const auto st=check_root(target_support.layout(),kind,budget);
        if(st!=Status::Ok)return st;
        T value{};
        const auto read=source_support.get(source,budget,value);
        if(read!=Status::Ok)return read;
        return target_support.set(target,{},ScalarValueTransfer::pack(value),budget);
    }

    // bound native root의 canonical 값을 읽어 기존 static setter로만 완성 값을 발행한다.
    template<class T>
    static Status from_dynamic(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<T>& target_support,const SampleRef& target,
                               OperationBudget& budget) noexcept {
        static_assert(ReviewedStaticScalar<T>::supported);
        constexpr auto kind=ScalarValueTransfer::kind<T>();
        auto st=check_root(source_support.layout(),kind,budget);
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
    static Status check_root(const ValueLayout& layout,Kind kind,OperationBudget& budget) noexcept;
};

// Static bindings require both paired evidence and a reviewed local mapping.
// Aggregate admission is defined with the structure conversion machinery.
class ParticipantRegistration final {
    std::shared_ptr<TypeRegistry> registry_;
public:
    static Status create(std::shared_ptr<TypeRegistry> registry,OperationBudget& budget,
                         ParticipantRegistration& out) noexcept {
        if(!registry)return Status::InvalidArgument;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        out.registry_=std::move(registry);
        return Status::Ok;
    }
    template<class T>
    Status register_static(std::string_view name,std::shared_ptr<const StaticTypeSupport<T>> support,
                           const OrdinaryRegistrationEvidence& proof,OperationBudget& budget,
                           RegistrationToken& out) const noexcept {
        if(!registry_ || !support || !proof.paired_minimal())return Status::Precondition;
        constexpr auto kind=ScalarValueTransfer::kind<T>();
        if constexpr(kind==Kind::None)return Status::Unsupported;
        ValueLayout layout;
        auto st=ValueLayout::compile(proof.native(),budget,layout);if(st!=Status::Ok)return st;
        auto root=layout.root();
        st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
        if((*layout.nodes())[root].kind!=kind || layout.root_keyed())return Status::InvalidArgument;
        ValidatedProfile profile;
        st=support->get_profile(profile);if(st!=Status::Ok)return st;
        st=admit_sample_profile(layout,profile.body(),budget);if(st!=Status::Ok)return st;
        return registry_->register_verified(name,proof,std::move(support),budget,out);
    }
    template<class T,class First,class... Rest>
    Status register_static(std::string_view name,std::shared_ptr<const StaticTypeSupport<T,First,Rest...>> support,
                           const OrdinaryRegistrationEvidence& proof,OperationBudget& budget,
                           RegistrationToken& out) const noexcept;

    Status register_dynamic(std::string_view name,std::shared_ptr<const DynamicTypeSupport> support,
                            const OrdinaryRegistrationEvidence& proof,OperationBudget& budget,
                            RegistrationToken& out) const noexcept {
        if(!registry_)return Status::Precondition;
        return DynamicTypeSupport::register_execution(*registry_,name,proof,std::move(support),budget,out);
    }
    Status unregister_type(RegistrationToken token,OperationBudget& budget) const noexcept {
        return registry_?registry_->unregister_type(token,budget):Status::Precondition;
    }
    Status pin_endpoint(RegistrationToken token,OperationBudget& budget,
                        std::optional<EndpointSupportLease>& out) const noexcept {
        return registry_?registry_->pin_support_endpoint(token,budget,out):Status::Precondition;
    }
};

class PublicTypeSupport {
protected:
    PublicTypeSupport() noexcept=default;
    PublicTypeSupport(const PublicTypeSupport&)=delete;
    PublicTypeSupport& operator=(const PublicTypeSupport&)=delete;
public:
    virtual ~PublicTypeSupport() noexcept=default;
    virtual Status get_type(OperationBudget&,TypeRef&) const noexcept=0;
    virtual std::shared_ptr<const TypeSupport> execution() const noexcept=0;
    Status print_data(const ConstSampleRef& sample,const PrintOptions& options,PrintSink& sink,
                      OperationBudget& budget) const noexcept {
        const auto pin=execution();
        return pin?pin->print_data(sample,options,sink,budget):Status::Precondition;
    }
};

class PublicDynamicTypeSupport final : public PublicTypeSupport {
    std::shared_ptr<const DynamicTypeSupport> support_;
    explicit PublicDynamicTypeSupport(std::shared_ptr<const DynamicTypeSupport> support) noexcept
        :support_(std::move(support)){}
public:
    static Status create_type_support(std::string_view name,const TypeRef& type,
            const DynamicSupportOptions& options,OperationBudget& budget,
            std::shared_ptr<PublicDynamicTypeSupport>& out) noexcept {
        auto st=budget.charge(1,1,sizeof(PublicDynamicTypeSupport));if(st!=Status::Ok)return st;
        std::shared_ptr<const DynamicTypeSupport> support;
        st=DynamicTypeSupport::create(name,type,options,budget,support);if(st!=Status::Ok)return st;
        try{
            std::shared_ptr<PublicDynamicTypeSupport> next(new PublicDynamicTypeSupport(std::move(support)));
            out.swap(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    static Status delete_type_support(std::shared_ptr<PublicDynamicTypeSupport>& support) noexcept {
        if(!support)return Status::Precondition;
        support.reset();
        return Status::Ok;
    }
    Status get_type(OperationBudget& budget,TypeRef& out) const noexcept override {
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        out=support_->type();
        return Status::Ok;
    }
    std::shared_ptr<const TypeSupport> execution() const noexcept override {return support_;}
    Status register_type(const ParticipantRegistration& participant,std::string_view name,
                         const OrdinaryRegistrationEvidence& proof,OperationBudget& budget,
                         RegistrationToken& out) const noexcept {
        return participant.register_dynamic(name,support_,proof,budget,out);
    }
};

} // namespace dds::xtypes::detail
