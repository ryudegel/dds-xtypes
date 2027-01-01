// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NativeData.hpp"
#include "BindingStatus.hpp"
#include "TypeView.hpp"

namespace dds::xtypes::detail {

// Compatibility entry point: mapping authority is shared with type operations.
inline binding_candidate::Status data_binding_status(Status s) noexcept {
    return binding_candidate::common_status(s);
}
struct DataBindingOptions {
    Limits work{2000000,2000000,64,64u*1024u*1024u};
    DataAccessLimits storage{100000,100000,64,64u*1024u*1024u};
};

// C++ 접근자 형식. scalar promotion은 선언 Kind를 확인한 뒤 공통 경로에서 수행한다.
template<class T> struct DataValueTraits;
#define XTYPES_DATA_TRAIT(T,K) template<> struct DataValueTraits<T>{static constexpr Kind kind=Kind::K;};
XTYPES_DATA_TRAIT(bool,Boolean)
XTYPES_DATA_TRAIT(std::int8_t,Int8)
XTYPES_DATA_TRAIT(std::uint8_t,UInt8)
XTYPES_DATA_TRAIT(std::int16_t,Int16)
XTYPES_DATA_TRAIT(std::uint16_t,UInt16)
XTYPES_DATA_TRAIT(std::int32_t,Int32)
XTYPES_DATA_TRAIT(std::uint32_t,UInt32)
XTYPES_DATA_TRAIT(std::int64_t,Int64)
XTYPES_DATA_TRAIT(std::uint64_t,UInt64)
XTYPES_DATA_TRAIT(float,Float32)
XTYPES_DATA_TRAIT(double,Float64)
XTYPES_DATA_TRAIT(Binary128,Float128)
XTYPES_DATA_TRAIT(long double,Float128)
XTYPES_DATA_TRAIT(char,Char8)
XTYPES_DATA_TRAIT(char16_t,Char16)
XTYPES_DATA_TRAIT(std::string,String8)
XTYPES_DATA_TRAIT(std::u16string,String16)
#undef XTYPES_DATA_TRAIT

// 고정 primitive와 String8/16의 owning vector를 지원. Byte/UInt8은 명시 Kind로 구별한다.
// The native and wire representation remains Binary128. Never copy host padding.
Status exact_float128(long double value,Binary128& out,OperationBudget& budget) noexcept;
Status exact_float128(const Binary128& value,long double& out,OperationBudget& budget) noexcept;
template<class To,class From>
Status exact_float128_values(const std::vector<From>& in,std::vector<To>& out,OperationBudget& budget) noexcept {
    if(in.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(To))return Status::BudgetExceeded;
    auto st=budget.charge(1,in.size(),in.size()*sizeof(To));if(st!=Status::Ok)return st;
    try{
        std::vector<To> next;
        next.reserve(in.size());
        for(const auto& element:in){
            To value{};
            st=exact_float128(element,value,budget);if(st!=Status::Ok)return st;
            next.push_back(value);
        }
        out.swap(next);return Status::Ok;
    }catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}
template<class T> struct BindingVectorTraits {static constexpr bool enabled=false;};
template<class T> struct BindingVectorTraits<std::vector<T>> {
    static constexpr bool enabled=true;
    using element=T;
};
template<class T,Kind K>
constexpr bool binding_collection_kind() noexcept {
    return DataValueTraits<T>::kind==K || (std::is_same_v<T,std::uint8_t> && K==Kind::Byte);
}

/**
 * @brief 두 독립 PSM의 공통 표본/대여 참조.
 * @note 복사는 표본을 복제하지 않고 같은 NativeData 또는 LoanLease를 소유한다.
 *       선언 MemberId와 기존 collection index만 지원한다. self sentinel 및
 *       name/index 매핑은 기존 preview 정책이며 최종 표준 ABI가 아니다.
 */
class BindingDataReference final {
    struct WriteAccess {
        NativeData::StorageState* state=nullptr;
        NativeData::InstanceRecord* record=nullptr;
    };
    struct View {const NativeData::PayloadState* payload=nullptr;std::uint64_t id=0;Kind kind=Kind::None;};
public:
    BindingDataReference()=default;
    BindingDataReference(const BindingDataReference&)=default;
    BindingDataReference& operator=(const BindingDataReference&)=default;
    // 이동한 원본은 null shared_ptr alternative가 아니라 명시 nil이다.
    BindingDataReference(BindingDataReference&& other) noexcept:owner_(std::move(other.owner_)) {other.owner_=std::monostate{};}
    BindingDataReference& operator=(BindingDataReference&& other) noexcept {
        if(this!=&other){owner_=std::move(other.owner_);other.owner_=std::monostate{};}return *this;
    }
    static constexpr MemberId self_id=0xffffffffu;
    // Local selector only. Never serialized or returned as a declaration ID.
    static constexpr MemberId separate_discriminator_id=self_id-1;
    static_assert(separate_discriminator_id>max_wire_member_id);
    static constexpr MemberId discriminator_id(const UnionSpec& spec) noexcept {
        return spec.id_policy==UnionIdPolicy::ReserveZero?0:separate_discriminator_id;
    }
    explicit operator bool() const noexcept {return !std::holds_alternative<std::monostate>(owner_);}
    // Apply the same root/active ReadWrite lease gate to metadata setters.
    bool writable() const noexcept {return writable_state()!=nullptr;}
    bool releasable_root() const noexcept {
        const auto* root=std::get_if<Root>(&owner_);
        return root && *root && NativeData::available((*root)->state_);
    }
    static Status make_root(NativeData&& root,OperationBudget& budget,BindingDataReference& out) noexcept {
        if(!root) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,sizeof(NativeData));
        if(debit!=Status::Ok) return debit;
        try {
            auto next=std::make_shared<NativeData>();
            *next=std::move(root);
            out.owner_=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    static Status create(const TypeRef& type,DataAccessLimits limits,OperationBudget& budget,
                         BindingDataReference& out) noexcept;
    Status view_type(TypeRef& out) const noexcept {
        if(const auto* root=std::get_if<Root>(&owner_)) {
            if(!NativeData::available((*root)->state_)) return Status::Precondition;
            out=(*root)->state_->payload->layout.model_type();return Status::Ok;
        }
        if(const auto* loan=std::get_if<Lease>(&owner_)) return (*loan)->view_type(out);
        return Status::Precondition;
    }
    // 선언 위치의 실제 이름을 사용한다. 조회 시 optional 생성은 하지 않는다.
    Status member_by_name(std::string_view name,MemberId& out,OperationBudget& budget) const noexcept;
    // 현재 값 유무와 별개로 선언 metadata의 원본 MemberView를 돌려준다.
    // 상속 멤버는 실제 declaring node 및 local index를 유지한다.
    struct ElementDescriptor {
        TypeRef type;
        MemberId index;
        CollectionFlags flags;
    };
    Status describe_element(MemberId id,ElementDescriptor& out,OperationBudget& budget) const noexcept;
    Status describe(MemberId id,std::optional<MemberView>& out,OperationBudget& budget) const noexcept;
    Status member_by_index(std::uint64_t index,MemberId& out,OperationBudget& budget) const noexcept;
    Status item_count(std::size_t& out,OperationBudget& budget) const noexcept;
    static Status convert_access_value(const TypeSpec& declared,ValueInput& value,Kind requested,
                                       bool writing,OperationBudget& budget) noexcept;
    Status select_union(MemberId id,const ValueInput& value,OperationBudget& budget) noexcept {
        View view{};
        auto st=inspect(view);if(st!=Status::Ok)return st;
        if(view.kind!=Kind::Union)return Status::InvalidArgument;
        const auto* record=NativeData::record_at(*view.payload,view.id);
        if(!record || !record->choice)return Status::Precondition;
        const auto& spec=std::get<UnionSpec>(NativeData::node_spec(*view.payload,record->node));
        if(id!=discriminator_id(spec))return Status::InvalidArgument;
        return write(id,value,budget);
    }
    Status promote_scalar(MemberId id,ValueInput& value,Kind requested,bool writing,OperationBudget& budget) const noexcept;
    // Match only a present scalar in a structure. No mutation, pointer cache or
    // debit on a miss. The caller then takes the full promotion/collection path.
    template<Kind K,class T>
    bool read_exact_field(MemberId id,T& out,OperationBudget& budget,Status& result) const noexcept {
        View view{};
        WriteAccess access{};
        result=inspect(view,&access);
        if(result!=Status::Ok)return true;
        if(view.kind!=Kind::Structure || !access.record || id==self_id)return false;
        const auto& record=*access.record;
        const auto& nodes=view.payload->layout.state_->nodes;
        const auto& slots=nodes[record.node].slots;
        if(slots.empty())return false;
        const std::size_t index=id-slots.front().member;
        if(index>=slots.size() || slots[index].member!=id || index>=record.aggregate.fields.size())return false;
        const auto& field=record.aggregate.fields[index];
        if(!field.value || nodes[field.resolved_node].kind!=K)return false;
        const auto* scalar=std::get_if<FixedScalarValue>(&*field.value);
        if(!scalar)return false;
        using Integer=std::conditional_t<std::is_signed_v<T> && !std::is_same_v<T,char>,std::int64_t,std::uint64_t>;
        using Stored=std::conditional_t<std::is_integral_v<T> && !std::is_same_v<T,bool>,Integer,T>;
        const auto* value=std::get_if<Stored>(scalar);
        const auto width=FixedScalarStorage::primitive_width(K);
        if(!width || !value)return false;
        result=validate_scalar_id(view,id,budget);
        if(result==Status::Ok && budget.remaining().depth<1)result=Status::BudgetExceeded;
        if(result==Status::Ok)result=budget.charge(binary_lookup_steps(slots.size()),1,0);
        if(result==Status::Ok)result=budget.charge(1,1,width);
        if(result==Status::Ok)out=static_cast<T>(*value);
        return true;
    }
    Status read(MemberId id,ValueInput& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if((view.kind==Kind::String8 || view.kind==Kind::String16) && id!=self_id){
            status=budget.charge(1,1,0);if(status!=Status::Ok)return status;
            if(view.kind==Kind::String8){
                const auto& text=std::get<NativeData::Text8>(view.payload->value);
                if(id>=text.size())return Status::NotFound;
                out={Kind::Char8,std::uint64_t{static_cast<unsigned char>(text[id])}};
            }else{
                const auto& text=std::get<NativeData::Text16>(view.payload->value);
                if(id>=text.size())return Status::NotFound;
                out={Kind::Char16,std::uint64_t{text[id]}};
            }
            return Status::Ok;
        }
        if(view.kind==Kind::Bitmask && id!=self_id){
            bool value=false;
            status=NativeData::mask_flag(*view.payload,view.id,{},id,value,budget);
            if(status==Status::Ok)out={Kind::Boolean,value};
            return status;
        }
        // Bitset ID는 로컬 preview의 절대 논리 위치다. 원격 wire ID와 무관하다.
        if(view.kind==Kind::Bitset)
            return NativeData::read_bitfield_at(*view.payload,view.id,id,out,budget);
        status=validate_scalar_id(view,id,budget);
        if(status!=Status::Ok) return status;
        if(!scalar_member_view(view.kind)) {
            if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read({},out,budget);
            return std::get<Lease>(owner_)->read({},out,budget);
        }
        if(budget.remaining().depth<1) return Status::BudgetExceeded;
        if(view.kind==Kind::Map){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record || !record->map)return Status::Error;
            return NativeData::read_field_value(*view.payload,record->aggregate.fields[2*static_cast<std::size_t>(id)+1],out,budget);
        }
        if(view.kind==Kind::Union && (id==0 || id==separate_discriminator_id)){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            const auto& spec=std::get<UnionSpec>(NativeData::node_spec(*view.payload,record->node));
            if(id==discriminator_id(spec))
                return NativeData::read_discriminator(*view.payload,view.id,out,budget);
        }
        if(view.kind!=Kind::Structure && view.kind!=Kind::Union)
            return NativeData::read_collection_element(*view.payload,view.id,id,out,budget);
        const auto* record=NativeData::record_at(*view.payload,view.id);
        if(!record) return Status::Error;
        std::size_t slot=0;
        status=NativeData::find_slot(*view.payload,*record,id,slot,budget);
        return status==Status::Ok?NativeData::read_field(*view.payload,*record,slot,out,budget):status;
    }
    Status write(MemberId id,const ValueInput& value,OperationBudget& budget) noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        return write_inspected(view,id,value,budget);
    }
    // Keep a scalar in its exact C++ domain until lookup succeeds. Conversion
    // and non-structure access still use the owning ValueInput path.
    template<Kind K,class T>
    Status write_scalar(MemberId id,T input,OperationBudget& budget) noexcept {
        static_assert(binding_collection_kind<T,K>() &&
                      ((std::is_integral_v<T> && K!=Kind::Char16) ||
                       std::is_same_v<T,float> || std::is_same_v<T,double>));
        if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T>)
            return write_input<K>(id,input,budget);
        else if constexpr(std::is_same_v<T,char>)
            return write_input<K>(id,std::uint64_t{static_cast<unsigned char>(input)},budget);
        else if constexpr(std::is_signed_v<T>)
            return write_input<K>(id,static_cast<std::int64_t>(input),budget);
        else return write_input<K>(id,static_cast<std::uint64_t>(input),budget);
    }

    Status write_typed(MemberId id,ValueInput& value,OperationBudget& budget) noexcept {
        return write_input<Kind::None>(id,value,budget);
    }
private:
    static Status admit_write(MemberId id,NativeData::StorageState* state,OperationBudget& budget) noexcept {
        if(id==self_id)return Status::InvalidArgument;
        const auto status=budget.charge(1,1,0);
        if(status!=Status::Ok)return status;
        if(!state)return Status::Precondition;
        if(state->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
        return budget.remaining().depth?Status::Ok:Status::BudgetExceeded;
    }

    static Status resolve_member(const View& view,const NativeData::InstanceRecord& record,
                                 MemberId id,std::size_t& slot,OperationBudget& budget) noexcept {
        const auto& slots=view.payload->layout.state_->nodes[record.node].slots;
        // IDs need not be ordinals. Use the prediction only on an exact
        // match and preserve the immutable reverse index's logical cost.
        const auto first=slots.empty()?0:slots.front().member;
        if(id>=first && id-first<slots.size() && slots[id-first].member==id){
            slot=id-first;
            return budget.charge(binary_lookup_steps(slots.size()),1,0);
        }
        return NativeData::find_slot(*view.payload,record,id,slot,budget);
    }

    // Only the stack frame of this call owns the resolved slot.
    template<Kind K,class Input>
    Status write_input(MemberId id,Input&& input,OperationBudget& budget) noexcept {
        View view{};
        WriteAccess access;
        auto status=inspect(view,&access);
        if(status!=Status::Ok)return status;
        std::size_t slot=0;
        if(view.kind==Kind::Structure){
            if(!access.record)return Status::Error;
            auto& record=*access.record;
            const auto& nodes=view.payload->layout.state_->nodes;
            status=resolve_member(view,record,id,slot,budget);
            if(status!=Status::Ok)return status;
            if constexpr(K!=Kind::None){
                auto& field=record.aggregate.fields[slot];
                auto* current=field.value?std::get_if<FixedScalarValue>(&*field.value):nullptr;
                const auto width=FixedScalarStorage::primitive_width(K);
                if(current && nodes[field.resolved_node].kind==K && width){
                    status=admit_write(id,access.state,budget);
                    if(status==Status::Ok)status=budget.charge(1,1,width);
                    if(status!=Status::Ok)return status;
                    *current=input;
                    ++access.state->revision;
                    return Status::Ok;
                }
                ValueInput value{K,input};
                return write_resolved(view,access,id,slot,value,budget);
            }else return write_resolved(view,access,id,slot,input,budget);
        }
        if constexpr(K!=Kind::None){
            ValueInput value{K,input};
            return write_other(view,id,value,budget);
        }else return write_other(view,id,input,budget);
    }
    static Status write_resolved(const View& view,WriteAccess access,MemberId id,
                                 std::size_t slot,ValueInput& value,OperationBudget& budget) noexcept {
        auto& record=*access.record;
        auto& field=record.aggregate.fields[slot];
        auto* current=field.value?std::get_if<FixedScalarValue>(&*field.value):nullptr;
        const auto& nodes=view.payload->layout.state_->nodes;
        auto status=Status::Ok;
        const bool direct=current && nodes[field.resolved_node].kind==value.kind &&
            value.kind!=Kind::Char16 && FixedScalarStorage::primitive_width(value.kind);
        const TypeSpec* spec=nullptr;
        const PrimitiveSpec* primitive=nullptr;
        if(!direct){
            spec=&NativeData::field_spec(*view.payload,field);
            primitive=std::get_if<PrimitiveSpec>(spec);
            if(!primitive || primitive->kind!=value.kind){
                status=convert_access_value(*spec,value,value.kind,true,budget);
                if(status!=Status::Ok)return status;
            }
        }
        auto* state=access.state;
        status=admit_write(id,state,budget);
        if(status!=Status::Ok)return status;
        if(direct)
            status=FixedScalarStorage::prepare_primitive(value.kind,value.scalar,budget,*current);
        else status=primitive?
            NativeData::write_fixed_field(*state->payload,field,*spec,value.kind,value.scalar,budget):
            NativeData::write_field(*state->payload,record,slot,value,budget);
        if(status==Status::Ok)++state->revision;
        return status;
    }
    Status write_other(const View& view,MemberId id,ValueInput& value,OperationBudget& budget) noexcept {
        std::size_t slot=0;
        auto status=promote_inspected(view,id,value,value.kind,true,budget,slot);
        if(status!=Status::Ok)return status;
        return write_inspected(view,id,value,budget);
    }
    static Status promote_inspected(const View&,MemberId,ValueInput&,Kind,bool,
                                    OperationBudget&,std::size_t&) noexcept;
    Status write_inspected(const View& view,MemberId id,const ValueInput& value,
                           OperationBudget& budget) noexcept {
        auto status=Status::Ok;
        if((view.kind==Kind::String8 || view.kind==Kind::String16) && id!=self_id)
            return edit_text_unit(id,&value,budget);
        if((view.kind==Kind::Bitmask && id!=self_id) || view.kind==Kind::Bitset){
            auto* state=writable_state();if(!state)return Status::Precondition;
            if(state->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
            if(view.kind==Kind::Bitmask){
                const auto* flag=std::get_if<bool>(&value.scalar);
                if(value.kind!=Kind::Boolean || !flag)return Status::InvalidArgument;
                status=NativeData::set_mask_flag(*state->payload,view.id,{},id,*flag,budget);
            }else status=NativeData::write_bitfield_at(*state->payload,view.id,id,value,budget);
            if(status==Status::Ok)++state->revision;
            return status;
        }
        if(view.kind==Kind::Sequence && id!=self_id && NativeData::collection_size(*view.payload,view.id)==id){
            auto* state=writable_state();if(!state)return Status::Precondition;
            if(state->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
            if(!budget.remaining().depth)return Status::BudgetExceeded;
            status=budget.charge(1,1,0);if(status!=Status::Ok)return status;
            status=NativeData::append_scalar(*state->payload,view.id,value,budget);
            if(status==Status::Ok)++state->revision;
            return status;
        }
        const auto requested=id;
        status=validate_scalar_id(view,id,budget);
        if(status==Status::NotFound && view.kind==Kind::Map)
            return insert_reserved_key(view,requested,value,budget);
        if(status!=Status::Ok) return status;
        if(!scalar_member_view(view.kind)) {
            if(auto* root=std::get_if<Root>(&owner_)) return (*root)->write({},value,budget);
            return std::get<Lease>(owner_)->write({},value,budget);
        }
        // 기존 typed values 경로와 동일한 writable root/active loan 권한.
        auto* state=writable_state();
        if(!state) return Status::Precondition;
        if(state->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(budget.remaining().depth<1) return Status::BudgetExceeded;
        auto& payload=*state->payload;
        if(view.kind==Kind::Map){
            auto* record=NativeData::record_at(payload,view.id);
            if(!record || !record->map)return Status::Error;
            status=NativeData::write_field_value(payload,record->aggregate.fields[2*static_cast<std::size_t>(id)+1],
                record->aggregate.fields.get_allocator(),value.kind,value.scalar,budget);
        }else if(view.kind==Kind::Structure || view.kind==Kind::Union) {
            auto* record=NativeData::record_at(payload,view.id);
            if(!record) return Status::Error;
            if(view.kind==Kind::Union &&
               id==discriminator_id(std::get<UnionSpec>(NativeData::node_spec(payload,record->node))))
                return NativeData::select_union_instance(*state,view.id,value,budget);
            std::size_t slot=0;
            status=NativeData::find_slot(payload,*record,id,slot,budget);
            if(status==Status::Ok && record->choice && record->choice->active!=slot)
                return activate_branch(*state,view.id,*record,slot,id,value,budget);
            if(status==Status::Ok) status=NativeData::write_field(payload,*record,slot,value,budget);
        } else status=NativeData::write_collection_element(payload,view.id,id,value,budget);
        if(status==Status::Ok) ++state->revision;
        return status;
    }
public:
    /**
     * @brief 선언 멤버 또는 현재 컬렉션 자체의 owning 원소 목록을 반환한다.
     * @param id 구조체의 선언 MemberId 또는 컬렉션 자체의 preview self_id
     * @param kind 정확한 원소 Kind
     * @param budget 누적 작업량
     * @param out 성공 시에만 교체되는 목록
     * @note 기존 root/loan 권한을 유지하며 표준 PSM sequence ABI를 정의하지 않는다.
     */
    Status read_values(MemberId id,Kind kind,OperationBudget& budget,
                       std::vector<ValueInput>& out) const noexcept;
    // 전체 원소를 먼저 검증하는 NativeData/LoanLease 경로로 전달한다.
    // 범위/Kind/권한 오류 시 기존 값 유지; PSM 계층에서는 추가 복제하지 않는다.
    Status write_values(MemberId id,const std::vector<ValueInput>& input,OperationBudget& budget) noexcept;
    /**
     * @brief 고정 primitive 컬렉션을 실제 typed vector에서 소유 출력으로 읽는다.
     * @param id 선언 MemberId 또는 컬렉션 자체의 preview self_id
     * @param out 성공 시에만 교체되는 기본 allocator vector
     * @param budget 호출 누적 작업량
     * @return 권한/타입/범위/할당 오류 시 기존 출력 보존.
     */
    template<class T,Kind K=DataValueTraits<T>::kind,bool ResolveOctet=false>
    Status read_typed_values(MemberId id,std::vector<T>& out,OperationBudget& budget) const noexcept {
        static_assert(binding_collection_kind<T,K>(),"exact scalar collection element required");
        View view{};const auto inspected=inspect(view);
        if(inspected!=Status::Ok) return inspected;
        // The synchronous read uses the same validated view for selector
        // admission and native lookup; no second lease/owner inspection.
        ValueSelector path;const auto status=collection_selector(view,id,path,budget);
        if(status!=Status::Ok) return status;
        std::uint64_t instance=0;
        if constexpr(std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) {
            std::uint32_t declared=0;
            const auto found=NativeData::locate_instance(*view.payload,path,instance,declared,budget,path.path.size(),view.id);
            if(found!=Status::Ok) return found;
            return NativeData::read_text_values(*view.payload,instance,K,out,budget);
        } else {
            const auto found=NativeData::locate_block(*view.payload,path,instance,budget,path.path.size(),view.id);
            if(found!=Status::Ok) return found;
            const auto& block=*NativeData::block_at(*view.payload,instance);
            if constexpr(std::is_same_v<T,long double>){
                std::vector<Binary128> raw;
                const auto st=NativeData::read_typed_block(block,K,budget,raw);
                return st==Status::Ok?exact_float128_values(raw,out,budget):st;
            }else if constexpr(ResolveOctet && std::is_same_v<T,std::uint8_t> && K==Kind::UInt8){
                const auto kind=block.element_kind()==Kind::Byte?Kind::Byte:K;
                return NativeData::read_typed_block(block,kind,budget,out);
            }else return NativeData::read_typed_block(block,K,budget,out);
        }
    }
    /**
     * @brief exact-kind 원소 전체를 같은 owner 장부의 후보로 교체한다.
     * @note root와 ReadWrite active loan만 허용. 입력은 호출 동안만 읽는다.
     *       검증/할당 실패 및 빈 입력의 Kind 불일치에도 원본/revision 유지.
     */
    template<class T,Kind K=DataValueTraits<T>::kind,bool ResolveOctet=false>
    Status write_typed_values(MemberId id,const std::vector<T>& input,OperationBudget& budget) noexcept {
        static_assert(binding_collection_kind<T,K>(),"exact scalar collection element required");
        View view{};
        WriteAccess access;
        auto status=inspect(view,&access);
        if(status!=Status::Ok)return status;
        const bool member=view.kind==Kind::Structure;
        if(member)status=validate_scalar_id(view,id,budget,sizeof(SelectorStep));
        else if(view.kind==Kind::Array || view.kind==Kind::Sequence)
            status=id==self_id?budget.charge(1,0,0):Status::InvalidArgument;
        else return Status::Unsupported;
        if(status!=Status::Ok)return status;
        std::uint64_t base=view.id;
        auto* state=member?access.state:writable_state(&base);
        if(!state) return Status::Precondition;
        if(state->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t instance=base;
        if(member){
            if(!budget.remaining().depth)return Status::BudgetExceeded;
            if(!access.record)return Status::Unsupported;
            std::size_t slot=0;
            status=resolve_member(view,*access.record,id,slot,budget);
            if(status!=Status::Ok)return status;
            status=NativeData::member_child(*state->payload,*access.record,slot,instance);
            if(status!=Status::Ok)return status;
        }
        Status changed;
        if constexpr(std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) {
            changed=NativeData::replace_text_values(*state->payload,instance,K,input,budget);
        } else {
            auto* target=NativeData::block_at(*state->payload,instance);
            if(!target)return Status::Unsupported;
            auto& block=*target;
            if constexpr(std::is_same_v<T,long double>){
                std::vector<Binary128> raw;
                const auto st=exact_float128_values(input,raw,budget);if(st!=Status::Ok)return st;
                changed=NativeData::replace_typed_block<Binary128,K>(block,raw,budget);
            }else if constexpr(ResolveOctet && std::is_same_v<T,std::uint8_t> && K==Kind::UInt8){
                changed=block.element_kind()==Kind::Byte?
                    NativeData::replace_typed_block<T,Kind::Byte>(block,input,budget):
                    NativeData::replace_typed_block<T,K>(block,input,budget);
            }else changed=NativeData::replace_typed_block<T,K>(block,input,budget);
        }
        if(changed==Status::Ok) ++state->revision;
        return changed;
    }
    // native holder 원소 개수 조회. CDR 크기 또는 바이트 수와 구별한다.
    Status measure_bulk(MemberId id,BulkRequest request,std::size_t& needed,OperationBudget& budget) const noexcept;
    // 호출자 소유 native byte 범위 복사. 실제 CDR 직렬화나 endian 변환이 아니다.
    Status read_collection_block(MemberId id,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept;
    // 기존 원소 범위를 정확한 native holder bytes로 교체한다. 크기 변경은 하지 않는다.
    Status write_collection_block(MemberId id,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept;
    // wrapper 할당을 권한 획득보다 먼저 끝낸다.
    Status loan(MemberId id,LoanMode mode,BindingDataReference& out,OperationBudget& budget) noexcept;
    Status return_loan(BindingDataReference& child) noexcept;
    // 대여권을 발급하지 않고 선택한 복합 값을 독립된 owner로 복제한다.
    Status read_complex_copy(MemberId id,OperationBudget& budget,BindingDataReference& out) const noexcept;
    Status write_complex_copy(MemberId id,const BindingDataReference& source,OperationBudget& budget) noexcept;
    Status clone(OperationBudget& budget,BindingDataReference& out) const noexcept;
    // 표준 required clear/append 정책과 구분한 명시적 preview extension.
    // preview map 삽입은 명시적 key로만 수행한다. 이름 조회는 변경하지 않는다.
    Status insert_map(const MapKey& key,const ValueInput& value,OperationBudget& budget) noexcept;
    Status clear(ClearMode mode,MemberId id,OperationBudget& budget) noexcept;
    Status equals(const BindingDataReference& other,bool& out,OperationBudget& budget) const noexcept;
    Status erase_optional(MemberId id,OperationBudget& budget) noexcept;
    Status resize(std::size_t count,OperationBudget& budget) noexcept;
private:
    friend class DynamicTypeSupport;
    static Status activate_branch(NativeData::StorageState& state,std::uint64_t instance,
        const NativeData::InstanceRecord& record,std::size_t slot,MemberId member,
        const ValueInput& value,OperationBudget& budget) noexcept;
    Status edit_text_unit(MemberId id,const ValueInput* value,OperationBudget& budget) noexcept;
    using Root=std::shared_ptr<NativeData>;
    using Lease=std::shared_ptr<LoanLease>;
    Status reserved_key(const View&,MemberId,MapKey&,OperationBudget&) const noexcept;
    Status create_complex_member(const View&,MemberId,const NativeData&,OperationBudget&) noexcept;
    static Status branch_discriminator(const NativeData::PayloadState&,const NativeData::InstanceRecord&,
                                       std::size_t,ValueInput&,OperationBudget&) noexcept;
    Status insert_reserved_key(const View&,MemberId,const ValueInput&,OperationBudget&) noexcept;
    std::uint64_t current_view() const noexcept {
        const auto* loan=std::get_if<Lease>(&owner_);
        return loan?(*loan)->token_.view_id:0;
    }
    Status inspect(View& out,WriteAccess* access=nullptr) const noexcept {
        if(const auto* root=std::get_if<Root>(&owner_)) {
            const auto& state=(*root)->state_;
            if(!NativeData::available(state)) return Status::Precondition;
            out={state->payload.get(),1,state->payload->kind};
            if(access && out.kind==Kind::Structure)
                *access={state.get(),NativeData::record_at(*state->payload,1)};
            return Status::Ok;
        }
        if(const auto* loan=std::get_if<Lease>(&owner_)) {
            NativeData::InstanceRecord* record=nullptr;
            const auto* active=(*loan)->active_record(record);
            if(!active) return Status::Precondition;
            auto& payload=*(*loan)->control_->payload;
            out={&payload,active->instance,payload.layout.state_->nodes[record->node].kind};
            if(access && out.kind==Kind::Structure)
                *access={active->mode==LoanMode::ReadWrite?(*loan)->control_.get():nullptr,record};
            return Status::Ok;
        }
        return Status::Precondition;
    }
    // 단일 scalar API의 기존 ID admission을 owning selector 없이 수행한다.
    static bool scalar_member_view(Kind kind) noexcept {
        return kind==Kind::Structure || kind==Kind::Union || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map;
    }
    // owning selector는 실제 SelectorStep 저장 바이트도 한 번에 차감한다.
    static Status validate_scalar_id(const View& view,MemberId& id,OperationBudget& budget,
                                     std::size_t selector_bytes=0) noexcept {
        if(!scalar_member_view(view.kind))
            return id==self_id?budget.charge(1,0,0):Status::InvalidArgument;
        if(id==self_id) return Status::InvalidArgument;
        const auto status=budget.charge(1,1,selector_bytes);
        if(status!=Status::Ok) return status;
        if(view.kind==Kind::Map){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record || !record->map)return Status::Error;
            const auto& fields=record->aggregate.fields;
            std::size_t lo=0,hi=fields.size()/2;
            const auto work=budget.charge(binary_lookup_steps(hi),0,0);
            if(work!=Status::Ok)return work;
            while(lo<hi){
                const auto mid=lo+(hi-lo)/2;
                if(fields[2*mid].map_id<id)lo=mid+1;else hi=mid;
            }
            if(lo==fields.size()/2 || fields[2*lo].map_id!=id)return Status::NotFound;
            id=static_cast<MemberId>(lo); // only the caller's local copy becomes an ordinal
            return Status::Ok;
        }
        if(view.kind!=Kind::Structure && view.kind!=Kind::Union) {
            const auto count=NativeData::collection_size(*view.payload,view.id);
            if(!count || id>=*count) return Status::NotFound;
        }
        return Status::Ok;
    }
    NativeData::StorageState* writable_state(std::uint64_t* base=nullptr) const noexcept {
        if(auto* root=std::get_if<Root>(&owner_)) {
            if(!NativeData::available((*root)->state_)) return nullptr;
            if(base) *base=1;
            return (*root)->state_.get();
        }
        if(auto* loan=std::get_if<Lease>(&owner_)) {
            const auto* active=(*loan)->writable();
            if(!active) return nullptr;
            if(base) *base=active->instance;
            return (*loan)->control_.get();
        }
        return nullptr;
    }
    // 컬렉션 단위 API는 원소 index API와 다르다. 현재 배열/시퀀스에서는 self만
    // 허용하고 구조체에서는 실제 선언 멤버를 사용한다. optional 생성은 하지 않는다.
    Status collection_selector(MemberId id,ValueSelector& out,OperationBudget& budget) const noexcept {
        View view{};const auto status=inspect(view);
        return status==Status::Ok?collection_selector(view,id,out,budget):status;
    }
    static Status collection_selector(const View& view,MemberId id,ValueSelector& out,
                                      OperationBudget& budget) noexcept {
        if(view.kind==Kind::Array || view.kind==Kind::Sequence)
            return id==self_id?budget.charge(1,0,0):Status::InvalidArgument;
        if(view.kind!=Kind::Structure) return Status::Unsupported;
        return make_selector(view,id,out,budget);
    }
    Status selector(MemberId id,ValueSelector& out,OperationBudget& budget) const noexcept {
        View view{};const auto status=inspect(view);
        return status==Status::Ok?make_selector(view,id,out,budget):status;
    }
    // 실제 경로를 소유해야 하는 loan/bulk/complex API만 allocation을 수행한다.
    // 이미 확인한 view와 단일 ID admission을 재사용한다.
    static Status make_selector(const View& view,MemberId id,ValueSelector& out,
                                OperationBudget& budget) noexcept {
        const auto status=validate_scalar_id(view,id,budget,sizeof(SelectorStep));
        if(status!=Status::Ok || !scalar_member_view(view.kind)) return status;
        try {
            if(view.kind==Kind::Map){
                // 검증된 현재 ordinal로 key를 복사한다.
                const auto* record=NativeData::record_at(*view.payload,view.id);
                if(!record || !record->map)return Status::Error;
                ValueInput key{};
                const auto st=NativeData::read_field_value(*view.payload,record->aggregate.fields[2*static_cast<std::size_t>(id)],key,budget);
                if(st!=Status::Ok)return st;
                out.path.emplace_back(MapKey{key.kind,std::move(key.scalar)});
            }else if(view.kind==Kind::Union && (id==0 || id==separate_discriminator_id)){
                const auto* record=NativeData::record_at(*view.payload,view.id);
                if(!record)return Status::Error;
                if(id==discriminator_id(std::get<UnionSpec>(NativeData::node_spec(*view.payload,record->node))))
                    out.path.emplace_back(DiscriminatorSelector{});
                else out.path.emplace_back(MemberSelector{id});
            }else if(view.kind==Kind::Structure || view.kind==Kind::Union) out.path.emplace_back(MemberSelector{id});
            else out.path.emplace_back(IndexSelector{id});
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    std::variant<std::monostate,Root,Lease> owner_;
};


template<class T,Kind K=DataValueTraits<T>::kind>
Status binding_read(const BindingDataReference& ref,MemberId id,T& out,OperationBudget& budget) noexcept {
    ValueInput value{};const auto status=ref.read(id,value,budget);
    if(status!=Status::Ok) return status;
    if(value.kind!=K){
        const auto promoted=ref.promote_scalar(id,value,K,false,budget);
        if(promoted!=Status::Ok)return promoted;
    }
    try {
        if constexpr(std::is_same_v<T,long double>)
            return exact_float128(std::get<Binary128>(value.scalar),out,budget);
        else if constexpr(std::is_same_v<T,char> || std::is_same_v<T,char16_t>)
            out=static_cast<T>(std::get<std::uint64_t>(value.scalar));
        else if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T> || std::is_same_v<T,Binary128>) out=std::get<T>(value.scalar);
        else if constexpr(std::is_integral_v<T>) {
            using V=std::conditional_t<std::is_signed_v<T>,std::int64_t,std::uint64_t>;
            out=static_cast<T>(std::get<V>(value.scalar));
        } else out.swap(std::get<T>(value.scalar));
        return Status::Ok;
    } catch(...) {return Status::Error;}
}
template<class T,Kind K=DataValueTraits<T>::kind>
Status binding_write(BindingDataReference& ref,MemberId id,const T& input,OperationBudget& budget) noexcept {
    try {
        if constexpr(binding_collection_kind<T,K>() &&
                     ((std::is_integral_v<T> && K!=Kind::Char16) ||
                      std::is_same_v<T,float> || std::is_same_v<T,double>)){
            return ref.write_scalar<K>(id,input,budget);
        }
        ValueInput value{K,false};
        if constexpr(std::is_same_v<T,long double>){
            Binary128 bits{};
            const auto st=exact_float128(input,bits,budget);if(st!=Status::Ok)return st;
            value.scalar=bits;
        }else if constexpr(std::is_same_v<T,char>) value.scalar=std::uint64_t{static_cast<unsigned char>(input)};
        else if constexpr(std::is_same_v<T,char16_t>) value.scalar=std::uint64_t{input};
        else if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T> || std::is_same_v<T,Binary128>) value.scalar=input;
        else if constexpr(std::is_integral_v<T>) {
            using V=std::conditional_t<std::is_signed_v<T>,std::int64_t,std::uint64_t>;
            value.scalar=static_cast<V>(input);
        } else {
            const auto n=input.size();
            if(n>(std::numeric_limits<std::size_t>::max)()/sizeof(typename T::value_type)) return Status::BudgetExceeded;
            const auto debit=budget.charge(1,n,n*sizeof(typename T::value_type));
            if(debit!=Status::Ok) return debit;
            value.scalar.template emplace<T>(input);
        }
        return ref.write_typed(id,value,budget);
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}
} // namespace dds::xtypes::detail
