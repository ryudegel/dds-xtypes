// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "ModernInternal.hpp"
namespace dds::core::runtime::preview_detail {
// Use the same exact-match path as Traditional. Fall back before any debit
// for conversions, sparse IDs, dynamic collections and missing fields.
struct DataCodecAccess {
    template<class T> static T read(const DynamicData& data,std::uint32_t id){
        if constexpr(std::is_arithmetic_v<T> && !std::is_same_v<T,long double>){
            using namespace dds::xtypes::detail;
            OperationBudget budget(data.options_.work);
            T out{};
            Status result{};
            if(data.ref_.read_exact_field<DataValueTraits<T>::kind>(id,out,budget,result)){
                DynamicData::require(result,binding_candidate::BindingOperation::MemberLookup);
                return out;
            }
        }
        return data.value<T>(id);
    }
};
}
namespace dds::core::xtypes {
using preview_detail::Access;
using Delegate=runtime::DynamicData;
static_assert(std::is_nothrow_move_constructible_v<Delegate> && std::is_nothrow_move_assignable_v<Delegate>);
DynamicData::DynamicData(){::new(delegate_) Delegate();}
DynamicData::~DynamicData(){Access::get(*this).~Delegate();}
DynamicData::DynamicData(const DynamicData& other){::new(delegate_) Delegate(Access::get(other));}
DynamicData::DynamicData(DynamicData&& other) noexcept{::new(delegate_) Delegate(std::move(Access::get(other)));}
DynamicData& DynamicData::operator=(const DynamicData& other){
    if(this!=&other)Access::get(*this)=Access::get(other);
    return *this;
}
DynamicData& DynamicData::operator=(DynamicData&& other) noexcept{
    if(this!=&other)Access::get(*this)=std::move(Access::get(other));
    return *this;
}
DynamicData::DynamicData(const DynamicType& type,Options options){::new(delegate_) Delegate(Access::get(type),options);}
bool DynamicData::is_nil() const noexcept{return Access::get(*this).is_nil();}
DynamicType DynamicData::type() const{return Access::wrap(Access::get(*this).type());}
void DynamicData::insert_map_value(const dds::xtypes::detail::MapKey& k,const dds::xtypes::detail::ValueInput& v) const{
    Access::get(*this).insert_map_value(k,v);
}
bool DynamicData::equals(const DynamicData& other) const{return Access::get(*this).equals(Access::get(other));}
void DynamicData::clear_all_values() const{Access::get(*this).clear_all_values();}
void DynamicData::clear_nonkey_values() const{Access::get(*this).clear_nonkey_values();}
void DynamicData::clear_value(std::uint32_t i) const{Access::get(*this).clear_value(i);}
std::uint32_t DynamicData::member_id_at_index(std::uint32_t i) const{return Access::get(*this).member_id_at_index(i);}
std::uint32_t DynamicData::member_id(const std::string& n) const{return Access::get(*this).member_id(n);}
MemberType DynamicData::member_type(std::uint32_t i) const{return Access::wrap(Access::get(*this).member_type(i));}
MemberType DynamicData::member_type(const std::string& n) const{return Access::wrap(Access::get(*this).member_type(n));}
DynamicData DynamicData::clone() const{return Access::wrap(Access::get(*this).clone());}
DynamicData DynamicData::loan_value(const std::string& n) const{return Access::wrap(Access::get(*this).loan_value(n));}
DynamicData DynamicData::loan_readonly_value(const std::string& n) const{return Access::wrap(Access::get(*this).loan_readonly_value(n));}
DynamicData DynamicData::loan_value(std::uint32_t i) const{return Access::wrap(Access::get(*this).loan_value(i));}
DynamicData DynamicData::loan_readonly_value(std::uint32_t i) const{return Access::wrap(Access::get(*this).loan_readonly_value(i));}
void DynamicData::return_loaned_value(DynamicData& child) const{Access::get(*this).return_loaned_value(Access::get(child));}
void DynamicData::resize(std::size_t n) const{Access::get(*this).resize(n);}
std::size_t DynamicData::item_count() const{return Access::get(*this).item_count();}
template<class T> T DynamicData::value(std::uint32_t id) const{
    if constexpr(std::is_same_v<T,DynamicData>)return Access::wrap(Access::get(*this).value<Delegate>(id));
    else return runtime::preview_detail::DataCodecAccess::read<T>(Access::get(*this),id);
}
template<class T> void DynamicData::value(std::uint32_t id,const T& v) const{
    if constexpr(std::is_same_v<T,DynamicData>)Access::get(*this).value(id,Access::get(v));
    else Access::get(*this).value(id,v);
}
template<class T> T DynamicData::value(const std::string& name) const{
    if constexpr(std::is_same_v<T,DynamicData>)return Access::wrap(Access::get(*this).value<Delegate>(name));
    else return Access::get(*this).value<T>(name);
}
template<class T> T DynamicData::value(const std::string& name,const T& v) const{
    if constexpr(std::is_same_v<T,DynamicData>)return Access::wrap(Access::get(*this).value(name,Access::get(v)));
    else return Access::get(*this).value(name,v);
}
#define XT_VALUE(T) \
    template DDS_XTYPES_API T DynamicData::value<T>(std::uint32_t) const; \
    template DDS_XTYPES_API void DynamicData::value<T>(std::uint32_t,const T&) const; \
    template DDS_XTYPES_API T DynamicData::value<T>(const std::string&) const; \
    template DDS_XTYPES_API T DynamicData::value<T>(const std::string&,const T&) const;
#define XT_BOTH(T) XT_VALUE(T) XT_VALUE(std::vector<T>)
XT_BOTH(bool) XT_BOTH(char) XT_BOTH(char16_t)
XT_BOTH(std::int8_t) XT_BOTH(std::uint8_t) XT_BOTH(std::int16_t) XT_BOTH(std::uint16_t)
XT_BOTH(std::int32_t) XT_BOTH(std::uint32_t) XT_BOTH(std::int64_t) XT_BOTH(std::uint64_t)
XT_BOTH(float) XT_BOTH(double) XT_BOTH(long double) XT_BOTH(dds::xtypes::detail::Binary128)
XT_BOTH(std::string) XT_BOTH(std::u16string)
XT_VALUE(DynamicData)
#undef XT_BOTH
#undef XT_VALUE
}
