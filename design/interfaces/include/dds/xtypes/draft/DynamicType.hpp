// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"
#include <utility>

namespace dds::xtypes::draft {
struct TypeDescriptor {
    TypeKind kind=TypeKind::None;
    std::string name;
    std::optional<Extensibility> extensibility;
    std::vector<Bound> bounds;
    std::optional<Bound> bit_bound;
    TypeRef base_type, discriminator_type, element_type, key_element_type;
    CollectionFlags element_flags, key_flags;
    bool nested=false;
    std::uint32_t allowed_representations=0xffffffffu;
};
struct MemberDescriptor {
    MemberRole role=MemberRole::Field;
    std::optional<MemberId> id;
    std::string name;
    TypeRef type;
    MemberFlags flags;
    std::vector<CaseLabel> labels;
    bool default_label=false, default_literal=false;
    std::optional<Scalar> default_value;
    std::optional<std::int32_t> literal_value;
    std::optional<std::uint32_t> bit_position, bit_width;
};
struct AnnotationDescriptor { std::string name; std::vector<std::pair<std::string,Scalar>> parameters; };
struct VerbatimDescriptor { std::string language, placement, text; };
class DynamicTypeMember final {
public:
    DynamicTypeMember() noexcept = default;
    Status get_descriptor(MemberDescriptor&) const;
    Status get_annotation(std::size_t, AnnotationDescriptor&) const;
    std::size_t get_annotation_count() const;
    Status get_verbatim_text(std::size_t, VerbatimDescriptor&) const;
    std::size_t get_verbatim_text_count() const;
private:
    friend class DynamicType;
    TypeRef owner_;
    std::size_t index_=0;
};
class DynamicType final {
public:
    DynamicType() noexcept = default;
    explicit DynamicType(TypeRef);
    TypeRef model_type() const noexcept;
    TypeKind get_kind() const;
    std::string get_name() const;
    Status get_descriptor(TypeDescriptor&) const;
    std::size_t get_member_count() const;
    Status get_member(MemberId, DynamicTypeMember&) const;
    Status get_member_by_name(std::string_view, DynamicTypeMember&) const;
    Status get_member_by_index(std::size_t, DynamicTypeMember&) const;
    Status get_all_members(std::vector<DynamicTypeMember>&) const;
    Status get_annotation(std::size_t, AnnotationDescriptor&) const;
    std::size_t get_annotation_count() const;
    Status get_verbatim_text(std::size_t, VerbatimDescriptor&) const;
    std::size_t get_verbatim_text_count() const;
    Status equals(const DynamicType&, bool& result, Limits={}) const;
private:
    TypeRef type_;
};
// 순환 그래프는 예약 후 정의한다. 다른 builder의 ID는 거부한다.
class DraftTypeId final {
public:
    DraftTypeId() noexcept = default;
private:
    friend class DynamicTypeBuilder;
    std::shared_ptr<const void> owner_;
    std::uint32_t slot_=0;
};
struct DraftTypeDescriptor {
    TypeDescriptor attributes; // 이 구조의 TypeRef들은 비어 있어야 한다.
    DraftTypeId base_type, discriminator_type, element_type, key_element_type;
};
struct DraftMemberDescriptor { MemberDescriptor attributes; DraftTypeId type; };
class DynamicTypeBuilder final {
public:
    explicit DynamicTypeBuilder(Limits={});
    ~DynamicTypeBuilder();
    DynamicTypeBuilder(const DynamicTypeBuilder&)=delete;
    DynamicTypeBuilder& operator=(const DynamicTypeBuilder&)=delete;
    Status reserve_type(DraftTypeId&);
    Status import_type(const TypeRef&, DraftTypeId&);
    Status define_type(DraftTypeId, const DraftTypeDescriptor&);
    Status add_member(DraftTypeId, const DraftMemberDescriptor&);
    Status apply_annotation(DraftTypeId, const AnnotationDescriptor&);
    Status build(DraftTypeId root, DynamicType& out) const;
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};
class DynamicTypeBuilderFactory final {
public:
    static Status create_builder(std::unique_ptr<DynamicTypeBuilder>&, Limits={});
    static Status create_primitive_type(TypeKind, DynamicType&);
};
} // namespace dds::xtypes::draft
