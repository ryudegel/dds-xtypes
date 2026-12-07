#include <dds/xtypes/detail/TypeView.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
NodeId add(TypeArenaBuilder& b,TypeSpec spec) { auto id=b.reserve_node(); b.define_node(id,std::move(spec)); return id; }
}
int main() {
    constexpr auto ext=AggregateExt::Appendable;
    using Site=AnnotationSiteKind;
    TypeArenaBuilder b({{64,128},10000});
    auto p=add(b,PrimitiveSpec{Kind::Int32});
    auto str=add(b,StringSpec{Kind::String16,42});
    auto seq=add(b,SequenceSpec{p,65536});
    auto arr=add(b,ArraySpec{str,{2,3}});
    auto map=add(b,MapSpec{p,arr,8});
    auto base=add(b,StructSpec{"Base",ext,{},{{7,"key",p,true,false,true},{3,"optional",str,false,true}}});
    auto ba=add(b,AliasSpec{"BaseAlias",base});
    auto derived=add(b,StructSpec{"Derived",ext,ba,{{1,"values",seq}}});
    auto alias=add(b,AliasSpec{"DerivedAlias",derived});
    auto en=add(b,EnumSpec{"EnumType",32,Extensibility::Final,{{"Minus",-2},{"Plus",7,true}}});
    auto mask=add(b,BitmaskSpec{"Flags",64,Extensibility::Final,{{"High",63}}});
    auto bs=add(b,BitsetSpec{"Bits",8,{{"ByteField",0,8,Kind::Byte}}});
    auto bd=add(b,BitsetSpec{"MoreBits",1,{{"Flag",0,1,Kind::Boolean}},bs});
    auto u=add(b,UnionSpec{"UnionType",ext,p,{{2,"first",p,{{std::int64_t{1}}}}},true});
    auto ud=add(b,UnionSpec{"DerivedUnion",ext,p,{{4,"second",map,{{},true}}},false,false,AutoId::Sequential,TryConstruct::Discard,u});
    auto uz=add(b,UnionSpec{"ZeroPolicy",ext,p,{{1,"item",p,{{std::int64_t{1}}}}},false,false,AutoId::Sequential,TryConstruct::Discard,{},UnionIdPolicy::ReserveZero});
    auto arena=b.freeze();
    auto foreign=b.freeze();
    auto tag=std::make_shared<const AnnotationDeclaration>(arena,"Tag",std::vector<AnnotationParameter>{{"value",p,AnnotationValue{std::int64_t{9}}}});
    AnnotationAttachmentBuilder custom(arena);
    custom.add_custom({alias,Site::Type},tag);
    custom.add_custom({base,Site::StructMember,0},tag);
    MemberDefaultBuilder defaults(arena);
    defaults.add({base,0},AnnotationValue{std::int64_t{11}});
    TypeUsageBuilder usage(arena);
    usage.add(derived,{{}, {all_representations,4u}});
    auto metadata=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{custom.freeze(),defaults.freeze(),{},usage.freeze()});
    rejects<std::invalid_argument>([&]{TypeRef invalid(foreign,alias,metadata);});
    rejects<std::invalid_argument>([]{TypeRef invalid({},0);});
    rejects<std::out_of_range>([&]{TypeRef invalid(arena,99);});
    rejects<std::logic_error>([]{TypeView invalid(TypeRef{});});
    TypeView dt(TypeRef(arena,alias,metadata));
    check(dt.get_kind()==Kind::Alias && dt.get_name()=="DerivedAlias");
    check(dt.get_descriptor().base_type().node()==derived);
    check(dt.model_type().resolve_alias().node()==derived);
    check(dt.custom_annotations().size()==1);
    check(dt.get_member_count()==3 && dt.get_all_members().size()==3);
    auto key=dt.get_member(7).value();
    check(key.same_declaration(dt.get_member_by_name("key").value()));
    check(key.same_declaration(dt.get_member_by_index(0).value()));
    check(key.declaring_type().node()==base && key.get_type().node()==p);
    check(key.custom_annotations().size()==1);
    check(std::get<std::int64_t>(*key.default_selection().value)==11);
    check(std::get<StructMember>(key.get_descriptor().definition).key);
    auto opt=dt.get_member(3).value();
    check(opt.default_selection().kind==MemberDefaultKind::Absent);
    check(dt.get_member_by_index(2)->get_type().node()==seq);
    check(!dt.get_member(99) && !dt.get_member_by_name("KEY") && !dt.get_member_by_index(3));
    rejects<std::length_error>([&]{dt.get_member_count(6);});
    check(dt.get_member_count(7)==3);
    const auto type=[&](NodeId id){return TypeView(TypeRef(arena,id,metadata));};
    check(type(p).get_kind()==Kind::Int32 && type(p).get_member_count()==0);
    check(type(str).get_descriptor().implicit_element_kind()==Kind::Char16);
    check(type(seq).get_descriptor().element_type().node()==p);
    check(type(arr).get_descriptor().element_type().node()==str);
    check(type(map).get_descriptor().key_element_type().node()==p);
    check(type(map).get_descriptor().element_type().node()==arr);
    check(type(derived).get_descriptor().usage().representations.effective()==4u);
    auto literal=type(en).get_member_by_name("Minus").value();
    check(!literal.get_id() && literal.get_type().node()==en);
    check(std::get<EnumLiteral>(literal.get_descriptor().definition).value==-2);
    check(!type(en).get_member(0) && type(en).get_member_count()==2);
    check(type(mask).get_descriptor().implicit_element_kind()==Kind::Boolean);
    auto flag=type(mask).get_member_by_index(0).value();
    check(!flag.get_id() && flag.implicit_type_kind()==Kind::Boolean);
    check(std::get<BitFlag>(flag.get_descriptor().definition).position==63);
    check(type(bd).get_kind()==Kind::Bitset && type(bd).get_member_count()==2);
    check(type(bd).get_member_by_index(0)->declaring_type().node()==bs);
    check(type(bd).get_member_by_index(1)->implicit_type_kind()==Kind::Boolean);
    check(type(ud).get_member_count()==2 && type(ud).get_member(2)->declaring_type().node()==u);
    check(type(ud).get_member(4)->get_type().node()==map);
    auto discriminator=type(ud).get_discriminator().value();
    check(!discriminator.get_id() && discriminator.get_type().node()==p);
    check(std::get<DiscriminatorDescriptor>(discriminator.get_descriptor().definition).effective_key);
    check(type(uz).get_discriminator()->get_id()==0u);
    check(!type(p).get_discriminator());
    check(!TypeRef(arena,alias).same_snapshot(dt.model_type()));
    check(TypeRef(arena,alias).same_node(dt.model_type()));
    check(!TypeRef(foreign,alias).same_node(dt.model_type()));
    // Member and descriptor views keep the source snapshot alive independently.
    auto survivor=dt.get_member(7).value();
    auto descriptor=dt.get_descriptor();
    arena.reset(); metadata.reset();
    check(survivor.get_name()=="key" && descriptor.name()=="DerivedAlias");
    check(survivor.custom_annotations().size()==1);
    const auto detached=[] {
        TypeArenaBuilder local({{2,1},100});
        auto value=add(local,PrimitiveSpec{Kind::Int32});
        auto object=add(local,StructSpec{"Detached",AggregateExt::Final,{},{{1,"retained",value}}});
        return TypeView(TypeRef(local.freeze(),object)).get_member(1).value();
    }();
    check(detached.get_name()=="retained" && detached.get_type().node()==0);
}
