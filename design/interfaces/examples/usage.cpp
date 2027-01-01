// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// 설계 검증용 compile-only 예제. 선언뿐인 초안 함수는 링크/실행하지 않는다.
#include <dds/xtypes/draft/DynamicData.hpp>
#include <dds/xtypes/draft/DynamicCodec.hpp>
#include <dds/xtypes/draft/StaticCodec.hpp>
#include <dds/xtypes/draft/Codegen.hpp>
#include <dds/xtypes/draft/TypeRegistration.hpp>
#include <dds/xtypes/draft/TypeLookupStore.hpp>
#include <dds/xtypes/draft/StaticKeyHash.hpp>
#include <dds/xtypes/draft/DynamicKeyHash.hpp>
#include <dds/xtypes/draft/TypeFrontend.hpp>
#include <dds/xtypes/draft/TextDataCodec.hpp>
#include <type_traits>
#include <utility>

namespace dds::xtypes::draft {
struct Sample { std::int32_t value; };
template<> struct MemberTraits<Sample,7> {
    static std::int32_t& get(Sample& x) { return x.value; }
    static const std::int32_t& get(const Sample& x) { return x.value; }
};
static_assert(std::is_same_v<decltype(static_member<Sample,7>(std::declval<Sample&>())),std::int32_t&>);
static_assert(std::is_same_v<decltype(static_member<Sample,7>(std::declval<const Sample&>())),const std::int32_t&>);
static_assert(!std::is_copy_constructible_v<DynamicTypeBuilder>);
static_assert(!std::is_copy_constructible_v<DynamicData>);
static_assert(!std::is_copy_constructible_v<ValueLoan>);
static_assert(std::is_copy_constructible_v<DynamicType>);
static_assert(!std::is_default_constructible_v<WireOptions>);

Status example_dynamic(Bytes& out) {
    DynamicTypeBuilder builder;
    DraftTypeId scalar, root;
    if (auto rc=builder.reserve_type(scalar); rc!=Status::Ok) return rc;
    DraftTypeDescriptor prim{}; prim.attributes.kind=TypeKind::Int32;
    if (auto rc=builder.define_type(scalar,prim); rc!=Status::Ok) return rc;
    if (auto rc=builder.reserve_type(root); rc!=Status::Ok) return rc;
    DraftTypeDescriptor st{}; st.attributes.kind=TypeKind::Structure;
    st.attributes.name="Sample"; st.attributes.extensibility=Extensibility::Final;
    if (auto rc=builder.define_type(root,st); rc!=Status::Ok) return rc;
    DraftMemberDescriptor member{}; member.attributes.id=7; member.attributes.name="value"; member.type=scalar;
    if (auto rc=builder.add_member(root,member); rc!=Status::Ok) return rc;
    DynamicType type;
    if (auto rc=builder.build(root,type); rc!=Status::Ok) return rc;
    DynamicData data;
    if (auto rc=DynamicDataFactory::create_data(type,data); rc!=Status::Ok) return rc;
    if (auto rc=data.write_int32(Field{7},42); rc!=Status::Ok) return rc;
    const WireOptions wire{Encoding::Xcdr2,Endian::Little,Framing::RtpsEncapsulation,Projection::Sample,MapProfile::NotApplicable};
    std::shared_ptr<const SerializationIR> ir;
    if (auto rc=SerializationIR::lower(type.model_type(),wire,ir); rc!=Status::Ok) return rc;
    std::shared_ptr<const WirePlan> plan;
    if (auto rc=WirePlan::compile(ir,plan); rc!=Status::Ok) return rc;
    std::shared_ptr<const DynamicCodec> codec;
    if (auto rc=DynamicCodec::bind(plan,data,codec); rc!=Status::Ok) return rc;
    return codec->serialize(data,out);
}
Status example_static(Sample& value, ByteView input) {
    static_member<Sample,7>(value)=42;
    const WireOptions wire{Encoding::Xcdr2,Endian::Little,Framing::RtpsEncapsulation,Projection::Sample,MapProfile::NotApplicable};
    return StaticCodec<Sample>::deserialize(input,wire,value);
}
Status example_static_key(const Sample& value, KeyHash& out) {
    return StaticKeyHash<Sample>::calculate(value,out);
}
Status example_dynamic_key(const DynamicData& value, KeyHash& out) {
    return calculate_dynamic_key_hash(value,out);
}
Status example_frontend(const SourceText& text, std::vector<GeneratedFile>& files) {
    ModelDocument model;
    std::vector<Diagnostic> errors;
    if (auto rc=TypeParser::parse(TypeSyntax::Idl,text,{},model,errors); rc!=Status::Ok) return rc;
    return CodeGenerator::generate(model,{},files);
}
} // namespace dds::xtypes::draft
