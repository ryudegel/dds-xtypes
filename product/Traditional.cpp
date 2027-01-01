// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingCalls.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
namespace dds::xtypes::traditional {
namespace bc=native::binding_candidate;
namespace preview_detail {
inline native::ArenaLimits limits() {return {{4096,32768},3000000};}
inline ReturnCode_t code(bc::Status s) noexcept {return bc::traditional::return_code(s);}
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
template<class Handle> class TypeQueries : public std::conditional_t<std::is_same_v<Handle,bc::TypeHandle>,DynamicType,DynamicTypeBuilder> {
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
AnnotationDescriptor::AnnotationDescriptor():value_(std::make_unique<native::AnnotationStringDescriptor>()){}
AnnotationDescriptor::~AnnotationDescriptor()=default;
AnnotationDescriptor::AnnotationDescriptor(const AnnotationDescriptor& src)
    :value_(std::make_unique<native::AnnotationStringDescriptor>(*src.value_)){}
AnnotationDescriptor& AnnotationDescriptor::operator=(const AnnotationDescriptor& src){
    if(this!=&src) { AnnotationDescriptor copy(src); value_.swap(copy.value_); }
    return *this;
}
ReturnCode_t AnnotationDescriptor::get_value(ObjectName& out,const ObjectName& key) const noexcept {return preview_detail::code(bc::get_annotation_value(value_.get(),&out,key));}
ReturnCode_t AnnotationDescriptor::get_all_value(Parameters& out) const noexcept {return preview_detail::code(bc::get_all_annotation_values(value_.get(),&out));}
ReturnCode_t AnnotationDescriptor::set_value(const ObjectName& key,const ObjectName& value) noexcept {return preview_detail::code(bc::set_annotation_value(value_.get(),key,value));}
ReturnCode_t AnnotationDescriptor::copy_from(const AnnotationDescriptor* other) noexcept {return preview_detail::code(bc::copy_annotation_descriptor(value_.get(),other?other->value_.get():nullptr));}
ReturnCode_t AnnotationDescriptor::compare(const AnnotationDescriptor* other,bool& out) const noexcept {return preview_detail::code(bc::equal_annotation_descriptors(*value_,other?other->value_.get():nullptr,out));}
ReturnCode_t AnnotationDescriptor::check_consistency(bool& out) const noexcept {return preview_detail::code(bc::check_annotation_descriptor(*value_,out));}
class DynamicTypeImpl final : public preview_detail::TypeQueries<bc::TypeHandle> {
public:
    std::uint32_t get_verbatim_text_count() const {return preview_detail::count(handle_->get_verbatim_text_count());}
    ReturnCode_t get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept;
private:
    friend struct preview_detail::Access;
    explicit DynamicTypeImpl(bc::TypeHandle h):TypeQueries(std::move(h)) {}
};
class DynamicTypeMemberImpl final : public DynamicTypeMember {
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
    ReturnCode_t compare(const DynamicTypeMemberRef& other,bool& out) const noexcept {return preview_detail::code(handle_->equal_to(other?static_cast<const DynamicTypeMemberImpl&>(*other).handle_.get():nullptr,out));}
    bool equals(const DynamicTypeMemberRef& other) const {bool out=false;const auto rc=compare(other,out);if(rc) throw preview_detail::StatusError(rc);return out;}
private:
    friend struct preview_detail::Access;
    DynamicTypeMemberImpl(const DynamicTypeMemberImpl&)=delete;
    DynamicTypeMemberImpl& operator=(const DynamicTypeMemberImpl&)=delete;
    explicit DynamicTypeMemberImpl(bc::MemberRef h):handle_(std::move(h)) {}
    bc::MemberRef handle_;
};
class DynamicTypeBuilderImpl final : public preview_detail::TypeQueries<bc::BuilderHandle> {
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
    explicit DynamicTypeBuilderImpl(bc::BuilderHandle h):TypeQueries(std::move(h)) {}
};
namespace preview_detail {
struct Access {
    // 내부 importer/interop 호출은 wrapper의 shared_ptr 멤버 주소 대신
    // 같은 immutable snapshot의 소유 참조를 받아 wrapper 수명에 묶이지 않는다.
    static bc::TypeHandle get(const DynamicTypeRef& r) {return r?static_cast<const DynamicTypeImpl&>(*r).handle_:bc::TypeHandle{};}
    static DynamicTypeRef wrap(bc::TypeHandle h) {return h?DynamicTypeRef(new DynamicTypeImpl(std::move(h))):DynamicTypeRef{};}
    // Descriptor and interop projections retain the same native snapshot.
    static DynamicTypeRef wrap_model(native::TypeRef ref) {
        return ref?wrap(std::make_shared<const bc::DynamicType>(std::move(ref))):DynamicTypeRef{};
    }
    static DynamicTypeBuilderRef wrap(bc::BuilderHandle h) {return h?DynamicTypeBuilderRef(new DynamicTypeBuilderImpl(std::move(h))):DynamicTypeBuilderRef{};}
    static DynamicTypeMemberRef wrap(bc::MemberRef h) {return h?DynamicTypeMemberRef(new DynamicTypeMemberImpl(std::move(h))):DynamicTypeMemberRef{};}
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
    static native::AnnotationStringDescriptor& annotation(AnnotationDescriptor& d) {return *d.value_;}
    static const native::AnnotationStringDescriptor& annotation(const AnnotationDescriptor& d) {return *d.value_;}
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
ReturnCode_t TypeDescriptor::copy_from(const TypeDescriptor* other) noexcept {return preview_detail::copy(*this,other);}
ReturnCode_t TypeDescriptor::compare(const TypeDescriptor* other,bool& out) const noexcept {
    return preview_detail::boundary([&]{if(!other){out=false;return bc::Status::Ok;}using A=preview_detail::Access;
        const auto b=A::properties(*other);const auto o=A::options(*other);return bc::equal_type_descriptors(A::properties(*this),A::options(*this),&b,&o,out);});
}
ReturnCode_t TypeDescriptor::check_consistency(bool& out) const noexcept {return preview_detail::boundary([&]{return bc::check_type_descriptor(preview_detail::Access::properties(*this),preview_detail::Access::options(*this),out);});}
ReturnCode_t MemberDescriptor::copy_from(const MemberDescriptor* other) noexcept {return preview_detail::copy(*this,other);}
ReturnCode_t MemberDescriptor::compare(const MemberDescriptor* other,bool& out) const noexcept {
    return preview_detail::boundary([&]{if(!other){out=false;return bc::Status::Ok;}using A=preview_detail::Access;
        const auto b=A::properties(*other);const auto o=A::options(*other);return bc::equal_member_descriptors(A::properties(*this),A::options(*this),&b,&o,out);});
}
ReturnCode_t MemberDescriptor::check_consistency(TypeKind owner,bool adding,bool& out) const noexcept {return preview_detail::boundary([&]{return bc::check_member_descriptor(preview_detail::Access::properties(*this),preview_detail::Access::options(*this),static_cast<native::Kind>(owner),adding,out);});}
ReturnCode_t MemberDescriptor::check_consistency(bool& out) const noexcept {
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
ReturnCode_t MemberDescriptor::check_consistency(const DynamicTypeRef& owner,bool adding,bool& out) const noexcept {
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
DynamicTypeRef AnnotationDescriptor::type() const {
    if(value_->is_contextual_builtin_projection())throw preview_detail::StatusError(RETCODE_UNSUPPORTED);
    return preview_detail::Access::wrap_model(value_->type_ref());
}
void AnnotationDescriptor::type(const DynamicTypeRef& value) {value_->set_type_ref(preview_detail::Access::link(value).type);}
ReturnCode_t VerbatimTextDescriptor::copy_from(const VerbatimTextDescriptor* other) noexcept {return preview_detail::copy(*this,other);}
ReturnCode_t VerbatimTextDescriptor::check_consistency(bool& out) const noexcept {return preview_detail::boundary([&]{return bc::check_verbatim_descriptor({placement,text},out);});}
ReturnCode_t DynamicTypeImpl::get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept {return preview_detail::verbatim(handle_,out,index);}
namespace preview_detail {
// 선언 타입과 데이터가 동일한 선언 설명자 투영 및 출력 보존 규칙을 사용한다.
bc::Status project_member_descriptor(const bc::DynamicTypeMember& member,MemberDescriptor& out) {
    native::MemberDescriptorProperties properties;
    native::MemberConstructionOptions options;
    const auto status=member.get_descriptor(properties,options);
    if(status==bc::Status::Ok) out=Access::project(properties,options);
    return status;
}
}
ReturnCode_t DynamicTypeMemberImpl::get_descriptor(MemberDescriptor& out) const noexcept {
    return preview_detail::boundary([&]{return preview_detail::project_member_descriptor(*handle_,out);});
}
ReturnCode_t DynamicTypeMemberImpl::get_enum_literal_value(std::int32_t& out) const noexcept {
    return preview_detail::boundary([&]{native::EnumLiteral literal;const auto rc=handle_->get_enum_literal(literal);
        if(rc==bc::Status::Ok)out=literal.value;
        return rc;});
}
ReturnCode_t DynamicTypeMemberImpl::get_bit_flag_position(std::uint32_t& out) const noexcept {
    return preview_detail::boundary([&]{native::BitFlag flag;const auto rc=handle_->get_bit_flag(flag);
        if(rc==bc::Status::Ok)out=flag.position;
        return rc;});
}
ReturnCode_t DynamicTypeMemberImpl::get_annotation(AnnotationDescriptor& out,std::uint32_t index) const noexcept {return preview_detail::code(handle_->get_annotation(preview_detail::Access::annotation(out),index));}
ReturnCode_t DynamicTypeMemberImpl::get_verbatim_text(VerbatimTextDescriptor& out,std::uint32_t index) const noexcept {return preview_detail::verbatim(handle_,out,index);}
ReturnCode_t DynamicTypeBuilderImpl::add_member(const MemberDescriptor* member) noexcept {
    if(!member)return RETCODE_BAD_PARAMETER;
    return preview_detail::boundary([&]{return handle_->add_member(preview_detail::Access::properties(*member),preview_detail::Access::options(*member));});
}
ReturnCode_t DynamicTypeBuilderImpl::add_enum_literal(const ObjectName& name,std::int32_t value,std::uint32_t index) noexcept {
    return preview_detail::boundary([&]{
        if (get_kind()!=TK_ENUM) return bc::Status::Precondition;
        return handle_->add_enum_literal(native::EnumLiteral{name,value},index);
    });
}
ReturnCode_t DynamicTypeBuilderImpl::apply_annotation(const AnnotationDescriptor* d) noexcept {
    if(!d)return RETCODE_BAD_PARAMETER;
    return preview_detail::code(handle_->apply_annotation(preview_detail::Access::annotation(*d)));
}
ReturnCode_t DynamicTypeBuilderImpl::apply_annotation_to_member(MemberId id,const AnnotationDescriptor* d) noexcept {
    if(!d)return RETCODE_BAD_PARAMETER;
    return preview_detail::code(handle_->apply_annotation_to_member(id,preview_detail::Access::annotation(*d)));
}
ReturnCode_t DynamicTypeBuilderImpl::apply_annotation_to_enumerated_member(std::uint32_t index,const AnnotationDescriptor* d) noexcept {
    if(!d)return RETCODE_BAD_PARAMETER;
    return preview_detail::code(handle_->apply_annotation_to_enumerated_member(index,preview_detail::Access::annotation(*d)));
}
ReturnCode_t DynamicTypeBuilderImpl::build(DynamicTypeRef& out) const noexcept {
    return preview_detail::boundary([&]{bc::TypeHandle h;const auto s=handle_->build(h);if(s==bc::Status::Ok)out=preview_detail::Access::wrap(std::move(h));return s;});
}
DynamicTypeRef DynamicTypeBuilderImpl::build() const noexcept {DynamicTypeRef out;(void)build(out);return out;}
namespace {
    using A=preview_detail::Access;
    template<class F> static DynamicTypeBuilderRef make(F&& f) noexcept {
        DynamicTypeBuilderRef out;(void)preview_detail::boundary([&]{bc::BuilderHandle h;const auto s=f(h);if(s==bc::Status::Ok)out=A::wrap(std::move(h));return s;});return out;
    }
}
    const DynamicTypeBuilderFactory* DynamicTypeBuilderFactory::get_instance() noexcept {static const DynamicTypeBuilderFactory instance;return &instance;}
    ReturnCode_t DynamicTypeBuilderFactory::delete_instance() noexcept {return preview_detail::code(bc::FactoryCore::delete_instance());}
    ReturnCode_t DynamicTypeBuilderFactory::delete_type(DynamicTypeRef& type) noexcept {
        auto h=A::get(type);const auto s=bc::FactoryCore::delete_type(h);if(s==bc::Status::Ok && !h)type.reset();return preview_detail::code(s);
    }
    DynamicTypeRef DynamicTypeBuilderFactory::get_primitive_type(TypeKind kind) noexcept {
        DynamicTypeRef out;(void)preview_detail::boundary([&]{bc::TypeHandle h;const auto s=bc::FactoryCore::get_primitive_type(static_cast<native::Kind>(kind),h,preview_detail::limits());if(s==bc::Status::Ok)out=A::wrap(std::move(h));return s;});return out;
    }
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type(const TypeDescriptor* d) noexcept {return d?make([&](auto& h){return bc::FactoryCore::create_type(A::properties(*d),h,preview_detail::limits(),A::options(*d));}):DynamicTypeBuilderRef{};}
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_copy(const DynamicTypeRef& t) noexcept {return make([&](auto& h){return bc::FactoryCore::create_type_copy(A::get(t),h,preview_detail::limits());});}
    // 지원 범위는 디코딩된 Complete 별칭, 구조체, 공용체, 익명 시퀀스·맵이다.
    // 의존성이나 메타데이터가 프로젝션 계약을 충족하지 못하면 nil을 반환한다.
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_w_type_object(
            const type_object_preview::CompleteTypeObject& object,
            const type_object_preview::CompleteDependencies& dependencies) noexcept {
        return create_type_w_type_object(object,dependencies,{});
    }
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_w_type_object(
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
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_from_complete_component(
            const type_object_preview::CompleteComponentMemberId& root,
            const type_object_preview::CompleteComponents& components,
            const type_object_preview::CompleteDependencies& dependencies) noexcept {
        return make([&](auto& out) {
            const auto limits=preview_detail::limits();
            const auto ref=native::CompleteObjectImport::import_component(root,components,dependencies,limits);
            return bc::FactoryCore::create_type_copy(ref,out,limits);
        });
    }
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_string_type(std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_string_type(bound,h,preview_detail::limits());});}
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_wstring_type(std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_wstring_type(bound,h,preview_detail::limits());});}
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_sequence_type(const DynamicTypeRef& element,std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_sequence_type(A::get(element),bound,h,preview_detail::limits());});}
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_array_type(const DynamicTypeRef& element,const BoundSeq& bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_array_type(A::get(element),bound,h,preview_detail::limits());});}
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_map_type(const DynamicTypeRef& key,const DynamicTypeRef& element,std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_map_type(A::get(key),A::get(element),bound,h,preview_detail::limits());});}
    // Annex C URI/document entry points share the configured frontend with
    // Modern TypeProvider. In the absence of a frontend, return nil; do
    // not manufacture a type or silently treat the document as another format.
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_w_uri(const std::string& uri,const std::string& name,const IncludePathSeq& paths) noexcept {
        return make([&](auto& h){const auto ref=native::ExternalTypeLoading::load_named_uri(uri,name,paths);
            return bc::FactoryCore::create_type_copy(ref,h,preview_detail::limits());});
    }
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_w_document(const std::string& document,const std::string& name,const IncludePathSeq& paths) noexcept {
        return make([&](auto& h){const auto ref=native::ExternalTypeLoading::load_named_document(document,name,paths);
            return bc::FactoryCore::create_type_copy(ref,h,preview_detail::limits());});
    }
    // Explicit XTypes preview extension. Existing Annex C signatures and
    // nil-on-failure policy remain; this path never touches the global provider.
    // Parser, named selection and existing import validation steps share the
    // supplied budget; full import allocation/peak accounting remains open.
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_w_uri_from(const native::TypeParser& parser,
            std::string_view uri,std::string_view name,const native::TypeParseOptions& options,
            native::OperationBudget& budget,native::ParseFailure* failure) noexcept {
        return make([&](auto& out){
            native::TypeRef ref;
            const auto selected=parser.load_named_uri(uri,name,options,budget,ref,failure);
            if(selected!=native::Status::Ok)return bc::common_status(selected);
            return bc::FactoryCore::create_type_copy(ref,out,preview_detail::limits(),budget);
        });
    }
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_type_w_document_from(const native::TypeParser& parser,
            const native::ParserSourceText& source,std::string_view name,const native::TypeParseOptions& options,
            native::OperationBudget& budget,native::ParseFailure* failure) noexcept {
        return make([&](auto& out){
            native::TypeRef ref;
            const auto selected=parser.load_named_document(source,name,options,budget,ref,failure);
            if(selected!=native::Status::Ok)return bc::common_status(selected);
            return bc::FactoryCore::create_type_copy(ref,out,preview_detail::limits(),budget);
        });
    }
    DynamicTypeBuilderRef DynamicTypeBuilderFactory::create_bitmask_type(std::uint32_t bound) noexcept {return make([&](auto& h){return bc::FactoryCore::create_bitmask_type(bound,h,preview_detail::limits());});}
}
namespace dds::xtypes::traditional {
namespace preview_detail {
struct DataCodecAccess;

// allocate_shared releases this storage only after the final weak reference.
// Keep raw, unconstructed slots on the freeing thread, never a live facade.
template<class T> struct LoanAllocator {
    using value_type=T;
    LoanAllocator() noexcept=default;
    template<class U> LoanAllocator(const LoanAllocator<U>&) noexcept {}
    template<class U> bool operator==(const LoanAllocator<U>&) const noexcept{return true;}
    template<class U> bool operator!=(const LoanAllocator<U>&) const noexcept{return false;}

    T* allocate(std::size_t n){
        if(n==1 && !closed){
            auto& pool=local();
            if(pool.count)return pool.slots[--pool.count];
        }
        return std::allocator<T>{}.allocate(n);
    }
    void deallocate(T* p,std::size_t n) noexcept {
        if(n==1 && !closed){
            auto& pool=local();
            if(pool.count<4){pool.slots[pool.count++]=p;return;}
        }
        std::allocator<T>{}.deallocate(p,n);
    }
private:
    // A different thread or a later TLS destructor can drop the last weak_ptr.
    inline static thread_local bool closed=false;
    struct Cache {
        T* slots[4]{};
        std::size_t count=0;
        ~Cache(){
            closed=true;
            while(count)std::allocator<T>{}.deallocate(slots[--count],1);
        }
    };
    static Cache& local() noexcept {static thread_local Cache pool;return pool;}
};
}
class DynamicDataImpl final : public DynamicData {
public:
    static ReturnCode_t create(const DynamicTypeRef& type,DynamicDataRef& out,
                               native::DataBindingOptions options={}) noexcept {
        if(!type) return RETCODE_BAD_PARAMETER;
        try {
            native::OperationBudget budget(options.work);
            // 네이티브 후보가 성공한 뒤에만 PSM 래퍼를 만들고 출력에 발행한다.
            native::BindingDataReference candidate;
            const auto status=native::BindingDataReference::create(
                preview_detail::Access::get(type)->model_type(),options.storage,budget,candidate);
            if(status!=native::Status::Ok) return code(status);
            auto next=make_result(options,budget,std::move(candidate));
            out=std::move(next);
            return RETCODE_OK;
        } catch(const preview_detail::StatusError& e) {return e.code;}
          catch(const std::bad_alloc&) {return RETCODE_OUT_OF_RESOURCES;}
          catch(...) {return RETCODE_ERROR;}
    }
    // 정확한 kind의 getter/setter, 실패 시 기존 값/출력 보존.
#define XTYPES_TR_VALUE(N,T,K) \
    ReturnCode_t get_##N##_value(T& out,MemberId id) const noexcept { \
        return read_exact<native::Kind::K>(id,out);} \
    ReturnCode_t set_##N##_value(MemberId id,T value) noexcept { \
        native::OperationBudget budget(options_.work);return code(native::binding_write<T,native::Kind::K>(ref_,id,value,budget));}
    XTYPES_TR_VALUE(boolean,bool,Boolean)
    XTYPES_TR_VALUE(byte,std::uint8_t,Byte)
    XTYPES_TR_VALUE(int8,std::int8_t,Int8)
    XTYPES_TR_VALUE(uint8,std::uint8_t,UInt8)
    XTYPES_TR_VALUE(int16,std::int16_t,Int16)
    XTYPES_TR_VALUE(uint16,std::uint16_t,UInt16)
    XTYPES_TR_VALUE(int32,std::int32_t,Int32)
    XTYPES_TR_VALUE(uint32,std::uint32_t,UInt32)
    XTYPES_TR_VALUE(int64,std::int64_t,Int64)
    XTYPES_TR_VALUE(uint64,std::uint64_t,UInt64)
    XTYPES_TR_VALUE(float32,float,Float32)
    XTYPES_TR_VALUE(float64,double,Float64)
    // NaN payload와 host에서 정확히 표현할 수 없는 값은 Binary128으로 접근한다.
    XTYPES_TR_VALUE(float128,long double,Float128)
    XTYPES_TR_VALUE(float128,native::Binary128,Float128)
    XTYPES_TR_VALUE(char8,char,Char8)
    XTYPES_TR_VALUE(char16,char16_t,Char16)
#undef XTYPES_TR_VALUE
    // Annex C 복수형 함수명을 유지하는 owning vector preview.
    // 최종 DDS XxxSeq ABI 및 promotion은 S05/S08 검증 후 별도 확정한다.
    // @param out 성공 시 교체되는 출력 vector; @param id 선언 멤버 또는 MEMBER_ID_INVALID(self).
    // @return 형식/권한/범위/예산 오류는 기존 ReturnCode로 변환하고 원본 및 출력을 보존한다.
#define XTYPES_TR_VALUES(N,T,K) \
    ReturnCode_t get_##N##_values(std::vector<T>& out,MemberId id) const noexcept { \
        native::OperationBudget budget(options_.work);return code(ref_.read_typed_values<T,native::Kind::K>(id,out,budget));} \
    ReturnCode_t set_##N##_values(MemberId id,const std::vector<T>& value) noexcept { \
        native::OperationBudget budget(options_.work);return code(ref_.write_typed_values<T,native::Kind::K>(id,value,budget));}
    XTYPES_TR_VALUES(boolean,bool,Boolean)
    XTYPES_TR_VALUES(byte,std::uint8_t,Byte)
    XTYPES_TR_VALUES(int8,std::int8_t,Int8)
    XTYPES_TR_VALUES(uint8,std::uint8_t,UInt8)
    XTYPES_TR_VALUES(int16,std::int16_t,Int16)
    XTYPES_TR_VALUES(uint16,std::uint16_t,UInt16)
    XTYPES_TR_VALUES(int32,std::int32_t,Int32)
    XTYPES_TR_VALUES(uint32,std::uint32_t,UInt32)
    XTYPES_TR_VALUES(int64,std::int64_t,Int64)
    XTYPES_TR_VALUES(uint64,std::uint64_t,UInt64)
    XTYPES_TR_VALUES(float32,float,Float32)
    XTYPES_TR_VALUES(float64,double,Float64)
    XTYPES_TR_VALUES(float128,native::Binary128,Float128)
    XTYPES_TR_VALUES(float128,long double,Float128)
    XTYPES_TR_VALUES(char8,char,Char8)
    XTYPES_TR_VALUES(char16,char16_t,Char16)
    XTYPES_TR_VALUES(string,std::string,String8)
    XTYPES_TR_VALUES(wstring,std::u16string,String16)
#undef XTYPES_TR_VALUES
    // 소유 문자열 preview: 표준 char*& / wchar_t allocator 계약과 구분.
    ReturnCode_t get_string_value(std::string& out,MemberId id) const noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_read(ref_,id,out,budget));
    }
    ReturnCode_t set_string_value(MemberId id,const std::string& value) noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_write(ref_,id,value,budget));
    }
    ReturnCode_t get_wstring_value(std::u16string& out,MemberId id) const noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_read(ref_,id,out,budget));
    }
    ReturnCode_t set_wstring_value(MemberId id,const std::u16string& value) noexcept {
        native::OperationBudget budget(options_.work);return code(native::binding_write(ref_,id,value,budget));
    }
    // 선언과 표본 원소 모두 동일한 frozen type snapshot을 유지한다.
    ReturnCode_t get_descriptor(MemberDescriptor& out,MemberId id) const noexcept {
        native::OperationBudget budget(options_.work);std::optional<native::MemberView> view;
        const auto status=ref_.describe(id,view,budget);
        if(status==native::Status::Unsupported){
            native::BindingDataReference::ElementDescriptor element{};
            auto st=ref_.describe_element(id,element,budget);
            if(st!=native::Status::Ok)return code(st);
            st=budget.charge(1,1,sizeof(DynamicTypeImpl)+sizeof(bc::DynamicType));
            if(st!=native::Status::Ok)return code(st);
            return preview_detail::boundary([&]{
                MemberDescriptor next;
                next.id=id;next.index=element.index;
                next.type=preview_detail::Access::wrap_model(element.type);
                next.try_construct_kind=preview_detail::action(element.flags.try_construct);
                next.is_shared=element.flags.external;
                out=std::move(next);return bc::Status::Ok;
            });
        }
        if(status!=native::Status::Ok) return code(status);
        return preview_detail::boundary([&]{
            if(!view->get_id()){
                // Separate discriminator selectors are local to a sample. Keep
                // the declaration ID unset even if branch ID zero is in use.
                const auto descriptor=view->get_descriptor();
                const auto& disc=std::get<native::DiscriminatorDescriptor>(descriptor.definition);
                MemberDescriptor next;
                next.name=view->get_name();
                next.type=preview_detail::Access::wrap_model(view->get_type());
                next.is_key=disc.effective_key;
                next.try_construct_kind=preview_detail::action(disc.try_construct);
                out=std::move(next);return bc::Status::Ok;
            }
            return preview_detail::project_member_descriptor(bc::DynamicTypeMember(*view),out);
        });
    }
    // Annex C, 7.5.2.11.2. A sample uses its frozen declaration or element
    // descriptor. Never change the shared type, manufacture an absent value,
    // or accept an override that would disagree with the codec.
    ReturnCode_t set_descriptor(MemberId id,const MemberDescriptor& value) noexcept {
        if(!ref_.writable())return RETCODE_PRECONDITION_NOT_MET;
        MemberDescriptor current;
        const auto rc=get_descriptor(current,id);
        if(rc!=RETCODE_OK)return rc;
        // A local discriminator selector need not be the declaration ID.
        if(!value.type || value.id!=current.id)return RETCODE_BAD_PARAMETER;
        bool equal=false;
        const auto compared=current.compare(&value,equal);
        if(compared!=RETCODE_OK)return compared;
        return equal?RETCODE_OK:RETCODE_PRECONDITION_NOT_MET;
    }
    ReturnCode_t set_descriptor(MemberId id,const MemberDescriptor* value) noexcept {
        return value?set_descriptor(id,*value):RETCODE_BAD_PARAMETER;
    }
    // 명시 preview: map의 새 key를 조회 API와 분리한다.
    ReturnCode_t insert_map_value(const native::MapKey& key,const native::ValueInput& value) noexcept {
        native::OperationBudget budget(options_.work);return code(ref_.insert_map(key,value,budget));
    }
    DynamicTypeRef get_type() const {
        native::OperationBudget budget(options_.work);
        native::TypeRef type;require(ref_.view_type(type));
        require(budget.charge(1,1,sizeof(DynamicTypeImpl)+sizeof(bc::DynamicType)));
        try {return preview_detail::Access::wrap_model(std::move(type));}
        catch(const std::bad_alloc&){throw preview_detail::StatusError(RETCODE_OUT_OF_RESOURCES);}
    }
    bool equals(const DynamicDataRef& other) const {
        if(!other)return false;
        native::OperationBudget budget(options_.work);bool equal=false;
        require(ref_.equals(static_cast<DynamicDataImpl&>(*other).ref_,equal,budget));return equal;
    }
    ReturnCode_t clear_all_values() noexcept {
        native::OperationBudget budget(options_.work);
        return code(ref_.clear(native::ClearMode::All,native::BindingDataReference::self_id,budget));
    }
    ReturnCode_t clear_nonkey_values() noexcept {
        native::OperationBudget budget(options_.work);
        return code(ref_.clear(native::ClearMode::NonKey,native::BindingDataReference::self_id,budget));
    }
    ReturnCode_t clear_value(MemberId id) noexcept {
        native::OperationBudget budget(options_.work);
        return code(ref_.clear(native::ClearMode::Value,id,budget));
    }
    MemberId get_member_id_by_name(const ObjectName& name) const {
        native::OperationBudget budget(options_.work);MemberId id{};
        require(ref_.member_by_name(name,id,budget));return id;
    }
    MemberId get_member_id_at_index(std::uint32_t index) const {
        native::OperationBudget budget(options_.work);MemberId id{};
        require(ref_.member_by_index(index,id,budget));return id;
    }
    std::uint32_t get_item_count() const {
        native::OperationBudget budget(options_.work);std::size_t count=0;
        require(ref_.item_count(count,budget));return preview_detail::count(count);
    }
    // Annex C 복합 조회의 owning shared_ptr preview. 반환값은 loan이 아닌 독립 사본이다.
    ReturnCode_t get_complex_value(DynamicDataRef& out,MemberId id) const noexcept {
        try {
            native::OperationBudget budget(options_.work);
            native::BindingDataReference candidate;
            const auto status=ref_.read_complex_copy(id,budget,candidate);
            if(status!=native::Status::Ok) return code(status);
            auto next=make_result(options_,budget,std::move(candidate));
            out=std::move(next);
            return RETCODE_OK;
        } catch(const preview_detail::StatusError& e) {return e.code;}
          catch(const std::bad_alloc&) {return RETCODE_OUT_OF_RESOURCES;}
          catch(...) {return RETCODE_ERROR;}
    }
    // 복합 입력의 owner 또는 loan 권한을 이전하지 않고 대상에 확인된 사본만 발행한다.
    ReturnCode_t set_complex_value(MemberId id,const DynamicDataRef& source) noexcept {
        if(!source)return RETCODE_BAD_PARAMETER;
        native::OperationBudget budget(options_.work);
        return code(ref_.write_complex_copy(id,static_cast<DynamicDataImpl&>(*source).ref_,budget));
    }
    DynamicDataRef loan_value(MemberId id) {
        native::OperationBudget budget(options_.work);
        auto next=make_loan(options_,budget);
        const auto status=ref_.loan(id,native::LoanMode::ReadWrite,static_cast<DynamicDataImpl&>(*next).ref_,budget);
        // 7.5.2.11.7: missing value or outstanding loan. Keep resource errors visible.
        if(status==native::Status::NotFound || status==native::Status::Precondition ||
           status==native::Status::InvalidArgument)return {};
        require(status);
        return next;
    }
    // Preview extension. Nested leases retain the parent's access restrictions.
    DynamicDataRef loan_readonly_value(MemberId id) {
        native::OperationBudget budget(options_.work);
        auto next=make_loan(options_,budget);
        require(ref_.loan(id,native::LoanMode::ReadOnly,static_cast<DynamicDataImpl&>(*next).ref_,budget));return next;
    }
    ReturnCode_t return_loaned_value(const DynamicDataRef& child) noexcept {
        return child?code(ref_.return_loan(static_cast<DynamicDataImpl&>(*child).ref_)):RETCODE_BAD_PARAMETER;
    }
    DynamicDataRef clone() const {
        native::OperationBudget budget(options_.work);auto next=make_result(options_,budget);
        require(ref_.clone(budget,static_cast<DynamicDataImpl&>(*next).ref_));return next;
    }
    // 명시 preview 확장: 표준 clear 및 append 예약과 구분.
    ReturnCode_t erase_optional(MemberId id) noexcept {
        native::OperationBudget budget(options_.work);return code(ref_.erase_optional(id,budget));
    }
    ReturnCode_t resize(std::size_t count) noexcept {
        native::OperationBudget budget(options_.work);return code(ref_.resize(count,budget));
    }
private:
    template<native::Kind K,class T>
    ReturnCode_t read_exact(MemberId id,T& out) const noexcept {
        native::OperationBudget budget(options_.work);
        if constexpr(!std::is_same_v<T,long double> && !std::is_same_v<T,native::Binary128>){
            native::Status result{};
            if(ref_.read_exact_field<K>(id,out,budget,result))return code(result);
        }
        return code(native::binding_read<T,K>(ref_,id,out,budget));
    }
    friend class DynamicDataFactory;
    friend struct preview_detail::DataCodecAccess;
    explicit DynamicDataImpl(native::DataBindingOptions options,native::BindingDataReference candidate={})
        :options_(options),ref_(std::move(candidate)) {}
    static DynamicDataRef make_loan(native::DataBindingOptions,native::OperationBudget&);
    // 직접 반환 프리뷰는 wrapper 할당 실패도 Native와 같은 ReturnCode 계열의 예외로 전달한다.
    static DynamicDataRef make_result(native::DataBindingOptions options,native::OperationBudget& budget,
                                      native::BindingDataReference candidate={}) {
        // Logical PSM object extent only; shared_ptr control block and allocator
        // overhead are not claimed as measured peak.
        require(budget.charge(1,1,sizeof(DynamicDataImpl)));
        try {return DynamicDataRef(new DynamicDataImpl(options,std::move(candidate)));}
        catch(const std::bad_alloc&) {throw preview_detail::StatusError(RETCODE_OUT_OF_RESOURCES);}
    }
    static ReturnCode_t code(native::Status s) noexcept {
        return s==native::Status::Ok?RETCODE_OK:bc::traditional::return_code(native::data_binding_status(s));
    }
    static void require(native::Status s){if(s!=native::Status::Ok) throw preview_detail::StatusError(code(s));}
    native::DataBindingOptions options_;
    native::BindingDataReference ref_;
};

inline DynamicDataRef DynamicDataImpl::make_loan(native::DataBindingOptions options,native::OperationBudget& budget){
    struct Wrapper {
        explicit Wrapper(native::DataBindingOptions opts):data(opts){}
        DynamicDataImpl data;
    };
    require(budget.charge(1,1,sizeof(DynamicDataImpl)));
    try{
        auto owner=std::allocate_shared<Wrapper>(preview_detail::LoanAllocator<Wrapper>{},options);
        return DynamicDataRef(owner,&owner->data);
    }catch(const std::bad_alloc&){throw preview_detail::StatusError(RETCODE_OUT_OF_RESOURCES);}
}

ReturnCode_t DynamicData::create(const DynamicTypeRef& type,DynamicDataRef& out,native::DataBindingOptions options) noexcept {
    return DynamicDataImpl::create(type,out,options);
}
    const DynamicDataFactory* DynamicDataFactory::get_instance() noexcept {
        static const DynamicDataFactory factory;
        return &factory;
    }
    ReturnCode_t DynamicDataFactory::delete_instance() noexcept {return RETCODE_OK;}
    // Checked preview operations preserve the caller's handle on failure.
    ReturnCode_t DynamicDataFactory::create_data_into(const DynamicTypeRef& type,DynamicDataRef& out,
                                         native::DataBindingOptions options) noexcept {
        return DynamicData::create(type,out,options);
    }
    ReturnCode_t DynamicDataFactory::clone_data(const DynamicDataRef& source,DynamicDataRef& out) noexcept {
        if(!source)return RETCODE_BAD_PARAMETER;
        try {
            auto next=source->clone();
            out.swap(next);
            return RETCODE_OK;
        } catch(const preview_detail::StatusError& e){return e.code;}
          catch(const std::bad_alloc&){return RETCODE_OUT_OF_RESOURCES;}
          catch(...){return RETCODE_ERROR;}
    }
    DynamicDataRef DynamicDataFactory::create_data(const DynamicTypeRef& type,native::DataBindingOptions options) noexcept {
        DynamicDataRef out;
        (void)create_data_into(type,out,options);
        return out;
    }
    ReturnCode_t DynamicDataFactory::delete_data(DynamicDataRef& data) noexcept {
        if(!data)return RETCODE_BAD_PARAMETER;
        if(!static_cast<DynamicDataImpl&>(*data).ref_.releasable_root())return RETCODE_PRECONDITION_NOT_MET;
        data.reset();
        return RETCODE_OK;
    }
}
#include "DynamicTypeSupport.hpp"
#include <dds/xtypes/wire/DynamicCodec.hpp>
namespace dds::xtypes::traditional::preview_detail {
struct DataCodecAccess {
    static native::BindingDataReference& data(const DynamicDataRef& value){
        return static_cast<DynamicDataImpl&>(*value).ref_;
    }
    static ReturnCode_t code(native::Status status){return DynamicDataImpl::code(status);}
    static DynamicDataRef wrap(native::DataBindingOptions options,native::OperationBudget& budget,native::BindingDataReference value){
        return DynamicDataImpl::make_result(options,budget,std::move(value));
    }
};
}
namespace dds::xtypes::wire {
using Access=traditional::preview_detail::DataCodecAccess;
struct DynamicCodec::Impl {
    detail::DynamicTypeSupport support;
    detail::BarePrimitiveProfile profile;
    detail::DataBindingOptions options;
    Impl(detail::BarePrimitiveProfile p,detail::DataBindingOptions w):profile(p),options(w){}
};
DynamicCodec::Result DynamicCodec::bind(const Data& data,bool little,bool rx_little,std::size_t bytes,
                                        std::size_t elements,detail::DataBindingOptions options,bool xcdr1) noexcept {
    if(!data)return traditional::RETCODE_BAD_PARAMETER;
    try{
        detail::OperationBudget work(options.work);
        detail::BarePrimitiveProfile p{little?cdr::Endianness::LITTLE:cdr::Endianness::BIG,bytes,elements,xcdr1?cdr::CdrVersion::XCDR1:cdr::CdrVersion::XCDR2};
        auto candidate=std::make_shared<Impl>(p,options);
        auto rx=p;rx.endian=rx_little?cdr::Endianness::LITTLE:cdr::Endianness::BIG;
        detail::DynamicSupportOptions opts{p,rx,options.storage,true};
        auto result=detail::DynamicTypeSupport::bind(Access::data(data),opts,work,candidate->support);
        if(result==detail::Status::Ok)impl_.swap(candidate);
        return Access::code(result);
    }catch(const std::bad_alloc&){return traditional::RETCODE_OUT_OF_RESOURCES;}
     catch(...){return traditional::RETCODE_ERROR;}
}
DynamicCodec::Result DynamicCodec::create_sample(Data& out) const noexcept {
    if(!impl_)return traditional::RETCODE_PRECONDITION_NOT_MET;
    try {
        detail::OperationBudget work(impl_->options.work);
        detail::BindingDataReference fresh;
        auto result=impl_->support.create_sample(work,fresh);
        if(result!=detail::Status::Ok)return Access::code(result);
        auto next=Access::wrap(impl_->options,work,std::move(fresh));
        out.swap(next);
        return traditional::RETCODE_OK;
    }catch(const traditional::preview_detail::StatusError& e){return e.code;}
     catch(const std::bad_alloc&){return traditional::RETCODE_OUT_OF_RESOURCES;}
     catch(...){return traditional::RETCODE_ERROR;}
}
DynamicCodec::Result DynamicCodec::serialize(const Data& data,std::vector<std::uint8_t>& out) const noexcept {
    if(!impl_||!data)return traditional::RETCODE_BAD_PARAMETER;
    detail::OperationBudget work(impl_->options.work);
    return Access::code(impl_->support.serialize(Access::data(data),work,out));
}
DynamicCodec::Result DynamicCodec::deserialize(const Data& data,const std::vector<std::uint8_t>& in,bool little) const noexcept {
    if(!impl_||!data)return traditional::RETCODE_BAD_PARAMETER;
    detail::OperationBudget work(impl_->options.work);
    auto p=impl_->profile;
    p.endian=little?cdr::Endianness::LITTLE:cdr::Endianness::BIG;
    return Access::code(impl_->support.deserialize_bare_exact({in.data(),in.size()},p,Access::data(data),work));
}
}
namespace dds::xtypes::traditional {
native::TypeRef unwrap_type(const DynamicTypeRef& t){return t?preview_detail::Access::get(t)->model_type():native::TypeRef{};}
DynamicTypeRef from_native(native::TypeRef type){return preview_detail::Access::wrap_model(std::move(type));}
}

extern "C" DDS_XTYPES_API unsigned dds_xtypes_abi_version() noexcept {
    return DDS_XTYPES_SDK_ABI;
}
