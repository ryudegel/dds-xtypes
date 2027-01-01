// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "ScalarTypeSupportConversion.hpp"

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
    // Conversion may reorder fields by ID. Registration must additionally
    // prove that this exact field pack is the declared wire order.
    template<class T,class... Fields>
    static Status validate_registration(const StaticTypeSupport<T,Fields...>& support,
                                        const ValueLayout& layout,OperationBudget& budget) noexcept {
        if(!layout || !support)return Status::Precondition;
        ValidatedProfile profile;
        auto st=support.get_profile(profile);if(st!=Status::Ok)return st;
        st=admit_sample_profile(layout,profile.body(),budget);if(st!=Status::Ok)return st;
        if(layout.root_keyed()!=StaticFinalStructCodec<T,Fields...>::root_keyed)return Status::InvalidArgument;
        if(support.state_->framing!=StaticAggregateFraming::Bare)return Status::Unsupported;
        auto type=layout.model_type();
        auto resolved=layout.root();
        st=resolve_declared_node(layout,type,resolved,budget);if(st!=Status::Ok)return st;
        std::vector<FieldMapping> mapping;
        return map_node_fields<T,Fields...>(layout,type,resolved,support.state_->framing,false,budget,mapping,true);
    }
    template<class T,class... Fields>
    static Status to_dynamic(const StaticTypeSupport<T,Fields...>& source_support,const ConstSampleRef& source,
                             const DynamicTypeSupport& target_support,const SampleRef& target,
                             OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const T*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        return write_native(source_support,*input,target_support,*output,budget);
    }

    template<class T,class... Fields>
    static Status create_dynamic_sample(const StaticTypeSupport<T,Fields...>& source_support,const T& source,
            const DynamicTypeSupport& target_support,NativeData& target,OperationBudget& budget) noexcept {
        if(target || !target_support)return Status::Precondition;
        NativeData next;
        auto st=target_support.create_sample(budget,next);if(st!=Status::Ok)return st;
        st=write_native(source_support,source,target_support,next,budget);
        if(st==Status::Ok)target=std::move(next);
        return st;
    }

private:
    template<class T,class... Fields>
    static Status write_native(const StaticTypeSupport<T,Fields...>& source_support,const T& source,
            const DynamicTypeSupport& target_support,NativeData& target,OperationBudget& budget) noexcept {
        const auto* input=std::addressof(source);
        auto* output=std::addressof(target);
        const auto layout=target_support.layout();
        std::vector<FieldMapping> mapping;
        auto st=map_fields<T,Fields...>(layout,source_support.state_->framing,
                                        target_support.graph_enabled(),budget,mapping);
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
        return write_and_commit<T,Fields...>(*input,candidate,root,mapping,budget);
    }
public:

    // 읽는 동안 하나의 bound DAT revision을 사용한다. 기존 static 값을 seed로 한 후보만 채운다.
    template<class T,class... Fields>
    static Status from_dynamic(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                               const StaticTypeSupport<T,Fields...>& target_support,const SampleRef& target,
                               OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<T*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        return read_native(source_support,*input,target_support,*output,budget);
    }

    template<class T,class... Fields>
    static Status create_sample(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<T,Fields...>& target_support,T& target,OperationBudget& budget) noexcept {
        if(!source || !source_support || source.layout().identity()!=source_support.layout().identity())
            return Status::Precondition;
        return read_native(source_support,source,target_support,target,budget);
    }

private:
    template<class T,class... Fields>
    static Status read_native(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<T,Fields...>& target_support,T& target,OperationBudget& budget) noexcept {
        const auto* input=std::addressof(source);
        auto* output=std::addressof(target);
        const auto layout=source_support.layout();
        std::vector<FieldMapping> mapping;
        auto st=map_fields<T,Fields...>(layout,target_support.state_->framing,
                                        source_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::uint64_t root=0;
        st=access.root_instance(root);if(st!=Status::Ok)return st;
        return read_and_publish(target_support,*output,access,root,mapping,budget);
    }
public:

    // 선택한 direct child 구조체의 값만 독립 static 표본에 복제한다.
    // parent를 변경하거나 nested key/합성 static compound schema를 추정하지 않는다.
    template<class T,class... Fields>
    static Status from_dynamic_child(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                                     MemberId member,const StaticTypeSupport<T,Fields...>& target_support,
                                     const SampleRef& target,OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<T*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto layout=source_support.layout();
        SelectedChild selected;
        auto st=select_child(layout,layout.root(),member,budget,selected);
        if(st!=Status::Ok)return st;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        // 부재 여부보다 선언의 일치 여부를 먼저 검증한다.
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,selected.type,selected.node,target_support.state_->framing,
                                       source_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::optional<std::uint64_t> child;
        st=read_path_instance(access,&selected,1,false,budget,child);if(st!=Status::Ok)return st;
        return read_and_publish(target_support,*output,access,*child,mapping,budget);
    }

    // 명시한 구조체 MemberId 경로의 마지막 child를 독립 static 표본으로 복제한다.
    // 각 ID는 직전 child의 실제 layout/instance를 기준으로 해석한다. 부재는 NotFound다.
    template<class T,class... Fields>
    static Status from_dynamic_path(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                                    const std::vector<MemberId>& path,const StaticTypeSupport<T,Fields...>& target_support,
                                    const SampleRef& target,OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<T*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        const auto layout=source_support.layout();
        std::vector<SelectedChild> selected;
        auto st=select_path(layout,path,budget,selected);if(st!=Status::Ok)return st;
        std::vector<FieldMapping> mapping;
        const auto& leaf=selected.back();
        st=map_node_fields<T,Fields...>(layout,leaf.type,leaf.node,target_support.state_->framing,
                                        source_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::optional<std::uint64_t> child;
        st=read_path_instance(access,selected.data(),selected.size(),false,budget,child);
        if(st!=Status::Ok)return st;
        return read_and_publish(target_support,*output,access,*child,mapping,budget);
    }

    // Optional child의 부재를 성공적인 presence=false 결과로 전달한다.
    // 정확한 정적 schema를 먼저 검증하며 부재 시 기존 static 표본은 보존한다.
    template<class T,class... Fields>
    static Status from_dynamic_optional_child(const DynamicTypeSupport& source_support,
                                              const ConstSampleRef& source,MemberId member,
                                              const StaticTypeSupport<T,Fields...>& target_support,
                                              const SampleRef& target,bool& present,OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<T*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto layout=source_support.layout();
        SelectedChild selected;
        auto st=select_child(layout,layout.root(),member,budget,selected);
        if(st!=Status::Ok)return st;
        if(!selected.optional)return Status::Precondition;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,selected.type,selected.node,target_support.state_->framing,
                                        source_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::optional<std::uint64_t> child;
        st=read_path_instance(access,&selected,1,true,budget,child);if(st!=Status::Ok)return st;
        if(!child){present=false;return Status::Ok;}
        st=read_and_publish(target_support,*output,access,*child,mapping,budget);
        if(st==Status::Ok)present=true;
        return st;
    }

    // 마지막 optional 구조체의 presence만 반환한다. 중간 부재는 NotFound이며
    // 실패 시 presence와 기존 static 표본을 모두 보존한다.
    template<class T,class... Fields>
    static Status from_dynamic_optional_path(const DynamicTypeSupport& source_support,
                                             const ConstSampleRef& source,const std::vector<MemberId>& path,
                                             const StaticTypeSupport<T,Fields...>& target_support,
                                             const SampleRef& target,bool& present,OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<T*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        const auto layout=source_support.layout();
        std::vector<SelectedChild> selected;
        auto st=select_path(layout,path,budget,selected);if(st!=Status::Ok)return st;
        const auto& leaf=selected.back();
        if(!leaf.optional)return Status::Precondition;
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,leaf.type,leaf.node,target_support.state_->framing,
                                        source_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        ConstBoundAccess access;
        st=input->bind_read(layout,access);if(st!=Status::Ok)return st;
        std::optional<std::uint64_t> child;
        st=read_path_instance(access,selected.data(),selected.size(),true,budget,child);
        if(st!=Status::Ok)return st;
        if(!child){present=false;return Status::Ok;}
        st=read_and_publish(target_support,*output,access,*child,mapping,budget);
        if(st==Status::Ok)present=true;
        return st;
    }

    // 검토된 정적 구조체를 선택된 native child에 원자적으로 전달한다.
    // 부재 optional은 기존 DAT 초기화 정책으로 후보 안에서만 생성한다.
    // 부모나 다른 child의 값은 변경하지 않으며 하나의 DAT Edit stage만 사용한다.
    template<class T,class... Fields>
    static Status to_dynamic_child(const StaticTypeSupport<T,Fields...>& source_support,const ConstSampleRef& source,
                                   const DynamicTypeSupport& target_support,const SampleRef& target,
                                   MemberId member,OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const T*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        const auto layout=target_support.layout();
        SelectedChild selected;
        auto st=select_child(layout,layout.root(),member,budget,selected);
        if(st!=Status::Ok)return st;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,selected.type,selected.node,source_support.state_->framing,
                                        target_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        std::size_t measured=0;
        using Codec=StaticFinalStructCodec<T,Fields...>;
        st=Codec::size(*input,source_support.state_->profile,budget,measured,source_support.state_->framing);
        if(st!=Status::Ok)return st;
        StagedWrite candidate;
        st=output->begin_write(layout,candidate,budget);if(st!=Status::Ok)return st;
        std::uint64_t child=0;
        st=walk_edit_path(candidate,&selected,1,true,budget,child);if(st!=Status::Ok)return st;
        return write_and_commit<T,Fields...>(*input,candidate,child,mapping,budget);
    }

    // 여러 단계의 경로에서 마지막 child의 값만 변경한다.
    // 중간 optional 부재는 자동 생성하지 않는다. 기존 부모의 무관한 기본값을 만들지 않기 위함이다.
    template<class T,class... Fields>
    static Status to_dynamic_path(const StaticTypeSupport<T,Fields...>& source_support,const ConstSampleRef& source,
                                  const DynamicTypeSupport& target_support,const SampleRef& target,
                                  const std::vector<MemberId>& path,OperationBudget& budget) noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=target_support.lock_sample(target);
        const auto* input=static_cast<const T*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!input || !output)return Status::Precondition;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        const auto layout=target_support.layout();
        std::vector<SelectedChild> selected;
        auto st=select_path(layout,path,budget,selected);if(st!=Status::Ok)return st;
        const auto& leaf=selected.back();
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,leaf.type,leaf.node,source_support.state_->framing,
                                        target_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        std::size_t measured=0;
        using Codec=StaticFinalStructCodec<T,Fields...>;
        st=Codec::size(*input,source_support.state_->profile,budget,measured,source_support.state_->framing);
        if(st!=Status::Ok)return st;
        StagedWrite candidate;
        st=output->begin_write(layout,candidate,budget);if(st!=Status::Ok)return st;
        std::uint64_t instance=0;
        st=walk_edit_path(candidate,selected.data(),selected.size(),true,budget,instance);
        if(st!=Status::Ok)return st;
        return write_and_commit<T,Fields...>(*input,candidate,instance,mapping,budget);
    }

    // 명시적 정적 child schema와 동일한 optional native child만 제거한다.
    // 표본 값의 default/0과 부재를 혼동하지 않으며 실제 제거는 DAT 후보에서 수행한다.
    template<class T,class... Fields>
    static Status clear_dynamic_child(const StaticTypeSupport<T,Fields...>& schema,
                                      const DynamicTypeSupport& target_support,const SampleRef& target,
                                      MemberId member,OperationBudget& budget) noexcept {
        const auto target_pin=target_support.lock_sample(target);
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!output)return Status::Precondition;
        const auto layout=target_support.layout();
        SelectedChild selected;
        auto st=select_child(layout,layout.root(),member,budget,selected);
        if(st!=Status::Ok)return st;
        if(!selected.optional)return Status::Precondition;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,selected.type,selected.node,schema.state_->framing,
                                        target_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        StagedWrite candidate;
        st=output->begin_write(layout,candidate,budget);if(st!=Status::Ok)return st;
        return clear_and_commit(candidate,&selected,1,budget);
    }

    // 명시한 경로의 마지막 optional 구조체만 제거한다.
    // 중간 경로를 생성하지 않고 actual candidate의 parent/node를 확인한다.
    template<class T,class... Fields>
    static Status clear_dynamic_path(const StaticTypeSupport<T,Fields...>& schema,
                                     const DynamicTypeSupport& target_support,const SampleRef& target,
                                     const std::vector<MemberId>& path,OperationBudget& budget) noexcept {
        const auto target_pin=target_support.lock_sample(target);
        auto* output=static_cast<NativeData*>(target_pin.get());
        if(!output)return Status::Precondition;
        if(StaticFinalStructCodec<T,Fields...>::has_key_fields)return Status::Unsupported;
        const auto layout=target_support.layout();
        std::vector<SelectedChild> selected;
        auto st=select_path(layout,path,budget,selected);if(st!=Status::Ok)return st;
        const auto& leaf=selected.back();
        if(!leaf.optional)return Status::Precondition;
        std::vector<FieldMapping> mapping;
        st=map_node_fields<T,Fields...>(layout,leaf.type,leaf.node,schema.state_->framing,
                                        target_support.graph_enabled(),budget,mapping);
        if(st!=Status::Ok)return st;
        StagedWrite candidate;
        st=output->begin_write(layout,candidate,budget);if(st!=Status::Ok)return st;
        return clear_and_commit(candidate,selected.data(),selected.size(),budget);
    }

private:
    // 정적 descriptor 순서를 유지하며 각 하위의 해소된 layout node를 보존한다.
    // vector는 임시 변환 계획에만 속하며 NativeData와 별도 value storage를 만들지 않는다.
    struct FieldMapping {
        LayoutAddress address{};
        std::uint32_t node=0;
        std::vector<FieldMapping> children;
    };

    struct SelectedChild {
        LayoutAddress address{};
        TypeRef type;
        std::uint32_t node=0;
        bool optional=false;
    };

    // child 선택과 typed field mapping에서 같은 선언/MemberId 증거를 확인한다.
    // owner 포인터의 수명은 호출자가 보유한 declaration.owner가 pin한다.
    static Status resolve_member(const ValueLayout& layout,std::uint32_t node,MemberId member,
                                 OperationBudget& budget,LayoutAddress& address,
                                 LayoutMemberDeclaration& declaration,const StructSpec*& owner) noexcept;

    // 선언의 원본 owner와 layout child 좌표를 동시에 해소한다. 실제 instance는 DAT에서 별도로 확인한다.
    // nested key 및 non_serialized는 미지원. external은 소유 값 descriptor로 전달한다.
    static Status select_child(const ValueLayout& layout,std::uint32_t parent_node,MemberId member,
                               OperationBudget& budget,SelectedChild& out) noexcept;

    // 동일 Edit stage의 실제 자식 경로를 따라간다. count=0이면 root를 반환한다.
    // 마지막 자식 생성은 명시적으로 허용한 쓰기 호출에만 적용한다.
    static Status walk_edit_path(StagedWrite& candidate,const SelectedChild* selected,std::size_t count,
                                 bool create_terminal,OperationBudget& budget,std::uint64_t& out) noexcept;

    // 모든 field를 동일 미발행 후보에 적용하고 검증이 끝난 경우에만 발행한다.
    template<class T,class... Fields>
    static Status write_and_commit(const T& input,StagedWrite& candidate,std::uint64_t instance,
                                   const std::vector<FieldMapping>& mapping,OperationBudget& budget) noexcept {
        const auto st=write_fields(input,candidate,instance,mapping,budget,StaticFieldPack<Fields...>{});
        return st==Status::Ok?candidate.commit_checked(budget):st;
    }

    // direct/path 공용 제거. 중간 경로는 읽기와 같은 존재 조건을 만족해야 한다.
    // 마지막 optional 선언을 다시 확인하고 검증 성공한 후보만 발행한다.
    static Status clear_and_commit(StagedWrite& candidate,const SelectedChild* selected,
                                   std::size_t count,OperationBudget& budget) noexcept;

    // 하나의 bound revision에서만 실제 child instance를 찾는다.
    // 마지막 optional 부재만 성공적인 빈 결과를 허용한다.
    static Status read_path_instance(const ConstBoundAccess& access,const SelectedChild* selected,
                                     std::size_t count,bool allow_absent_terminal,OperationBudget& budget,
                                     std::optional<std::uint64_t>& out) noexcept;

    // 값 접근 전에 전체 경로를 같은 불변 layout에서 검증한다.
    // 반복 해소이므로 stack recursion은 없지만 의미적 경로 깊이와 후보 vector는 제한한다.
    static Status select_path(const ValueLayout& layout,const std::vector<MemberId>& path,
                              OperationBudget& budget,std::vector<SelectedChild>& out) noexcept;

    template<class T,class... Fields>
    static Status read_and_publish(const StaticTypeSupport<T,Fields...>& target_support,T& output,
                                   const ConstBoundAccess& access,std::uint64_t root,
                                   const std::vector<FieldMapping>& mapping,OperationBudget& budget) noexcept {
        if(mapping.size()!=sizeof...(Fields))return Status::Error;
        auto st=budget.charge(1,1,sizeof(T));
        if(st!=Status::Ok)return st;
        try{
            return with_static_candidate(output,[&](T& candidate){
                st=read_fields(candidate,access,root,mapping,budget,StaticFieldPack<Fields...>{});
                if(st!=Status::Ok)return st;
                return target_support.replace_final(candidate,output,budget);
            });
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    template<class T,class F>
    using FieldType=std::remove_reference_t<decltype(std::declval<T&>().*F::pointer)>;
    template<class T,class F>
    using FieldTraits=StaticFinalFieldTraits<FieldType<T,F>>;

    template<class T,class... Fields>
    static Status map_fields(const ValueLayout& layout,StaticAggregateFraming framing,bool native_graph,
                             OperationBudget& budget,std::vector<FieldMapping>& out) noexcept {
        auto type=layout.model_type();
        auto resolved=layout.root();
        const auto st=resolve_declared_node(layout,type,resolved,budget);
        if(st!=Status::Ok)return st;
        return map_node_fields<T,Fields...>(layout,type,resolved,framing,native_graph,budget,out);
    }

    // NodeId와 layout 좌표는 다르므로 원래 같은 타입의 alias link를 각각 따라간다.
    static Status resolve_declared_node(const ValueLayout& layout,TypeRef& type,std::uint32_t& resolved,
                                        OperationBudget& budget) noexcept;

    template<class T,class... Fields>
    static Status map_node_fields(const ValueLayout& layout,const TypeRef& type,std::uint32_t resolved,
                                  StaticAggregateFraming framing,bool native_graph,OperationBudget& budget,
                                  std::vector<FieldMapping>& out,bool registration=false) noexcept {
        static_assert(sizeof...(Fields)>0 && StaticFinalStructCodec<T,Fields...>::reviewed);
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto& nodes=*layout.nodes();
        if(!type || resolved>=nodes.size() || !layout.matches_declared_node(resolved,type))
            return Status::Error;
        const auto* definition=std::get_if<StructSpec>(&type.spec());
        if(!definition || !matching_profile(definition->ext,framing,native_graph) ||
           (definition->base && definition->ext!=AggregateExt::Final))return Status::Unsupported;
        // FINAL 상속은 기존 base-first layout의 전체 effective field 집합만 대조한다.
        const auto member_count=nodes[resolved].slots.size();
        if(member_count!=sizeof...(Fields))return Status::InvalidArgument;
        constexpr auto count=sizeof...(Fields);
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(FieldMapping))return Status::LimitExceeded;
        auto st=budget.charge(count,count,count*sizeof(FieldMapping));if(st!=Status::Ok)return st;
        try{
            std::vector<FieldMapping> candidate;
            candidate.reserve(count);
            if(!((st=map_field<T,Fields>(layout,resolved,definition->ext,native_graph,budget,candidate,registration),
                  st==Status::Ok) && ...))return st;
            out.swap(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    // DDS-XTypes 1.3 Table 35의 이미 지원되는 profile만 사용한다.
    // APPENDABLE은 양쪽 exact field 집합과 실제 native graph 실행 증거가 있을 때만 열린다.
    static bool matching_profile(AggregateExt ext,StaticAggregateFraming framing,bool native_graph) noexcept;

    // 하위 descriptor는 새로운 arena 없이 실제 child type과 layout node를 따라간다.
    template<class V,class... Children>
    static Status map_nested(const ValueLayout& layout,const TypeRef& type,std::uint32_t node,
                             bool native_graph,OperationBudget& budget,std::vector<FieldMapping>& out,
                             StaticFieldPack<Children...>,bool registration) noexcept {
        return map_node_fields<V,Children...>(layout,type,node,StaticAggregateFraming::Bare,native_graph,budget,out,registration);
    }

    template<class T,class F>
    static Status map_field(const ValueLayout& layout,std::uint32_t node,AggregateExt ext,bool native_graph,
                            OperationBudget& budget,std::vector<FieldMapping>& target,bool registration) {
        using Traits=FieldTraits<T,F>;
        using V=typename Traits::Value;
        using Nested=StaticNestedCodec<V,F>;
        constexpr auto kind=StaticFieldIsArray<F>::value?Kind::Array:
            Nested::nested?Kind::Structure:ScalarValueTransfer::kind<V>();
        if constexpr(kind==Kind::None)return Status::Unsupported;
        LayoutAddress address{};
        LayoutMemberDeclaration declaration;
        const StructSpec* owner=nullptr;
        auto st=resolve_member(layout,node,F::id,budget,address,declaration,owner);
        if(st==Status::NotFound)return Status::InvalidArgument;
        if(st!=Status::Ok)return st;
        if(owner->ext!=ext)return Status::Error;
        const auto& member=owner->members[declaration.index];
        // 키 표시가 양쪽 선언에서 같을 때만 exact 값을 전달한다.
        if(member.optional!=Traits::optional || member.key!=StaticFieldIsKey<F>::value)return Status::InvalidArgument;
        if(member.non_serialized)return Status::Unsupported;
        if(registration){
            if(address.node!=node || address.slot!=target.size() || member.external!=Traits::external ||
               member.must_understand!=(F::must_understand || StaticFieldIsKey<F>::value))
                return Status::InvalidArgument;
            if(member.try_construct!=TryConstruct::Discard)return Status::Unsupported;
        }
        auto child=(*layout.nodes())[address.node].slots[address.slot].child;
        auto type=declaration.owner.related(member.type);
        st=resolve_declared_node(layout,type,child,budget);if(st!=Status::Ok)return st;
        if((*layout.nodes())[child].kind!=kind)return Status::InvalidArgument;
        FieldMapping mapping{address,child,{}};
        if constexpr(StaticFieldIsArray<F>::value){
            const auto* array=std::get_if<ArraySpec>(&type.spec());
            const auto& shape=(*layout.nodes())[child];
            if(!array || !shape.element)return Status::Error;
            if(registration && (array->element_flags.external ||
               array->element_flags.try_construct!=TryConstruct::Discard))return Status::Unsupported;
            if(array->dimensions.size()!=1 || array->dimensions.front()!=std::tuple_size<V>::value)
                return Status::InvalidArgument;
            auto element=type.related(array->element);
            auto index=*shape.element;
            st=resolve_declared_node(layout,element,index,budget);if(st!=Status::Ok)return st;
            constexpr auto expected=ScalarValueTransfer::kind<typename V::value_type>();
            if constexpr(expected==Kind::None)return Status::Unsupported;
            if((*layout.nodes())[index].kind!=expected)return Status::InvalidArgument;
        }else if constexpr(Nested::nested){
            st=map_nested<V>(layout,type,child,native_graph,budget,mapping.children,typename Nested::Fields{},registration);
            if(st!=Status::Ok)return st;
        }
        target.push_back(std::move(mapping));
        return Status::Ok;
    }

    // 하나의 상위 typed candidate에서만 재귀적으로 값을 채운다.
    // 매 단계의 mapping 수 및 semantic depth를 확인하고 전체 발행은 호출자만 수행한다.
    template<class T,class... Fields>
    static Status read_fields(T& candidate,const ConstBoundAccess& access,std::uint64_t root,
                              const std::vector<FieldMapping>& mapping,OperationBudget& budget,
                              StaticFieldPack<Fields...>) noexcept {
        if(mapping.size()!=sizeof...(Fields))return Status::Error;
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        std::size_t index=0;
        if(!((st=read_field<T,Fields>(candidate,access,root,mapping[index++],budget),st==Status::Ok) && ...))
            return st;
        return Status::Ok;
    }

    template<class T,class F>
    static Status read_field(T& candidate,const ConstBoundAccess& access,std::uint64_t root,
                             const FieldMapping& mapping,OperationBudget& budget) noexcept {
        using Traits=FieldTraits<T,F>;
        using V=typename Traits::Value;
        using Nested=StaticNestedCodec<V,F>;
        auto& field=candidate.*F::pointer;
        if constexpr(StaticFieldIsArray<F>::value){
            DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
            std::optional<ConstBoundAccess::ChildLocation> child;
            auto st=access.resolve_child_location(root,mapping.address,child,budget);
            if(st!=Status::Ok)return st;
            if(!child){
                if constexpr(Traits::optional){field.reset();return Status::Ok;}
                return Status::Error;
            }
            if(child->node!=mapping.node)return Status::Error;
            std::size_t count=0;
            st=access.collection_count(child->instance,count,budget);if(st!=Status::Ok)return st;
            if(count!=std::tuple_size<V>::value)return Status::Error;
            const auto fill=[&](V& items){
                for(std::size_t i=0;i<count;++i){
                    ValueInput item{};
                    auto result=access.collection_value(child->instance,i,item,budget);
                    if(result!=Status::Ok)return result;
                    result=ScalarValueTransfer::unpack(item,items[i]);
                    if(result!=Status::Ok)return result;
                }
                return Status::Ok;
            };
            if constexpr(Traits::external){
                st=budget.charge(1,1,sizeof(V));if(st!=Status::Ok)return st;
                try{
                    auto next=std::make_shared<V>();
                    st=fill(*next);
                    if(st==Status::Ok)field.value_=std::move(next);
                    return st;
                }catch(const std::bad_alloc&){return Status::NoMemory;}
                 catch(...){return Status::Error;}
            }else return fill(field);
        }else if constexpr(Nested::nested){
            std::optional<ConstBoundAccess::ChildLocation> child;
            const auto st=access.resolve_child_location(root,mapping.address,child,budget);
            if(st!=Status::Ok)return st;
            if(!child){
                if constexpr(Traits::optional){field.reset();return Status::Ok;}
                else return Status::Error;
            }
            if(child->node!=mapping.node)return Status::Error;
            if constexpr(Traits::external){
                const auto debit=budget.charge(1,1,sizeof(V));if(debit!=Status::Ok)return debit;
                try{
                    auto detached=std::make_shared<V>(field.get());
                    const auto copy=read_fields(*detached,access,child->instance,mapping.children,
                                                budget,typename Nested::Fields{});
                    if(copy==Status::Ok)field.value_=std::move(detached);
                    return copy;
                }catch(const std::bad_alloc&){return Status::NoMemory;}
                 catch(...){return Status::Error;}
            }else if constexpr(Traits::optional){
                // 별도 하위 표본이나 stack 사본을 만들지 않는다.
                if(!field)field.emplace();
                return read_fields(*field,access,child->instance,mapping.children,budget,typename Nested::Fields{});
            }else return read_fields(field,access,child->instance,mapping.children,budget,typename Nested::Fields{});
        }else{
            if(!mapping.children.empty())return Status::Error;
            constexpr auto kind=ScalarValueTransfer::kind<V>();
            if constexpr(Traits::optional){
                bool present=false;
                const auto presence=access.slot_present(root,mapping.address,present,budget);
                if(presence!=Status::Ok)return presence;
                if(!present){field.reset();return Status::Ok;}
            }
            ValueInput value{};
            const auto st=access.read_slot(root,mapping.address,value,budget);
            if(st!=Status::Ok)return st;
            if constexpr(kind==Kind::None)return Status::Unsupported;
            else{
                V decoded{};
                const auto checked=ScalarValueTransfer::unpack(value,decoded);
                if(checked!=Status::Ok)return checked;
                if constexpr(Traits::external){
                    const auto debit=budget.charge(1,1,sizeof(V));if(debit!=Status::Ok)return debit;
                    try{field=FieldType<T,F>(decoded);}
                    catch(const std::bad_alloc&){return Status::NoMemory;}
                    catch(...){return Status::Error;}
                }else field=decoded;
                return Status::Ok;
            }
        }
    }

    // 모든 재귀 쓰기는 동일 stage에 속한다. 하위 구조체는 직접 commit하지 않는다.
    template<class T,class... Fields>
    static Status write_fields(const T& sample,StagedWrite& candidate,std::uint64_t root,
                               const std::vector<FieldMapping>& mapping,OperationBudget& budget,
                               StaticFieldPack<Fields...>) noexcept {
        if(mapping.size()!=sizeof...(Fields))return Status::Error;
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);if(st!=Status::Ok)return st;
        std::size_t index=0;
        if(!((st=write_field<T,Fields>(sample,candidate,root,mapping[index++],budget),st==Status::Ok) && ...))
            return st;
        return Status::Ok;
    }

    template<class T,class F>
    static Status write_field(const T& sample,StagedWrite& candidate,std::uint64_t root,
                              const FieldMapping& mapping,OperationBudget& budget) noexcept {
        using Traits=FieldTraits<T,F>;
        using V=typename Traits::Value;
        using Nested=StaticNestedCodec<V,F>;
        const auto& field=sample.*F::pointer;
        if constexpr(StaticFieldIsArray<F>::value){
            DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
            if constexpr(Traits::optional){
                if(!field)return candidate.clear_optional(root,mapping.address,budget);
            }
            std::uint64_t child=0;
            auto st=candidate.prepare_child(root,mapping.address,child,budget);
            if(st!=Status::Ok)return st;
            const V& items=[&]() -> const V& {
                if constexpr(Traits::external)return field.get();
                else return field;
            }();
            st=candidate.prepare_collection(child,items.size(),budget);
            if(st!=Status::Ok)return st;
            for(std::size_t i=0;i<items.size();++i){
                st=candidate.write_collection_value(child,i,ScalarValueTransfer::pack(items[i]),budget);
                if(st!=Status::Ok)return st;
            }
            return Status::Ok;
        }else if constexpr(Nested::nested){
            // 부재는 subtree 제거로 처리한다. 존재는 같은 candidate의 실제 child에만 기록한다.
            if constexpr(Traits::optional){
                if(!field)return candidate.clear_structure_child(root,mapping.address,mapping.node,budget);
            }
            std::uint64_t child=0;
            const auto st=candidate.prepare_structure_child(root,mapping.address,mapping.node,child,budget,Traits::optional);
            if(st!=Status::Ok)return st;
            if constexpr(Traits::optional || Traits::external)
                return write_fields(*field,candidate,child,mapping.children,budget,typename Nested::Fields{});
            else return write_fields(field,candidate,child,mapping.children,budget,typename Nested::Fields{});
        }else{
            if(!mapping.children.empty())return Status::Error;
            constexpr auto kind=ScalarValueTransfer::kind<V>();
            if constexpr(Traits::optional){
                if(!field)return candidate.clear_optional(root,mapping.address,budget);
            }
            const V& value=[&]() -> const V& {
                if constexpr(Traits::optional || Traits::external)return *field;
                else return field;
            }();
            // stage.write_slot은 원소 검증 성공 후에만 optional presence를 만든다.
            if constexpr(kind==Kind::None)return Status::Unsupported;
            else return candidate.write_slot(root,mapping.address,ScalarValueTransfer::pack(value),budget);
        }
    }

};

template<class T,class First,class... Rest>
Status ParticipantRegistration::register_static(std::string_view name,
        std::shared_ptr<const StaticTypeSupport<T,First,Rest...>> support,
        const OrdinaryRegistrationEvidence& proof,OperationBudget& budget,RegistrationToken& out) const noexcept {
    if(!registry_ || !support || !proof.paired_minimal())return Status::Precondition;
    ValueLayout layout;
    auto st=ValueLayout::compile(proof.native(),budget,layout);if(st!=Status::Ok)return st;
    st=StructureTypeSupportConversion::validate_registration(*support,layout,budget);
    if(st!=Status::Ok)return st;
    return registry_->register_verified(name,proof,std::move(support),budget,out);
}

} // namespace dds::xtypes::detail
