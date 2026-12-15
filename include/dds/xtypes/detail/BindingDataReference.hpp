#pragma once
#include "NativeData.hpp"
#include "BindingMapping.hpp"

namespace dds::xtypes::detail {

// COMMON 오류를 기존 PSM 후보 오류 체계에 연결한다. 실제 nil/예외 선택은
// 각 매핑의 함수가 담당하며 실패를 정상적인 false로 숨기지 않는다.
inline binding_candidate::Status data_binding_status(Status s) noexcept {
    using B=binding_candidate::Status;
    switch(s) {
    case Status::Ok:return B::Ok;
    case Status::InvalidArgument:case Status::Malformed:return B::BadParameter;
    case Status::NotFound:return B::NoData;
    case Status::Precondition:return B::Precondition;
    case Status::Unsupported:case Status::InsufficientInformation:return B::Unsupported;
    case Status::BudgetExceeded:case Status::LimitExceeded:case Status::NoMemory:return B::OutOfResources;
    default:return B::Error;
    }
}
struct DataBindingOptions {
    Limits work{2000000,2000000,64,64u*1024u*1024u};
    DataAccessLimits storage{100000,100000,64,64u*1024u*1024u};
};

// 정확한 C++ 값 형식만 허용. 장기 표준 promotion/long double 매핑은 별도.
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
XTYPES_DATA_TRAIT(char,Char8)
XTYPES_DATA_TRAIT(char16_t,Char16)
XTYPES_DATA_TRAIT(std::string,String8)
XTYPES_DATA_TRAIT(std::u16string,String16)
#undef XTYPES_DATA_TRAIT

// 고정 primitive와 String8/16의 owning vector를 지원. Byte/UInt8은 명시 Kind로 구별한다.
// long double 표준 ABI는 별도 gate로 보존한다.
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
    explicit operator bool() const noexcept {return !std::holds_alternative<std::monostate>(owner_);}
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
                         BindingDataReference& out) noexcept {
        ValueLayout layout;auto status=ValueLayout::compile(type,budget,layout);
        if(status!=Status::Ok) return status;
        NativeData root;status=NativeData::create(layout,{},limits,budget,root);
        return status==Status::Ok?make_root(std::move(root),budget,out):status;
    }
    Status view_type(TypeRef& out) const noexcept {
        if(const auto* root=std::get_if<Root>(&owner_)) {
            if(!NativeData::available((*root)->state_)) return Status::Precondition;
            out=(*root)->state_->payload->layout.model_type();return Status::Ok;
        }
        if(const auto* loan=std::get_if<Lease>(&owner_)) return (*loan)->view_type(out);
        return Status::Precondition;
    }
    // 선언 위치의 실제 이름을 사용한다. 조회 시 optional 생성은 하지 않는다.
    Status member_by_name(std::string_view name,MemberId& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind!=Kind::Structure) return Status::Unsupported;
        const auto& payload=*view.payload;
        const auto* record=NativeData::record_at(payload,view.id);
        const auto& slots=NativeData::record_slots(payload,*record);
        const auto& layout=*payload.layout.state_;
        const auto& sites=layout.member_sites[record->node];
        for(std::size_t i=0;i<slots.size();++i) {
            const auto& site=sites[i];
            const auto& member=std::get<StructSpec>(layout.model.arena()->at(site.owner)).members[site.index];
            status=budget.charge(1,1,(std::min)(name.size(),member.name.size()));
            if(status!=Status::Ok) return status;
            if(std::string_view(member.name)==name){out=slots[i].member;return Status::Ok;}
        }
        return Status::NotFound;
    }
    // 현재 값 유무와 별개로 선언 metadata의 원본 MemberView를 돌려준다.
    // 상속 멤버는 실제 declaring node 및 local index를 유지한다.
    Status describe(MemberId id,std::optional<MemberView>& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind!=Kind::Structure) return Status::Unsupported;
        const auto& payload=*view.payload;
        const auto* record=NativeData::record_at(payload,view.id);
        if(!record) return Status::Error;
        std::size_t slot=0;status=NativeData::find_slot(payload,*record,id,slot,budget);
        if(status!=Status::Ok) return status;
        try {
            const auto& layout=*payload.layout.state_;
            const auto& site=layout.member_sites[record->node][slot];
            const auto& declared=NativeData::record_slots(payload,*record)[slot];
            MemberView next(layout.model.related(site.owner),AnnotationSiteKind::StructMember,
                            site.index,declared.declaration_index);
            out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    Status member_by_index(std::uint64_t index,MemberId& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind==Kind::Structure) {
            const auto* record=NativeData::record_at(*view.payload,view.id);
            const auto& slots=NativeData::record_slots(*view.payload,*record);
            for(std::size_t i=0;i<slots.size();++i){
                status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
                if(!record->aggregate.fields[i].value) continue;
                if(!index){out=slots[i].member;return Status::Ok;}
                --index;
            }
            return Status::NotFound;
        }
        if(view.kind==Kind::Sequence || view.kind==Kind::Array) {
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            const auto count=NativeData::collection_size(*view.payload,view.id);
            if(!count || index>=*count) return Status::NotFound;
            if(index>=self_id) return Status::LimitExceeded;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(is_primitive(view.kind)||view.kind==Kind::Enum){
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            if(index) return Status::NotFound;
            out=self_id;return Status::Ok;
        }
        return Status::Unsupported;
    }
    Status item_count(std::size_t& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(is_primitive(view.kind)||view.kind==Kind::Enum){
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            out=1;return Status::Ok;
        }
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->item_count({},out,budget);
        return std::get<Lease>(owner_)->item_count({},out,budget);
    }
    Status read(MemberId id,ValueInput& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        status=validate_scalar_id(view,id,budget);
        if(status!=Status::Ok) return status;
        if(!scalar_member_view(view.kind)) {
            if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read({},out,budget);
            return std::get<Lease>(owner_)->read({},out,budget);
        }
        if(budget.remaining().depth<1) return Status::BudgetExceeded;
        if(view.kind!=Kind::Structure)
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
        status=validate_scalar_id(view,id,budget);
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
        if(view.kind==Kind::Structure) {
            auto* record=NativeData::record_at(payload,view.id);
            if(!record) return Status::Error;
            std::size_t slot=0;
            status=NativeData::find_slot(payload,*record,id,slot,budget);
            if(status==Status::Ok) status=NativeData::write_field(payload,*record,slot,value,budget);
        } else status=NativeData::write_collection_element(payload,view.id,id,value,budget);
        if(status==Status::Ok) ++state->revision;
        return status;
    }
    /**
     * @brief 선언 멤버 또는 현재 컬렉션 자체의 owning 원소 목록을 반환한다.
     * @param id 구조체의 선언 MemberId 또는 컬렉션 자체의 preview self_id
     * @param kind 정확한 원소 Kind
     * @param budget 누적 작업량
     * @param out 성공 시에만 교체되는 목록
     * @note 기존 root/loan 권한을 유지하며 표준 PSM sequence ABI를 정의하지 않는다.
     */
    Status read_values(MemberId id,Kind kind,OperationBudget& budget,
                       std::vector<ValueInput>& out) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read_collection_as(path,kind,budget,out);
        return std::get<Lease>(owner_)->read_collection_as(path,kind,budget,out);
    }
    // 전체 원소를 먼저 검증하는 NativeData/LoanLease 경로로 전달한다.
    // 범위/Kind/권한 오류 시 기존 값 유지; PSM 계층에서는 추가 복제하지 않는다.
    Status write_values(MemberId id,const std::vector<ValueInput>& input,OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->replace_collection(path,input,budget);
        return std::get<Lease>(owner_)->replace_collection(path,input,budget);
    }
    /**
     * @brief 고정 primitive 컬렉션을 실제 typed vector에서 소유 출력으로 읽는다.
     * @param id 선언 MemberId 또는 컬렉션 자체의 preview self_id
     * @param out 성공 시에만 교체되는 기본 allocator vector
     * @param budget 호출 누적 작업량
     * @return 권한/타입/범위/할당 오류 시 기존 출력 보존.
     */
    template<class T,Kind K=DataValueTraits<T>::kind>
    Status read_typed_values(MemberId id,std::vector<T>& out,OperationBudget& budget) const noexcept {
        static_assert(binding_collection_kind<T,K>(),"exact scalar collection element required");
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        View view{};const auto inspected=inspect(view);
        if(inspected!=Status::Ok) return inspected;
        std::uint64_t instance=0;
        if constexpr(std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) {
            std::uint32_t declared=0;
            const auto found=NativeData::locate_instance(*view.payload,path,instance,declared,budget,path.path.size(),view.id);
            if(found!=Status::Ok) return found;
            return NativeData::read_text_values(*view.payload,instance,K,out,budget);
        } else {
            const auto found=NativeData::locate_block(*view.payload,path,instance,budget,path.path.size(),view.id);
            if(found!=Status::Ok) return found;
            return NativeData::read_typed_block(*NativeData::block_at(*view.payload,instance),K,budget,out);
        }
    }
    /**
     * @brief exact-kind 원소 전체를 같은 owner 장부의 후보로 교체한다.
     * @note root와 ReadWrite active loan만 허용. 입력은 호출 동안만 읽는다.
     *       검증/할당 실패 및 빈 입력의 Kind 불일치에도 원본/revision 유지.
     */
    template<class T,Kind K=DataValueTraits<T>::kind>
    Status write_typed_values(MemberId id,const std::vector<T>& input,OperationBudget& budget) noexcept {
        static_assert(binding_collection_kind<T,K>(),"exact scalar collection element required");
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        std::uint64_t base=1;
        auto* state=writable_state(&base);
        if(!state) return Status::Precondition;
        if(state->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t instance=0;
        Status changed;
        if constexpr(std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) {
            std::uint32_t declared=0;
            const auto found=NativeData::locate_instance(*state->payload,path,instance,declared,budget,path.path.size(),base);
            if(found!=Status::Ok) return found;
            changed=NativeData::replace_text_values(*state->payload,instance,K,input,budget);
        } else {
            const auto found=NativeData::locate_block(*state->payload,path,instance,budget,path.path.size(),base);
            if(found!=Status::Ok) return found;
            changed=NativeData::replace_typed_block<T,K>(*NativeData::block_at(*state->payload,instance),input,budget);
        }
        if(changed==Status::Ok) ++state->revision;
        return changed;
    }
    // native holder 원소 개수 조회. CDR 크기 또는 바이트 수와 구별한다.
    Status measure_bulk(MemberId id,BulkRequest request,std::size_t& needed,OperationBudget& budget) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->measure_bulk(path,request,needed,budget);
        return std::get<Lease>(owner_)->measure_bulk(path,request,needed,budget);
    }
    // 호출자 소유 native byte 범위 복사. 실제 CDR 직렬화나 endian 변환이 아니다.
    Status read_collection_block(MemberId id,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read_collection_block(path,request,output,result,budget);
        return std::get<Lease>(owner_)->read_collection_block(path,request,output,result,budget);
    }
    // 기존 원소 범위를 정확한 native holder bytes로 교체한다. 크기 변경은 하지 않는다.
    Status write_collection_block(MemberId id,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->write_collection_block(path,request,input,budget);
        return std::get<Lease>(owner_)->write_collection_block(path,request,input,budget);
    }
    // wrapper 할당을 권한 획득보다 먼저 끝낸다.
    Status loan(MemberId id,LoanMode mode,BindingDataReference& out,OperationBudget& budget) noexcept {
        ValueSelector path;auto status=selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(path.path.empty() || out) return Status::Precondition;
        status=budget.charge(1,1,sizeof(LoanLease));
        if(status!=Status::Ok) return status;
        try {
            auto next=std::make_shared<LoanLease>();
            if(auto* root=std::get_if<Root>(&owner_)) status=(*root)->loan(path,mode,*next,budget);
            else status=std::get<Lease>(owner_)->loan(path,mode,*next,budget);
            if(status==Status::Ok) out.owner_=std::move(next);
            return status;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    Status return_loan(BindingDataReference& child) noexcept {
        auto* lease=std::get_if<Lease>(&child.owner_);
        if(!lease) return Status::Precondition;
        Status status=Status::Precondition;
        if(auto* root=std::get_if<Root>(&owner_)) status=(*root)->return_loan(**lease);
        else if(auto* parent=std::get_if<Lease>(&owner_)) status=(*parent)->return_loan(**lease);
        if(status==Status::Ok) child.owner_=std::monostate{};
        return status;
    }
    // 대여권을 발급하지 않고 선택한 복합 값을 독립된 owner로 복제한다.
    Status read_complex_copy(MemberId id,OperationBudget& budget,BindingDataReference& out) const noexcept {
        ValueSelector path;const auto selected=selector(id,path,budget);
        if(selected!=Status::Ok) return selected;
        NativeData candidate;
        const auto* root=std::get_if<Root>(&owner_);
        const auto status=root?(*root)->read_complex_copy(path,budget,candidate):
            std::get<Lease>(owner_)->read_complex_copy(path,budget,candidate);
        return status==Status::Ok?make_root(std::move(candidate),budget,out):status;
    }
    Status write_complex_copy(MemberId id,const BindingDataReference& source,OperationBudget& budget) noexcept {
        const auto* owning_source=std::get_if<Root>(&source.owner_);
        const auto* leased_source=std::get_if<Lease>(&source.owner_);
        if((!owning_source || !*owning_source) && (!leased_source || !*leased_source))return Status::Precondition;
        ValueSelector path;
        const auto selected=selector(id,path,budget);
        if(selected!=Status::Ok)return selected;
        NativeData detached;
        const NativeData* input=owning_source?owning_source->get():nullptr;
        if(!input){
            // 활성 loan은 먼저 독립 사본을 만든다. 입력 lease 또는 권한을 대상에 이전하지 않는다.
            const auto copied=(*leased_source)->clone(budget,detached);
            if(copied!=Status::Ok)return copied;
            input=&detached;
        }
        // 대상의 기존 allocator/loan 및 동일 schema 규칙으로 완성 후보를 발행한다.
        if(auto* root=std::get_if<Root>(&owner_))return (*root)->write_complex_copy(path,*input,budget);
        return std::get<Lease>(owner_)->write_complex_copy(path,*input,budget);
    }
    Status clone(OperationBudget& budget,BindingDataReference& out) const noexcept {
        NativeData copy;
        Status status=Status::Unsupported;
        if(const auto* root=std::get_if<Root>(&owner_))status=(*root)->clone(budget,copy);
        else if(const auto* lease=std::get_if<Lease>(&owner_)){
            // 활성 복합 loan을 같은 권한으로 읽고 새 독립 root에만 발행한다.
            // 읽기 전용 loan 자체는 계속 읽기 전용이며 만료 loan에서 복사하지 않는다.
            status=(*lease)->clone(budget,copy);
        }
        return status==Status::Ok?make_root(std::move(copy),budget,out):status;
    }
    // 표준 required clear/append 정책과 구분한 명시적 preview extension.
    Status erase_optional(MemberId id,OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->erase(path,budget);
        return std::get<Lease>(owner_)->erase(path,budget);
    }
    Status resize(std::size_t count,OperationBudget& budget) noexcept {
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->resize({},count,budget);
        if(auto* loan=std::get_if<Lease>(&owner_)) return (*loan)->resize({},count,budget);
        return Status::Precondition;
    }
private:
    friend class DynamicTypeSupport;
    friend class DynamicExecutionTypeSupport;
    using Root=std::shared_ptr<NativeData>;
    using Lease=std::shared_ptr<LoanLease>;
    struct View {const NativeData::PayloadState* payload=nullptr;std::uint64_t id=0;Kind kind=Kind::None;};
    Status inspect(View& out) const noexcept {
        if(const auto* root=std::get_if<Root>(&owner_)) {
            const auto& state=(*root)->state_;
            if(!NativeData::available(state)) return Status::Precondition;
            out={state->payload.get(),1,state->payload->kind};return Status::Ok;
        }
        if(const auto* loan=std::get_if<Lease>(&owner_)) {
            const auto* active=(*loan)->active();
            if(!active) return Status::Precondition;
            const auto& payload=*(*loan)->control_->payload;
            const auto* record=NativeData::record_at(payload,active->instance);
            if(!record) return Status::Error;
            out={&payload,active->instance,payload.layout.state_->nodes[record->node].kind};
            return Status::Ok;
        }
        return Status::Precondition;
    }
    // 단일 scalar API의 기존 ID admission을 owning selector 없이 수행한다.
    static bool scalar_member_view(Kind kind) noexcept {
        return kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence;
    }
    static Status validate_scalar_id(const View& view,MemberId id,OperationBudget& budget) noexcept {
        if(!scalar_member_view(view.kind))
            return id==self_id?budget.charge(1,0,0):Status::InvalidArgument;
        if(id==self_id) return Status::InvalidArgument;
        const auto status=budget.charge(1,1,0);
        if(status!=Status::Ok) return status;
        if(view.kind!=Kind::Structure) {
            const auto count=NativeData::collection_size(*view.payload,view.id);
            if(!count || id>=*count) return Status::NotFound;
        }
        return Status::Ok;
    }
    NativeData::StorageState* writable_state(std::uint64_t* base=nullptr) noexcept {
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
        if(status!=Status::Ok) return status;
        if(view.kind==Kind::Array || view.kind==Kind::Sequence)
            return id==self_id?budget.charge(1,0,0):Status::InvalidArgument;
        if(view.kind!=Kind::Structure) return Status::Unsupported;
        return selector(id,out,budget);
    }
    Status selector(MemberId id,ValueSelector& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);if(status!=Status::Ok) return status;
        if(view.kind==Kind::Structure || view.kind==Kind::Array || view.kind==Kind::Sequence) {
            if(id==self_id) return Status::InvalidArgument;
            status=budget.charge(1,1,sizeof(SelectorStep));
            if(status!=Status::Ok) return status;
            try {
                if(view.kind==Kind::Structure) out.path.emplace_back(MemberSelector{id});
                else {
                    const auto count=NativeData::collection_size(*view.payload,view.id);
                    if(!count || id>=*count) return Status::NotFound;
                    out.path.emplace_back(IndexSelector{id});
                }
                return Status::Ok;
            } catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        }
        if(id!=self_id) return Status::InvalidArgument;
        return budget.charge(1,0,0);
    }
    std::variant<std::monostate,Root,Lease> owner_;
};


template<class T,Kind K=DataValueTraits<T>::kind>
Status binding_read(const BindingDataReference& ref,MemberId id,T& out,OperationBudget& budget) noexcept {
    ValueInput value{};const auto status=ref.read(id,value,budget);
    if(status!=Status::Ok) return status;
    if(value.kind!=K) return Status::InvalidArgument;
    try {
        if constexpr(std::is_same_v<T,char> || std::is_same_v<T,char16_t>)
            out=static_cast<T>(std::get<std::uint64_t>(value.scalar));
        else if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T>) out=std::get<T>(value.scalar);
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
        ValueInput value{K,false};
        if constexpr(std::is_same_v<T,char>) value.scalar=std::uint64_t{static_cast<unsigned char>(input)};
        else if constexpr(std::is_same_v<T,char16_t>) value.scalar=std::uint64_t{input};
        else if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T>) value.scalar=input;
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
        return ref.write(id,value,budget);
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}
} // namespace dds::xtypes::detail
