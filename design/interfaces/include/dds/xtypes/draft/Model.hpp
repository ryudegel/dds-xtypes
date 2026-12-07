#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// 설계 초안: 설치/배포 API가 아니며, 구현 및 표준 매핑은 후속 단계에서 확정한다.
namespace dds::xtypes::detail { class TypeArena; class DeclarationMetadata; class ScopedDeclarationModel; }
namespace dds::xtypes::draft {
using MemberId = std::uint32_t;
using Bound = std::uint32_t;
// Annex B/C kind code의 경계 표현. 내부의 권위 있는 데이터는 TypeArena에만 있다.
enum class TypeKind : std::uint8_t {
    None=0, Boolean=1, Byte=2, Int16=3, Int32=4, Int64=5, UInt16=6,
    UInt32=7, UInt64=8, Float32=9, Float64=10, Float128=11, Int8=12,
    UInt8=13, Char8=0x10, Char16=0x11, String8=0x20, String16=0x21,
    Alias=0x30, Enum=0x40, Bitmask=0x41, Annotation=0x50, Structure=0x51,
    Union=0x52, Bitset=0x53, Sequence=0x60, Array=0x61, Map=0x62
};
enum class Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, Limit, NoMemory, Malformed, Incompatible, Error };
// 내부 반환 계약이며 DDS::ReturnCode_t의 값/ABI를 의미하지 않는다.
struct Limits {
    std::size_t steps=1000000, items=1000000, depth=256, bytes=64u*1024u*1024u;
};
struct ByteView { const std::uint8_t* data=nullptr; std::size_t size=0; };
struct MutableByteView { std::uint8_t* data=nullptr; std::size_t size=0; };
using Bytes = std::vector<std::uint8_t>;
struct Octet { std::uint8_t value; };
struct Char8 { std::uint8_t value; };
struct Binary128 { std::array<std::uint8_t,16> big_endian; };
// 경계 값 전달용. DynamicData의 내부 저장 구조나 wire representation이 아니다.
using Scalar = std::variant<bool,Octet,std::int8_t,std::uint8_t,std::int16_t,std::uint16_t,
    std::int32_t,std::uint32_t,std::int64_t,std::uint64_t,float,double,Binary128,Char8,char16_t,
    std::string,std::u16string>;
using CaseLabel = std::variant<std::int64_t,std::uint64_t>;
enum class Extensibility { Final, Appendable, Mutable };
enum class TryConstruct { Discard, UseDefault, Trim };
enum class MemberRole { Field, Branch, Discriminator, EnumLiteral, BitFlag, BitField, AnnotationParameter };
struct MemberFlags {
    bool key=false, optional=false, must_understand=false, external=false, non_serialized=false;
    TryConstruct try_construct=TryConstruct::Discard;
};
struct CollectionFlags { bool external=false; TryConstruct try_construct=TryConstruct::Discard; };
class ModelAccess;
class TypeRef final {
public:
    TypeRef() noexcept = default;
    explicit operator bool() const noexcept;
    // 같은 저장 위치의 판정일 뿐, 표준 타입 동등성/assignability가 아니다.
    bool same_node(const TypeRef&) const noexcept;
private:
    friend class ModelAccess;
    std::shared_ptr<const detail::TypeArena> arena_;
    std::shared_ptr<const detail::DeclarationMetadata> metadata_;
    std::uint32_t node_=0;
};
// 내부 연결점: 실제 불변 아레나와 메타데이터의 소유권 및 일치 여부 확인.
class ModelAccess final {
public:
    static Status bind(std::shared_ptr<const detail::TypeArena>,
        std::shared_ptr<const detail::DeclarationMetadata>, std::uint32_t node, TypeRef& out);
    static Status resolve_alias(const TypeRef&, TypeRef& out, Limits={});
};
// 읽기 전용 결과; 실제 source scope/metadata를 보존하고 복제하지 않는다.
struct ModelDocument {
    std::shared_ptr<const detail::ScopedDeclarationModel> declarations;
    std::vector<TypeRef> roots;
};
} // namespace dds::xtypes::draft
