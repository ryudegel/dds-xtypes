// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Export.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>
namespace dds::xtypes::detail {
class TypeParser;
struct TypeParseOptions;
class OperationBudget;
struct ParseFailure;
struct ParserSourceText;
class AnnotationStringDescriptor;
}
#ifndef DDS_XTYPES_BUILD
namespace dds::xtypes::detail {
enum class [[nodiscard]] Status {
    Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded,
    LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error
};
enum class AggregateExt { Final, Appendable, Mutable };
enum class TypeSyntax {Idl,Xml,Xsd,Json};
enum class ParserMemoryPolicy {AccountedPeakRequired,SourceBoundedDom};
enum class IdlInputForm {Preprocessed,RestrictedIncludes};
struct ParserSourceText {std::string uri,text;};
struct TypeParseLimits {
    std::size_t source_bytes=0,path_bytes=0,include_count=0,type_count=0,include_depth=0;
    std::size_t max_session_bytes=0,syntax_depth=64,syntax_items=65536;
    // Zero bytes disallows nonempty diagnostic text; zero count disables diagnostics.
    std::size_t max_diagnostic_bytes=0,diagnostics=32;
};
struct TypeParseOptions {
    TypeSyntax syntax;
    std::vector<std::string> include_roots;
    TypeParseLimits limits;
    AggregateExt default_ext=AggregateExt::Appendable;
    IdlInputForm idl_input=IdlInputForm::Preprocessed;
    ParserMemoryPolicy memory=ParserMemoryPolicy::AccountedPeakRequired;
};
struct ParseFailure {
    Status status=Status::Ok;
    std::size_t line=0,column=0;
    std::array<char,256> uri{};
    bool uri_truncated=false;
};
inline constexpr std::uint32_t max_application_member_id = 0x0fffbfffu;
enum class Kind : std::uint8_t {
    None=0x00, Boolean=0x01, Byte=0x02, Int16=0x03, Int32=0x04, Int64=0x05,
    UInt16=0x06, UInt32=0x07, UInt64=0x08, Float32=0x09, Float64=0x0A,
    Float128=0x0B, Int8=0x0C, UInt8=0x0D, Char8=0x10, Char16=0x11,
    String8=0x20, String16=0x21, Alias=0x30, Enum=0x40, Bitmask=0x41,
    Annotation=0x50, Structure=0x51, Union=0x52, Bitset=0x53,
    Sequence=0x60, Array=0x61, Map=0x62
};
struct Limits {
    std::size_t steps, items, depth, bytes;
};
struct DataAccessLimits { std::size_t max_live_instances,max_lookup_tokens,max_live_loans,max_storage_bytes; };
struct DataBindingOptions {
    Limits work{2000000,2000000,64,64u*1024u*1024u};
    DataAccessLimits storage{100000,100000,64,64u*1024u*1024u};
};
struct Binary128 { std::array<std::uint8_t,16> bits; };
using ScalarValue=std::variant<bool,std::int64_t,std::uint64_t,float,double,
    Binary128,std::string,std::u16string>;
struct MapKey { Kind kind; ScalarValue value; };
struct ValueInput { Kind kind; ScalarValue scalar; };
using AnnotationValue = std::variant<bool, std::int64_t, std::uint64_t, float, double,
    std::array<std::uint8_t,16>, std::string, std::u16string>;
using NameHash = std::array<std::uint8_t,4>;
enum class Extensibility { Final, Appendable };
}
namespace dds::xtypes::type_object_preview {
using EquivalenceHash=std::array<std::uint8_t,14>;
struct CompleteHash {
    EquivalenceHash bytes{};
};
// Annex B의 EK_COMPLETE SCC 멤버 식별자.
struct CompleteComponentMemberId {
    CompleteHash component;
    std::int32_t length;
    std::int32_t index;
};
// Separate equivalence domains: equal digest bytes do not imply type identity.
struct MinimalHash { EquivalenceHash bytes{}; };
struct MinimalComponentMemberId {
    MinimalHash component;
    std::int32_t length;
    std::int32_t index;
};
struct StringIdentifier {
    std::uint8_t discriminator;
    std::uint32_t bound;
};
struct TypeIdentifier {
    struct PlainCollection {
        std::uint8_t discriminator;
        std::uint8_t equivalence_kind;
        std::uint16_t element_flags;
        std::uint16_t key_flags;
        // 시퀀스·맵은 한 경계, 배열은 차원 순서의 경계를 저장한다.
        std::vector<std::uint32_t> bounds;
        // 맵은 값, 키 순서이며 시퀀스·배열에는 원소 식별자 하나가 있다.
        std::vector<TypeIdentifier> children;
    };
    std::variant<detail::Kind,StringIdentifier,PlainCollection,CompleteHash,CompleteComponentMemberId,MinimalHash,MinimalComponentMemberId> value;
};
// Annex B ann_custom의 decoded 부분집합. 해시와 값은 검증 전 입력이다.
struct AppliedAnnotationParameter {
    detail::NameHash paramname_hash;
    detail::Kind value_kind;
    detail::AnnotationValue value;
};
struct AppliedAnnotation {
    CompleteHash annotation_typeid;
    std::optional<std::vector<AppliedAnnotationParameter>> param_seq={};
};
using AppliedAnnotationSeq=std::vector<AppliedAnnotation>;
struct AppliedVerbatimAnnotation {
    std::string placement,language,text;
};
struct AppliedBuiltinTypeAnnotations {
    std::optional<AppliedVerbatimAnnotation> verbatim={};
};
struct BuiltinNumericValue {
    detail::Kind value_kind;
    detail::AnnotationValue value;
};
struct AppliedBuiltinMemberAnnotations {
    std::optional<std::string> unit={};
    std::optional<BuiltinNumericValue> min={},max={};
    std::optional<std::string> hash_id={};
};
struct CompleteTypeDetail {
    std::string type_name;
    // 선택적 주석이 있는 원본을 이 부분 프로젝션으로 가져올 수 없다.
    bool has_annotations=false;
    std::optional<AppliedBuiltinTypeAnnotations> ann_builtin={};
};
struct CompleteAliasType {
    CompleteTypeDetail detail;
    TypeIdentifier related_type;
    bool has_body_annotations=false;
    // Annex B의 미사용 플래그도 입력 경계에서 검증한다.
    std::uint16_t flags=0;
    std::uint16_t related_flags=0;
    AppliedAnnotationSeq ann_custom={};
    AppliedAnnotationSeq related_ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> related_ann_builtin={};
};
struct CompleteStructMember {
    std::uint32_t id;
    std::uint16_t flags;
    TypeIdentifier type;
    std::string name;
    bool has_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> ann_builtin={};
};
struct CompleteStructType {
    std::uint16_t flags;
    CompleteTypeDetail detail;
    TypeIdentifier base;
    std::vector<CompleteStructMember> members;
    AppliedAnnotationSeq ann_custom={};
};
struct CompleteUnionMember {
    std::uint32_t id;
    std::uint16_t flags;
    TypeIdentifier type;
    std::vector<std::int32_t> labels;
    std::string name;
    bool has_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> ann_builtin={};
};
struct CompleteUnionType {
    std::uint16_t flags;
    CompleteTypeDetail detail;
    std::uint16_t discriminator_flags;
    TypeIdentifier discriminator;
    std::vector<CompleteUnionMember> members;
    bool has_discriminator_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    AppliedAnnotationSeq discriminator_ann_custom={};
    std::optional<AppliedBuiltinTypeAnnotations> discriminator_ann_builtin={};
};
struct CompleteSequenceType {
    std::uint16_t flags;
    std::uint32_t bound;
    std::optional<CompleteTypeDetail> detail;
    std::uint16_t element_flags;
    TypeIdentifier element;
    bool has_element_annotations=false;
    AppliedAnnotationSeq element_ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> element_ann_builtin={};
    AppliedAnnotationSeq ann_custom={}; // header detail; wire-only if named
};
// Complete map: 키와 원소의 플래그 및 주석 유무는 독립적이다.
struct CompleteMapType {
    std::uint16_t flags;
    std::uint32_t bound;
    std::optional<CompleteTypeDetail> detail;
    std::uint16_t key_flags;
    TypeIdentifier key;
    std::uint16_t element_flags;
    TypeIdentifier element;
    bool has_key_annotations=false;
    bool has_element_annotations=false;
    AppliedAnnotationSeq key_ann_custom={};
    AppliedAnnotationSeq element_ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> key_ann_builtin={},element_ann_builtin={};
    AppliedAnnotationSeq ann_custom={}; // header detail; wire-only if named
};
// Annex B array detail is mandatory (unlike sequence/map). The current
// unnamed model accepts only an empty name; supported custom annotations
// are retained in the existing metadata sidecar.
struct CompleteArrayType {
    std::uint16_t flags;
    std::vector<std::uint32_t> dimensions;
    CompleteTypeDetail detail;
    std::uint16_t element_flags;
    TypeIdentifier element;
    bool has_element_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    AppliedAnnotationSeq element_ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> element_ann_builtin={};
};
// Annex B의 정렬된 배열에는 원래 선언 순서와 extensibility가 없다.
// 아래 projection은 wire 필드가 아니며 호출자가 검증한 원본 정보다.
struct EnumeratedProjection {
    detail::Extensibility extensibility;
    std::vector<std::size_t> declaration_order;
};
struct CompleteEnumeratedLiteral {
    std::int32_t value;
    std::uint16_t flags;
    std::string name;
    bool has_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> ann_builtin={};
};
struct CompleteEnumeratedType {
    std::uint16_t flags;
    std::uint16_t bit_bound;
    CompleteTypeDetail detail;
    std::vector<CompleteEnumeratedLiteral> literals;
    std::optional<EnumeratedProjection> projection={};
    AppliedAnnotationSeq ann_custom={};
};
struct CompleteBitflag {
    std::uint16_t position;
    std::uint16_t flags;
    std::string name;
    bool has_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> ann_builtin={};
};
struct CompleteBitmaskType {
    std::uint16_t flags;
    std::uint16_t bit_bound;
    CompleteTypeDetail detail;
    std::vector<CompleteBitflag> bits;
    std::optional<EnumeratedProjection> projection={};
    AppliedAnnotationSeq ann_custom={};
};
struct CompleteBitfield {
    std::uint16_t position;
    std::uint16_t flags;
    std::uint8_t bitcount;
    detail::Kind holder_type;
    std::string name;
    bool has_annotations=false;
    AppliedAnnotationSeq ann_custom={};
    std::optional<AppliedBuiltinMemberAnnotations> ann_builtin={};
};
struct CompleteBitsetType {
    std::uint16_t flags;
    CompleteTypeDetail detail;
    std::vector<CompleteBitfield> fields;
    // 상속이 없음을 검증한 원본의 전체 extent(마지막 예약 비트 포함).
    std::optional<std::uint32_t> unbased_extent={};
    AppliedAnnotationSeq ann_custom={};
};
struct CompleteAnnotationParameter {
    std::uint16_t flags;
    TypeIdentifier type;
    std::string name;
    detail::Kind value_kind;
    detail::AnnotationValue default_value;
    // Annex B 값만으로는 원본 default 구문의 존재 여부를 알 수 없다.
    std::optional<bool> explicit_default={};
};
struct CompleteAnnotationType {
    std::uint16_t flags;
    CompleteTypeDetail detail;
    std::vector<CompleteAnnotationParameter> parameters;
    std::optional<std::vector<std::size_t>> declaration_order={};
};
using CompleteTypeObject=std::variant<CompleteAliasType,CompleteStructType,CompleteUnionType,
    CompleteSequenceType,CompleteMapType,CompleteArrayType,CompleteEnumeratedType,
    CompleteBitmaskType,CompleteBitsetType,CompleteAnnotationType>;
// 호출자가 출처 및 해시 일치 여부를 검증한 Complete 객체 저장소.
using CompleteDependencies=std::map<std::array<std::uint8_t,14>,CompleteTypeObject>;
// 해시를 확인한 TypeObjectSeq를 Annex B의 1기반 인덱스 순서로 제공한다.
using CompleteComponents=std::map<std::array<std::uint8_t,14>,std::vector<CompleteTypeObject>>;

// Decoded Annex B records, not a second semantic model or a codec.
struct MinimalAliasType { std::uint16_t flags,related_flags; TypeIdentifier related_type; };
struct MinimalStructMember { std::uint32_t id; std::uint16_t flags; TypeIdentifier type; detail::NameHash name_hash; };
struct MinimalStructType { std::uint16_t flags; TypeIdentifier base; std::vector<MinimalStructMember> members; };
struct MinimalUnionMember { std::uint32_t id; std::uint16_t flags; TypeIdentifier type; std::vector<std::int32_t> labels; detail::NameHash name_hash; };
struct MinimalUnionType { std::uint16_t flags,discriminator_flags; TypeIdentifier discriminator; std::vector<MinimalUnionMember> members; };
struct MinimalSequenceType { std::uint16_t flags; std::uint32_t bound; std::uint16_t element_flags; TypeIdentifier element; };
struct MinimalMapType { std::uint16_t flags; std::uint32_t bound; std::uint16_t key_flags; TypeIdentifier key; std::uint16_t element_flags; TypeIdentifier element; };
struct MinimalArrayType { std::uint16_t flags; std::vector<std::uint32_t> dimensions; std::uint16_t element_flags; TypeIdentifier element; };
struct MinimalEnumeratedLiteral { std::int32_t value; std::uint16_t flags; detail::NameHash name_hash; };
struct MinimalEnumeratedType { std::uint16_t flags,bit_bound; std::vector<MinimalEnumeratedLiteral> literals; };
struct MinimalBitflag { std::uint16_t position,flags; detail::NameHash name_hash; };
struct MinimalBitmaskType { std::uint16_t flags,bit_bound; std::vector<MinimalBitflag> bits; };
struct MinimalBitfield { std::uint16_t position,flags; std::uint8_t bitcount; detail::Kind holder_type; detail::NameHash name_hash; };
struct MinimalBitsetType { std::uint16_t flags; std::vector<MinimalBitfield> fields; };
struct MinimalAnnotationParameter { std::uint16_t flags; TypeIdentifier type; detail::NameHash name_hash; detail::Kind value_kind; detail::AnnotationValue default_value; };
struct MinimalAnnotationType { std::uint16_t flags; std::vector<MinimalAnnotationParameter> parameters; };
using MinimalTypeObject=std::variant<MinimalAliasType,MinimalStructType,MinimalUnionType,MinimalSequenceType,
    MinimalMapType,MinimalArrayType,MinimalEnumeratedType,MinimalBitmaskType,MinimalBitsetType,MinimalAnnotationType>;
using MinimalDependencies=std::map<EquivalenceHash,MinimalTypeObject>;
using MinimalComponents=std::map<EquivalenceHash,std::vector<MinimalTypeObject>>;

} // namespace dds::xtypes::type_object_preview
#endif
