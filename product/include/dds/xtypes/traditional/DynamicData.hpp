// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
namespace dds::xtypes::traditional {
class DynamicData;
using DynamicDataRef=std::shared_ptr<DynamicData>;
class DynamicData {
public:
    static DDS_XTYPES_API ReturnCode_t create(const DynamicTypeRef&, DynamicDataRef&, native::DataBindingOptions={}) noexcept;
    virtual ~DynamicData() = default;
    virtual ReturnCode_t get_boolean_value(bool& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_boolean_value(MemberId id,bool value) noexcept = 0;
    virtual ReturnCode_t get_byte_value(std::uint8_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_byte_value(MemberId id,std::uint8_t value) noexcept = 0;
    virtual ReturnCode_t get_int8_value(std::int8_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int8_value(MemberId id,std::int8_t value) noexcept = 0;
    virtual ReturnCode_t get_uint8_value(std::uint8_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint8_value(MemberId id,std::uint8_t value) noexcept = 0;
    virtual ReturnCode_t get_int16_value(std::int16_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int16_value(MemberId id,std::int16_t value) noexcept = 0;
    virtual ReturnCode_t get_uint16_value(std::uint16_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint16_value(MemberId id,std::uint16_t value) noexcept = 0;
    virtual ReturnCode_t get_int32_value(std::int32_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int32_value(MemberId id,std::int32_t value) noexcept = 0;
    virtual ReturnCode_t get_uint32_value(std::uint32_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint32_value(MemberId id,std::uint32_t value) noexcept = 0;
    virtual ReturnCode_t get_int64_value(std::int64_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int64_value(MemberId id,std::int64_t value) noexcept = 0;
    virtual ReturnCode_t get_uint64_value(std::uint64_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint64_value(MemberId id,std::uint64_t value) noexcept = 0;
    virtual ReturnCode_t get_float32_value(float& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float32_value(MemberId id,float value) noexcept = 0;
    virtual ReturnCode_t get_float64_value(double& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float64_value(MemberId id,double value) noexcept = 0;
    virtual ReturnCode_t get_float128_value(long double& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float128_value(MemberId id,long double value) noexcept = 0;
    virtual ReturnCode_t get_float128_value(native::Binary128& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float128_value(MemberId id,native::Binary128 value) noexcept = 0;
    virtual ReturnCode_t get_char8_value(char& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_char8_value(MemberId id,char value) noexcept = 0;
    virtual ReturnCode_t get_char16_value(char16_t& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_char16_value(MemberId id,char16_t value) noexcept = 0;
    virtual ReturnCode_t get_boolean_values(std::vector<bool>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_boolean_values(MemberId id,const std::vector<bool>& value) noexcept = 0;
    virtual ReturnCode_t get_byte_values(std::vector<std::uint8_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_byte_values(MemberId id,const std::vector<std::uint8_t>& value) noexcept = 0;
    virtual ReturnCode_t get_int8_values(std::vector<std::int8_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int8_values(MemberId id,const std::vector<std::int8_t>& value) noexcept = 0;
    virtual ReturnCode_t get_uint8_values(std::vector<std::uint8_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint8_values(MemberId id,const std::vector<std::uint8_t>& value) noexcept = 0;
    virtual ReturnCode_t get_int16_values(std::vector<std::int16_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int16_values(MemberId id,const std::vector<std::int16_t>& value) noexcept = 0;
    virtual ReturnCode_t get_uint16_values(std::vector<std::uint16_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint16_values(MemberId id,const std::vector<std::uint16_t>& value) noexcept = 0;
    virtual ReturnCode_t get_int32_values(std::vector<std::int32_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int32_values(MemberId id,const std::vector<std::int32_t>& value) noexcept = 0;
    virtual ReturnCode_t get_uint32_values(std::vector<std::uint32_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint32_values(MemberId id,const std::vector<std::uint32_t>& value) noexcept = 0;
    virtual ReturnCode_t get_int64_values(std::vector<std::int64_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_int64_values(MemberId id,const std::vector<std::int64_t>& value) noexcept = 0;
    virtual ReturnCode_t get_uint64_values(std::vector<std::uint64_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_uint64_values(MemberId id,const std::vector<std::uint64_t>& value) noexcept = 0;
    virtual ReturnCode_t get_float32_values(std::vector<float>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float32_values(MemberId id,const std::vector<float>& value) noexcept = 0;
    virtual ReturnCode_t get_float64_values(std::vector<double>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float64_values(MemberId id,const std::vector<double>& value) noexcept = 0;
    virtual ReturnCode_t get_float128_values(std::vector<native::Binary128>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float128_values(MemberId id,const std::vector<native::Binary128>& value) noexcept = 0;
    virtual ReturnCode_t get_float128_values(std::vector<long double>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_float128_values(MemberId id,const std::vector<long double>& value) noexcept = 0;
    virtual ReturnCode_t get_char8_values(std::vector<char>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_char8_values(MemberId id,const std::vector<char>& value) noexcept = 0;
    virtual ReturnCode_t get_char16_values(std::vector<char16_t>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_char16_values(MemberId id,const std::vector<char16_t>& value) noexcept = 0;
    virtual ReturnCode_t get_string_values(std::vector<std::string>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_string_values(MemberId id,const std::vector<std::string>& value) noexcept = 0;
    virtual ReturnCode_t get_wstring_values(std::vector<std::u16string>& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_wstring_values(MemberId id,const std::vector<std::u16string>& value) noexcept = 0;
    virtual ReturnCode_t get_string_value(std::string& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_string_value(MemberId id,const std::string& value) noexcept = 0;
    virtual ReturnCode_t get_wstring_value(std::u16string& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_wstring_value(MemberId id,const std::u16string& value) noexcept = 0;
    virtual ReturnCode_t get_descriptor(MemberDescriptor& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_descriptor(MemberId id,const MemberDescriptor& value) noexcept = 0;
    virtual ReturnCode_t set_descriptor(MemberId id,const MemberDescriptor* value) noexcept = 0;
    virtual ReturnCode_t insert_map_value(const native::MapKey& key,const native::ValueInput& value) noexcept = 0;
    virtual DynamicTypeRef get_type() const = 0;
    virtual bool equals(const DynamicDataRef& other) const = 0;
    virtual ReturnCode_t clear_all_values() noexcept = 0;
    virtual ReturnCode_t clear_nonkey_values() noexcept = 0;
    virtual ReturnCode_t clear_value(MemberId id) noexcept = 0;
    virtual MemberId get_member_id_by_name(const ObjectName& name) const = 0;
    virtual MemberId get_member_id_at_index(std::uint32_t index) const = 0;
    virtual std::uint32_t get_item_count() const = 0;
    virtual ReturnCode_t get_complex_value(DynamicDataRef& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t set_complex_value(MemberId id,const DynamicDataRef& source) noexcept = 0;
    virtual DynamicDataRef loan_value(MemberId id) = 0;
    virtual DynamicDataRef loan_readonly_value(MemberId id) = 0;
    virtual ReturnCode_t return_loaned_value(const DynamicDataRef& child) noexcept = 0;
    virtual DynamicDataRef clone() const = 0;
    virtual ReturnCode_t erase_optional(MemberId id) noexcept = 0;
    virtual ReturnCode_t resize(std::size_t count) noexcept = 0;
private:
    DynamicData() = default;
    DynamicData(const DynamicData&) = delete;
    DynamicData& operator=(const DynamicData&) = delete;
    friend class DynamicDataImpl;
    template<class> friend class preview_detail::TypeQueries;
};
class DynamicDataFactory {
    DynamicDataFactory() = default;
public:
    static DDS_XTYPES_API const DynamicDataFactory* get_instance() noexcept;
    static DDS_XTYPES_API ReturnCode_t delete_instance() noexcept;
    static DDS_XTYPES_API ReturnCode_t create_data_into(const DynamicTypeRef& type,DynamicDataRef& out,
                                         native::DataBindingOptions options={}) noexcept;
    static DDS_XTYPES_API ReturnCode_t clone_data(const DynamicDataRef& source,DynamicDataRef& out) noexcept;
    static DDS_XTYPES_API DynamicDataRef create_data(const DynamicTypeRef& type,native::DataBindingOptions options={}) noexcept;
    static DDS_XTYPES_API ReturnCode_t delete_data(DynamicDataRef& data) noexcept;
};
}
