// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
#include <dds/xtypes/detail/BindingDataReference.hpp>

namespace dds::xtypes::traditional {
class DynamicData;
using DynamicDataRef=std::shared_ptr<DynamicData>;
namespace preview_detail {
struct DataCodecAccess;

// allocate_shared releases this storage only after the final weak reference.
// Keep raw, unconstructed slots on the freeing thread, never a live facade.
template<class T> struct LoanAllocator {
    using value_type=T;
    LoanAllocator() noexcept=default;
    template<class U> LoanAllocator(const LoanAllocator<U>&) noexcept {}
    template<class U> bool operator==(const LoanAllocator<U>&) const noexcept{return true;}
    template<class U> bool operator!=(const LoanAllocator<U>&) const noexcept{return false;}

    T* allocate(std::size_t n){
        if(n==1 && !closed){
            auto& pool=local();
            if(pool.count)return pool.slots[--pool.count];
        }
        return std::allocator<T>{}.allocate(n);
    }
    void deallocate(T* p,std::size_t n) noexcept {
        if(n==1 && !closed){
            auto& pool=local();
            if(pool.count<4){pool.slots[pool.count++]=p;return;}
        }
        std::allocator<T>{}.deallocate(p,n);
    }
private:
    // A different thread or a later TLS destructor can drop the last weak_ptr.
    inline static thread_local bool closed=false;
    struct Cache {
        T* slots[4]{};
        std::size_t count=0;
        ~Cache(){
            closed=true;
            while(count)std::allocator<T>{}.deallocate(slots[--count],1);
        }
    };
    static Cache& local() noexcept {static thread_local Cache pool;return pool;}
};
}

/**
 * @brief Annex C 명칭의 독립 Traditional 데이터 preview.
 * @note 기존 shared_ptr preview의 ABI만 사용. 최종 DDS _ptr/_var 및 allocator
 *       매핑은 별도 바인딩 단계에서 확정한다.
 */
class DynamicData final {
public:
    DynamicData(const DynamicData&)=delete;
    DynamicData& operator=(const DynamicData&)=delete;
    // 명시적인 type 인자 및 소유 출력은 preview 생성 경계이다.
    static ReturnCode_t create(const DynamicTypeRef& type,DynamicDataRef& out,
                               native::DataBindingOptions options={}) noexcept {
        if(!type) return RETCODE_BAD_PARAMETER;
        try {
            native::OperationBudget budget(options.work);
            // 네이티브 후보가 성공한 뒤에만 PSM 래퍼를 만들고 출력에 발행한다.
            native::BindingDataReference candidate;
            const auto status=native::BindingDataReference::create(
                preview_detail::Access::get(type)->model_type(),options.storage,budget,candidate);
            if(status!=native::Status::Ok) return code(status);
            auto next=make_result(options,budget,std::move(candidate));
            out=std::move(next);
            return RETCODE_OK;
        } catch(const preview_detail::StatusError& e) {return e.code;}
          catch(const std::bad_alloc&) {return RETCODE_OUT_OF_RESOURCES;}
          catch(...) {return RETCODE_ERROR;}
    }
    // 정확한 kind의 getter/setter, 실패 시 기존 값/출력 보존.
#define XTYPES_TR_VALUE(N,T,K) \
    ReturnCode_t get_##N##_value(T& out,MemberId id) const noexcept { \
        native::OperationBudget budget(options_.work);return code(native::binding_read<T,native::Kind::K>(ref_,id,out,budget));} \
    ReturnCode_t set_##N##_value(MemberId id,T value) noexcept { \
        native::OperationBudget budget(options_.work);return code(native::binding_write<T,native::Kind::K>(ref_,id,value,budget));}
    XTYPES_TR_VALUE(boolean,bool,Boolean)
    XTYPES_TR_VALUE(byte,std::uint8_t,Byte)
    XTYPES_TR_VALUE(int8,std::int8_t,Int8)
    XTYPES_TR_VALUE(uint8,std::uint8_t,UInt8)
    XTYPES_TR_VALUE(int16,std::int16_t,Int16)
    XTYPES_TR_VALUE(uint16,std::uint16_t,UInt16)
    XTYPES_TR_VALUE(int32,std::int32_t,Int32)
    XTYPES_TR_VALUE(uint32,std::uint32_t,UInt32)
    XTYPES_TR_VALUE(int64,std::int64_t,Int64)
    XTYPES_TR_VALUE(uint64,std::uint64_t,UInt64)
    XTYPES_TR_VALUE(float32,float,Float32)
    XTYPES_TR_VALUE(float64,double,Float64)
    // NaN payload와 host에서 정확히 표현할 수 없는 값은 Binary128으로 접근한다.
    XTYPES_TR_VALUE(float128,long double,Float128)
    XTYPES_TR_VALUE(float128,native::Binary128,Float128)
    XTYPES_TR_VALUE(char8,char,Char8)
    XTYPES_TR_VALUE(char16,char16_t,Char16)
#undef XTYPES_TR_VALUE
    // Annex C 복수형 함수명을 유지하는 owning vector preview.
    // 최종 DDS XxxSeq ABI 및 promotion은 S05/S08 검증 후 별도 확정한다.
    // @param out 성공 시 교체되는 출력 vector; @param id 선언 멤버 또는 MEMBER_ID_INVALID(self).
    // @return 형식/권한/범위/예산 오류는 기존 ReturnCode로 변환하고 원본 및 출력을 보존한다.
#define XTYPES_TR_VALUES(N,T,K) \
    ReturnCode_t get_##N##_values(std::vector<T>& out,MemberId id) const noexcept { \
        native::OperationBudget budget(options_.work);return code(ref_.read_typed_values<T,native::Kind::K>(id,out,budget));} \
    ReturnCode_t set_##N##_values(MemberId id,const std::vector<T>& value) noexcept { \
        native::OperationBudget budget(options_.work);return code(ref_.write_typed_values<T,native::Kind::K>(id,value,budget));}
    XTYPES_TR_VALUES(boolean,bool,Boolean)
    XTYPES_TR_VALUES(byte,std::uint8_t,Byte)
    XTYPES_TR_VALUES(int8,std::int8_t,Int8)
    XTYPES_TR_VALUES(uint8,std::uint8_t,UInt8)
    XTYPES_TR_VALUES(int16,std::int16_t,Int16)
    XTYPES_TR_VALUES(uint16,std::uint16_t,UInt16)
    XTYPES_TR_VALUES(int32,std::int32_t,Int32)
    XTYPES_TR_VALUES(uint32,std::uint32_t,UInt32)
    XTYPES_TR_VALUES(int64,std::int64_t,Int64)
    XTYPES_TR_VALUES(uint64,std::uint64_t,UInt64)
    XTYPES_TR_VALUES(float32,float,Float32)
    XTYPES_TR_VALUES(float64,double,Float64)
    XTYPES_TR_VALUES(float128,native::Binary128,Float128)
    XTYPES_TR_VALUES(float128,long double,Float128)
    XTYPES_TR_VALUES(char8,char,Char8)
    XTYPES_TR_VALUES(char16,char16_t,Char16)
    XTYPES_TR_VALUES(string,std::string,String8)
    XTYPES_TR_VALUES(wstring,std::u16string,String16)
#undef XTYPES_TR_VALUES
    // 소유 문자열 preview: 표준 char*& / wchar_t allocator 계약과 구분.
    ReturnCode_t get_string_value(std::string& out,MemberId id) const noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_read(ref_,id,out,budget));
    }
    ReturnCode_t set_string_value(MemberId id,const std::string& value) noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_write(ref_,id,value,budget));
    }
    ReturnCode_t get_wstring_value(std::u16string& out,MemberId id) const noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_read(ref_,id,out,budget));
    }
    ReturnCode_t set_wstring_value(MemberId id,const std::u16string& value) noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_write(ref_,id,value,budget));
    }
    // 선언과 표본 원소 모두 동일한 frozen type snapshot을 유지한다.
    ReturnCode_t get_descriptor(MemberDescriptor& out,MemberId id) const noexcept {
        native::OperationBudget budget(options_.work);std::optional<native::MemberView> view;
        const auto status=ref_.describe(id,view,budget);
        if(status==native::Status::Unsupported){
            native::BindingDataReference::ElementDescriptor element{};
            auto st=ref_.describe_element(id,element,budget);
            if(st!=native::Status::Ok)return code(st);
            st=budget.charge(1,1,sizeof(DynamicType)+sizeof(bc::DynamicType));
            if(st!=native::Status::Ok)return code(st);
            return preview_detail::boundary([&]{
                MemberDescriptor next;
                next.id=id;next.index=element.index;
                next.type=preview_detail::Access::wrap_model(element.type);
                next.try_construct_kind=preview_detail::action(element.flags.try_construct);
                next.is_shared=element.flags.external;
                out=std::move(next);return bc::Status::Ok;
            });
        }
        if(status!=native::Status::Ok) return code(status);
        return preview_detail::boundary([&]{
            if(!view->get_id()){
                // Separate discriminator selectors are local to a sample. Keep
                // the declaration ID unset even if branch ID zero is in use.
                const auto descriptor=view->get_descriptor();
                const auto& disc=std::get<native::DiscriminatorDescriptor>(descriptor.definition);
                MemberDescriptor next;
                next.name=view->get_name();
                next.type=preview_detail::Access::wrap_model(view->get_type());
                next.is_key=disc.effective_key;
                next.try_construct_kind=preview_detail::action(disc.try_construct);
                out=std::move(next);return bc::Status::Ok;
            }
            return preview_detail::project_member_descriptor(bc::DynamicTypeMember(*view),out);
        });
    }
    // Annex C, 7.5.2.11.2. A sample uses its frozen declaration or element
    // descriptor. Never change the shared type, manufacture an absent value,
    // or accept an override that would disagree with the codec.
    ReturnCode_t set_descriptor(MemberId id,const MemberDescriptor& value) noexcept {
        if(!ref_.writable())return RETCODE_PRECONDITION_NOT_MET;
        MemberDescriptor current;
        const auto rc=get_descriptor(current,id);
        if(rc!=RETCODE_OK)return rc;
        // A local discriminator selector need not be the declaration ID.
        if(!value.type || value.id!=current.id)return RETCODE_BAD_PARAMETER;
        bool equal=false;
        const auto compared=current.compare(&value,equal);
        if(compared!=RETCODE_OK)return compared;
        return equal?RETCODE_OK:RETCODE_PRECONDITION_NOT_MET;
    }
    ReturnCode_t set_descriptor(MemberId id,const MemberDescriptor* value) noexcept {
        return value?set_descriptor(id,*value):RETCODE_BAD_PARAMETER;
    }
    // 명시 preview: map의 새 key를 조회 API와 분리한다.
    ReturnCode_t insert_map_value(const native::MapKey& key,const native::ValueInput& value) noexcept {
        native::OperationBudget budget(options_.work);return code(ref_.insert_map(key,value,budget));
    }
    DynamicTypeRef get_type() const {
        native::OperationBudget budget(options_.work);
        native::TypeRef type;require(ref_.view_type(type));
        require(budget.charge(1,1,sizeof(DynamicType)+sizeof(bc::DynamicType)));
        try {return preview_detail::Access::wrap_model(std::move(type));}
        catch(const std::bad_alloc&){throw preview_detail::StatusError(RETCODE_OUT_OF_RESOURCES);}
    }
    bool equals(const DynamicDataRef& other) const {
        if(!other)return false;
        native::OperationBudget budget(options_.work);bool equal=false;
        require(ref_.equals(other->ref_,equal,budget));return equal;
    }
    ReturnCode_t clear_all_values() noexcept {
        native::OperationBudget budget(options_.work);
        return code(ref_.clear(native::ClearMode::All,native::BindingDataReference::self_id,budget));
    }
    ReturnCode_t clear_nonkey_values() noexcept {
        native::OperationBudget budget(options_.work);
        return code(ref_.clear(native::ClearMode::NonKey,native::BindingDataReference::self_id,budget));
    }
    ReturnCode_t clear_value(MemberId id) noexcept {
        native::OperationBudget budget(options_.work);
        return code(ref_.clear(native::ClearMode::Value,id,budget));
    }
    MemberId get_member_id_by_name(const ObjectName& name) const {
        native::OperationBudget budget(options_.work);MemberId id{};
        require(ref_.member_by_name(name,id,budget));return id;
    }
    MemberId get_member_id_at_index(std::uint32_t index) const {
        native::OperationBudget budget(options_.work);MemberId id{};
        require(ref_.member_by_index(index,id,budget));return id;
    }
    std::uint32_t get_item_count() const {
        native::OperationBudget budget(options_.work);std::size_t count=0;
        require(ref_.item_count(count,budget));return preview_detail::count(count);
    }
    // Annex C 복합 조회의 owning shared_ptr preview. 반환값은 loan이 아닌 독립 사본이다.
    ReturnCode_t get_complex_value(DynamicDataRef& out,MemberId id) const noexcept {
        try {
            native::OperationBudget budget(options_.work);
            native::BindingDataReference candidate;
            const auto status=ref_.read_complex_copy(id,budget,candidate);
            if(status!=native::Status::Ok) return code(status);
            auto next=make_result(options_,budget,std::move(candidate));
            out=std::move(next);
            return RETCODE_OK;
        } catch(const preview_detail::StatusError& e) {return e.code;}
          catch(const std::bad_alloc&) {return RETCODE_OUT_OF_RESOURCES;}
          catch(...) {return RETCODE_ERROR;}
    }
    // 복합 입력의 owner 또는 loan 권한을 이전하지 않고 대상에 확인된 사본만 발행한다.
    ReturnCode_t set_complex_value(MemberId id,const DynamicDataRef& source) noexcept {
        if(!source)return RETCODE_BAD_PARAMETER;
        native::OperationBudget budget(options_.work);
        return code(ref_.write_complex_copy(id,source->ref_,budget));
    }
    DynamicDataRef loan_value(MemberId id) {
        native::OperationBudget budget(options_.work);
        auto next=make_loan(options_,budget);
        const auto status=ref_.loan(id,native::LoanMode::ReadWrite,next->ref_,budget);
        // 7.5.2.11.7: missing value or outstanding loan. Keep resource errors visible.
        if(status==native::Status::NotFound || status==native::Status::Precondition ||
           status==native::Status::InvalidArgument)return {};
        require(status);
        return next;
    }
    // Preview extension. Nested leases retain the parent's access restrictions.
    DynamicDataRef loan_readonly_value(MemberId id) {
        native::OperationBudget budget(options_.work);
        auto next=make_loan(options_,budget);
        require(ref_.loan(id,native::LoanMode::ReadOnly,next->ref_,budget));return next;
    }
    ReturnCode_t return_loaned_value(const DynamicDataRef& child) noexcept {
        return child?code(ref_.return_loan(child->ref_)):RETCODE_BAD_PARAMETER;
    }
    DynamicDataRef clone() const {
        native::OperationBudget budget(options_.work);auto next=make_result(options_,budget);
        require(ref_.clone(budget,next->ref_));return next;
    }
    // 명시 preview 확장: 표준 clear 및 append 예약과 구분.
    ReturnCode_t erase_optional(MemberId id) noexcept {
        native::OperationBudget budget(options_.work);return code(ref_.erase_optional(id,budget));
    }
    ReturnCode_t resize(std::size_t count) noexcept {
        native::OperationBudget budget(options_.work);return code(ref_.resize(count,budget));
    }
private:
    friend class DynamicDataFactory;
    friend struct preview_detail::DataCodecAccess;
    explicit DynamicData(native::DataBindingOptions options,native::BindingDataReference candidate={})
        :options_(options),ref_(std::move(candidate)) {}
    static DynamicDataRef make_loan(native::DataBindingOptions,native::OperationBudget&);
    // 직접 반환 프리뷰는 wrapper 할당 실패도 Native와 같은 ReturnCode 계열의 예외로 전달한다.
    static DynamicDataRef make_result(native::DataBindingOptions options,native::OperationBudget& budget,
                                      native::BindingDataReference candidate={}) {
        // Logical PSM object extent only; shared_ptr control block and allocator
        // overhead are not claimed as measured peak.
        require(budget.charge(1,1,sizeof(DynamicData)));
        try {return DynamicDataRef(new DynamicData(options,std::move(candidate)));}
        catch(const std::bad_alloc&) {throw preview_detail::StatusError(RETCODE_OUT_OF_RESOURCES);}
    }
    static ReturnCode_t code(native::Status s) noexcept {
        return bc::traditional::return_code(native::data_binding_status(s));
    }
    static void require(native::Status s){if(s!=native::Status::Ok) throw preview_detail::StatusError(code(s));}
    native::DataBindingOptions options_;
    native::BindingDataReference ref_;
};

inline DynamicDataRef DynamicData::make_loan(native::DataBindingOptions options,native::OperationBudget& budget){
    struct Wrapper {
        explicit Wrapper(native::DataBindingOptions opts):data(opts){}
        DynamicData data;
    };
    require(budget.charge(1,1,sizeof(DynamicData)));
    try{
        auto owner=std::allocate_shared<Wrapper>(preview_detail::LoanAllocator<Wrapper>{},options);
        return DynamicDataRef(owner,&owner->data);
    }catch(const std::bad_alloc&){throw preview_detail::StatusError(RETCODE_OUT_OF_RESOURCES);}
}

// The preview factory has no registry. Releasing a shared handle never
// invalidates other owners, and a loan must be returned to its parent.
class DynamicDataFactory final {
    DynamicDataFactory()=default;
public:
    static const DynamicDataFactory* get_instance() noexcept {
        static const DynamicDataFactory factory;
        return &factory;
    }
    static ReturnCode_t delete_instance() noexcept {return RETCODE_OK;}
    // Checked preview operations preserve the caller's handle on failure.
    static ReturnCode_t create_data_into(const DynamicTypeRef& type,DynamicDataRef& out,
                                         native::DataBindingOptions options={}) noexcept {
        return DynamicData::create(type,out,options);
    }
    static ReturnCode_t clone_data(const DynamicDataRef& source,DynamicDataRef& out) noexcept {
        if(!source)return RETCODE_BAD_PARAMETER;
        try {
            auto next=source->clone();
            out.swap(next);
            return RETCODE_OK;
        } catch(const preview_detail::StatusError& e){return e.code;}
          catch(const std::bad_alloc&){return RETCODE_OUT_OF_RESOURCES;}
          catch(...){return RETCODE_ERROR;}
    }
    static DynamicDataRef create_data(const DynamicTypeRef& type,native::DataBindingOptions options={}) noexcept {
        DynamicDataRef out;
        (void)create_data_into(type,out,options);
        return out;
    }
    static ReturnCode_t delete_data(DynamicDataRef& data) noexcept {
        if(!data)return RETCODE_BAD_PARAMETER;
        if(!data->ref_.releasable_root())return RETCODE_PRECONDITION_NOT_MET;
        data.reset();
        return RETCODE_OK;
    }
};
} // namespace dds::xtypes::traditional
