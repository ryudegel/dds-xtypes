// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ByteView.hpp"
#include "KeyHash.hpp"
#include "OperationBudget.hpp"
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// Runtime limits are not declaration bounds.
struct GraphSizeBound {
    enum class Knowledge {Unknown,Exact,Unbounded};
    Knowledge knowledge=Knowledge::Unknown;
    std::size_t bytes=0;
};

using SampleSizeBound=GraphSizeBound;

struct PrintOptions { std::size_t max_output_bytes,max_collection_elements,max_depth; };
class PrintSink {
public:
    virtual ~PrintSink() noexcept=default;
    virtual Status write(std::string_view) noexcept=0;
protected:
    PrintSink() noexcept=default;
    PrintSink(const PrintSink&)=delete;
    PrintSink& operator=(const PrintSink&)=delete;
};

class TypeSupport;
class ValidatedProfile;

class ConstSampleRef final {
public:
    ConstSampleRef() noexcept=default;
private:
    friend class TypeSupport;
    std::weak_ptr<const void> sample_;
    std::shared_ptr<const void> binding_;
};
class SampleRef final {
public:
    SampleRef() noexcept=default;
private:
    friend class TypeSupport;
    std::weak_ptr<void> sample_;
    std::shared_ptr<const void> binding_;
};

class OwnedSample final {
public:
    OwnedSample() noexcept=default;
    OwnedSample(OwnedSample&&) noexcept=default;
    OwnedSample& operator=(OwnedSample&& source) noexcept {
        if(this!=&source) {
            sample_.reset();
            binding_=std::move(source.binding_);
            sample_=std::move(source.sample_);
        }
        return *this;
    }
    OwnedSample(const OwnedSample&)=delete;
    OwnedSample& operator=(const OwnedSample&)=delete;
    explicit operator bool() const noexcept {return bool(sample_);}
private:
    friend class TypeSupport;
    // sample deleter는 binding 또는 allocator 모듈 pin보다 먼저 해제된다.
    std::shared_ptr<const void> binding_;
    std::shared_ptr<void> sample_;
};

// 내부 실행 모델의 표본 소유권. 동기 borrow는 같은 binding의 안정된 표본을 가리킨다.
class TypeSupport {
public:
    virtual ~TypeSupport() noexcept=default;
    virtual Status get_profile(ValidatedProfile&) const noexcept {return Status::Unsupported;}
    virtual std::string_view get_type_name() const noexcept=0;
    virtual Status create_data(OperationBudget&,OwnedSample&) const noexcept=0;
    virtual Status copy_data(const ConstSampleRef&,const SampleRef&,OperationBudget&) const noexcept=0;
    virtual Status serialized_size(const ConstSampleRef&,OperationBudget&,std::size_t&) const noexcept=0;
    // Preserve existing support subclasses that cannot report key metadata.
    virtual Status get_serialized_sample_max_size(OperationBudget&,SampleSizeBound&) const noexcept {
        return Status::Unsupported;
    }
    virtual Status get_key_hash(const ConstSampleRef&,OperationBudget&,KeyHash&) const noexcept {
        return Status::Unsupported;
    }
    virtual Status is_keyed(bool&) const noexcept { return Status::Unsupported; }
    virtual Status get_serialized_sample_size(const ConstSampleRef& sample,OperationBudget& budget,
                                              std::size_t& out) const noexcept {
        return serialized_size(sample,budget,out);
    }
    virtual Status serialize(const ConstSampleRef&,OperationBudget&,std::vector<std::uint8_t>&) const noexcept=0;
    virtual Status deserialize(ByteView,const SampleRef&,OperationBudget&) const noexcept=0;
    // 진단 문자열만 생성한다. codec과 동일 표본 소유 확인 및 실패 출력 보존을 사용한다.
    virtual Status data_to_string(const ConstSampleRef&,std::size_t max_chars,OperationBudget&,std::string&) const noexcept=0;

    Status print_data(const ConstSampleRef& sample,const PrintOptions& options,
                      PrintSink& sink,OperationBudget& budget) const noexcept {
        std::string rendered;
        {
            auto cap=budget.remaining();
            cap.depth=options.max_depth;
            OperationBudget::LimitScope scope(budget,cap,options.max_collection_elements);
            const auto st=data_to_string(sample,options.max_output_bytes,budget,rendered);
            if(st!=Status::Ok)return st;
            if(rendered.size()>options.max_output_bytes)return Status::LimitExceeded;
        }
        // No sample pin or temporary budget limit survives across user I/O.
        return sink.write(rendered);
    }

    Status serialize_into(const ConstSampleRef& sample,MutableByteView output,OperationBudget& budget,
                          std::size_t& written) const noexcept {
        return serialize_into_checked(sample,output,budget,written,
            [this](const ConstSampleRef& ref,OperationBudget& work,std::size_t& size) noexcept {
                return serialized_size(ref,work,size);
            },
            [this](const ConstSampleRef& ref,OperationBudget& work,std::vector<std::uint8_t>& bytes) noexcept {
                return serialize(ref,work,bytes);
            });
    }

    Status borrow_data(const OwnedSample& sample,ConstSampleRef& out) const noexcept {
        const auto binding=binding_identity();
        if(!sample || !owner_matches(binding,sample.binding_)) return Status::Precondition;
        out.sample_=sample.sample_;
        out.binding_=binding;
        return Status::Ok;
    }
    Status borrow_data(OwnedSample& sample,SampleRef& out) const noexcept {
        const auto binding=binding_identity();
        if(!sample || !owner_matches(binding,sample.binding_)) return Status::Precondition;
        out.sample_=sample.sample_;
        out.binding_=binding;
        return Status::Ok;
    }
    Status borrow_data(const OwnedSample&&,ConstSampleRef&) const=delete;
    Status borrow_data(OwnedSample&&,SampleRef&) const=delete;

    Status delete_data(OwnedSample& sample) const noexcept {
        if(!sample || !owner_matches(binding_identity(),sample.binding_)) return Status::Precondition;
        sample=OwnedSample{};
        return Status::Ok;
    }

protected:
    friend class TypeRegistry;
    friend class DynamicEncoder;
    // 공통 실행 및 NativeData 직접 경로의 bounded span 계약. DAT/TypeRef 의존 없음.
    // 호출자는 유효하고 독립적인 출력 메모리 및 안정된 sample을 제공한다.
    // 출력과 관리 객체가 중첩되면 아무것도 쓰지 않고 InvalidArgument.
    template<class Sample,class Measure,class Encode>
    static Status serialize_into_checked(const Sample& sample,MutableByteView output,
                                         OperationBudget& budget,std::size_t& written,
                                         Measure measure,Encode encode) noexcept {
        const auto begin=reinterpret_cast<std::uintptr_t>(output.data);
        const auto overlaps=[&](const void* address,std::size_t size) noexcept {
            const auto value=reinterpret_cast<std::uintptr_t>(address);
            return output.size && (value>=begin?value-begin<output.size:begin-value<size);
        };
        // 출력과 관리 객체가 겹치면 written=0 자체도 출력을 손상시킬 수 있다.
        if(overlaps(&written,sizeof(written)) || overlaps(&budget,sizeof(budget)) ||
           overlaps(std::addressof(sample),sizeof(sample))) return Status::InvalidArgument;
        written=0;
        if(output.size && !output.data) return Status::InvalidArgument;
        std::size_t size=0;
        auto status=measure(sample,budget,size);
        if(status!=Status::Ok) return status;
        if(size>output.size) return Status::LimitExceeded;
        std::vector<std::uint8_t> candidate;
        status=encode(sample,budget,candidate);
        if(status!=Status::Ok) return status;
        if(candidate.size()!=size) return Status::Error;
        status=budget.charge(1,0,size);
        if(status!=Status::Ok) return status;
        // 같은 호출 예산에서 sizing/직렬화/최종 복사를 차감하고 완성 후보만 복사한다.
        if(size) std::memcpy(output.data,candidate.data(),size);
        written=size;
        return Status::Ok;
    }

    // 공통 base는 독립적으로 재대입하지 않는다. concrete handle은 복사 가능.
    TypeSupport() noexcept=default;
    TypeSupport(const TypeSupport&) noexcept=default;
    TypeSupport& operator=(const TypeSupport&) noexcept=default;
    TypeSupport(TypeSupport&&) noexcept=default;
    TypeSupport& operator=(TypeSupport&&) noexcept=default;
    // 호출 동안 표본을 move/reset하지 않는다. borrow가 binding을 pin해도 표본 수명은 caller가 책임진다.
    static bool owner_matches(const std::shared_ptr<const void>& a,const std::shared_ptr<const void>& b) noexcept {
        return a && a.get()==b.get() && !a.owner_before(b) && !b.owner_before(a);
    }
    Status borrow_shared(const std::shared_ptr<const void>& sample,ConstSampleRef& out) const noexcept {
        auto binding=binding_identity();
        if(!binding || !sample)return Status::Precondition;
        out.sample_=sample;
        out.binding_=std::move(binding);
        return Status::Ok;
    }
    Status borrow_shared(const std::shared_ptr<void>& sample,SampleRef& out) const noexcept {
        auto binding=binding_identity();
        if(!binding || !sample)return Status::Precondition;
        out.sample_=sample;
        out.binding_=std::move(binding);
        return Status::Ok;
    }
    Status adopt_owned(std::shared_ptr<void> sample,OwnedSample& out) const noexcept {
        auto binding=binding_identity();
        if(!sample || !binding) return Status::Precondition;
        OwnedSample candidate;
        candidate.binding_=std::move(binding);
        candidate.sample_=std::move(sample);
        out=std::move(candidate);
        return Status::Ok;
    }
    // 호출 경계에서만 표본의 임시 pin을 얻는다. 반환/삭제된 borrow는 재사용되지 않는다.
    std::shared_ptr<const void> lock_sample(const ConstSampleRef& sample) const noexcept {
        return owner_matches(binding_identity(),sample.binding_)?sample.sample_.lock():std::shared_ptr<const void>{};
    }
    std::shared_ptr<void> lock_sample(const SampleRef& sample) const noexcept {
        return owner_matches(binding_identity(),sample.binding_)?sample.sample_.lock():std::shared_ptr<void>{};
    }
    virtual std::shared_ptr<const void> binding_identity() const noexcept=0;
};

inline Status to_cdr_buffer(const TypeSupport& support,const OwnedSample& input,OperationBudget& budget,
                            std::vector<std::uint8_t>& out) noexcept {
    ConstSampleRef sample;
    const auto status=support.borrow_data(input,sample);
    return status==Status::Ok?support.serialize(sample,budget,out):status;
}

inline Status from_cdr_buffer(const TypeSupport& support,ByteView input,OperationBudget& budget,
                              OwnedSample& out) noexcept {
    if(input.size && !input.data) return Status::InvalidArgument;
    OwnedSample candidate;
    auto status=support.create_data(budget,candidate);
    if(status!=Status::Ok) return status;
    {
        SampleRef target;
        status=support.borrow_data(candidate,target);
        if(status!=Status::Ok) return status;
        status=support.deserialize(input,target,budget);
        if(status!=Status::Ok) return status;
    }
    // 모든 decode 검증을 통과한 동일 지원/할당자 후보만 호출자에게 발행한다.
    out=std::move(candidate);
    return Status::Ok;
}
} // namespace dds::xtypes::detail
