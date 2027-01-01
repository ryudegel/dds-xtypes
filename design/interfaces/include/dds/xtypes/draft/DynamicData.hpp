// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"

namespace dds::xtypes::draft {
struct Field { MemberId id; };
struct Element { std::size_t index; };
struct MapKey { Scalar key; };
struct Discriminator {};
using ValueSelector = std::variant<Field,Element,MapKey,Discriminator>;
class ValueLoan;
class DynamicData final {
public:
    DynamicData() noexcept;
    ~DynamicData();
    DynamicData(DynamicData&&) noexcept;
    DynamicData& operator=(DynamicData&&) noexcept;
    DynamicData(const DynamicData&)=delete;
    DynamicData& operator=(const DynamicData&)=delete;
    DynamicType type() const;
    Status clone(DynamicData&, Limits={}) const;
    Status get_member_id_by_name(std::string_view, MemberId&) const;
    Status get_member_id_at_index(std::size_t, MemberId&) const;
    Status get_item_count(std::size_t&) const;
    Status get_descriptor(MemberId, MemberDescriptor&) const;
    Status has_value(const ValueSelector&, bool&) const;
    Status read_scalar(const ValueSelector&, Scalar&) const;
    Status write_scalar(const ValueSelector&, const Scalar&);
    // 타입별 빠른 접근은 이 경계에서 직접 storage slot을 사용한다.
    Status read_int32(const ValueSelector&, std::int32_t&) const;
    Status write_int32(const ValueSelector&, std::int32_t);
    Status read_int32_elements(std::size_t first, std::int32_t* out, std::size_t count) const;
    Status write_int32_elements(std::size_t first, const std::int32_t* values, std::size_t count);
    Status read_complex(const ValueSelector&, DynamicData&, Limits={}) const;
    Status write_complex(const ValueSelector&, const DynamicData&, Limits={});
    Status read_elements(std::size_t first, std::size_t count, std::vector<Scalar>&) const;
    Status write_elements(std::size_t first, const std::vector<Scalar>&);
    Status resize(std::size_t);
    Status insert_map(const Scalar& key, const DynamicData& value);
    Status erase_map(const Scalar& key);
    Status select_union(CaseLabel);
    Status clear_value(const ValueSelector&);
    Status clear_all_values();
    Status clear_nonkey_values();
    Status loan_value(const ValueSelector&, ValueLoan&);
    Status return_loaned_value(ValueLoan&);
private:
    friend class DynamicDataFactory;
    friend class ValueLoan;
    class Impl;
    std::shared_ptr<Impl> impl_;
};
// 이동 전용 loan은 원본 storage 수명을 유지한다. 활성 loan 중 구조 변경은 거부한다.
class ValueLoan final {
public:
    ValueLoan() noexcept;
    ~ValueLoan();
    ValueLoan(ValueLoan&&) noexcept;
    ValueLoan& operator=(ValueLoan&&) noexcept;
    ValueLoan(const ValueLoan&)=delete;
    ValueLoan& operator=(const ValueLoan&)=delete;
    Status read_scalar(const ValueSelector&, Scalar&) const;
    Status write_scalar(const ValueSelector&, const Scalar&);
    Status close() noexcept;
private:
    friend class DynamicData;
    class Impl;
    std::unique_ptr<Impl> impl_;
};
class DynamicDataFactory final {
public:
    static Status create_data(const DynamicType&, DynamicData&, Limits={});
};
} // namespace dds::xtypes::draft
