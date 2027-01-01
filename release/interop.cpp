// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/extensions/BindingInterop.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <stdexcept>
#include <memory>
namespace t=dds::xtypes::traditional;
namespace m=dds::core::xtypes;
namespace x=dds::xtypes::extensions;
static void check(bool v) {if(!v) throw std::runtime_error("binding interop");}
template<class F> static void rejects(F&& f) {try {f();} catch(const std::logic_error&) {return;} check(false);}
// Exercise inline constructors, consumer-side copies and virtual destruction
// against the installed import library, for every exported discriminator.
template<class T> static void check_union_abi() {
    const auto tag=m::PrimitiveType<T>();
    const m::UnionType<T> u("AbiChoice",tag,
        {{T{},m::MemberType("item",m::PrimitiveType<std::int32_t>(),m::annotation::Id(5))}});
    auto copy=std::make_unique<m::UnionType<T>>(u);
    check(copy->member(5).name()=="item");
    std::unique_ptr<m::DynamicType> base=std::move(copy);
    check(*base==u);
}
static void check_projections() {
    const auto n=m::PrimitiveType<std::int32_t>();
    const auto b=m::PrimitiveType<bool>();
    m::SequenceType seq(n,2);
    m::MapType map(n,b,4);
    m::DynamicType& s=seq;
    m::DynamicType& k=map;
    s=map;
    rejects([&]{(void)seq.element_type();});
    k=m::SequenceType(b,3);
    rejects([&]{(void)map.key_type();});
    rejects([&]{(void)map.value_type();});
    s=m::TStringType<char>(5);
    k=m::TStringType<char>(6);
    rejects([&]{(void)seq.element_type();});
    rejects([&]{(void)map.key_type();});
    rejects([&]{(void)map.value_type();});
    s=m::SequenceType(b,7);
    k=m::MapType(n,b,8);
    check(seq.bounds()==7 && seq.element_type().kind()==m::TypeKind::BOOLEAN_TYPE);
    check(map.bounds()==8 && map.key_type().kind()==m::TypeKind::INT_32_TYPE &&
          map.value_type().kind()==m::TypeKind::BOOLEAN_TYPE);

    auto disc=n;
    m::DynamicType& base=disc;
    const std::vector<m::UnionCase<std::int32_t>> cases{{1,m::MemberType("item",n)}};
    base=b;
    rejects([&]{(void)m::UnionType<std::int32_t>("Choice",disc,cases);});
    base=m::DynamicType{};
    rejects([&]{(void)m::UnionType<std::int32_t>("Choice",disc,cases);});
    base=n;
    check(m::UnionType<std::int32_t>("Choice",disc,cases).members().size()==1);
}
static void check_moved_member() {
    const auto n=m::PrimitiveType<std::int32_t>();
    m::MemberType a("item",n,m::annotation::Id(2));
    auto copy=a;
    auto b=std::move(a);
    check(b.type()==n && b.name()=="item" && m::getId(b)==2 && copy.type()==n);
    check(a.type().is_nil() && a.name().empty() && a.annotations().empty());
    rejects([&]{(void)a.effective_id();});
    rejects([&]{(void)a.add_annotation(m::annotation::Key());});
    rejects([&]{(void)a.remove_annotation(m::annotation::Id(2));});
    rejects([&]{(void)m::StructType("R",m::StructType{},{a});});
    a=std::move(b);
    check(a.type()==n && a.name()=="item" && m::getId(a)==2);
    check(b.type().is_nil() && b.name().empty() && b.annotations().empty());
}
int main() {
    check_projections();
    check_moved_member();
    rejects([]{check_union_abi<float>();});
    rejects([]{check_union_abi<double>();});
    check_union_abi<bool>();
    // char links, but the 2012 mapping rejects this discriminator.
    rejects([]{check_union_abi<char>();});
    check_union_abi<std::int16_t>(); check_union_abi<std::uint16_t>();
    check_union_abi<std::int32_t>(); check_union_abi<std::uint32_t>();
    check_union_abi<std::int64_t>(); check_union_abi<std::uint64_t>();
    check(!x::to_traditional(m::DynamicType{}) && x::to_modern({}).is_nil() && x::to_modern_struct({}).is_nil());
    const auto primitive=m::PrimitiveType<std::int32_t>();
    const m::MapType unbounded_map(primitive,primitive);
    const m::SequenceType unbounded_seq(primitive);
    check(unbounded_map.bounds()==m::CollectionType::UNBOUNDED);
    check(unbounded_seq.bounds()==m::CollectionType::UNBOUNDED);
    auto p=x::to_traditional(primitive);
    check(p->get_kind()==t::TK_INT32 && x::to_modern(p)==primitive);
    rejects([&]{(void)x::to_modern_struct(p);});
    const auto modern=m::StructType("Record",m::StructType{},
        {m::MemberType("value",primitive,m::annotation::Id(7))},m::annotation::Final());
    auto classic=x::to_traditional(modern);
    check(classic->get_kind()==t::TK_STRUCTURE && classic->get_name()=="Record");
    t::DynamicTypeMemberRef member;
    check(classic->get_member(member,7)==t::RETCODE_OK);
    t::MemberDescriptor descriptor;check(member->get_descriptor(descriptor)==t::RETCODE_OK && descriptor.name=="value");
    check(x::to_modern(descriptor.type)==modern.member(7).type());
    const auto reflected=x::to_modern_struct(classic);
    check(reflected==modern && m::isFinal(reflected) && m::getId(reflected.member(7))==7);
    t::AnnotationDescriptor annotation;
    check(classic->get_annotation(annotation,0)==t::RETCODE_OK && annotation.is_consistent());
    auto builder=t::DynamicTypeBuilderFactory::create_type_copy(classic);
    t::MemberDescriptor next;next.name="extra";next.id=9;next.type=p;next.index=100;
    check(builder->add_member(&next)==t::RETCODE_OK);
    auto extended=builder->build();const auto modern_extended=x::to_modern_struct(extended);
    check(modern_extended!=modern && modern_extended.members().size()==2 && modern_extended.member(9).name()=="extra");
    check(modern.members().size()==1 && classic->get_member_count()==1);
    builder.reset();extended.reset();classic.reset();
    check(modern_extended.member(7).name()=="value" && reflected==modern && member->get_name()=="value");
    const auto newer=modern_extended.add_member(m::MemberType("third",primitive,m::annotation::Id(11)));
    check(x::to_traditional(newer)->get_member_count()==3 && modern_extended.members().size()==2);
    auto collection=t::DynamicTypeBuilderFactory::create_sequence_type(p,20)->build();
    const auto generic=x::to_modern(collection);
    check(generic.kind()==m::TypeKind::SEQUENCE_TYPE);
    t::TypeDescriptor td;check(x::to_traditional(generic)->get_descriptor(td)==t::RETCODE_OK && td.bound==t::BoundSeq{20});
    // Typed collection projections retain the original child references and bounds.
    const auto sequence=x::to_modern_sequence(collection);
    check(sequence==generic && sequence.bounds()==20 && sequence.element_type().kind()==m::TypeKind::INT_32_TYPE);
    collection.reset();check(sequence.element_type().name()=="int32_t");
    auto unbounded=t::DynamicTypeBuilderFactory::create_sequence_type(p,0)->build();
    check(x::to_modern_sequence(unbounded).bounds()==m::CollectionType::UNBOUNDED);
    auto ambiguous=t::DynamicTypeBuilderFactory::create_sequence_type(p,(std::numeric_limits<std::uint32_t>::max)())->build();
    check(bool(ambiguous));rejects([&]{(void)x::to_modern_sequence(ambiguous);});
    rejects([&]{(void)x::to_modern_sequence({});});
    rejects([&]{(void)x::to_modern_sequence(p);});
    m::MapType map(primitive,sequence,12);
    auto typed_map=x::to_modern_map(x::to_traditional(map));
    check(typed_map==map && typed_map.bounds()==12 && typed_map.key_type()==map.key_type());
    check(x::to_modern_sequence(x::to_traditional(typed_map.value_type())).bounds()==20);
    rejects([&]{(void)x::to_modern_map(unbounded);});
    const auto string=x::to_modern_string(t::DynamicTypeBuilderFactory::create_string_type(32)->build());
    check(string.kind()==m::TypeKind::STRING_TYPE && string.bounds()==32);
    rejects([&]{(void)x::to_modern_string(t::DynamicTypeBuilderFactory::create_wstring_type(8)->build());});
    // Union single-label projection uses the existing typed native domain checks.
    const m::UnionType<std::int32_t> choice("Choice",primitive,{{-4,m::MemberType("one",primitive,m::annotation::Id(5))}});
    auto choice_classic=x::to_traditional(choice);
    const auto choice_modern=x::to_modern_union<std::int32_t>(choice_classic);
    check(choice_modern==choice && choice_modern.members()[0].discriminator()==-4 && choice_modern.member(5).name()=="one");
    rejects([&]{(void)x::to_modern_union<std::uint32_t>(choice_classic);});
    rejects([&]{(void)x::to_modern_union<std::int32_t>({});});
    auto union_builder=t::DynamicTypeBuilderFactory::create_type_copy(choice_classic);
    t::MemberDescriptor multi;multi.name="multi";multi.type=p;multi.label={1,2};multi.index=100;
    check(union_builder->add_member(&multi)==t::RETCODE_OK);
    const auto multi_type=union_builder->build();
    check(x::to_modern(multi_type).kind()==m::TypeKind::UNION_TYPE);
    rejects([&]{(void)x::to_modern_union<std::int32_t>(multi_type);});
    const auto u64=m::PrimitiveType<std::uint64_t>();
    const m::UnionType<std::uint64_t> wide("Wide",u64,{{(std::numeric_limits<std::uint64_t>::max)(),m::MemberType("max",primitive)}});
    const auto wide_roundtrip=x::to_modern_union<std::uint64_t>(x::to_traditional(wide));
    check(wide_roundtrip==wide && wide_roundtrip.members()[0].discriminator()==(std::numeric_limits<std::uint64_t>::max)());
    auto mask=t::DynamicTypeBuilderFactory::create_bitmask_type(8)->build();
    check(bool(mask));rejects([&]{(void)x::to_modern(mask);});
    auto unsupported_child=t::DynamicTypeBuilderFactory::create_sequence_type(mask,8)->build();
    check(bool(unsupported_child));rejects([&]{(void)x::to_modern_sequence(unsupported_child);});
    // Custom annotation survives generic roundtrip; typed reflection rejects.
    t::TypeDescriptor tag;tag.kind=t::TK_ANNOTATION;tag.name="Tag";
    auto schema=t::DynamicTypeBuilderFactory::create_type(&tag);
    t::MemberDescriptor parameter;parameter.name="value";parameter.type=p;
    check(schema->add_member(&parameter)==t::RETCODE_OK);
    t::AnnotationDescriptor custom;custom.type(schema->build());check(custom.set_value("value","8")==t::RETCODE_OK);
    auto edited=t::DynamicTypeBuilderFactory::create_type_copy(x::to_traditional(modern));
    check(edited->apply_annotation(&custom)==t::RETCODE_OK);auto annotated=edited->build();
    const auto retained=x::to_modern(annotated);auto roundtrip=x::to_traditional(retained);
    check(roundtrip->get_annotation_count()==annotated->get_annotation_count());
    rejects([&]{(void)retained.annotations();});
    rejects([&]{(void)x::to_modern_struct(annotated);});
    annotated.reset();edited.reset();
    bool found=false;for(std::uint32_t i=0;i<roundtrip->get_annotation_count();++i) {
        t::AnnotationDescriptor a;check(roundtrip->get_annotation(a,i)==t::RETCODE_OK);
        if(a.type()->get_name()=="Tag") {check(a.equals(&custom));found=true;}
    }
    check(found);
}
