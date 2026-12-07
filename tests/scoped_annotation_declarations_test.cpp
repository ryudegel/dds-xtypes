#include <dds/xtypes/detail/ScopedDeclarationModel.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch(const E&) { return; } std::abort(); }
}
int main() {
    using K=ScopeSymbolKind;
    const ArenaLimits al{{16,24},500};
    const ScopeLimits sl{32,1024,256,64};
    ScopeArenaBuilder b(al,sl,4), other(al,sl,4);
    auto p=b.reserve_node(), q=b.reserve_node(), t=b.reserve_node();
    b.define_node(p,PrimitiveSpec{Kind::Int32}); b.define_node(q,PrimitiveSpec{Kind::Int32});
    const auto m=b.enter_module("M");
    const auto tag=b.declare_annotation("Tag"), marker=b.declare_annotation("Marker");
    auto a=b.reserve_node(); b.declare_type("AliasType",K::Alias,a);
    b.define_node(a,AliasSpec{"M::AliasType",b.local_id(q)},{q});
    const auto st=b.begin_aggregate("Tag",K::Structure,t);
    b.define_node(t,StructSpec{"M::Tag",AggregateExt::Final,{},{{0,"v",b.local_id(p)}}},{p});
    b.leave(st); b.leave(m);
    const auto types=b.freeze(); const auto second=b.freeze();
    const auto foreign=other.declare_annotation("Tag");
    const auto arena=types->arena_ref();
    const auto make=[&](std::string name,NodeId type,std::optional<AnnotationValue> value) {
        return std::make_shared<const AnnotationDeclaration>(arena,std::move(name),
            std::vector<AnnotationParameter>{{"value",type,std::move(value)}});
    };
    const AnnotationValue five=std::int64_t{5};
    const auto first=make("M::Tag",b.local_id(p),five);
    const auto same=make("M::Tag",b.local_id(a),five);
    const auto different=make("M::Tag",b.local_id(p),AnnotationValue{std::int64_t{6}});
    const auto empty=std::make_shared<const AnnotationDeclaration>(arena,"M::Marker",std::vector<AnnotationParameter>{});
    ScopedAnnotationDeclarationBuilder bindings(types);
    rejects<std::logic_error>([&]{bindings.freeze();});
    rejects<std::invalid_argument>([&]{bindings.bind(foreign,first);});
    rejects<std::invalid_argument>([&]{bindings.bind(tag,{});});
    rejects<std::invalid_argument>([&]{bindings.bind(tag,empty);});
    auto wrong=std::make_shared<const AnnotationDeclaration>(second->arena_ref(),"M::Tag",first->parameters());
    rejects<std::invalid_argument>([&]{bindings.bind(tag,wrong);});
    check(bindings.bind(tag,first)==first);
    check(bindings.bind(tag,same)==first);
    rejects<std::invalid_argument>([&]{bindings.bind(tag,different);});
    rejects<std::invalid_argument>([&]{bindings.bind(tag,make("M::Tag",b.local_id(p),{}));});
    rejects<std::logic_error>([&]{bindings.freeze();});
    check(bindings.bind(marker,empty)==empty);
    const auto catalog=bindings.freeze();
    check(catalog->lookup(m,"TAG")==first && catalog->at(marker)==empty);
    rejects<std::invalid_argument>([&]{catalog->at(foreign);});
    ScopedAnnotationDeclarationBuilder limited(types,1);
    limited.bind(tag,first); check(limited.bind(tag,same)==first);
    rejects<std::length_error>([&]{limited.bind(marker,empty);});
    ScopedAnnotationDeclarationBuilder bounded(types,2,1);
    bounded.bind(tag,first);
    rejects<std::length_error>([&]{bounded.bind(tag,same);});
    bounded.bind(marker,empty); check(bounded.freeze()->at(tag)==first);
    DeclarationMetadataParts parts{};
    AnnotationAttachmentBuilder applications(arena);
    const AnnotationSite site{types->local_id(t),AnnotationSiteKind::Type};
    applications.add_custom_bare(site,catalog->at(tag),AnnotationOmissionPolicy::Idl42);
    applications.add_custom_bare(site,catalog->at(marker));
    parts.custom=applications.freeze();
    rejects<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,parts);});
    const auto model=ScopedDeclarationModel::create(types,parts,{},100,100,catalog,4);
    check(model->annotations()==catalog && model->metadata().parts().custom==parts.custom);
    check(model->metadata().parts().custom->at(site)[0].values[0]==five);
    rejects<std::length_error>([&]{ScopedDeclarationModel::create(types,parts,{},100,100,catalog,3);});
    rejects<std::invalid_argument>([&]{ScopedDeclarationModel::create(second,{}, {},100,100,catalog);});
    applications.add_custom_bare(site,same); // equal definition, not canonical object
    parts.custom=applications.freeze();
    rejects<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,parts,{},100,100,catalog);});
    check(model->metadata().parts().custom->at(site).size()==2);
    check(model->types().arena().size()==4);
}
