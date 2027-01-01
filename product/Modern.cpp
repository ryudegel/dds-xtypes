// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeObjectDto.hpp>
#include "ModernInternal.hpp"
namespace dds::core::xtypes {
using preview_detail::Access;
using preview_detail::TypeDelegate;
using preview_detail::MemberDelegate;
bool DynamicType::is_nil() const noexcept{return !impl_||impl_->value.is_nil();}
TypeKind DynamicType::kind() const{return Access::get(*this).kind();}
const std::string& DynamicType::name() const{return Access::get(*this).name();}
const std::vector<Annotation>& DynamicType::annotations() const{return Access::get(*this).annotations();}
bool DynamicType::operator==(const DynamicType& other) const{return Access::get(*this)==Access::get(other);}
#define XT_PRIM(T) DynamicType preview_detail::primitive(Tag<T>){return Access::wrap(runtime::PrimitiveType<T>());}
XT_PRIM(bool) XT_PRIM(char) XT_PRIM(std::int16_t) XT_PRIM(std::uint16_t)
XT_PRIM(std::int32_t) XT_PRIM(std::uint32_t) XT_PRIM(std::int64_t) XT_PRIM(std::uint64_t)
XT_PRIM(float) XT_PRIM(double)
#undef XT_PRIM
MemberType::MemberType(const std::string& n,const DynamicType& t,const std::vector<Annotation>& a)
    :impl_(std::make_shared<MemberDelegate>(runtime::MemberType(n,Access::get(t),a))){}
const std::string& MemberType::name() const noexcept{
    if(impl_)return impl_->value.name();
    static const std::string empty;
    return empty;
}
const DynamicType& MemberType::type() const noexcept{
    if(impl_)return impl_->type;
    static const DynamicType nil;
    return nil;
}
const std::vector<Annotation>& MemberType::annotations() const noexcept{
    if(impl_)return impl_->value.annotations();
    static const std::vector<Annotation> empty;
    return empty;
}
MemberType MemberType::add_annotation(const Annotation& a) const{return Access::wrap(Access::get(*this).add_annotation(a));}
MemberType MemberType::remove_annotation(const Annotation& a) const{return Access::wrap(Access::get(*this).remove_annotation(a));}
std::uint32_t MemberType::effective_id() const{return Access::get(*this).effective_id();}
std::int32_t getId(const MemberType& m){return runtime::getId(Access::get(m));}
// Keep child projections distinct: assignment through DynamicType& replaces
// the delegate without changing the C++ type of the receiving wrapper.
struct CollectionState:TypeDelegate {
    std::uint32_t bound;
    explicit CollectionState(const runtime::CollectionType& t):TypeDelegate(t),bound(t.bounds()){}
};
struct SequenceState final:CollectionState {
    DynamicType element;
    explicit SequenceState(const runtime::SequenceType& t)
        :CollectionState(t),element(Access::wrap(t.element_type())){}
};
struct MapState final:CollectionState {
    DynamicType key,value_type;
    explicit MapState(const runtime::MapType& t)
        :CollectionState(t),key(Access::wrap(t.key_type())),value_type(Access::wrap(t.value_type())){}
};
std::uint32_t CollectionType::bounds() const{return Access::as<CollectionState>(*this).bound;}
SequenceType::SequenceType(const DynamicType& t,std::uint32_t n)
    :CollectionType(std::make_shared<SequenceState>(runtime::SequenceType(Access::get(t),n))){}
const DynamicType& SequenceType::element_type() const{return Access::as<SequenceState>(*this).element;}
MapType::MapType(const DynamicType& k,const DynamicType& v,std::uint32_t n)
    :CollectionType(std::make_shared<MapState>(runtime::MapType(Access::get(k),Access::get(v),n))){}
const DynamicType& MapType::key_type() const{return Access::as<MapState>(*this).key;}
const DynamicType& MapType::value_type() const{return Access::as<MapState>(*this).value_type;}
std::shared_ptr<const TypeDelegate> preview_detail::string_type(std::uint32_t n){
    return std::make_shared<CollectionState>(runtime::TStringType<char>(n));
}
struct StructState final:TypeDelegate {
    runtime::StructType type;
    std::vector<MemberType> fields;
    explicit StructState(runtime::StructType t):TypeDelegate(t),type(std::move(t)){
        for(auto& m:type.members())fields.push_back(Access::wrap(m));
    }
};
static const runtime::StructType& structure(const StructType& t){
    static const runtime::StructType nil;
    return t.is_nil()?nil:Access::as<StructState>(t).type;
}
static StructType wrap_structure(runtime::StructType t){
    return t.is_nil()?StructType{}:Access::project<StructType>(std::make_shared<StructState>(std::move(t)));
}
StructType::StructType(const std::string& n,const StructType& p,const std::vector<MemberType>& m,const std::vector<Annotation>& a){
    std::vector<runtime::MemberType> fields;
    for(auto& f:m)fields.push_back(Access::get(f));
    impl_=std::make_shared<StructState>(runtime::StructType(n,structure(p),fields,a));
}
StructType StructType::parent() const{return wrap_structure(structure(*this).parent());}
const std::vector<MemberType>& StructType::members() const{return Access::as<StructState>(*this).fields;}
const MemberType& StructType::member(std::uint32_t id) const{
    for(auto& m:members())if(m.effective_id()==id)return m;
    throw std::out_of_range("member ID");
}
const MemberType& StructType::member(const std::string& n) const{
    for(auto& m:members())if(m.name()==n)return m;
    throw std::out_of_range("member name");
}
const std::vector<Annotation>& StructType::annotations() const{return structure(*this).annotations();}
StructType StructType::add_member(const MemberType& m) const{return wrap_structure(structure(*this).add_member(Access::get(m)));}
StructType StructType::remove_member(const MemberType& m) const{return wrap_structure(structure(*this).remove_member(Access::get(m)));}
StructType StructType::add_annotation(const Annotation& a) const{return wrap_structure(structure(*this).add_annotation(a));}
StructType StructType::remove_annotation(const Annotation& a) const{return wrap_structure(structure(*this).remove_annotation(a));}
bool isFinal(const StructType& t){return runtime::isFinal(structure(t));}
bool isMutable(const StructType& t){return runtime::isMutable(structure(t));}
bool isNested(const StructType& t){return runtime::isNested(structure(t));}
DynamicType TypeProvider::load_type(const std::string& uri){
    auto result=runtime::TypeProvider::load_type(uri);
    return Access::wrap(std::move(result));
}
std::vector<DynamicType> TypeProvider::load_types(const std::string& uri){
    auto result=runtime::TypeProvider::load_types(uri);
    std::vector<DynamicType> out;out.reserve(result.size());
    for(auto& t:result) out.push_back(Access::wrap(std::move(t)));
    return out;
}
DynamicType TypeProvider::load_type(const std::string& uri,const std::string& name){
    auto result=runtime::TypeProvider::load_type(uri,name);
    return Access::wrap(std::move(result));
}
DynamicType TypeProvider::load_type_from(const dds::xtypes::detail::TypeParser& parser,
            std::string_view uri,std::string_view name,
            const dds::xtypes::detail::TypeParseOptions& options,dds::xtypes::detail::OperationBudget& budget,
            dds::xtypes::detail::ParseFailure* failure){
    auto result=runtime::TypeProvider::load_type_from(parser,uri,name,options,budget,failure);
    return Access::wrap(std::move(result));
}
DynamicType TypeProvider::load_type_from_document(const dds::xtypes::detail::TypeParser& parser,
            const dds::xtypes::detail::ParserSourceText& source,std::string_view name,
            const dds::xtypes::detail::TypeParseOptions& options,dds::xtypes::detail::OperationBudget& budget,
            dds::xtypes::detail::ParseFailure* failure){
    auto result=runtime::TypeProvider::load_type_from_document(parser,source,name,options,budget,failure);
    return Access::wrap(std::move(result));
}
std::vector<DynamicType> TypeProvider::load_types_from(const dds::xtypes::detail::TypeParser& parser,
            std::string_view uri,const dds::xtypes::detail::TypeParseOptions& options,
            dds::xtypes::detail::OperationBudget& budget,dds::xtypes::detail::ParseFailure* failure){
    auto result=runtime::TypeProvider::load_types_from(parser,uri,options,budget,failure);
    std::vector<DynamicType> out;out.reserve(result.size());
    for(auto& t:result) out.push_back(Access::wrap(std::move(t)));
    return out;
}
std::vector<DynamicType> TypeProvider::load_types_from_document(const dds::xtypes::detail::TypeParser& parser,
            const dds::xtypes::detail::ParserSourceText& source,const dds::xtypes::detail::TypeParseOptions& options,
            dds::xtypes::detail::OperationBudget& budget,dds::xtypes::detail::ParseFailure* failure){
    auto result=runtime::TypeProvider::load_types_from_document(parser,source,options,budget,failure);
    std::vector<DynamicType> out;out.reserve(result.size());
    for(auto& t:result) out.push_back(Access::wrap(std::move(t)));
    return out;
}
}
#include <dds/xtypes/extensions/BindingInterop.hpp>
namespace dds::xtypes::traditional {
native::TypeRef unwrap_type(const DynamicTypeRef&);
DynamicTypeRef from_native(native::TypeRef);
}
namespace dds::xtypes::extensions {
namespace engine=dds::core::runtime;
using Access=modern::preview_detail::Access;
struct BindingInteropAccess {
    static detail::TypeRef checked(const classic::DynamicTypeRef& t,detail::Kind k){
        auto ref=classic::unwrap_type(t);
        if(!ref||detail::binding_kind(ref.spec())!=k)throw std::invalid_argument("type kind mismatch");
        return ref;
    }
    static classic::DynamicTypeRef classic_type(const engine::DynamicType& t){
        return t.is_nil()?classic::DynamicTypeRef{}:classic::from_native(engine::DynamicType::native(t).model_type());
    }
    static engine::DynamicType base(const classic::DynamicTypeRef& t){return engine::DynamicType::reflect_model(classic::unwrap_type(t));}
    static engine::StructType structure(const classic::DynamicTypeRef& t){return engine::StructType(checked(t,detail::Kind::Structure));}
    static engine::SequenceType seq(const classic::DynamicTypeRef& t){return engine::SequenceType(detail::psm2012::SequenceReference(checked(t,detail::Kind::Sequence)));}
    static engine::MapType map(const classic::DynamicTypeRef& t){return engine::MapType(detail::psm2012::MapReference(checked(t,detail::Kind::Map)));}
    static engine::TStringType<char> str(const classic::DynamicTypeRef& t){return engine::TStringType<char>(detail::psm2012::StringReference(checked(t,detail::Kind::String8)));}
    template<class T> static engine::UnionType<T> variant(const classic::DynamicTypeRef& t){return engine::UnionType<T>(checked(t,detail::Kind::Union));}
};
classic::DynamicTypeRef to_traditional(const modern::DynamicType& t){return BindingInteropAccess::classic_type(Access::get(t));}
modern::DynamicType to_modern(const classic::DynamicTypeRef& t){return Access::wrap(BindingInteropAccess::base(t));}
modern::StructType to_modern_struct(const classic::DynamicTypeRef& t){return t?modern::wrap_structure(BindingInteropAccess::structure(t)):modern::StructType{};}
modern::SequenceType to_modern_sequence(const classic::DynamicTypeRef& t){
    return Access::project<modern::SequenceType>(std::make_shared<modern::SequenceState>(BindingInteropAccess::seq(t)));
}
modern::MapType to_modern_map(const classic::DynamicTypeRef& t){
    return Access::project<modern::MapType>(std::make_shared<modern::MapState>(BindingInteropAccess::map(t)));
}
modern::TStringType<char> to_modern_string(const classic::DynamicTypeRef& t){
    return Access::project<modern::TStringType<char>>(std::make_shared<modern::CollectionState>(BindingInteropAccess::str(t)));
}
}
namespace dds::core::xtypes {
template<class T> struct UnionState final:TypeDelegate {
    runtime::UnionType<T> type;
    std::vector<UnionCase<T>> fields;
    explicit UnionState(runtime::UnionType<T> t):TypeDelegate(t),type(std::move(t)){
        for(auto& c:type.members())fields.emplace_back(c.discriminator(),Access::wrap(c.member()));
    }
};
template<class T> static UnionType<T> wrap_union(runtime::UnionType<T> t){
    return Access::project<UnionType<T>>(std::make_shared<UnionState<T>>(std::move(t)));
}
template<class T> static runtime::UnionCase<T> label(const UnionCase<T>& c){
    return runtime::UnionCase<T>(c.discriminator(),Access::get(c.member()));
}
template<class T> UnionType<T>::UnionType(const std::string& n,const TPrimitiveType<T>& discriminator,
        const std::vector<UnionCase<T>>& cases,const std::vector<Annotation>& a){
    // Preserve the caller's actual snapshot, including a reassigned or nil
    // reference. The runtime constructor checks its kind against T.
    auto disc=runtime::PrimitiveType<T>();
    static_cast<runtime::DynamicType&>(disc)=Access::get(discriminator);
    std::vector<runtime::UnionCase<T>> fields;
    fields.reserve(cases.size());
    for(auto& c:cases)fields.push_back(label(c));
    impl_=std::make_shared<UnionState<T>>(runtime::UnionType<T>(n,disc,fields,a));
}
template<class T> const std::vector<UnionCase<T>>& UnionType<T>::members() const{return Access::as<UnionState<T>>(*this).fields;}
template<class T> const MemberType& UnionType<T>::member(std::uint32_t id) const{
    for(auto& c:members())if(c.member().effective_id()==id)return c.member();
    throw std::out_of_range("union member ID");
}
template<class T> const MemberType& UnionType<T>::member(const std::string& n) const{
    for(auto& c:members())if(c.member().name()==n)return c.member();
    throw std::out_of_range("union member name");
}
template<class T> const std::vector<Annotation>& UnionType<T>::annotations() const{return Access::as<UnionState<T>>(*this).type.annotations();}
template<class T> UnionType<T> UnionType<T>::add_member(const UnionCase<T>& c) const{return wrap_union(Access::as<UnionState<T>>(*this).type.add_member(label(c)));}
template<class T> UnionType<T> UnionType<T>::remove_member(const UnionCase<T>& c) const{return wrap_union(Access::as<UnionState<T>>(*this).type.remove_member(label(c)));}
template<class T> UnionType<T> UnionType<T>::add_annotation(const Annotation& a) const{return wrap_union(Access::as<UnionState<T>>(*this).type.add_annotation(a));}
template<class T> UnionType<T> UnionType<T>::remove_annotation(const Annotation& a) const{return wrap_union(Access::as<UnionState<T>>(*this).type.remove_annotation(a));}
}
namespace dds::xtypes::extensions {
template<class T> modern::UnionType<T> to_modern_union(const classic::DynamicTypeRef& t){
    return modern::wrap_union(BindingInteropAccess::variant<T>(t));
}
}
#define XT_UNION(T) \
    template class dds::core::xtypes::UnionType<T>; \
    template DDS_XTYPES_API dds::core::xtypes::UnionType<T> dds::xtypes::extensions::to_modern_union<T>(const dds::xtypes::traditional::DynamicTypeRef&);
XT_UNION(bool) XT_UNION(char) XT_UNION(std::int16_t) XT_UNION(std::uint16_t)
XT_UNION(std::int32_t) XT_UNION(std::uint32_t) XT_UNION(std::int64_t) XT_UNION(std::uint64_t)
// PrimitiveType also supports floating point. Preserve the runtime's
// UnsupportedProjection exception when used as a discriminator.
XT_UNION(float) XT_UNION(double)
#undef XT_UNION
