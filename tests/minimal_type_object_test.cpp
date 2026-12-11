#include <dds/xtypes/detail/MinimalTypeObject.hpp>
#include <cstdlib>
namespace w=dds::xtypes::type_object_preview;
namespace n=dds::xtypes::detail;
using n::Kind;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} std::abort();}
}
int main() {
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
}
