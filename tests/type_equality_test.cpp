// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
#include <limits>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
const ArenaLimits limits{{64,256},100000};
TypeRef make_recursive(bool changed=false,bool reverse=false) {
    TypeArenaBuilder b(limits);
    auto a=b.reserve_node(),c=b.reserve_node(),d=b.reserve_node();
    auto root=reverse?d:a,scalar=c,seq=reverse?a:d;
    b.define_node(scalar,PrimitiveSpec{Kind::Int32});
    b.define_node(seq,SequenceSpec{root,changed?8u:0u});
    b.define_node(root,StructSpec{"Node",AggregateExt::Final,{},{{7,"value",scalar},{8,"children",seq}}});
    return TypeRef(b.freeze(),root);
}
}
int main() {
    const auto a=make_recursive(),b=make_recursive(false,true),c=make_recursive(true);
    check(!a.same_node(b) && same_resolved_declaration(a,b));
    check(same_resolved_declaration(b,a) && !same_resolved_declaration(a,c));
    ResolvedTypeComparison reusable(100000);
    check(reusable.compare(make_recursive(),make_recursive(false,true)));
    check(!reusable.compare(make_recursive(),make_recursive(true)));
    check(reusable.compare(a,b));
    check(same_resolved_declaration({},{}));check(!same_resolved_declaration(a,{}));
    rejects<std::length_error>([&]{same_resolved_declaration(a,b,1);});
    const TypeView av(a),bv(b),cv(c);
    check(av.same_resolved_type(bv) && !av.same_resolved_type(cv));
    check(av.get_member(7)->same_resolved_member(*bv.get_member(7)));
    check(!av.get_member(7)->same_resolved_member(*bv.get_member(8)));
    check(!av.get_member(7)->same_resolved_member(*cv.get_member(7)));
    TypeArenaBuilder src(limits);
    auto p=src.reserve_node(),alias=src.reserve_node(),root=src.reserve_node(),param=src.reserve_node();
    src.define_node(p,PrimitiveSpec{Kind::Int32});
    src.define_node(alias,AliasSpec{"Number",p});
    src.define_node(root,StructSpec{"Record",AggregateExt::Final,{},{{7,"value",alias}}});
    src.define_node(param,StringSpec{Kind::String8,64});
    auto arena=src.freeze();
    auto tag=std::make_shared<const AnnotationDeclaration>(arena,"Tag",std::vector<AnnotationParameter>{{"text",param,AnnotationValue{std::string("default")}}});
    const auto metadata=[&](int change) {
        AnnotationAttachmentBuilder custom(arena);custom.add_custom({root,AnnotationSiteKind::Type},tag,{{0,std::string(change==1?"different":"text")}});
        MemberDefaultBuilder defaults(arena);defaults.add_alias(alias,std::int64_t{4});defaults.add({root,0},std::int64_t{change==2?6:5});
        NumericRangeBuilder ranges(arena);ranges.add_alias(alias,{AnnotationValue{std::int64_t{0}},AnnotationValue{std::int64_t{20}}});
        ranges.add_member({root,0},{AnnotationValue{std::int64_t{0}},AnnotationValue{std::int64_t{change==3?12:10}}});
        TypeUsageBuilder usage(arena);usage.add(root,{{},{all_representations,change==4?1u:4u}});
        BuiltinTextBuilder text;text.set_unit(change==5?"km":"m");
        BuiltinSiteBuilder builtin(arena);builtin.add_text({root,AnnotationSiteKind::StructMember,0},text.freeze());
        return std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{custom.freeze(),defaults.freeze(),ranges.freeze(),usage.freeze(),builtin.freeze()});
    };
    const TypeRef original(arena,root,metadata(0));
    check(same_resolved_declaration(original,TypeRef(arena,root,metadata(0))));
    for (int i=1;i<=5;++i) check(!same_resolved_declaration(original,TypeRef(arena,root,metadata(i))));
    check(!same_resolved_declaration(original,TypeRef(arena,root)));
    const auto copied=TypeBuilderFactoryCore::create_type_copy(original,limits)->build().model_type();
    check(same_resolved_declaration(original,copied));
    check(!same_resolved_declaration(original.related(alias),original.related(p)));
    auto changed=TypeBuilderFactoryCore::create_type_copy(original,limits);changed->set_member_default(0,std::int64_t{7});
    check(!same_resolved_declaration(original,changed->build().model_type()));
    const auto float_record=[](float f) {
        auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Float32,limits);
        TypeBuilderCore builder(limits);auto id=builder.import_type(primitive);
        builder.define_type(StructSpec{"FloatRecord",AggregateExt::Final,{},{{7,"v",builder.local_id(id)}}},{id});
        builder.set_member_default(0,f);return builder.build().model_type();
    };
    auto n=std::numeric_limits<float>::quiet_NaN();
    check(same_resolved_declaration(float_record(n),float_record(n)));
    check(!same_resolved_declaration(float_record(0.0f),float_record(-0.0f)));
}
