// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/Values.hpp>
namespace dds::xtypes::traditional {
namespace native = dds::xtypes::detail;
using ReturnCode_t=std::int32_t;
using TypeKind=std::uint8_t;
inline constexpr TypeKind TK_NONE=0x00,TK_BOOLEAN=0x01,TK_BYTE=0x02,TK_INT16=0x03,TK_INT32=0x04,
    TK_INT64=0x05,TK_UINT16=0x06,TK_UINT32=0x07,TK_UINT64=0x08,TK_FLOAT32=0x09,TK_FLOAT64=0x0a,
    TK_FLOAT128=0x0b,TK_INT8=0x0c,TK_UINT8=0x0d,TK_CHAR8=0x10,TK_CHAR16=0x11,TK_STRING8=0x20,
    TK_STRING16=0x21,TK_ALIAS=0x30,TK_ENUM=0x40,TK_BITMASK=0x41,TK_ANNOTATION=0x50,TK_STRUCTURE=0x51,
    TK_UNION=0x52,TK_BITSET=0x53,TK_SEQUENCE=0x60,TK_ARRAY=0x61,TK_MAP=0x62;
inline constexpr ReturnCode_t RETCODE_OK=0, RETCODE_ERROR=1, RETCODE_UNSUPPORTED=2,
    RETCODE_BAD_PARAMETER=3, RETCODE_PRECONDITION_NOT_MET=4, RETCODE_OUT_OF_RESOURCES=5, RETCODE_NO_DATA=11;
using MemberId=std::uint32_t;
// Annex C에 수치 정의가 없는 sentinel: 독립 프리뷰의 선택이다.
inline constexpr MemberId MEMBER_ID_INVALID=0xffffffffu;
using ObjectName=std::string;
using BoundSeq=std::vector<std::uint32_t>;
using IncludePathSeq=std::vector<std::string>;
using UnionCaseLabelSeq=std::vector<std::int32_t>;
using Parameters=std::map<ObjectName,ObjectName,std::less<>>;
enum ExtensibilityKind { FINAL, APPENDABLE, MUTABLE };
enum TryConstructKind { USE_DEFAULT, DISCARD, TRIM };
class DynamicType;
class DynamicTypeMember;
class DynamicTypeBuilder;
class DynamicTypeBuilderFactory;
using DynamicTypeRef=std::shared_ptr<const DynamicType>;
using DynamicTypeMemberRef=std::shared_ptr<const DynamicTypeMember>;
using DynamicTypeBuilderRef=std::shared_ptr<DynamicTypeBuilder>;
using DynamicTypeMembersByName=std::map<ObjectName,DynamicTypeMemberRef,std::less<>>;
using DynamicTypeMembersById=std::map<MemberId,DynamicTypeMemberRef>;
struct TypeDescriptor;
struct MemberDescriptor;
class AnnotationDescriptor;
struct VerbatimTextDescriptor;
namespace preview_detail {
struct Access;
template<class> class TypeQueries;
class StatusError : public std::runtime_error {
public:
    explicit StatusError(ReturnCode_t value):std::runtime_error("Traditional XTypes preview"),code(value) {}
    ReturnCode_t code;
};
}
class DynamicType {
public:
    virtual ~DynamicType() = default;
    virtual ObjectName get_name() const = 0;
    virtual TypeKind get_kind() const = 0;
    virtual std::uint32_t get_member_count() const = 0;
    virtual ReturnCode_t get_descriptor(TypeDescriptor& out) const noexcept = 0;
    virtual ReturnCode_t get_member(DynamicTypeMemberRef& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t get_member_by_name(DynamicTypeMemberRef& out,const ObjectName& name) const noexcept = 0;
    virtual ReturnCode_t get_member_by_index(DynamicTypeMemberRef& out,std::uint32_t index) const noexcept = 0;
    virtual ReturnCode_t get_all_members(DynamicTypeMembersById& out) const noexcept = 0;
    virtual ReturnCode_t get_all_members_by_name(DynamicTypeMembersByName& out) const noexcept = 0;
    virtual std::uint32_t get_annotation_count() const = 0;
    virtual ReturnCode_t get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept = 0;
    virtual ReturnCode_t compare(const DynamicTypeRef& other,bool& out) const noexcept = 0;
    virtual bool equals(const DynamicTypeRef& other) const = 0;
    virtual std::uint32_t get_verbatim_text_count() const = 0;
    virtual ReturnCode_t get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept = 0;
private:
    DynamicType() = default;
    DynamicType(const DynamicType&) = delete;
    DynamicType& operator=(const DynamicType&) = delete;
    friend class DynamicTypeImpl;
    template<class> friend class preview_detail::TypeQueries;
};
class DynamicTypeBuilder {
public:
    virtual ~DynamicTypeBuilder() = default;
    virtual ObjectName get_name() const = 0;
    virtual TypeKind get_kind() const = 0;
    virtual std::uint32_t get_member_count() const = 0;
    virtual ReturnCode_t get_descriptor(TypeDescriptor& out) const noexcept = 0;
    virtual ReturnCode_t get_member(DynamicTypeMemberRef& out,MemberId id) const noexcept = 0;
    virtual ReturnCode_t get_member_by_name(DynamicTypeMemberRef& out,const ObjectName& name) const noexcept = 0;
    virtual ReturnCode_t get_member_by_index(DynamicTypeMemberRef& out,std::uint32_t index) const noexcept = 0;
    virtual ReturnCode_t get_all_members(DynamicTypeMembersById& out) const noexcept = 0;
    virtual ReturnCode_t get_all_members_by_name(DynamicTypeMembersByName& out) const noexcept = 0;
    virtual std::uint32_t get_annotation_count() const = 0;
    virtual ReturnCode_t get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept = 0;
    virtual ReturnCode_t compare(const DynamicTypeRef& other,bool& out) const noexcept = 0;
    virtual bool equals(const DynamicTypeRef& other) const = 0;
    virtual ReturnCode_t add_member(const MemberDescriptor* member) noexcept = 0;
    virtual ReturnCode_t add_enum_literal(const ObjectName& name,std::int32_t value,std::uint32_t index) noexcept = 0;
    virtual ReturnCode_t apply_annotation(const AnnotationDescriptor* descriptor) noexcept = 0;
    virtual ReturnCode_t apply_annotation_to_member(MemberId id,const AnnotationDescriptor* descriptor) noexcept = 0;
    virtual ReturnCode_t apply_annotation_to_enumerated_member(std::uint32_t index,const AnnotationDescriptor* descriptor) noexcept = 0;
    virtual DynamicTypeRef build() const noexcept = 0;
    virtual ReturnCode_t build(DynamicTypeRef& out) const noexcept = 0;
private:
    DynamicTypeBuilder() = default;
    DynamicTypeBuilder(const DynamicTypeBuilder&) = delete;
    DynamicTypeBuilder& operator=(const DynamicTypeBuilder&) = delete;
    friend class DynamicTypeBuilderImpl;
    template<class> friend class preview_detail::TypeQueries;
};
class DynamicTypeMember {
public:
    virtual ~DynamicTypeMember() = default;
    virtual ObjectName get_name() const = 0;
    virtual MemberId get_id() const = 0;
    virtual ReturnCode_t get_descriptor(MemberDescriptor& out) const noexcept = 0;
    virtual ReturnCode_t get_enum_literal_value(std::int32_t& out) const noexcept = 0;
    virtual ReturnCode_t get_bit_flag_position(std::uint32_t& out) const noexcept = 0;
    virtual std::uint32_t get_annotation_count() const = 0;
    virtual ReturnCode_t get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept = 0;
    virtual std::uint32_t get_verbatim_text_count() const = 0;
    virtual ReturnCode_t get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept = 0;
    virtual ReturnCode_t compare(const DynamicTypeMemberRef& other,bool& out) const noexcept = 0;
    virtual bool equals(const DynamicTypeMemberRef& other) const = 0;
private:
    DynamicTypeMember() = default;
    DynamicTypeMember(const DynamicTypeMember&) = delete;
    DynamicTypeMember& operator=(const DynamicTypeMember&) = delete;
    friend class DynamicTypeMemberImpl;
    template<class> friend class preview_detail::TypeQueries;
};
struct TypeDescriptor {
    TypeKind kind=TK_NONE;
    ObjectName name;
    DynamicTypeRef base_type,discriminator_type;
    BoundSeq bound;
    DynamicTypeRef element_type,key_element_type;
    ExtensibilityKind extensibility_kind=APPENDABLE;
    bool is_nested=false;
    DDS_XTYPES_API ReturnCode_t copy_from(const TypeDescriptor* other) noexcept;
    DDS_XTYPES_API ReturnCode_t compare(const TypeDescriptor* other,bool& out) const noexcept;
    DDS_XTYPES_API ReturnCode_t check_consistency(bool& out) const noexcept;
    bool equals(const TypeDescriptor* other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
};
struct MemberDescriptor {
    ObjectName name;
    MemberId id=MEMBER_ID_INVALID;
    DynamicTypeRef type;
    std::string default_value;
    std::uint32_t index=0;
    UnionCaseLabelSeq label;
    TryConstructKind try_construct_kind=DISCARD;
    bool is_key=false,is_optional=false,is_must_understand=false,is_shared=false,is_default_label=false;
    DDS_XTYPES_API ReturnCode_t copy_from(const MemberDescriptor* other) noexcept;
    DDS_XTYPES_API ReturnCode_t compare(const MemberDescriptor* other,bool& out) const noexcept;
    // 소유 타입 문맥이 없으면 전체 Table 53 일관성을 결정할 수 없다.
    DDS_XTYPES_API ReturnCode_t check_consistency(TypeKind owner,bool adding,bool& out) const noexcept;
    // Table 53 depends on the containing type. An ownerless descriptor
    // can prove invalidity, but cannot prove all contextual constraints.
    DDS_XTYPES_API ReturnCode_t check_consistency(bool& out) const noexcept;
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
    // Context-aware, read-only assessment. Adding checks sibling constraints;
    // existing checks the actual reflected declaration, without mutating it.
    DDS_XTYPES_API ReturnCode_t check_consistency(const DynamicTypeRef& owner,bool adding,bool& out) const noexcept;
    bool equals(const MemberDescriptor* other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
};
class AnnotationDescriptor {
public:
    DDS_XTYPES_API AnnotationDescriptor();
    DDS_XTYPES_API ~AnnotationDescriptor();
    DDS_XTYPES_API AnnotationDescriptor(const AnnotationDescriptor&);
    DDS_XTYPES_API AnnotationDescriptor& operator=(const AnnotationDescriptor&);
    DDS_XTYPES_API DynamicTypeRef type() const;
    DDS_XTYPES_API void type(const DynamicTypeRef& value);
    DDS_XTYPES_API ReturnCode_t get_value(ObjectName& out,const ObjectName& key) const noexcept;
    DDS_XTYPES_API ReturnCode_t get_all_value(Parameters& out) const noexcept;
    DDS_XTYPES_API ReturnCode_t set_value(const ObjectName& key,const ObjectName& value) noexcept;
    DDS_XTYPES_API ReturnCode_t copy_from(const AnnotationDescriptor* other) noexcept;
    DDS_XTYPES_API ReturnCode_t compare(const AnnotationDescriptor* other,bool& out) const noexcept;
    DDS_XTYPES_API ReturnCode_t check_consistency(bool& out) const noexcept;
    bool equals(const AnnotationDescriptor* other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
private:
    friend struct preview_detail::Access;
    std::unique_ptr<native::AnnotationStringDescriptor> value_;
};
struct VerbatimTextDescriptor {
    std::string placement,text;
    DDS_XTYPES_API ReturnCode_t copy_from(const VerbatimTextDescriptor* other) noexcept;
    bool equals(const VerbatimTextDescriptor* other) const noexcept {return other && placement==other->placement && text==other->text;}
    DDS_XTYPES_API ReturnCode_t check_consistency(bool& out) const noexcept;
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
};
class DynamicTypeBuilderFactory {
    DynamicTypeBuilderFactory() = default;
public:
    static DDS_XTYPES_API const DynamicTypeBuilderFactory* get_instance() noexcept;
    static DDS_XTYPES_API ReturnCode_t delete_instance() noexcept;
    static DDS_XTYPES_API ReturnCode_t delete_type(DynamicTypeRef& type) noexcept;
    static DDS_XTYPES_API DynamicTypeRef get_primitive_type(TypeKind kind) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type(const TypeDescriptor* d) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_copy(const DynamicTypeRef& t) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_w_type_object(
            const type_object_preview::CompleteTypeObject& object,
            const type_object_preview::CompleteDependencies& dependencies={}) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_w_type_object(
            const type_object_preview::CompleteTypeObject& object,
            const type_object_preview::CompleteDependencies& dependencies,
            const type_object_preview::CompleteComponents& components) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_from_complete_component(
            const type_object_preview::CompleteComponentMemberId& root,
            const type_object_preview::CompleteComponents& components,
            const type_object_preview::CompleteDependencies& dependencies={}) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_string_type(std::uint32_t bound) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_wstring_type(std::uint32_t bound) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_sequence_type(const DynamicTypeRef& element,std::uint32_t bound) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_array_type(const DynamicTypeRef& element,const BoundSeq& bound) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_map_type(const DynamicTypeRef& key,const DynamicTypeRef& element,std::uint32_t bound) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_w_uri(const std::string& uri,const std::string& name,const IncludePathSeq& paths) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_w_document(const std::string& document,const std::string& name,const IncludePathSeq& paths) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_w_uri_from(const native::TypeParser& parser,
            std::string_view uri,std::string_view name,const native::TypeParseOptions& options,
            native::OperationBudget& budget,native::ParseFailure* failure=nullptr) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_type_w_document_from(const native::TypeParser& parser,
            const native::ParserSourceText& source,std::string_view name,const native::TypeParseOptions& options,
            native::OperationBudget& budget,native::ParseFailure* failure=nullptr) noexcept;
    static DDS_XTYPES_API DynamicTypeBuilderRef create_bitmask_type(std::uint32_t bound) noexcept;
};
}
