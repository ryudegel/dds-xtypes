// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/Psm2012Reference.hpp>
#include <dds/xtypes/detail/BindingMapping.hpp>
#include <stdexcept>
using namespace dds::xtypes::detail;
namespace p=dds::xtypes::detail::psm2012;
namespace bc=dds::xtypes::detail::binding_candidate;
using C=p::TypeKindCode;
using E=EqualityDecision;
static void check(bool value) {if (!value) throw std::runtime_error("PSM reference test");}
template<class Exception,class F> static void rejects(F&& f) {try {f();} catch(const Exception&) {return;} check(false);}
int main() {
    const ArenaLimits limits{{64,256},1000000};
    const p::TypeReference nil;
    check(nil.is_nil() && nil.kind()==C::NoType && nil.same_reference({}));
    check(nil.compare_projection({})==E::Equal && !p::isPrimitiveType(nil));
    rejects<std::invalid_argument>([&]{(void)nil.model_type();});
    rejects<std::invalid_argument>([&]{(void)nil.native_name();});
    static_assert(p::primitive_kind<std::int32_t>()==Kind::Int32);
    static_assert(!p::primitive_kind<std::uint8_t>() && !p::primitive_kind<wchar_t>() && !p::primitive_kind<long double>());
    const auto i=p::primitive_type<std::int32_t>(limits), i2=p::primitive_type<std::int32_t>(limits),u=p::primitive_type<std::uint32_t>(limits);
    check(i.kind()==C::Int32 && i.native_name()=="Int32" && p::isPrimitiveType(i));
    check(i.same_reference(i) && !i.same_reference(i2) && i.compare_projection(i2)==E::Equal);
    check(i.compare_projection(u)==E::NotEqual && i.compare_projection(nil)==E::NotEqual);
    check(p::primitive_type<bool>(limits).kind()==C::Boolean);
    check(p::primitive_type<std::int16_t>(limits).kind()==C::Int16);
    check(p::primitive_type<std::uint16_t>(limits).kind()==C::UInt16);
    check(p::primitive_type<std::int64_t>(limits).kind()==C::Int64);
    check(p::primitive_type<std::uint64_t>(limits).kind()==C::UInt64);
    check(p::primitive_type<float>(limits).kind()==C::Float32 && p::primitive_type<double>(limits).kind()==C::Float64);
    check(p::primitive_type<char>(limits).kind()==C::Char8);
    rejects<p::UnsupportedProjection>([&]{(void)p::primitive_type<std::uint8_t>(limits);});
    rejects<p::UnsupportedProjection>([&]{(void)p::TypeReference(TypeBuilderFactoryCore::get_primitive_type(Kind::Char16,limits));});
    const p::SequenceReference seq(i,12,limits), unlimited(i,limits);
    check(seq.kind()==C::Sequence && seq.bounds()==12 && unlimited.bounds()==p::unbounded);
    check(p::isCollectionType(seq) && p::isConstructedType(seq) && !p::isAggregationType(seq));
    check(seq.element_type().compare_projection(i)==E::Equal && seq.element_type().model_type().arena()==seq.model_type().arena());
    check(seq.compare_projection(unlimited)==E::NotEqual);
    const p::MapReference map(i,seq,7,limits), unbounded_map(i,seq,limits);
    check(map.bounds()==7 && unbounded_map.bounds()==p::unbounded);
    check(map.key_type().compare_projection(i)==E::Equal && map.value_type().compare_projection(seq)==E::Equal);
    const p::StringReference str(20,limits), unbounded_str(p::unbounded,limits);
    check(str.kind()==C::String && str.bounds()==20 && unbounded_str.bounds()==p::unbounded);
    rejects<p::UnsupportedProjection>([&]{(void)p::SequenceReference(i,0,limits);});
    rejects<p::UnsupportedProjection>([&]{(void)p::SequenceReference(TypeBuilderFactoryCore::create_sequence_type(i.model_type(),p::unbounded,limits));});
    rejects<p::UnsupportedProjection>([&]{(void)p::CollectionReference(TypeBuilderFactoryCore::create_array_type(i.model_type(),{2,3},limits));});
    rejects<std::invalid_argument>([&]{(void)p::MapReference(seq,i,limits);});
    rejects<std::invalid_argument>([&]{(void)p::SequenceReference(nil,limits);});
    rejects<std::invalid_argument>([&]{(void)p::SequenceReference(map.model_type());});
    rejects<std::length_error>([&]{(void)p::SequenceReference(i,12,ArenaLimits{{1,0},1000000});});
    // Returned values own the snapshot even after all parent wrappers die.
    auto child=[&]{const p::MapReference temporary(i,seq,limits);return temporary.value_type();}();
    check(child.compare_projection(seq)==E::Equal);
    auto moved=std::move(child);check(child.is_nil() && moved.compare_projection(seq)==E::Equal);
    // Both existing Annex C mapping candidates operate on this same model.
    const bc::modern::TypeReference modern(std::make_shared<const bc::DynamicType>(map.model_type()));
    const auto native_i=bc::modern::ReferenceFactory::get_primitive_type(Kind::Int32,limits);
    const auto native_seq=bc::modern::ReferenceFactory::create_sequence_type(native_i,12,limits).build();
    const auto native_map=bc::modern::ReferenceFactory::create_map_type(native_i,native_seq,7,limits).build();
    check(modern.equals(native_map));
    bool equal=false;check(bc::traditional::return_code(modern.native()->equal_to(native_map.native().get(),&equal))==0 && equal);
    const p::MapReference from_annex(native_map.native()->model_type());
    check(from_annex.compare_projection(map)==E::Equal && from_annex.model_type().same_snapshot(native_map.native()->model_type()));
    // Functional structure construction and member reflection use the same
    // model and preserve the original snapshot across edits and inheritance.
    const p::StructureReference root("Root",{{"count",i},{"values",seq}},limits);
    check(root.native_name()=="Root" && p::isAggregationType(root) && root.parent().is_nil());
    check(root.effective_members().size()==2 && root.member(0).name()=="count" && root.member("values").effective_id()==1);
    check(root.member(1).type().compare_projection(seq)==E::Equal && !root.member(1).is_key());
    const auto extended=root.add_member({"lookup",map},limits);
    check(root.effective_members().size()==2 && extended.effective_members().size()==3 && extended.member(2).name()=="lookup");
    check(root.compare_projection(extended)==E::NotEqual);
    const p::StructureReference derived("Derived",root,{{"extra",u}},limits);
    check(derived.effective_members().size()==3 && derived.member(2).type().compare_projection(u)==E::Equal);
    check(derived.parent().compare_projection(root)==E::Equal);
    rejects<std::invalid_argument>([&]{(void)root.add_member({"count",u},limits);});
    rejects<std::invalid_argument>([&]{(void)root.add_member({"bad::name",u},limits);});
    rejects<std::invalid_argument>([&]{(void)p::StructureReference("bad name",{},limits);});
    rejects<std::invalid_argument>([&]{(void)p::StructureReference("BadMember",{{"bad::name",u}},limits);});
    rejects<std::invalid_argument>([&]{(void)p::StructureReference("Bad",root,{{"count",u}},limits);});
    rejects<std::out_of_range>([&]{(void)root.member("unknown");});
    rejects<std::out_of_range>([&]{(void)root.member(99);});
    auto saved=[&]{auto temp=p::StructureReference("Temp",{{"value",i}},limits);return temp.member(0);}();
    check(saved.type().compare_projection(i)==E::Equal && saved.name()=="value");
    const auto native_struct=bc::modern::TypeReference(std::make_shared<const bc::DynamicType>(extended.model_type()));
    check(native_struct.member_count()==3 && native_struct.member(2).name()=="lookup");
    const p::StructureReference reflected(native_struct.native()->model_type());
    check(reflected.same_reference(extended));
    TypeBuilderCore explicit_id(limits);const auto it=explicit_id.import_type(i.model_type());
    explicit_id.define_type(StructSpec{"ExplicitId",AggregateExt::Appendable,{},{{7,"count",explicit_id.local_id(it)}}},{it});
    const p::StructureReference nonordinal(explicit_id.build().model_type());
    check(nonordinal.member(7).name()=="count");
    rejects<p::UnsupportedProjection>([&]{(void)nonordinal.add_member({"next",u},limits);});
    rejects<p::UnsupportedProjection>([&]{(void)p::StructureReference("NonordinalChild",nonordinal,{{"next",u}},limits);});
    // An existing annotated declaration retains its metadata under reflection
    // and graph import into a collection. No reconstruction from name alone.
    TypeBuilderCore e(limits);e.define_type(EnumSpec{"Example",32,Extensibility::Appendable,{{"A",0}}});
    apply_builtin_lexical_annotation(e,AnnotationSiteKind::Type,0,"final",{},limits);
    const p::TypeReference annotated(e.build().model_type());
    const p::SequenceReference nested(annotated,limits);
    const auto element=nested.element_type().model_type();
    check(element.builtin_occurrences({element.node(),AnnotationSiteKind::Type,0}).size()==1);
    check(nested.element_type().compare_projection(annotated)==E::Equal);
}
