// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberType.hpp"
namespace dds::core::xtypes {
class DynamicData final {
    friend struct preview_detail::Access;
    // Inline storage for the owning reference. No second heap allocation per sample.
    alignas(std::max_align_t) mutable unsigned char delegate_[192];
    using Options=dds::xtypes::detail::DataBindingOptions;
public:
    DDS_XTYPES_API DynamicData();
    DDS_XTYPES_API ~DynamicData();
    DDS_XTYPES_API DynamicData(const DynamicData&);
    DDS_XTYPES_API DynamicData(DynamicData&&) noexcept;
    DDS_XTYPES_API DynamicData& operator=(const DynamicData&);
    DDS_XTYPES_API DynamicData& operator=(DynamicData&&) noexcept;
    DDS_XTYPES_API explicit DynamicData(const DynamicType&,Options options={});
    DDS_XTYPES_API bool is_nil() const noexcept;
    DDS_XTYPES_API DynamicType type() const;
    DDS_XTYPES_API void insert_map_value(const dds::xtypes::detail::MapKey&,const dds::xtypes::detail::ValueInput&) const;
    DDS_XTYPES_API bool equals(const DynamicData&) const;
    DDS_XTYPES_API void clear_all_values() const;
    DDS_XTYPES_API void clear_nonkey_values() const;
    DDS_XTYPES_API void clear_value(std::uint32_t) const;
    DDS_XTYPES_API std::uint32_t member_id_at_index(std::uint32_t) const;
    DDS_XTYPES_API std::uint32_t member_id(const std::string&) const;
    DDS_XTYPES_API MemberType member_type(std::uint32_t) const;
    DDS_XTYPES_API MemberType member_type(const std::string&) const;
    static constexpr std::uint32_t collection_self_id=0xffffffffu;
    template<class T> DDS_XTYPES_API T value(std::uint32_t) const;
    template<class T> DDS_XTYPES_API void value(std::uint32_t,const T&) const;
    template<class T> DDS_XTYPES_API T value(const std::string&) const;
    template<class T> DDS_XTYPES_API T value(const std::string&,const T&) const;
    DDS_XTYPES_API DynamicData clone() const;
    DDS_XTYPES_API DynamicData loan_value(const std::string&) const;
    DDS_XTYPES_API DynamicData loan_readonly_value(const std::string&) const;
    DDS_XTYPES_API DynamicData loan_value(std::uint32_t) const;
    DDS_XTYPES_API DynamicData loan_readonly_value(std::uint32_t) const;
    DDS_XTYPES_API void return_loaned_value(DynamicData&) const;
    DDS_XTYPES_API void resize(std::size_t) const;
    DDS_XTYPES_API std::size_t item_count() const;
};
}
