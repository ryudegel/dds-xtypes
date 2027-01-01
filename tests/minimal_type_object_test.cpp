// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "test_check.hpp"
#include <dds/xtypes/detail/MinimalTypeObject.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <cstdlib>
namespace w=dds::xtypes::type_object_preview;
namespace n=dds::xtypes::detail;
using n::Kind;
namespace {
using xtypes_test::rejects;
}
int main() {
    using Equivalence=w::MinimalEquivalenceResult;
    const auto equivalent=Equivalence::Equivalent, different=Equivalence::NotEquivalent;
    const w::TypeIdentifier integer{Kind::Int32},string_id{w::StringIdentifier{0x70,16}};
    check(w::MinimalEquivalence::check(integer,integer)==equivalent);
    check(w::MinimalEquivalence::check(integer,string_id)==different);
    check(w::MinimalEquivalence::check(string_id,{w::StringIdentifier{0x70,17}})==different);
    const w::TypeIdentifier vector{w::TypeIdentifier::PlainCollection{0x80,0xf3,1,0,{5},{integer}}};
    const w::TypeIdentifier matrix{w::TypeIdentifier::PlainCollection{0x90,0xf3,1,0,{2,3},{vector}}};
    check(w::MinimalEquivalence::check(matrix,matrix)==equivalent);
    auto changed=matrix;
    std::get<w::TypeIdentifier::PlainCollection>(changed.value).bounds[1]=4;
    check(w::MinimalEquivalence::check(changed,matrix)==different);
    check(w::MinimalEquivalence::check(matrix,changed)==different);
    std::get<w::TypeIdentifier::PlainCollection>(changed.value).equivalence_kind=0xf1;
    rejects<std::invalid_argument>([&]{(void)w::MinimalEquivalence::check(changed,matrix);});
    rejects<std::length_error>([&]{(void)w::MinimalEquivalence::check(matrix,matrix,{},{},{},{},1);});
    const w::MinimalHash unhashed{};
    const w::MinimalDependencies unverified{{unhashed.bytes,w::MinimalAliasType{0,0,integer}}};
    check(w::MinimalEquivalence::check({unhashed},{unhashed},unverified,unverified)==Equivalence::Indeterminate);

    w::CompleteToMinimalIds ids;
    w::CompleteHash ch{};ch.bytes[0]=1;
    w::MinimalHash mh{};mh.bytes[0]=2;
    ids.objects.emplace(ch.bytes,mh);ids.components.emplace(ch.bytes,mh);
    auto project=[&](const w::CompleteTypeObject& o,w::MinimalProjectionPolicy p={}) {return w::MinimalProjection::project(o,ids,10000,p);};
    const w::CompleteAliasType alias{{"M::Alias"},{ch}};
    check(std::get<w::MinimalHash>(std::get<w::MinimalAliasType>(project(alias)).related_type.value).bytes==mh.bytes);
    rejects<std::invalid_argument>([&]{(void)w::MinimalProjection::project(alias,{});});
    const w::CompleteAliasType wrong{{"M::Alias"},{mh}};
    rejects<std::invalid_argument>([&]{(void)project(wrong);});
    rejects<std::invalid_argument>([&]{(void)n::CompleteObjectImport::import(wrong,{},{{10,10},100});});
    const w::CompleteAliasType scc{{"M::Alias"},{w::CompleteComponentMemberId{ch,3,2}}};
    const auto sc=std::get<w::MinimalComponentMemberId>(std::get<w::MinimalAliasType>(project(scc)).related_type.value);
    check(sc.component.bytes==mh.bytes && sc.length==3 && sc.index==2);
    const w::TypeIdentifier::PlainCollection seq{0x80,0xf2,1,0,{8},{{ch}}};
    const w::CompleteSequenceType sequence{0,16,{},1,{seq}};
    const auto sq=std::get<w::MinimalSequenceType>(project(sequence));
    const auto& child=std::get<w::TypeIdentifier::PlainCollection>(sq.element.value);
    check(child.equivalence_kind==0xf1 && std::get<w::MinimalHash>(child.children[0].value).bytes==mh.bytes);
    const w::TypeIdentifier::PlainCollection both{0x80,0xf3,5,0,{8},{{Kind::Int32}}};
    const auto both_out=std::get<w::MinimalAliasType>(project(w::CompleteAliasType{{"M::Plain"},{both}}));
    const auto& both_id=std::get<w::TypeIdentifier::PlainCollection>(both_out.related_type.value);
    check(both_id.equivalence_kind==0xf3 && both_id.element_flags==5);
    const w::CompleteArrayType array{0,{2,3},{},1,{Kind::Int32}};
    check(std::get<w::MinimalArrayType>(project(array)).dimensions==array.dimensions);
    const w::CompleteMapType map{0,7,{},1,{Kind::UInt32},1,{ch}};
    const auto mp=std::get<w::MinimalMapType>(project(map));
    check(mp.bound==7 && std::get<Kind>(mp.key.value)==Kind::UInt32 && std::get<w::MinimalHash>(mp.element.value).bytes==mh.bytes);
    const w::CompleteStructType st{0x1c,{"M::S"},{},{{9,1,{Kind::Int32},"last"},{1,0x31,{ch},"first"}}};
    rejects<std::invalid_argument>([&]{(void)project(st);});
    const w::MinimalProjectionPolicy sorted{w::MinimalMemberOrder::AnnexBMemberId,w::MinimalMemberFlags::RequireAgreement};
    const auto ms=std::get<w::MinimalStructType>(project(st,sorted));
    check(ms.flags==4 && ms.members[0].id==1 && ms.members[1].name_hash==n::name_hash_bytes("last"));
    const w::MinimalProjectionPolicy declaration{w::MinimalMemberOrder::DeclarationOrder,w::MinimalMemberFlags::RequireAgreement};
    check(std::get<w::MinimalStructType>(project(st,declaration)).members[0].id==9);
    auto duplicate=st;duplicate.members[0].id=1;
    rejects<std::invalid_argument>([&]{(void)project(duplicate,sorted);});
    auto ext=sequence;ext.element_flags=5;
    rejects<std::invalid_argument>([&]{(void)project(ext);});
    const w::MinimalProjectionPolicy named{w::MinimalMemberOrder::AnnexBMemberId,w::MinimalMemberFlags::NamedBits};
    const w::MinimalProjectionPolicy numeric{w::MinimalMemberOrder::AnnexBMemberId,w::MinimalMemberFlags::AnnexBNumericMask};
    check(std::get<w::MinimalSequenceType>(project(ext,named)).element_flags==1);
    check(std::get<w::MinimalSequenceType>(project(ext,numeric)).element_flags==5);
    const w::CompleteUnionType un{2,{"M::U"},1,{Kind::Int32},{{1,1,{Kind::Boolean},{1},"on"},{2,0x41,{Kind::Int32},{},"other"}}};
    rejects<std::invalid_argument>([&]{(void)project(un);});
    check(std::get<w::MinimalUnionType>(project(un,named)).members[1].flags==0x41);
    check(std::get<w::MinimalUnionType>(project(un,numeric)).members[1].flags==1);
    // No original declaration witnesses in the following four objects.
    const w::CompleteEnumeratedType en{0,8,{"M::E"},{{-3,0,"neg"},{8,0,"pos"}}};
    check(std::get<w::MinimalEnumeratedType>(project(en)).literals[0].value==-3);
    const w::CompleteBitmaskType bm{0,64,{"M::M"},{{1,0,"low"},{63,0,"high"}}};
    check(std::get<w::MinimalBitmaskType>(project(bm)).bits[1].position==63);
    const w::CompleteBitsetType bs{0,{"M::B"},{{2,0,4,Kind::UInt8,"small"},{16,0,8,Kind::UInt16,"large"}}};
    check(std::get<w::MinimalBitsetType>(project(bs)).fields[1].bitcount==8);
    const w::CompleteAnnotationType an{0,{"M::A"},{{0,{Kind::Int32},"count",Kind::Int32,std::int64_t{3}},
        {0,{Kind::Boolean},"enable",Kind::Boolean,true}}};
    const auto ma=std::get<w::MinimalAnnotationType>(project(an));
    check(ma.parameters.size()==2 && ma.parameters[0].name_hash<ma.parameters[1].name_hash);
    auto bad=an;bad.parameters[0].value_kind=Kind::Int16;
    rejects<std::invalid_argument>([&]{(void)project(bad);});
    bad=an;bad.parameters[1].name="count";
    rejects<std::invalid_argument>([&]{(void)project(bad);});
    auto bad_seq=sequence;std::get<w::TypeIdentifier::PlainCollection>(bad_seq.element.value).equivalence_kind=0xf3;
    rejects<std::invalid_argument>([&]{(void)project(bad_seq);});
    auto dep_value=an;dep_value.parameters[0].type={ch};dep_value.parameters[0].value_kind=Kind::Enum;
    check(std::get<w::MinimalAnnotationType>(project(dep_value)).parameters.size()==2);
    dep_value.parameters[0].default_value=true;
    rejects<std::invalid_argument>([&]{(void)project(dep_value);});
    auto bad_enum=en;bad_enum.literals[1].value=128;
    rejects<std::invalid_argument>([&]{(void)project(bad_enum);});
    auto bad_scc=scc;std::get<w::CompleteComponentMemberId>(bad_scc.related_type.value).index=0;
    rejects<std::invalid_argument>([&]{(void)project(bad_scc);});
    auto no_components=ids;no_components.components.clear();
    rejects<std::invalid_argument>([&]{(void)w::MinimalProjection::project(scc,no_components);});
    w::TypeIdentifier deep{Kind::Int32};
    for (unsigned i=0;i<65;++i) deep={w::TypeIdentifier::PlainCollection{0x80,0xf3,1,0,{1},{std::move(deep)}}};
    rejects<std::length_error>([&]{(void)project(w::CompleteAliasType{{"Deep"},deep});});
    rejects<std::length_error>([&]{(void)w::MinimalProjection::project(st,ids,1,sorted);});

    // Independent received Minimal references, without Complete objects or IDL.
    using Validator=w::MinimalDependencyValidator;
    w::MinimalHash h1{},h2{},h3{},group{},other{};
    h1.bytes[0]=11;h2.bytes[0]=12;h3.bytes[0]=13;group.bytes[0]=21;other.bytes[0]=22;
    w::MinimalDependencies deps{{h1.bytes,w::MinimalAliasType{0,0,{h2}}},
        {h2.bytes,w::MinimalMapType{0,8,1,{Kind::UInt32},1,{h3}}},
        {h3.bytes,w::MinimalEnumeratedType{0,8,{{0,0,{}}}}}};
    Validator::validate({h1},deps);
    Validator::validate({Kind::Int32},{});
    Validator::validate({w::StringIdentifier{0x70,255}},{});
    Validator::validate({w::TypeIdentifier::PlainCollection{0xa0,0xf1,1,1,{8},{{h1},{Kind::UInt32}}}},deps);
    rejects<std::invalid_argument>([&]{Validator::validate({w::TypeIdentifier::PlainCollection{0xa0,0xf3,1,1,{8},{{h1},{Kind::UInt32}}}},deps);});
    rejects<std::invalid_argument>([&]{Validator::validate({w::TypeIdentifier::PlainCollection{0x90,0xf3,1,0,{0},{{Kind::Int32}}}},{});});
    rejects<std::invalid_argument>([&]{Validator::validate({w::StringIdentifier{0x70,256}},{});});
    rejects<std::invalid_argument>([&]{Validator::validate({Kind::None},{});});
    rejects<std::invalid_argument>([&]{Validator::validate({ch},deps);});
    auto missing=deps;missing.erase(h3.bytes);
    rejects<std::invalid_argument>([&]{Validator::validate({h1},missing);});
    auto cycle=deps;cycle[h3.bytes]=w::MinimalAliasType{0,0,{h1}};
    rejects<std::invalid_argument>([&]{Validator::validate({h1},cycle);});
    auto unrelated=deps;unrelated[h3.bytes]=w::MinimalAliasType{0,0,{ch}};
    Validator::validate({Kind::Int32},unrelated); // Only reachable entries are checked.
    const w::TypeIdentifier c1{w::MinimalComponentMemberId{group,2,1}},c2{w::MinimalComponentMemberId{group,2,2}};
    const w::TypeIdentifier o1{w::MinimalComponentMemberId{other,2,1}},o2{w::MinimalComponentMemberId{other,2,2}};
    const w::TypeIdentifier recursive_seq{w::TypeIdentifier::PlainCollection{0x80,0xf1,1,0,{8},{c2}}};
    w::MinimalComponents groups{{group.bytes,{w::MinimalStructType{4,{},{{1,1,recursive_seq,{}},{2,1,{h1},{}}}},
        w::MinimalSequenceType{0,8,1,c1}}}};
    Validator::validate(c1,deps,groups);Validator::validate(c2,deps,groups);
    rejects<std::invalid_argument>([&]{Validator::validate(c1,deps);});
    rejects<std::invalid_argument>([&]{Validator::validate({w::MinimalComponentMemberId{group,3,1}},deps,groups);});
    rejects<std::invalid_argument>([&]{Validator::validate({w::MinimalComponentMemberId{group,2,0}},deps,groups);});
    rejects<std::invalid_argument>([&]{Validator::validate({w::MinimalComponentMemberId{group,1,1}},deps,groups);});
    rejects<std::invalid_argument>([&]{Validator::validate({w::MinimalComponentMemberId{{},2,1}},deps,groups);});
    auto disconnected=groups;disconnected[group.bytes][1]=w::MinimalSequenceType{0,8,1,{Kind::Int32}};
    rejects<std::invalid_argument>([&]{Validator::validate(c1,deps,disconnected);});
    auto one_way=groups;one_way[group.bytes][0]=w::MinimalSequenceType{0,8,1,{Kind::Int32}};
    rejects<std::invalid_argument>([&]{Validator::validate(c1,deps,one_way);});
    auto cross=groups;cross[other.bytes]={w::MinimalMapType{0,8,1,o2,1,c1},w::MinimalSequenceType{0,8,1,o1}};
    std::get<w::MinimalStructType>(cross[group.bytes][0]).members.push_back({3,1,o1,{}});
    rejects<std::invalid_argument>([&]{Validator::validate(c1,deps,cross);});
    auto mixed=deps;mixed[h3.bytes]=w::MinimalAliasType{0,0,c1};
    rejects<std::invalid_argument>([&]{Validator::validate(c1,mixed,groups);});
    auto leaves=deps;leaves[h1.bytes]=w::MinimalAnnotationType{0,{{0,{h2},{},Kind::Int32,std::int64_t{0}}}};
    leaves[h2.bytes]=w::MinimalUnionType{2,1,{h3},{{1,1,{Kind::Int32},{1},{}}}};
    leaves[h3.bytes]=w::MinimalBitmaskType{0,8,{{0,0,{}}}};
    Validator::validate({h1},leaves);
    leaves[h3.bytes]=w::MinimalBitsetType{0,{}};Validator::validate({h1},leaves);
    leaves[h3.bytes]=w::MinimalArrayType{0,{2,3},1,{Kind::Int32}};Validator::validate({h1},leaves);
    rejects<std::length_error>([&]{Validator::validate(c1,deps,groups,1);});
    rejects<std::length_error>([&]{Validator::validate(deep,{});});

    // Object checks are opt-in in addition to reference closure checks.
    // Validate decoded fields directly; no original IDL or Complete witnesses.
    const auto validate_object=[&](const w::MinimalTypeObject& obj,w::MinimalProjectionPolicy policy={}) {
        Validator::validate_objects({h1},{{h1.bytes,obj}}, {},10000,policy);
    };
    const auto bad_object=[&](const w::MinimalTypeObject& obj,w::MinimalProjectionPolicy policy={}) {
        rejects<std::invalid_argument>([&]{validate_object(obj,policy);});
    };
    validate_object(w::MinimalAliasType{0,0,{Kind::Int32}});
    bad_object(w::MinimalAliasType{1,0,{Kind::Int32}});
    bad_object(w::MinimalAliasType{0,1,{Kind::Int32}});
    w::MinimalStructType valid_struct{2,{},{{1,0x31,{Kind::Int32},{}},{2,1,{Kind::Boolean},{}}}};
    validate_object(valid_struct);
    auto bad_struct=valid_struct;bad_struct.flags=3;bad_object(bad_struct);
    bad_struct=valid_struct;bad_struct.members[1].id=1;bad_object(bad_struct);
    bad_struct=valid_struct;bad_struct.members[1].id=0x10000000u;bad_object(bad_struct);
    bad_struct=valid_struct;bad_struct.members[0].flags=0x39;bad_object(bad_struct);
    bad_struct=valid_struct;bad_struct.members[0].flags=0;bad_object(bad_struct);
    bad_struct=valid_struct;std::swap(bad_struct.members[0],bad_struct.members[1]);
    bad_object(bad_struct);validate_object(bad_struct,declaration);
    bad_struct=valid_struct;bad_struct.base={Kind::Int32};bad_object(bad_struct);
    w::MinimalUnionType valid_union{2,1,{Kind::Boolean},{{1,1,{Kind::Int32},{0},{}},{2,1,{Kind::Int32},{1},{}}}};
    validate_object(valid_union);
    auto bad_union=valid_union;bad_union.members[1].labels={0};bad_object(bad_union);
    bad_union=valid_union;bad_union.members[1].labels={2};bad_object(bad_union);
    bad_union=valid_union;bad_union.discriminator={Kind::Float64};bad_object(bad_union);
    bad_union=valid_union;bad_union.discriminator_flags=3;bad_object(bad_union);
    bad_union=valid_union;bad_union.members.clear();bad_object(bad_union);
    auto default_union=valid_union;default_union.members[1].labels.clear();default_union.members[1].flags=0x41;
    bad_object(default_union);validate_object(default_union,named);
    default_union.members[1].flags=1;validate_object(default_union,numeric);bad_object(default_union,named);
    default_union.members[0].labels.clear();bad_object(default_union,numeric);
    validate_object(w::MinimalSequenceType{0,0,1,{Kind::Int32}});
    bad_object(w::MinimalSequenceType{0,0,0,{Kind::Int32}});
    bad_object(w::MinimalSequenceType{0,0,5,{Kind::Int32}});
    validate_object(w::MinimalSequenceType{0,0,5,{Kind::Int32}},numeric);
    bad_object(w::MinimalSequenceType{0,0,5,{Kind::Int32}},named);
    validate_object(w::MinimalMapType{0,1,1,{Kind::UInt32},1,{Kind::Int32}});
    bad_object(w::MinimalMapType{0,1,8,{Kind::UInt32},1,{Kind::Int32}});
    validate_object(w::MinimalArrayType{0,{2,3},1,{Kind::Int32}});
    bad_object(w::MinimalArrayType{0,{2,0},1,{Kind::Int32}});
    bad_object(w::MinimalArrayType{0,{},1,{Kind::Int32}});
    validate_object(w::MinimalEnumeratedType{0,8,{{-1,0,{}},{127,0,{}}}});
    bad_object(w::MinimalEnumeratedType{0,8,{{128,0,{}}}});
    bad_object(w::MinimalEnumeratedType{0,8,{{0,0,{}},{0,0,{}}}});
    bad_object(w::MinimalEnumeratedType{0,0,{{0,0,{}}}});
    bad_object(w::MinimalEnumeratedType{0,8,{{0,64,{}},{1,64,{}}}},named);
    validate_object(w::MinimalBitmaskType{0,64,{{0,0,{}},{63,0,{}}}});
    bad_object(w::MinimalBitmaskType{0,64,{{64,0,{}}}});
    bad_object(w::MinimalBitmaskType{0,8,{{2,0,{}},{1,0,{}}}});
    validate_object(w::MinimalBitsetType{0,{{0,0,4,Kind::UInt8,{}},{4,0,16,Kind::UInt16,{}}}});
    bad_object(w::MinimalBitsetType{0,{{0,0,5,Kind::UInt8,{}},{4,0,16,Kind::UInt16,{}}}});
    bad_object(w::MinimalBitsetType{0,{{0,0,9,Kind::UInt8,{}}}});
    w::MinimalAnnotationType valid_annotation{0,{{0,{Kind::Int32},{},Kind::Int32,std::int64_t{3}}}};
    validate_object(valid_annotation);
    auto bad_annotation=valid_annotation;bad_annotation.parameters[0].value_kind=Kind::Int16;bad_object(bad_annotation);
    bad_annotation=valid_annotation;bad_annotation.parameters[0].default_value=true;bad_object(bad_annotation);
    bad_annotation=valid_annotation;bad_annotation.parameters.push_back(bad_annotation.parameters[0]);bad_object(bad_annotation);
    bad_annotation=valid_annotation;bad_annotation.parameters[0].type={w::StringIdentifier{0x70,2}};
    bad_annotation.parameters[0].value_kind=Kind::String8;bad_annotation.parameters[0].default_value=std::string("abc");bad_object(bad_annotation);

    // Dependent types: bounded aliases, base kind/extensibility and inherited
    // IDs, enum discriminator labels, enum-valued annotation defaults.
    w::MinimalDependencies semantics{{h1.bytes,w::MinimalStructType{2,{h2},{{2,1,{Kind::Int32},{}}}}},
        {h2.bytes,w::MinimalAliasType{0,0,{h3}}},{h3.bytes,w::MinimalStructType{2,{},{{1,1,{Kind::Int32},{}}}}}};
    const auto validate_semantics=[&]{Validator::validate_objects({h1},semantics);};
    validate_semantics();
    std::get<w::MinimalStructType>(semantics[h3.bytes]).members[0].id=2;
    rejects<std::invalid_argument>(validate_semantics);
    std::get<w::MinimalStructType>(semantics[h3.bytes]).members[0].id=1;
    std::get<w::MinimalStructType>(semantics[h3.bytes]).flags=4;
    rejects<std::invalid_argument>(validate_semantics);
    semantics[h3.bytes]=w::MinimalEnumeratedType{0,8,{{-1,0,{}},{2,0,{}}}};
    rejects<std::invalid_argument>(validate_semantics);
    semantics[h1.bytes]=w::MinimalUnionType{2,1,{h2},{{1,1,{Kind::Int32},{-1},{}},{2,1,{Kind::Boolean},{2},{}}}};
    validate_semantics();
    std::get<w::MinimalUnionType>(semantics[h1.bytes]).members[1].labels={3};
    rejects<std::invalid_argument>(validate_semantics);
    semantics[h1.bytes]=w::MinimalAnnotationType{0,{{0,{h2},{},Kind::Enum,std::int64_t{-1}}}};
    validate_semantics();
    std::get<w::MinimalAnnotationType>(semantics[h1.bytes]).parameters[0].default_value=std::int64_t{3};
    rejects<std::invalid_argument>(validate_semantics);
    w::MinimalComponents alias_cycle{{group.bytes,{w::MinimalAliasType{0,0,c2},w::MinimalAliasType{0,0,c1}}}};
    Validator::validate(c1,{},alias_cycle);
    rejects<std::invalid_argument>([&]{Validator::validate_objects(c1,{},alias_cycle);});
    w::MinimalComponents base_cycle{{group.bytes,{w::MinimalStructType{2,c2,{}},w::MinimalStructType{2,c1,{}}}}};
    Validator::validate(c1,{},base_cycle);
    rejects<std::invalid_argument>([&]{Validator::validate_objects(c1,{},base_cycle);});
    bad_object(w::MinimalMapType{0,1,1,{Kind::Float32},1,{Kind::Int32}});
    const w::TypeIdentifier wrong_key{w::TypeIdentifier::PlainCollection{0xa0,0xf3,1,1,{1},{{Kind::Int32},{Kind::Float32}}}};
    Validator::validate(wrong_key,{});
    rejects<std::invalid_argument>([&]{Validator::validate_objects(wrong_key,{});});
    w::MinimalDependencies annotation_data{{h1.bytes,w::MinimalSequenceType{0,8,1,{h2}}},{h2.bytes,valid_annotation}};
    Validator::validate({h1},annotation_data);
    rejects<std::invalid_argument>([&]{Validator::validate_objects({h1},annotation_data);});
    Validator::validate_objects({h2},annotation_data);
    Validator::validate_objects(c1,deps,groups);
    w::MinimalComponents nonaggregate{{group.bytes,{w::MinimalSequenceType{0,8,1,c2},w::MinimalSequenceType{0,8,1,c1}}}};
    Validator::validate(c1,{},nonaggregate); // graph-only contract unchanged
    rejects<std::invalid_argument>([&]{Validator::validate_objects(c1,{},nonaggregate);});
    // A recursive path through an aggregate and nested plain collections is legal in this check.
    const w::TypeIdentifier s1{w::MinimalComponentMemberId{group,3,1}},s2{w::MinimalComponentMemberId{group,3,2}},s3{w::MinimalComponentMemberId{group,3,3}};
    const w::TypeIdentifier array_of_s1{w::TypeIdentifier::PlainCollection{0x90,0xf1,1,0,{2},{s1}}};
    const w::TypeIdentifier map_to_s3{w::TypeIdentifier::PlainCollection{0xa0,0xf1,1,1,{4},{s3,{Kind::Int32}}}};
    w::MinimalComponents mixed_cycle{{group.bytes,{w::MinimalStructType{1,{},{{1,1,s2,{}}}},
        w::MinimalSequenceType{0,8,1,s3},w::MinimalSequenceType{0,8,1,s2}}}};
    std::get<w::MinimalSequenceType>(mixed_cycle[group.bytes][2]).element=array_of_s1;
    Validator::validate_objects(s1,{},mixed_cycle);
    std::get<w::MinimalSequenceType>(mixed_cycle[group.bytes][1]).element=map_to_s3;
    Validator::validate_objects(s1,{},mixed_cycle);

    rejects<std::length_error>([&]{Validator::validate_objects({h1},semantics,{},1);});
    // Base assignability is distinct from sample construction and QoS.
    using Compatibility=w::MinimalCompatibility;
    const auto assign=[](const w::TypeIdentifier& r,const w::TypeIdentifier& s) {
        return w::MinimalAssignability::check_non_aggregate(r,{},s,{});
    };
    const auto yes=Compatibility::Assignable,no=Compatibility::NotAssignable,unknown=Compatibility::Indeterminate;
    check(assign({Kind::Int16},{Kind::Int16})==yes);
    check(assign({Kind::Int32},{Kind::Int16})==no);
    check(assign({Kind::UInt32},{Kind::Int32})==no);
    check(assign({Kind::Char8},{Kind::Byte})==no);
    check(assign({w::StringIdentifier{0x70,2}},{w::StringIdentifier{0x71,1000}})==yes);
    check(assign({w::StringIdentifier{0x72,0}},{w::StringIdentifier{0x70,0}})==no);
    const w::TypeIdentifier seq_small{w::TypeIdentifier::PlainCollection{0x80,0xf3,1,0,{2},{{Kind::Int32}}}};
    const w::TypeIdentifier seq_large{w::TypeIdentifier::PlainCollection{0x81,0xf3,1,0,{1000},{{Kind::Int32}}}};
    check(assign(seq_small,seq_large)==yes && assign(seq_large,seq_small)==yes);
    const w::TypeIdentifier arr_a{w::TypeIdentifier::PlainCollection{0x90,0xf3,1,0,{2,3},{{Kind::Int32}}}};
    const w::TypeIdentifier arr_b{w::TypeIdentifier::PlainCollection{0x90,0xf3,1,0,{3,2},{{Kind::Int32}}}};
    check(assign(arr_a,arr_a)==yes && assign(arr_a,arr_b)==no);
    check(assign(seq_small,arr_a)==no);
    const w::TypeIdentifier map_a{w::TypeIdentifier::PlainCollection{0xa0,0xf3,1,1,{2},{{Kind::Int32},{Kind::UInt32}}}};
    const w::TypeIdentifier map_b{w::TypeIdentifier::PlainCollection{0xa1,0xf3,1,1,{1000},{{Kind::Int32},{Kind::UInt32}}}};
    const w::TypeIdentifier map_c{w::TypeIdentifier::PlainCollection{0xa0,0xf3,1,1,{2},{{Kind::Int32},{Kind::Int32}}}};
    check(assign(map_a,map_b)==yes && assign(map_a,map_c)==no);
    w::MinimalDependencies reader_deps{{h1.bytes,w::MinimalAliasType{0,0,{h2}}},
        {h2.bytes,w::MinimalSequenceType{0,10,1,{Kind::Int32}}}};
    w::MinimalDependencies writer_deps{{h1.bytes,w::MinimalSequenceType{0,20,1,{Kind::Int32}}}};
    const auto compare_deps=[&] {
        return w::MinimalAssignability::check_non_aggregate({h1},reader_deps,{h1},writer_deps);
    };
    check(compare_deps()==yes);
    std::get<w::MinimalSequenceType>(writer_deps[h1.bytes]).element={Kind::Int16};
    check(compare_deps()==no); // Equal received hash is not verified identity.
    writer_deps[h1.bytes]=valid_struct;
    check(compare_deps()==unknown);
    writer_deps[h1.bytes]=w::MinimalSequenceType{0,8,1,{h2}};
    writer_deps[h2.bytes]=valid_struct;
    check(compare_deps()==unknown);
    reader_deps[h1.bytes]=w::MinimalBitmaskType{0,16,{{0,0,{}}}};
    writer_deps[h1.bytes]=w::MinimalBitmaskType{0,16,{{3,0,{}}}};
    check(compare_deps()==yes);
    writer_deps[h1.bytes]=w::MinimalBitmaskType{0,9,{{3,0,{}}}};
    check(compare_deps()==no);
    check(w::MinimalAssignability::check_non_aggregate({Kind::UInt16},{},{h1},writer_deps)==yes);
    check(w::MinimalAssignability::check_non_aggregate({h1},reader_deps,{Kind::UInt16},{})==yes);
    check(w::MinimalAssignability::check_non_aggregate({Kind::UInt32},{},{h1},writer_deps)==no);
    reader_deps[h1.bytes]=w::MinimalEnumeratedType{0,8,{{0,0,{}}}};
    writer_deps[h1.bytes]=reader_deps[h1.bytes];
    check(compare_deps()==unknown);
    check(w::MinimalAssignability::check_non_aggregate(c1,deps,c1,deps,groups,groups)==unknown);
    rejects<std::invalid_argument>([&]{(void)w::MinimalAssignability::check_non_aggregate({h1},{},{Kind::Int32},{});});
    rejects<std::length_error>([&]{(void)w::MinimalAssignability::check_non_aggregate(seq_small,{},seq_large,{}, {},{},3);});
    // Aggregate compatibility is opt-in; preserve the previous leaf API.
    const auto nm=[](const char* text){return n::name_hash_bytes(text);};
    const w::MinimalStructMember x{1,1,{Kind::Int32},nm("x")};
    const w::MinimalStructMember y{2,1,{Kind::Boolean},nm("y")};
    const w::MinimalStructMember z{3,1,{Kind::Int16},nm("z")};
    w::MinimalDependencies ar{{h1.bytes,w::MinimalStructType{4,{}, {x,y}}}},
        aw{{h1.bytes,w::MinimalStructType{4,{}, {x,y,z}}}};
    const auto aggregate=[&](w::MinimalProjectionPolicy policy={}) {
        return w::MinimalAssignability::check_aggregate({h1},ar,{h1},aw,{}, {},1000000,policy);
    };
    check(aggregate()==yes);
    auto& sr=std::get<w::MinimalStructType>(ar.at(h1.bytes));
    auto& sw=std::get<w::MinimalStructType>(aw.at(h1.bytes));
    sw.members[2].flags=0x11;check(aggregate()==no);
    sw.members[2].flags=0x19;check(aggregate()==yes); // optional MU need not be present
    sw.members[2].flags=0x31;check(aggregate()==no); // missing writer key
    sw.members[2]=z;sw.members[0].name_hash=nm("different");check(aggregate()==no);
    sw.members[0]=x;sw.members[2].name_hash=nm("x");check(aggregate()==unknown);
    sw.members[2]=z;sw.members[0].type={Kind::Int16};check(aggregate()==no);
    sw.members[0]=x;sr.members={x};sw.members={z};check(aggregate()==no);
    sr.members={x,y};sw.members={x,y,z};sr.flags=2;sw.flags=2;
    check(aggregate()==unknown); // ID order is not proof of declaration order
    check(aggregate(declaration)==yes);
    std::swap(sw.members[0],sw.members[1]);check(aggregate(declaration)==no);
    std::swap(sw.members[0],sw.members[1]);sw.members[1].flags=9;check(aggregate(declaration)==no);
    sw.members[1]=y;sr.flags=1;sw.flags=1;check(aggregate(declaration)==no);
    sw.members.pop_back();check(aggregate(declaration)==yes);
    sw.flags=4;check(aggregate(declaration)==no);
    sr.flags=4;sr.members={x};sw.members={x};
    sr.members[0].flags=0x31;sw.members[0].flags=0x31;
    sr.members[0].type={w::StringIdentifier{0x70,3}};
    sw.members[0].type={w::StringIdentifier{0x70,5}};check(aggregate()==no);
    sr.members[0].type={w::StringIdentifier{0x70,0}};check(aggregate()==yes);
    sr.members[0].type=seq_small;sw.members[0].type=seq_large;check(aggregate()==no);
    sr.members[0].type=map_b;sw.members[0].type=map_a;check(aggregate()==yes);
    // Inherited members participate as an expanded prefix.
    sr.members={y};sr.base={h2};ar[h2.bytes]=w::MinimalStructType{4,{}, {x}};
    sw.members={x,y};check(aggregate()==yes);
    sr.members={y};sr.base={Kind::None};sr.members[0].type={h2};
    sw.members={y};sw.members[0].type={h2};aw[h2.bytes]=ar[h2.bytes];check(aggregate()==unknown);
    // Explicit case/default correspondence for all aggregate extensibilities.
    w::MinimalUnionType ur{4,1,{Kind::Int32},{{1,1,{Kind::Int32},{0},nm("x")},
        {2,0x41,{Kind::Int16},{},nm("y")}}};
    auto uw=ur;
    ar[h1.bytes]=ur;aw[h1.bytes]=uw;
    auto& rr=std::get<w::MinimalUnionType>(ar[h1.bytes]);
    auto& ww=std::get<w::MinimalUnionType>(aw[h1.bytes]);
    check(aggregate(named)==yes);
    ww.members[1].type={Kind::Int32};check(aggregate(named)==no);ww.members[1].type={Kind::Int16};
    ww.members.push_back({3,1,{Kind::Int16},{1},nm("z")});check(aggregate(named)==yes);
    ww.members.back().type={Kind::Int32};check(aggregate(named)==no);ww.members.pop_back();
    rr.members.push_back({3,1,{Kind::Int16},{1},nm("z")});check(aggregate(named)==yes);
    rr.members.back().type={Kind::Int32};check(aggregate(named)==no);rr.members.pop_back();
    rr.flags=1;ww.flags=1;check(aggregate(named)==yes);
    ww.members[0].labels={0,1};check(aggregate(named)==no);ww.members[0].labels={0};
    ww.members.pop_back();check(aggregate(named)==no);ww=ur;rr=ur;
    ww.members[0].labels={1};check(aggregate(named)==no);ww=ur;
    ww.discriminator_flags=0x21;check(aggregate(named)==no);ww=ur;
    rr.flags=2;ww.flags=2;check(aggregate(named)==yes);
    rr.members[1].flags=1;rr.members[1].labels={2};ww.members[1]=rr.members[1];
    check(aggregate()==unknown); // absence of default bit is ambiguous
    check(aggregate(named)==yes);
    // Explicit encoding-dependent nested compatibility. No unverified
    // hash equivalence shortcut for non-delimited FINAL types.
    using Encoding=w::MinimalEncodingVersion;
    const auto nested=[&](Encoding encoding=Encoding::Xcdr2,w::MinimalProjectionPolicy policy={}) {
        return w::MinimalAssignability::check_nested({h1},ar,{h1},aw,encoding,{}, {},1000000,policy);
    };
    auto nested_member=x;nested_member.type={h2};
    ar[h1.bytes]=w::MinimalStructType{4,{}, {nested_member}};
    aw[h1.bytes]=ar[h1.bytes];
    ar[h2.bytes]=w::MinimalStructType{4,{}, {x}};
    aw[h2.bytes]=w::MinimalStructType{4,{}, {x,y}};
    check(nested()==yes);
    auto& nr=std::get<w::MinimalStructType>(ar.at(h2.bytes));
    auto& nw=std::get<w::MinimalStructType>(aw.at(h2.bytes));
    nr.members[0].type={w::StringIdentifier{0x70,2}};
    nw.members[0].type={w::StringIdentifier{0x70,4}};
    nw.members[0].flags=0x31;check(nested()==yes); // KeyErased: bound not constrained
    nw.members[1].flags=0x11;check(nested()==no); // MU is not erased
    nr.members[0]=x;nw.members[0]=x;nw.members[1]=y;
    std::get<w::MinimalStructType>(ar.at(h1.bytes)).members[0].flags=0x31;
    std::get<w::MinimalStructType>(aw.at(h1.bytes)).members[0].flags=0x31;
    check(nested()==no); // implicit KeyHolder selects all members
    nr.members[0].flags=0x31;nw.members[0].flags=0x31;
    check(nested()==yes); // explicit key: non-key addition is irrelevant
    nr.members[0].type={w::StringIdentifier{0x70,2}};
    nw.members[0].type={w::StringIdentifier{0x70,4}};check(nested()==no);
    nr.members[0]=x;nw.members[0]=x;
    ar[h1.bytes]=w::MinimalSequenceType{0,8,1,{h2}};
    aw[h1.bytes]=ar[h1.bytes];
    check(nested(Encoding::Xcdr1)==yes);
    nr.flags=2;nw.flags=2;
    check(nested(Encoding::Xcdr2,declaration)==yes);
    check(nested(Encoding::Xcdr1,declaration)==unknown);
    // Positional struct members require strong compatibility too.
    ar[h1.bytes]=w::MinimalStructType{2,{}, {nested_member}};aw[h1.bytes]=ar[h1.bytes];
    check(nested(Encoding::Xcdr2,declaration)==yes);
    check(nested(Encoding::Xcdr1,declaration)==unknown);
    ar[h1.bytes]=w::MinimalSequenceType{0,8,1,{h2}};aw[h1.bytes]=ar[h1.bytes];
    nr.flags=1;nw.flags=1;nw.members={x};
    check(nested(Encoding::Xcdr2,declaration)==unknown);
    nr.flags=4;nw.flags=4;nw.members[0].type={Kind::Int16};
    check(nested()==no);
    ar[h1.bytes]=w::MinimalStructType{4,{}, {nested_member}};aw[h1.bytes]=ar[h1.bytes];
    ar[h2.bytes]=ur;aw[h2.bytes]=ur;
    std::get<w::MinimalUnionType>(aw.at(h2.bytes)).discriminator_flags=0x21;
    check(nested(Encoding::Xcdr2,named)==yes); // nested union discriminator key erased
    // Both holders must select the same member before varying the discriminator key.
    std::get<w::MinimalStructType>(ar.at(h1.bytes)).members[0].flags=0x31;
    std::get<w::MinimalStructType>(aw.at(h1.bytes)).members[0].flags=0x31;
    check(nested(Encoding::Xcdr2,named)==no); // mismatched discriminator key in KeyHolder
    auto& kr=std::get<w::MinimalUnionType>(ar.at(h2.bytes));
    auto& kw=std::get<w::MinimalUnionType>(aw.at(h2.bytes));
    kr.discriminator_flags=0x21;
    check(nested(Encoding::Xcdr2,named)==yes);
    kr.discriminator_flags=1;kw.discriminator_flags=1;
    check(nested(Encoding::Xcdr2,named)==yes);
    // Losing a selected writer branch is permitted for ordinary unions,
    // but not for a union used as a key.
    kr.members.pop_back();
    check(nested(Encoding::Xcdr2,named)==no);
    kr=ur;kw=ur;kr.members.pop_back();kw.members[1].flags=1;kw.members[1].labels={1};
    check(nested(Encoding::Xcdr2,named)==no); // explicit writer label missing
    kr=ur;kw=ur;
    // Boolean finite domain: explicit labels exhaust the domain, so a
    // missing reader default is not itself a loss of writer coverage.
    kr.discriminator={Kind::Boolean};kw.discriminator={Kind::Boolean};
    kr.members[1].flags=1;kr.members[1].labels={1};
    check(nested(Encoding::Xcdr2,named)==yes);
    kr.members[1].type={Kind::Int32};check(nested(Encoding::Xcdr2,named)==no);
    kr.members[1].type={Kind::Int16};kr.discriminator={Kind::Int32};kw.discriminator={Kind::Int32};
    check(nested(Encoding::Xcdr2,named)==no); // residual integer default domain
    kr=ur;kw=ur;
    // Branch KeyHolder: implicit all-key writer cannot lose a member.
    kr.members[0].type={h3};kw.members[0].type={h3};
    ar[h3.bytes]=w::MinimalStructType{4,{}, {x}};
    aw[h3.bytes]=w::MinimalStructType{4,{}, {x,y}};
    check(nested(Encoding::Xcdr2,named)==no);
    std::get<w::MinimalStructType>(ar[h3.bytes]).members[0].flags=0x31;
    std::get<w::MinimalStructType>(aw[h3.bytes]).members[0].flags=0x31;
    check(nested(Encoding::Xcdr2,named)==yes);
    // Key erasure does not erase the writer's must-understand requirement.
    auto& extra_branch_field=std::get<w::MinimalStructType>(aw[h3.bytes]).members[1];
    extra_branch_field.flags=0x11;
    check(nested(Encoding::Xcdr2,named)==no);
    extra_branch_field.flags=1;
    rejects<std::invalid_argument>([&]{(void)nested(static_cast<Encoding>(99));});
    check(w::MinimalAssignability::check_nested(c1,deps,c1,deps,Encoding::Xcdr2,groups,groups)==unknown);
    // Explicit source witnesses for information absent from Annex B enum_flags.
    using Ext=n::Extensibility;
    w::MinimalEnumEvidenceCatalog revidence{{h1.bytes,{Ext::Appendable,false}}},wevidence=revidence;
    const w::MinimalEnumeratedLiteral ea{0,0,nm("A")},eb{1,0,nm("B")},ec{2,0,nm("C")};
    ar[h1.bytes]=w::MinimalEnumeratedType{0,8,{ea,eb}};
    aw[h1.bytes]=w::MinimalEnumeratedType{0,8,{ea,ec}};
    const auto enum_compare=[&] {
        return w::MinimalAssignability::check_nested({h1},ar,{h1},aw,Encoding::Xcdr2,
            {},{},1000000,{},revidence,wevidence);
    };
    check(nested()==unknown);check(enum_compare()==yes);
    revidence.at(h1.bytes).extensibility=Ext::Final;check(enum_compare()==no);
    wevidence.at(h1.bytes).extensibility=Ext::Final;check(enum_compare()==no);
    aw[h1.bytes]=ar[h1.bytes];check(enum_compare()==yes);
    auto& enum_writer=std::get<w::MinimalEnumeratedType>(aw.at(h1.bytes));
    enum_writer.literals[0].name_hash=nm("Different");check(enum_compare()==no);
    revidence.at(h1.bytes).ignore_literal_names=true;check(enum_compare()==no);
    wevidence.at(h1.bytes).ignore_literal_names=true;check(enum_compare()==yes);
    revidence.at(h1.bytes).ignore_literal_names=false;wevidence.at(h1.bytes).ignore_literal_names=false;
    enum_writer.literals[0].name_hash=nm("B");check(enum_compare()==unknown); // hash collision
    // Enum key literal inclusion is stricter than appendable assignability.
    ar[h2.bytes]=w::MinimalEnumeratedType{0,8,{ea,eb}};
    aw[h2.bytes]=w::MinimalEnumeratedType{0,8,{ea,ec}};
    revidence[h2.bytes]={Ext::Appendable,false};wevidence[h2.bytes]={Ext::Appendable,false};
    auto enum_key=x;enum_key.flags=0x31;enum_key.type={h2};
    ar[h1.bytes]=w::MinimalStructType{4,{}, {enum_key}};aw[h1.bytes]=ar[h1.bytes];
    check(enum_compare()==no);
    std::get<w::MinimalEnumeratedType>(ar.at(h2.bytes)).literals.push_back(ec);
    check(enum_compare()==yes);
    ar[h1.bytes]=w::MinimalBitsetType{0,{{0,0,1,Kind::UInt8,nm("f")}}};aw[h1.bytes]=ar[h1.bytes];
    check(enum_compare()==unknown); // no normative general bitset rule claimed
}
