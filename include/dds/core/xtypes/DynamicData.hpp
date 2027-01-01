// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberType.hpp"
#include <dds/xtypes/detail/BindingDataReference.hpp>

namespace dds::core::xtypes {
namespace preview_detail { struct DataCodecAccess; }
/**
 * @brief 기존 Modern owning-reference preview의 DynamicData 접근.
 * @note historical value<T>() 호출 형식을 사용하며 최종 Reference<DELEGATE>
 *       ABI/승격은 미완. 복사본은 동일 표본을 참조한다.
 */
class DynamicData final {
    using NativeDataRef=dds::xtypes::detail::BindingDataReference;
    using Options=dds::xtypes::detail::DataBindingOptions;
    using Status=dds::xtypes::detail::Status;
    using Budget=dds::xtypes::detail::OperationBudget;
    using Operation=dds::xtypes::detail::binding_candidate::BindingOperation;
public:
    DynamicData()=default;
    explicit DynamicData(const DynamicType& type,Options options={}):options_(options) {
        Budget budget(options_.work);
        if(type.is_nil()) require(Status::InvalidArgument);
        require(NativeDataRef::create(DynamicType::native(type).model_type(),options_.storage,budget,ref_));
    }
    bool is_nil() const noexcept {return !ref_;}
    DynamicType type() const {
        Budget budget(options_.work);
        dds::xtypes::detail::TypeRef type;require(ref_.view_type(type));
        // Reuse the budget-aware owning type projection used by TypeProvider.
        return DynamicType::reflect_model(std::move(type),&budget);
    }
    // 명시 preview: key와 값의 정확한 native 종류를 전달한다.
    void insert_map_value(const dds::xtypes::detail::MapKey& key,
                          const dds::xtypes::detail::ValueInput& value) const {
        Budget budget(options_.work);require(ref_.insert_map(key,value,budget));
    }
    bool equals(const DynamicData& other) const {
        Budget budget(options_.work);bool equal=false;
        require(ref_.equals(other.ref_,equal,budget));return equal;
    }
    void clear_all_values() const {
        Budget budget(options_.work);
        require(ref_.clear(dds::xtypes::detail::ClearMode::All,NativeDataRef::self_id,budget));
    }
    void clear_nonkey_values() const {
        Budget budget(options_.work);
        require(ref_.clear(dds::xtypes::detail::ClearMode::NonKey,NativeDataRef::self_id,budget));
    }
    void clear_value(std::uint32_t id) const {
        Budget budget(options_.work);
        require(ref_.clear(dds::xtypes::detail::ClearMode::Value,id,budget),Operation::MemberLookup);
    }
    std::uint32_t member_id_at_index(std::uint32_t index) const {
        Budget budget(options_.work);std::uint32_t id=0;
        require(ref_.member_by_index(index,id,budget),Operation::MemberLookup);return id;
    }
    std::uint32_t member_id(const std::string& name) const {
        Budget budget(options_.work);std::uint32_t id=0;require(ref_.member_by_name(name,id,budget),Operation::MemberLookup);return id;
    }
    // 선언 metadata를 복제한 별도 Arena가 아니라 동일 MemberView를 투영.
    MemberType member_type(std::uint32_t id) const {
        Budget budget(options_.work);return project_member(id,budget);
    }
    MemberType member_type(const std::string& name) const {
        Budget budget(options_.work);std::uint32_t id=0;
        require(ref_.member_by_name(name,id,budget),Operation::MemberLookup);
        return project_member(id,budget);
    }
    // 기존 value<T> preview의 owning vector 확장. 컬렉션 자체를 지정할 때 사용하며
    // 실제 표준 MemberId sentinel 또는 최종 Reference ABI로 주장하지 않는다.
    static constexpr std::uint32_t collection_self_id=NativeDataRef::self_id;
    template<class T> T value(std::uint32_t id) const {
        // 수치 selector의 기존 preview 분류를 유지한다. 이름 경로의
        // 발행된 멤버는 이후 value 부재를 NoData로 분리할 수 있다.
        Budget budget(options_.work);T out{};require(read_value(id,out,budget),Operation::MemberLookup);return out;
    }
    template<class T> void value(std::uint32_t id,const T& input) const {
        Budget budget(options_.work);require(write_value(id,input,budget),Operation::MemberLookup);
    }
    template<class T> T value(const std::string& name) const {
        Budget budget(options_.work);std::uint32_t id=0;T out{};
        require(ref_.member_by_name(name,id,budget),Operation::MemberLookup);require(read_value(id,out,budget));return out;
    }
    template<class T> T value(const std::string& name,const T& input) const {
        Budget budget(options_.work);std::uint32_t id=0;
        require(ref_.member_by_name(name,id,budget),Operation::MemberLookup);
        // 반환 문자열 후보를 먼저 준비한다. 발행 후 실패할 복사를 남기지 않는다.
        if constexpr(std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string> ||
                     dds::xtypes::detail::BindingVectorTraits<T>::enabled) {
            if(input.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(typename T::value_type))
                require(Status::BudgetExceeded);
            require(budget.charge(1,input.size(),input.size()*sizeof(typename T::value_type)));
        }
        T accepted=input;
        require(write_value(id,accepted,budget));return accepted;
    }
    // 다음은 명시 preview extension이며 historical method inventory에 산입하지 않는다.
    DynamicData clone() const {
        DynamicData next;next.options_=options_;Budget budget(options_.work);
        require(ref_.clone(budget,next.ref_));return next;
    }
    DynamicData loan_value(const std::string& name) const {
        return named_loan(name,dds::xtypes::detail::LoanMode::ReadWrite);
    }
    DynamicData loan_readonly_value(const std::string& name) const {
        return named_loan(name,dds::xtypes::detail::LoanMode::ReadOnly);
    }
    DynamicData loan_value(std::uint32_t id) const {
        DynamicData next;next.options_=options_;Budget budget(options_.work);
        require(ref_.loan(id,dds::xtypes::detail::LoanMode::ReadWrite,next.ref_,budget),Operation::MemberLookup);return next;
    }
    // Preview extension. Nested leases retain the parent's access restrictions.
    DynamicData loan_readonly_value(std::uint32_t id) const {
        DynamicData next;next.options_=options_;Budget budget(options_.work);
        require(ref_.loan(id,dds::xtypes::detail::LoanMode::ReadOnly,next.ref_,budget),Operation::MemberLookup);return next;
    }
    void return_loaned_value(DynamicData& child) const {require(ref_.return_loan(child.ref_));}
    void resize(std::size_t count) const {Budget budget(options_.work);require(ref_.resize(count,budget));}
    std::size_t item_count() const {Budget budget(options_.work);std::size_t n=0;require(ref_.item_count(n,budget));return n;}
private:
    friend struct preview_detail::DataCodecAccess;
    DynamicData named_loan(const std::string& name,dds::xtypes::detail::LoanMode mode) const {
        Budget budget(options_.work);
        std::uint32_t id=0;
        require(ref_.member_by_name(name,id,budget),Operation::MemberLookup);
        DynamicData next;next.options_=options_;
        require(ref_.loan(id,mode,next.ref_,budget),Operation::MemberLookup);
        return next;
    }
    MemberType project_member(std::uint32_t id,Budget& budget) const {
        std::optional<dds::xtypes::detail::MemberView> view;
        const auto st=ref_.describe(id,view,budget);
        if(st==Status::Unsupported){
            NativeDataRef::ElementDescriptor element{};
            require(ref_.describe_element(id,element,budget),Operation::MemberLookup);
            return MemberType(id,DynamicType::reflect_model(std::move(element.type),&budget));
        }
        require(st,Operation::MemberLookup);
        auto result=MemberType::reflect(*view);
        if(!view->get_id())result.sample_id_=id;
        return result;
    }
    // 양 PSM의 scalar promotion과 소유 값 복사 경로를 공유한다.
    template<class T> Status read_value(std::uint32_t id,T& out,Budget& budget) const noexcept {
        if constexpr(std::is_same_v<T,DynamicData>) {
            // 복합 값은 Traditional과 같은 독립 owner 사본 경로를 사용한다.
            const auto status=ref_.read_complex_copy(id,budget,out.ref_);
            if(status==Status::Ok) out.options_=options_;
            return status;
        } else if constexpr(dds::xtypes::detail::BindingVectorTraits<T>::enabled) {
            // Modern uses the same vector holder for IDL octet and uint8.
            if constexpr(std::is_same_v<T,std::vector<std::uint8_t>>)
                return ref_.read_typed_values<std::uint8_t,dds::xtypes::detail::Kind::UInt8,true>(id,out,budget);
            else return ref_.read_typed_values(id,out,budget);
        } else return dds::xtypes::detail::binding_read(ref_,id,out,budget);
    }
    template<class T> Status write_value(std::uint32_t id,const T& input,Budget& budget) const noexcept {
        if constexpr(std::is_same_v<T,DynamicData>) {
            // Traditional과 같은 checked 복사 경계에서 대상 owner로 발행한다.
            return ref_.write_complex_copy(id,input.ref_,budget);
        } else if constexpr(dds::xtypes::detail::BindingVectorTraits<T>::enabled) {
            // Modern uses the same vector holder for IDL octet and uint8.
            if constexpr(std::is_same_v<T,std::vector<std::uint8_t>>)
                return ref_.write_typed_values<std::uint8_t,dds::xtypes::detail::Kind::UInt8,true>(id,input,budget);
            else return ref_.write_typed_values(id,input,budget);
        } else return dds::xtypes::detail::binding_write(ref_,id,input,budget);
    }
    static void require(Status status,Operation operation=Operation::General) {
        dds::xtypes::detail::binding_candidate::modern::require(dds::xtypes::detail::data_binding_status(status),operation);
    }
    Options options_;
    mutable NativeDataRef ref_;
};
} // namespace dds::core::xtypes
