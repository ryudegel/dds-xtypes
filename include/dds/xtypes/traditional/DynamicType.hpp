#pragma once
#include <dds/xtypes/detail/BindingMapping.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>

// Annex C 독립 프리뷰. DDS Core의 IDL C++ ABI와 _ptr/_var 매핑은
// 확정되지 않았으므로 별도 이름공간과 명시적 소유 참조를 사용한다.
namespace dds::xtypes::traditional {
namespace native = dds::xtypes::detail;
namespace bc = native::binding_candidate;
using ReturnCode_t=bc::traditional::ReturnCode;
using TypeKind=std::uint8_t;
inline constexpr TypeKind TK_NONE=0x00,TK_BOOLEAN=0x01,TK_BYTE=0x02,TK_INT16=0x03,TK_INT32=0x04,
    TK_INT64=0x05,TK_UINT16=0x06,TK_UINT32=0x07,TK_UINT64=0x08,TK_FLOAT32=0x09,TK_FLOAT64=0x0a,
    TK_FLOAT128=0x0b,TK_INT8=0x0c,TK_UINT8=0x0d,TK_CHAR8=0x10,TK_CHAR16=0x11,TK_STRING8=0x20,
    TK_STRING16=0x21,TK_ALIAS=0x30,TK_ENUM=0x40,TK_BITMASK=0x41,TK_ANNOTATION=0x50,TK_STRUCTURE=0x51,
    TK_UNION=0x52,TK_BITSET=0x53,TK_SEQUENCE=0x60,TK_ARRAY=0x61,TK_MAP=0x62;
inline constexpr ReturnCode_t RETCODE_OK=bc::traditional::return_code(bc::Status::Ok),
    RETCODE_ERROR=bc::traditional::return_code(bc::Status::Error),
    RETCODE_UNSUPPORTED=bc::traditional::return_code(bc::Status::Unsupported),
    RETCODE_BAD_PARAMETER=bc::traditional::return_code(bc::Status::BadParameter),
    RETCODE_PRECONDITION_NOT_MET=bc::traditional::return_code(bc::Status::Precondition),
    RETCODE_OUT_OF_RESOURCES=bc::traditional::return_code(bc::Status::OutOfResources),
    RETCODE_NO_DATA=bc::traditional::return_code(bc::Status::NoData);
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
inline native::ArenaLimits limits() {return {{4096,32768},3000000};}
inline ReturnCode_t code(bc::Status s) noexcept {return bc::traditional::return_code(s);}
// Boolean/직접 반환형의 불확실한 결과를 false/0으로 은폐하지 않는다.
// 최종 DDS 오류/예외 계약 확정 전까지의 명시적 프리뷰 예외.
class StatusError : public std::runtime_error {
public:
    explicit StatusError(ReturnCode_t value):std::runtime_error("Traditional XTypes preview"),code(value) {}
    ReturnCode_t code;
};
inline void require(bc::Status s) {if (s!=bc::Status::Ok) throw StatusError(code(s));}
inline std::uint32_t count(std::size_t n) {
    if (n>(std::numeric_limits<std::uint32_t>::max)()) throw StatusError(RETCODE_OUT_OF_RESOURCES);
    return static_cast<std::uint32_t>(n);
}
inline native::AggregateExt ext(ExtensibilityKind e) {
    switch(e) {case FINAL:return native::AggregateExt::Final;case APPENDABLE:return native::AggregateExt::Appendable;
    case MUTABLE:return native::AggregateExt::Mutable;} throw std::invalid_argument("extensibility");
}
inline ExtensibilityKind ext(native::AggregateExt e) {
    switch(e) {case native::AggregateExt::Final:return FINAL;case native::AggregateExt::Appendable:return APPENDABLE;
    case native::AggregateExt::Mutable:return MUTABLE;} throw std::invalid_argument("extensibility");
}
inline native::TryConstruct action(TryConstructKind a) {
    switch(a) {case USE_DEFAULT:return native::TryConstruct::UseDefault;case DISCARD:return native::TryConstruct::Discard;
    case TRIM:return native::TryConstruct::Trim;} throw std::invalid_argument("try construct");
}
inline TryConstructKind action(native::TryConstruct a) {
    switch(a) {case native::TryConstruct::UseDefault:return USE_DEFAULT;case native::TryConstruct::Discard:return DISCARD;
    case native::TryConstruct::Trim:return TRIM;} throw std::invalid_argument("try construct");
}
// 단일 native handle의 조회 동작을 두 공개 인터페이스에서 공유한다.
template<class Handle> class TypeQueries {
public:
    ObjectName get_name() const {return handle_->get_name();}
    TypeKind get_kind() const {return static_cast<TypeKind>(handle_->get_kind());}
    std::uint32_t get_member_count() const {return count(handle_->get_member_count());}
    ReturnCode_t get_descriptor(TypeDescriptor& out) const noexcept;
    ReturnCode_t get_member(DynamicTypeMemberRef& out,MemberId id) const noexcept;
    ReturnCode_t get_member_by_name(DynamicTypeMemberRef& out,const ObjectName& name) const noexcept;
    ReturnCode_t get_member_by_index(DynamicTypeMemberRef& out,std::uint32_t index) const noexcept;
    ReturnCode_t get_all_members(DynamicTypeMembersById& out) const noexcept;
    ReturnCode_t get_all_members_by_name(DynamicTypeMembersByName& out) const noexcept;
    std::uint32_t get_annotation_count() const;
    ReturnCode_t get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept;
    ReturnCode_t compare(const DynamicTypeRef& other,bool& out) const noexcept;
    bool equals(const DynamicTypeRef& other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw StatusError(rc);return out;}
protected:
    TypeQueries(const TypeQueries&)=delete;
    TypeQueries& operator=(const TypeQueries&)=delete;
    explicit TypeQueries(Handle h):handle_(std::move(h)) {}
    Handle handle_;
private:
    friend struct Access;
    template<class F> ReturnCode_t member(DynamicTypeMemberRef& out,F&& f) const noexcept;
    template<class NativeMap,class Map,class F> ReturnCode_t members(Map& out,F&& f) const noexcept;
};
} // namespace preview_detail
class DynamicType final : public preview_detail::TypeQueries<bc::TypeHandle> {
public:
    std::uint32_t get_verbatim_text_count() const {return preview_detail::count(handle_->get_verbatim_text_count());}
    ReturnCode_t get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept;
private:
    friend struct preview_detail::Access;
    explicit DynamicType(bc::TypeHandle h):TypeQueries(std::move(h)) {}
};
struct TypeDescriptor {
    TypeKind kind=TK_NONE;
    ObjectName name;
    DynamicTypeRef base_type,discriminator_type;
    BoundSeq bound;
    DynamicTypeRef element_type,key_element_type;
    ExtensibilityKind extensibility_kind=APPENDABLE;
    bool is_nested=false;
    ReturnCode_t copy_from(const TypeDescriptor* other) noexcept;
    ReturnCode_t compare(const TypeDescriptor* other,bool& out) const noexcept;
    ReturnCode_t check_consistency(bool& out) const noexcept;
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
    ReturnCode_t copy_from(const MemberDescriptor* other) noexcept;
    ReturnCode_t compare(const MemberDescriptor* other,bool& out) const noexcept;
    // 소유 타입 문맥이 없으면 전체 Table 53 일관성을 결정할 수 없다.
    ReturnCode_t check_consistency(TypeKind owner,bool adding,bool& out) const noexcept;
    // Table 53 depends on the containing type. An ownerless descriptor
    // can prove invalidity, but cannot prove all contextual constraints.
    ReturnCode_t check_consistency(bool& out) const noexcept;
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
    // Context-aware, read-only assessment. Adding checks sibling constraints;
    // existing checks the actual reflected declaration, without mutating it.
    ReturnCode_t check_consistency(const DynamicTypeRef& owner,bool adding,bool& out) const noexcept;
    bool equals(const MemberDescriptor* other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
};
class AnnotationDescriptor {
public:
    DynamicTypeRef type() const;
    void type(const DynamicTypeRef& value);
    ReturnCode_t get_value(ObjectName& out,const ObjectName& key) const noexcept {return preview_detail::code(bc::get_annotation_value(&value_,&out,key));}
    ReturnCode_t get_all_value(Parameters& out) const noexcept {return preview_detail::code(bc::get_all_annotation_values(&value_,&out));}
    ReturnCode_t set_value(const ObjectName& key,const ObjectName& value) noexcept {return preview_detail::code(bc::set_annotation_value(&value_,key,value));}
    ReturnCode_t copy_from(const AnnotationDescriptor* other) noexcept {return preview_detail::code(bc::copy_annotation_descriptor(&value_,other?&other->value_:nullptr));}
    ReturnCode_t compare(const AnnotationDescriptor* other,bool& out) const noexcept {return preview_detail::code(bc::equal_annotation_descriptors(value_,other?&other->value_:nullptr,out));}
    ReturnCode_t check_consistency(bool& out) const noexcept {return preview_detail::code(bc::check_annotation_descriptor(value_,out));}
    bool equals(const AnnotationDescriptor* other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
private:
    friend struct preview_detail::Access;
    native::AnnotationStringDescriptor value_;
};
struct VerbatimTextDescriptor {
    std::string placement,text;
    ReturnCode_t copy_from(const VerbatimTextDescriptor* other) noexcept;
    bool equals(const VerbatimTextDescriptor* other) const noexcept {return other && placement==other->placement && text==other->text;}
    ReturnCode_t check_consistency(bool& out) const noexcept;
    bool is_consistent() const {bool out=false;const auto rc=check_consistency(out);if(rc) throw preview_detail::StatusError(rc);return out;}
};
class DynamicTypeMember final {
public:
    ObjectName get_name() const {ObjectName out;preview_detail::require(handle_->get_name(out));return out;}
    MemberId get_id() const {std::optional<MemberId> out;preview_detail::require(handle_->get_id(out));return out.value_or(MEMBER_ID_INVALID);}
    ReturnCode_t get_descriptor(MemberDescriptor& out) const noexcept;
    // Resolved-value preview extensions: neither field is represented by
    // Annex C MemberDescriptor. Wrong kind leaves caller output unchanged.
    ReturnCode_t get_enum_literal_value(std::int32_t& out) const noexcept;
    ReturnCode_t get_bit_flag_position(std::uint32_t& out) const noexcept;
    std::uint32_t get_annotation_count() const {std::size_t out=0;preview_detail::require(handle_->get_annotation_count(out));return preview_detail::count(out);}
    ReturnCode_t get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept;
    std::uint32_t get_verbatim_text_count() const {std::size_t out=0;preview_detail::require(handle_->get_verbatim_text_count(out));return preview_detail::count(out);}
    ReturnCode_t get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept;
    ReturnCode_t compare(const DynamicTypeMemberRef& other,bool& out) const noexcept {return preview_detail::code(handle_->equal_to(other?other->handle_.get():nullptr,out));}
    bool equals(const DynamicTypeMemberRef& other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
private:
    friend struct preview_detail::Access;
    DynamicTypeMember(const DynamicTypeMember&)=delete;
    DynamicTypeMember& operator=(const DynamicTypeMember&)=delete;
    explicit DynamicTypeMember(bc::MemberRef h):handle_(std::move(h)) {}
    bc::MemberRef handle_;
};
class DynamicTypeBuilder final : public preview_detail::TypeQueries<bc::BuilderHandle> {
public:
    ReturnCode_t add_member(const MemberDescriptor* member) noexcept;
    // 비표준 프리뷰 확장: 첫 Enum 리터럴 생성 및 명시적 Int32 값 삽입.
    // 표준 add_member의 non-nil self-type 조건은 그대로 유지한다.
    // index는 선언 순서이며 범위를 넘으면 마지막에 추가한다.
    ReturnCode_t add_enum_literal(const ObjectName& name,std::int32_t value,std::uint32_t index) noexcept;
    ReturnCode_t apply_annotation(const AnnotationDescriptor* descriptor) noexcept;
    // XTypes 1.3 section 7.5.2.9.6 (omitted from Annex C IDL).
    ReturnCode_t apply_annotation_to_member(MemberId id,const AnnotationDescriptor* descriptor) noexcept;
    // Nonstandard extension for enumerated declarations without MemberId.
    ReturnCode_t apply_annotation_to_enumerated_member(std::uint32_t index,const AnnotationDescriptor* descriptor) noexcept;
    DynamicTypeRef build() const noexcept;
    ReturnCode_t build(DynamicTypeRef& out) const noexcept; // 상태 보존 확장
private:
    friend struct preview_detail::Access;
    explicit DynamicTypeBuilder(bc::BuilderHandle h):TypeQueries(std::move(h)) {}
};
namespace preview_detail {
struct Access {
    // 내부 importer/interop 호출은 wrapper의 shared_ptr 멤버 주소 대신
    // 같은 immutable snapshot의 소유 참조를 받아 wrapper 수명에 묶이지 않는다.
    static bc::TypeHandle get(const DynamicTypeRef& r) {return r?r->handle_:bc::TypeHandle{};}
    static DynamicTypeRef wrap(bc::TypeHandle h) {return h?DynamicTypeRef(new DynamicType(std::move(h))):DynamicTypeRef{};}
    // Descriptor and interop projections retain the same native snapshot.
    static DynamicTypeRef wrap_model(native::TypeRef ref) {
        return ref?wrap(std::make_shared<const bc::DynamicType>(std::move(ref))):DynamicTypeRef{};
    }
    static DynamicTypeBuilderRef wrap(bc::BuilderHandle h) {return h?DynamicTypeBuilderRef(new DynamicTypeBuilder(std::move(h))):DynamicTypeBuilderRef{};}
    static DynamicTypeMemberRef wrap(bc::MemberRef h) {return h?DynamicTypeMemberRef(new DynamicTypeMember(std::move(h))):DynamicTypeMemberRef{};}
    static native::DescriptorTypeLink link(const DynamicTypeRef& r) {return {r?get(r)->model_type():native::TypeRef{}, {}};}
    static DynamicTypeRef link(const native::DescriptorTypeLink& r) {
        if (!r.present()) return {};
        if (r.type) return wrap_model(r.type);
        bc::TypeHandle h;require(bc::FactoryCore::get_primitive_type(*r.implicit,h,limits()));return wrap(std::move(h));
    }
    static native::TypeDescriptorProperties properties(const TypeDescriptor& d) {
        native::TypeDescriptorProperties p;p.kind=static_cast<native::Kind>(d.kind);p.name=d.name;p.bound=d.bound;
        p.base_type=link(d.base_type);p.discriminator_type=link(d.discriminator_type);p.element_type=link(d.element_type);p.key_element_type=link(d.key_element_type);return p;
    }
    static native::DescriptorConstructionOptions options(const TypeDescriptor& d) {return {ext(d.extensibility_kind),d.is_nested};}
    static TypeDescriptor project(const native::TypeDescriptorProperties& p,native::DescriptorConstructionOptions o) {
        TypeDescriptor d;d.kind=static_cast<TypeKind>(p.kind);d.name=p.name;d.bound=p.bound;d.base_type=link(p.base_type);
        d.discriminator_type=link(p.discriminator_type);d.element_type=link(p.element_type);d.key_element_type=link(p.key_element_type);
        d.extensibility_kind=ext(o.extensibility);d.is_nested=o.nested;return d;
    }
    static native::MemberDescriptorProperties properties(const MemberDescriptor& d) {
        native::MemberDescriptorProperties p;p.name=d.name;if(d.id!=MEMBER_ID_INVALID)p.id=d.id;p.type=link(d.type);
        if(!d.default_value.empty())p.default_value=d.default_value;
        p.index=d.index;p.label.assign(d.label.begin(),d.label.end());p.default_label=d.is_default_label;return p;
    }
    static native::MemberConstructionOptions options(const MemberDescriptor& d) {return {d.is_key,d.is_optional,d.is_must_understand,d.is_shared,action(d.try_construct_kind)};}
    static MemberDescriptor project(const native::MemberDescriptorProperties& p,native::MemberConstructionOptions o) {
        MemberDescriptor d;d.name=p.name;d.id=p.id.value_or(MEMBER_ID_INVALID);d.type=link(p.type);d.default_value=p.default_value.value_or("");d.index=p.index;
        for(const auto label:p.label) {
            if(label<(std::numeric_limits<std::int32_t>::min)() || label>(std::numeric_limits<std::int32_t>::max)()) throw native::UnsupportedDescriptorConstruction();
            d.label.push_back(static_cast<std::int32_t>(label));
        }
        d.is_default_label=p.default_label;d.is_key=o.key;d.is_optional=o.optional;d.is_must_understand=o.must_understand;d.is_shared=o.shared;d.try_construct_kind=action(o.try_construct);return d;
    }
    static native::AnnotationStringDescriptor& annotation(AnnotationDescriptor& d) {return d.value_;}
    static const native::AnnotationStringDescriptor& annotation(const AnnotationDescriptor& d) {return d.value_;}
};
template<class F> ReturnCode_t boundary(F&& f) noexcept {
    return code(bc::boundary([&]()->bc::Status {try {return f();} catch(const StatusError& e) {
        return bc::traditional::failure_status(e.code);
    }}));
}
template<class D> ReturnCode_t copy(D& out,const D* other) noexcept {
    if(!other)return RETCODE_BAD_PARAMETER;
    return boundary([&]{D next=*other;out=std::move(next);return bc::Status::Ok;});
}
template<class H> ReturnCode_t TypeQueries<H>::get_descriptor(TypeDescriptor& out) const noexcept {
    return boundary([&]{native::TypeDescriptorProperties p;native::DescriptorConstructionOptions o;const auto s=handle_->get_descriptor(p,o);
        if(s==bc::Status::Ok)out=Access::project(p,o);
        return s;});
}
template<class H> template<class F> ReturnCode_t TypeQueries<H>::member(DynamicTypeMemberRef& out,F&& f) const noexcept {
    return boundary([&]{bc::MemberRef next;const auto s=f(next);if(s==bc::Status::Ok)out=Access::wrap(std::move(next));return s;});
}
template<class H> ReturnCode_t TypeQueries<H>::get_member(DynamicTypeMemberRef& out,MemberId id) const noexcept {return member(out,[&](auto& v){return handle_->get_member(v,id);});}
template<class H> ReturnCode_t TypeQueries<H>::get_member_by_name(DynamicTypeMemberRef& out,const ObjectName& name) const noexcept {return member(out,[&](auto& v){return handle_->get_member_by_name(v,name);});}
template<class H> ReturnCode_t TypeQueries<H>::get_member_by_index(DynamicTypeMemberRef& out,std::uint32_t index) const noexcept {return member(out,[&](auto& v){return handle_->get_member_by_index(v,index);});}
template<class H> template<class N,class M,class F> ReturnCode_t TypeQueries<H>::members(M& out,F&& f) const noexcept {
    return boundary([&]{N values;const auto s=f(values);if(s!=bc::Status::Ok)return s;M next;
        for(auto& entry:values)next.emplace(entry.first,Access::wrap(std::move(entry.second)));
        out.swap(next);return s;});
}
template<class H> ReturnCode_t TypeQueries<H>::get_all_members(DynamicTypeMembersById& out) const noexcept {return members<bc::MembersById>(out,[&](auto& v){return handle_->get_all_members(v);});}
template<class H> ReturnCode_t TypeQueries<H>::get_all_members_by_name(DynamicTypeMembersByName& out) const noexcept {return members<bc::MembersByName>(out,[&](auto& v){return handle_->get_all_members_by_name(v);});}
template<class H> std::uint32_t TypeQueries<H>::get_annotation_count() const {
    if constexpr(std::is_same_v<H,bc::TypeHandle>)return count(handle_->get_annotation_count());
    else {std::size_t n=0;require(handle_->get_annotation_count(n));return count(n);}
}
template<class H> ReturnCode_t TypeQueries<H>::get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept {return code(handle_->get_annotation(Access::annotation(out),index));}
template<class H> ReturnCode_t TypeQueries<H>::compare(const DynamicTypeRef& other,bool& out) const noexcept {return code(handle_->equal_to(Access::get(other).get(),out));}
template<class H> ReturnCode_t verbatim(const H& h,VerbatimTextDescriptor& out,std::uint32_t index) noexcept {
    return boundary([&]{bc::VerbatimDescriptorValue v;const auto s=h->get_verbatim_text(v,index);
        if(s==bc::Status::Ok)out={std::move(v.placement),std::move(v.text)};
        return s;});
}
} // namespace preview_detail
inline ReturnCode_t TypeDescriptor::copy_from(const TypeDescriptor* other) noexcept {return preview_detail::copy(*this,other);}
inline ReturnCode_t TypeDescriptor::compare(const TypeDescriptor* other,bool& out) const noexcept {
    return preview_detail::boundary([&]{if(!other){out=false;return bc::Status::Ok;}using A=preview_detail::Access;
        const auto b=A::properties(*other);const auto o=A::options(*other);return bc::equal_type_descriptors(A::properties(*this),A::options(*this),&b,&o,out);});
}
inline ReturnCode_t TypeDescriptor::check_consistency(bool& out) const noexcept {return preview_detail::boundary([&]{return bc::check_type_descriptor(preview_detail::Access::properties(*this),preview_detail::Access::options(*this),out);});}
inline ReturnCode_t MemberDescriptor::copy_from(const MemberDescriptor* other) noexcept {return preview_detail::copy(*this,other);}
inline ReturnCode_t MemberDescriptor::compare(const MemberDescriptor* other,bool& out) const noexcept {
    return preview_detail::boundary([&]{if(!other){out=false;return bc::Status::Ok;}using A=preview_detail::Access;
        const auto b=A::properties(*other);const auto o=A::options(*other);return bc::equal_member_descriptors(A::properties(*this),A::options(*this),&b,&o,out);});
}
inline ReturnCode_t MemberDescriptor::check_consistency(TypeKind owner,bool adding,bool& out) const noexcept {return preview_detail::boundary([&]{return bc::check_member_descriptor(preview_detail::Access::properties(*this),preview_detail::Access::options(*this),static_cast<native::Kind>(owner),adding,out);});}
inline ReturnCode_t MemberDescriptor::check_consistency(bool& out) const noexcept {
    return preview_detail::boundary([&]{
        const auto p=preview_detail::Access::properties(*this);const auto o=preview_detail::Access::options(*this);
        // Table 55 kinds; alias behavior is that of its resolved base.
        for (auto kind:{native::Kind::Structure,native::Kind::Union,native::Kind::Annotation,native::Kind::Enum,native::Kind::Bitmask}) {
            const auto result=native::check_member_descriptor_properties(p,o,kind,true);
            if (result!=native::DescriptorPropertyCheck::Invalid) return bc::Status::Unsupported;
        }
        out=false;return bc::Status::Ok;
    });
}
inline ReturnCode_t MemberDescriptor::check_consistency(const DynamicTypeRef& owner,bool adding,bool& out) const noexcept {
    if (!owner) return RETCODE_BAD_PARAMETER;
    return preview_detail::boundary([&]{
        using C=native::DescriptorPropertyCheck;
        const auto p=preview_detail::Access::properties(*this);const auto o=preview_detail::Access::options(*this);
        const auto root=preview_detail::Access::get(owner)->model_type().resolve_alias();const auto kind=native::binding_kind(root.spec());
        const native::TypeView view(root);
        if (adding) {
            const auto local=native::check_member_descriptor_properties(p,o,kind,true);
            if (local==C::Unsupported) return bc::Status::Unsupported;
            if (local==C::Invalid || !native::permits_member_key(root.spec(),o)) {
                out=false;return bc::Status::Ok;
            }
            const auto plan=native::assess_member_insertion(view,p);
            if (plan.status==C::Unsupported) return bc::Status::Unsupported;
            out=plan.status==C::ValidSubset;return bc::Status::Ok;
        }
        const auto actual=view.get_member_by_index(index);
        if (!actual) {out=false;return bc::Status::Ok;}
        const auto result=native::check_existing_member_descriptor(*actual);
        if (result==C::Unsupported) return bc::Status::Unsupported;
        if (result==C::Invalid) {out=false;return bc::Status::Ok;}
        native::MemberDescriptorProperties properties;native::MemberConstructionOptions options;
        const auto rc=bc::DynamicTypeMember(*actual).get_descriptor(properties,options);
        if (rc!=bc::Status::Ok) return rc;
        return bc::equal_member_descriptors(p,o,&properties,&options,out);
    });
}
inline DynamicTypeRef AnnotationDescriptor::type() const {
    if(value_.is_contextual_builtin_projection())throw preview_detail::StatusError(RETCODE_UNSUPPORTED);
    return preview_detail::Access::wrap_model(value_.type_ref());
}
inline void AnnotationDescriptor::type(const DynamicTypeRef& value) {value_.set_type_ref(preview_detail::Access::link(value).type);}
inline ReturnCode_t VerbatimTextDescriptor::copy_from(const VerbatimTextDescriptor* other) noexcept {return preview_detail::copy(*this,other);}
inline ReturnCode_t VerbatimTextDescriptor::check_consistency(bool& out) const noexcept {return preview_detail::boundary([&]{return bc::check_verbatim_descriptor({placement,text},out);});}
inline ReturnCode_t DynamicType::get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept {return preview_detail::verbatim(handle_,out,index);}
namespace preview_detail {
// 선언 타입과 데이터가 동일한 선언 설명자 투영 및 출력 보존 규칙을 사용한다.
inline bc::Status project_member_descriptor(const bc::DynamicTypeMember& member,MemberDescriptor& out) {
    native::MemberDescriptorProperties properties;
    native::MemberConstructionOptions options;
    const auto status=member.get_descriptor(properties,options);
    if(status==bc::Status::Ok) out=Access::project(properties,options);
    return status;
}
}
inline ReturnCode_t DynamicTypeMember::get_descriptor(MemberDescriptor& out) const noexcept {
    return preview_detail::boundary([&]{return preview_detail::project_member_descriptor(*handle_,out);});
}
inline ReturnCode_t DynamicTypeMember::get_enum_literal_value(std::int32_t& out) const noexcept {
    return preview_detail::boundary([&]{native::EnumLiteral literal;const auto rc=handle_->get_enum_literal(literal);
        if(rc==bc::Status::Ok)out=literal.value;
        return rc;});
}
inline ReturnCode_t DynamicTypeMember::get_bit_flag_position(std::uint32_t& out) const noexcept {
    return preview_detail::boundary([&]{native::BitFlag flag;const auto rc=handle_->get_bit_flag(flag);
        if(rc==bc::Status::Ok)out=flag.position;
        return rc;});
}
inline ReturnCode_t DynamicTypeMember::get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept {return preview_detail::code(handle_->get_annotation(preview_detail::Access::annotation(out),index));}
inline ReturnCode_t DynamicTypeMember::get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept {return preview_detail::verbatim(handle_,out,index);}
inline ReturnCode_t DynamicTypeBuilder::add_member(const MemberDescriptor* member) noexcept {
    if(!member)return RETCODE_BAD_PARAMETER;
    return preview_detail::boundary([&]{return handle_->add_member(preview_detail::Access::properties(*member),preview_detail::Access::options(*member));});
}
inline ReturnCode_t DynamicTypeBuilder::add_enum_literal(const ObjectName& name,std::int32_t value,std::uint32_t index) noexcept {
    return preview_detail::boundary([&]{
        if (get_kind()!=TK_ENUM) return bc::Status::Precondition;
        return handle_->add_enum_literal(native::EnumLiteral{name,value},index);
    });
}
inline ReturnCode_t DynamicTypeBuilder::apply_annotation(const AnnotationDescriptor* d) noexcept {
    if(!d)return RETCODE_BAD_PARAMETER;
    return preview_detail::code(handle_->apply_annotation(preview_detail::Access::annotation(*d)));
}
inline ReturnCode_t DynamicTypeBuilder::apply_annotation_to_member(MemberId id,const AnnotationDescriptor* d) noexcept {
    if(!d)return RETCODE_BAD_PARAMETER;
    return preview_detail::code(handle_->apply_annotation_to_member(id,preview_detail::Access::annotation(*d)));
}
inline ReturnCode_t DynamicTypeBuilder::apply_annotation_to_enumerated_member(std::uint32_t index,const AnnotationDescriptor* d) noexcept {
    if(!d)return RETCODE_BAD_PARAMETER;
    return preview_detail::code(handle_->apply_annotation_to_enumerated_member(index,preview_detail::Access::annotation(*d)));
}
inline ReturnCode_t DynamicTypeBuilder::build(DynamicTypeRef& out) const noexcept {
    return preview_detail::boundary([&]{bc::TypeHandle h;const auto s=handle_->build(h);if(s==bc::Status::Ok)out=preview_detail::Access::wrap(std::move(h));return s;});
}
inline DynamicTypeRef DynamicTypeBuilder::build() const noexcept {DynamicTypeRef out;(void)build(out);return out;}
class DynamicTypeBuilderFactory final {
    using A=preview_detail::Access;
    template<class F> static DynamicTypeBuilderRef make(F&& f) noexcept {
        DynamicTypeBuilderRef out;(void)preview_detail::boundary([&]{bc::BuilderHandle h;const auto s=f(h);if(s==bc::Status::Ok)out=A::wrap(std::move(h));return s;});return out;
    }
public:
    static const DynamicTypeBuilderFactory* get_instance() noexcept {static const DynamicTypeBuilderFactory instance;return &instance;}
    static ReturnCode_t delete_instance() noexcept {return preview_detail::code(bc::FactoryCore::delete_instance());}
    static ReturnCode_t delete_type(DynamicTypeRef& type) noexcept {
        auto h=A::get(type);const auto s=bc::FactoryCore::delete_type(h);if(s==bc::Status::Ok && !h)type.reset();return preview_detail::code(s);
    }
    static DynamicTypeRef get_primitive_type(TypeKind kind) noexcept {
        DynamicTypeRef out;(void)preview_detail::boundary([&]{bc::TypeHandle h;const auto s=bc::FactoryCore::get_primitive_type(static_cast<native::Kind>(kind),h,preview_detail::limits());if(s==bc::Status::Ok)out=A::wrap(std::move(h));return s;});return out;
    }
    static DynamicTypeBuilderRef create_type(const TypeDescriptor* d) noexcept {return d?make([&](auto& h){return bc::FactoryCore::create_type(A::properties(*d),h,preview_detail::limits(),A::options(*d));}):DynamicTypeBuilderRef{};}
    static DynamicTypeBuilderRef create_type_copy(const DynamicTypeRef& t) noexcept {return make([&](auto& h){return bc::FactoryCore::create_type_copy(A::get(t),h,preview_detail::limits());});}
    // 지원 범위는 디코딩된 Complete 별칭, 구조체, 공용체, 익명 시퀀스·맵이다.
    // 의존성이나 메타데이터가 프로젝션 계약을 충족하지 못하면 nil을 반환한다.
    static DynamicTypeBuilderRef create_type_w_type_object(
            const type_object_preview::CompleteTypeObject& object,
            const type_object_preview::CompleteDependencies& dependencies={}) noexcept {
        return create_type_w_type_object(object,dependencies,{});
    }
    static DynamicTypeBuilderRef create_type_w_type_object(
            const type_object_preview::CompleteTypeObject& object,
            const type_object_preview::CompleteDependencies& dependencies,
            const type_object_preview::CompleteComponents& components) noexcept {
        return make([&](auto& out) {
            const auto limits=preview_detail::limits();
            const auto ref=native::CompleteObjectImport::import(object,dependencies,limits,components);
            return bc::FactoryCore::create_type_copy(ref,out,limits);
        });
    }
    // 디코딩된 SCC의 특정 루트를 고르는 프리뷰 확장.
    static DynamicTypeBuilderRef create_type_from_complete_component(
            const type_object_preview::CompleteComponentMemberId& root,
            const type_object_preview::CompleteComponents& components,
            const type_object_preview::CompleteDependencies& dependencies={}) noexcept {
        return make([&](auto& out) {
            const auto limits=preview_detail::limits();
            const auto ref=native::CompleteObjectImport::import_component(root,components,dependencies,limits);
            return bc::FactoryCore::create_type_copy(ref,out,limits);
        });
    }
    static DynamicTypeBuilderRef create_string_type(std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_string_type(bound,h,preview_detail::limits());});}
    static DynamicTypeBuilderRef create_wstring_type(std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_wstring_type(bound,h,preview_detail::limits());});}
    static DynamicTypeBuilderRef create_sequence_type(const DynamicTypeRef& element,std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_sequence_type(A::get(element),bound,h,preview_detail::limits());});}
    static DynamicTypeBuilderRef create_array_type(const DynamicTypeRef& element,const BoundSeq& bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_array_type(A::get(element),bound,h,preview_detail::limits());});}
    static DynamicTypeBuilderRef create_map_type(const DynamicTypeRef& key,const DynamicTypeRef& element,std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_map_type(A::get(key),A::get(element),bound,h,preview_detail::limits());});}
    // Annex C URI/document entry points share the configured frontend with
    // Modern TypeProvider. In the absence of a frontend, return nil; do
    // not manufacture a type or silently treat the document as another format.
    static DynamicTypeBuilderRef create_type_w_uri(const std::string& uri,const std::string& name,const IncludePathSeq& paths) noexcept {
        return make([&](auto& h){const auto ref=native::ExternalTypeLoading::load_named_uri(uri,name,paths);
            return bc::FactoryCore::create_type_copy(ref,h,preview_detail::limits());});
    }
    static DynamicTypeBuilderRef create_type_w_document(const std::string& document,const std::string& name,const IncludePathSeq& paths) noexcept {
        return make([&](auto& h){const auto ref=native::ExternalTypeLoading::load_named_document(document,name,paths);
            return bc::FactoryCore::create_type_copy(ref,h,preview_detail::limits());});
    }
    // Explicit SMART DDS preview extension. Existing Annex C signatures and
    // nil-on-failure policy remain; this path never touches the global provider.
    // Parser, named selection and existing import validation steps share the
    // supplied budget; full import allocation/peak accounting remains open.
    static DynamicTypeBuilderRef create_type_w_uri_from(const native::TypeParser& parser,
            std::string_view uri,std::string_view name,const native::TypeParseOptions& options,
            native::OperationBudget& budget,native::ParseFailure* failure=nullptr) noexcept {
        return make([&](auto& out){
            native::ParsedTypeDocument result;
            const auto st=parser.load_uri(uri,options,budget,result,failure);
            if(st!=native::Status::Ok)return bc::common_status(st);
            native::TypeRef ref;
            const auto selected=native::ExternalTypeLoading::take_named(std::move(result.roots),name,budget,ref);
            if(selected!=native::Status::Ok)return bc::common_status(selected);
            return bc::FactoryCore::create_type_copy(ref,out,preview_detail::limits(),budget);
        });
    }
    static DynamicTypeBuilderRef create_type_w_document_from(const native::TypeParser& parser,
            const native::ParserSourceText& source,std::string_view name,const native::TypeParseOptions& options,
            native::OperationBudget& budget,native::ParseFailure* failure=nullptr) noexcept {
        return make([&](auto& out){
            native::ParsedTypeDocument result;
            const auto st=parser.load_document(source,options,budget,result,failure);
            if(st!=native::Status::Ok)return bc::common_status(st);
            native::TypeRef ref;
            const auto selected=native::ExternalTypeLoading::take_named(std::move(result.roots),name,budget,ref);
            if(selected!=native::Status::Ok)return bc::common_status(selected);
            return bc::FactoryCore::create_type_copy(ref,out,preview_detail::limits(),budget);
        });
    }
    static DynamicTypeBuilderRef create_bitmask_type(std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_bitmask_type(bound,h,preview_detail::limits());});}
private:
    DynamicTypeBuilderFactory()=default;
};
} // namespace dds::xtypes::traditional
