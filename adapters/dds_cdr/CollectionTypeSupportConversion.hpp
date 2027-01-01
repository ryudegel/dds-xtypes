// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "DynamicTypeSupport.hpp"
#include "ScalarTypeSupportConversion.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace dds::xtypes::detail {

// 지원 profile의 동일 native holder 값만 전달한다. wire/endianness 변환이나 임의 view를 노출하지 않는다.
class CollectionTypeSupportConversion final {
public:
    // 두 sample을 각 지원 객체에 pin하고 실제 dynamic root의 rank, extent, element Kind를 검증한다.
    template<class Element,std::size_t N>
    static Status to_dynamic(const StaticTypeSupport<std::array<Element,N>>& source_support,
                             const ConstSampleRef& source,const DynamicTypeSupport& target_support,
                             const SampleRef& target,OperationBudget& budget) noexcept {
        using Array=std::array<Element,N>;
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const Array*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        return write_native(source_support,*input,target_support,*output,budget);
    }

    template<class Element,std::size_t N>
    static Status create_dynamic_sample(const StaticTypeSupport<std::array<Element,N>>& source_support,const std::array<Element,N>& source,
            const DynamicTypeSupport& target_support,NativeData& target,OperationBudget& budget) noexcept {
        if(target || !target_support)return Status::Precondition;
        NativeData next;
        auto st=target_support.create_sample(budget,next);if(st!=Status::Ok)return st;
        st=write_native(source_support,source,target_support,next,budget);
        if(st==Status::Ok)target=std::move(next);
        return st;
    }

private:
    template<class Element,std::size_t N>
    static Status write_native(const StaticTypeSupport<std::array<Element,N>>& source_support,const std::array<Element,N>& source,
            const DynamicTypeSupport& target_support,NativeData& target,OperationBudget& budget) noexcept {
        constexpr auto kind=collection_kind<Element>();
        std::size_t measured=0;
        const auto arrayStatus=source_support.array_size(source_support.state_->profile,budget,measured);
        if(arrayStatus!=Status::Ok)return arrayStatus;
        const auto* input=std::addressof(source);
        auto* output=std::addressof(target);
        const auto st=check_collection(target_support.layout(),Kind::Array,kind,N,budget);
        if(st!=Status::Ok)return st;
        // Boolean canonical scan과 전체 원소/byte 검사는 기존 DAT block publication이 소유한다.
        return output->write_collection_block({},BulkRequest{0,N,kind},
            {reinterpret_cast<const std::uint8_t*>(input->data()),N*sizeof(Element)},budget);
    }
public:

    // 정확히 같은 rank-1 배열만 복사한다. DAT의 원자 bulk read가 사전 검사 후 목적지 native 값을 쓴다.
    template<class Element,std::size_t N>
    static Status from_dynamic(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<std::array<Element,N>>& target_support,
                               const SampleRef& target,OperationBudget& budget) noexcept {
        using Array=std::array<Element,N>;
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<Array*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        return read_native(source_support,*input,target_support,*output,budget);
    }

    template<class Element,std::size_t N>
    static Status create_sample(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<std::array<Element,N>>& target_support,std::array<Element,N>& target,OperationBudget& budget) noexcept {
        if(!source || !source_support || source.layout().identity()!=source_support.layout().identity())
            return Status::Precondition;
        return read_native(source_support,source,target_support,target,budget);
    }

private:
    template<class Element,std::size_t N>
    static Status read_native(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<std::array<Element,N>>& target_support,std::array<Element,N>& target,OperationBudget& budget) noexcept {
        constexpr auto kind=collection_kind<Element>();
        std::size_t measured=0;
        const auto arrayStatus=target_support.array_size(target_support.state_->profile,budget,measured);
        if(arrayStatus!=Status::Ok)return arrayStatus;
        const auto* input=std::addressof(source);
        auto* output=std::addressof(target);
        const auto st=check_collection(source_support.layout(),Kind::Array,kind,N,budget);
        if(st!=Status::Ok)return st;
        BulkResult result{};
        return input->read_collection_block({},BulkRequest{0,N,kind},
            {reinterpret_cast<std::uint8_t*>(output->data()),N*sizeof(Element)},result,budget);
    }
public:

    // 전체 sequence를 destination DAT의 동일 계정 edit stage에서 resize/검증한 뒤 한 번에 발행한다.
    template<class Element>
    static Status to_dynamic(const StaticTypeSupport<std::vector<Element>>& source_support,
                             const ConstSampleRef& source,const DynamicTypeSupport& target_support,
                             const SampleRef& target,OperationBudget& budget) noexcept {
        using Sequence=std::vector<Element>;
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const Sequence*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        return write_native(source_support,*input,target_support,*output,budget);
    }

    template<class Element>
    static Status create_dynamic_sample(const StaticTypeSupport<std::vector<Element>>& source_support,const std::vector<Element>& source,
            const DynamicTypeSupport& target_support,NativeData& target,OperationBudget& budget) noexcept {
        if(target || !target_support)return Status::Precondition;
        NativeData next;
        auto st=target_support.create_sample(budget,next);if(st!=Status::Ok)return st;
        st=write_native(source_support,source,target_support,next,budget);
        if(st==Status::Ok)target=std::move(next);
        return st;
    }

private:
    template<class Element>
    static Status write_native(const StaticTypeSupport<std::vector<Element>>& source_support,const std::vector<Element>& source,
            const DynamicTypeSupport& target_support,NativeData& target,OperationBudget& budget) noexcept {
        constexpr auto kind=collection_kind<Element>();
        const auto* input=std::addressof(source);
        auto* output=std::addressof(target);
        const auto layout=target_support.layout();
        auto st=check_collection(layout,Kind::Sequence,kind,0,budget);
        if(st!=Status::Ok)return st;
        std::size_t measured=0;
        st=source_support.sequence_size(input->size(),source_support.state_->profile,budget,measured);
        if(st!=Status::Ok)return st;
        StagedWrite stage;
        st=output->begin_write(layout,stage,budget);if(st!=Status::Ok)return st;
        std::uint64_t instance=0;
        st=stage.root_instance(instance);if(st!=Status::Ok)return st;
        st=stage.prepare_collection(instance,input->size(),budget);if(st!=Status::Ok)return st;
        st=stage.write_collection_block(instance,{0,input->size(),kind},
            {reinterpret_cast<const std::uint8_t*>(input->data()),input->size()*sizeof(Element)},budget);
        return st==Status::Ok?stage.commit_checked(budget):st;
    }
public:

    // count와 값을 같은 bound DAT snapshot에서 읽는다. static cap을 확인한 후에만 후보를 할당한다.
    template<class Element>
    static Status from_dynamic(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<std::vector<Element>>& target_support,
                               const SampleRef& target,OperationBudget& budget) noexcept {
        using Sequence=std::vector<Element>;
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<Sequence*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        return read_native(source_support,*input,target_support,*output,budget);
    }

    template<class Element>
    static Status create_sample(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<std::vector<Element>>& target_support,std::vector<Element>& target,OperationBudget& budget) noexcept {
        if(!source || !source_support || source.layout().identity()!=source_support.layout().identity())
            return Status::Precondition;
        return read_native(source_support,source,target_support,target,budget);
    }

private:
    template<class Element>
    static Status read_native(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<std::vector<Element>>& target_support,std::vector<Element>& target,OperationBudget& budget) noexcept {
        constexpr auto kind=collection_kind<Element>();
        const auto* input=std::addressof(source);
        auto* output=std::addressof(target);
        const auto layout=source_support.layout();
        auto st=check_collection(layout,Kind::Sequence,kind,0,budget);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::uint64_t instance=0;
        st=access.root_instance(instance);if(st!=Status::Ok)return st;
        std::size_t count=0;
        st=access.collection_count(instance,count,budget);if(st!=Status::Ok)return st;
        std::size_t measured=0;
        st=target_support.sequence_size(count,target_support.state_->profile,budget,measured);
        if(st!=Status::Ok)return st;
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(Element))return Status::LimitExceeded;
        const auto bytes=count*sizeof(Element);
        st=budget.charge(count,count,bytes);if(st!=Status::Ok)return st;
        try{
            std::vector<Element> candidate(count);
            BulkResult result{};
            st=access.read_collection_block(instance,{0,count,kind},
                {reinterpret_cast<std::uint8_t*>(candidate.data()),bytes},result,budget);
            if(st==Status::Ok)output->swap(candidate);
            return st;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
private:
    template<class Element>
    static constexpr Kind collection_kind() noexcept {
        static_assert(StaticCollectionShape<std::vector<Element>>::sequence);
        if constexpr(std::is_same_v<Element,std::uint8_t>)return Kind::Boolean;
        else if constexpr(std::is_same_v<Element,std::byte>)return Kind::Byte;
        else {
            constexpr auto mapped=ScalarValueTransfer::kind<Element>();
            static_assert(mapped!=Kind::None);
            return mapped;
        }
    }

    static Status check_collection(const ValueLayout& layout,Kind shape,Kind kind,std::size_t extent,
                                   OperationBudget& budget) noexcept;
};

} // namespace dds::xtypes::detail
