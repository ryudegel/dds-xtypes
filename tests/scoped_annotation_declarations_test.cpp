// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedDeclarationModel.hpp>
#include <cstdlib>
#include <limits>
#include <type_traits>
using namespace dds::xtypes::detail;
static_assert(!std::is_copy_constructible_v<ScopedAnnotationDeclarationBuilder>);
static_assert(!std::is_copy_assignable_v<ScopedAnnotationDeclarationBuilder>);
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
    b.leave(st);
    const auto tag_node=b.reserve_node(), marker_node=b.reserve_node();
    b.define_annotation_node(tag,tag_node,AnnotationSpec{"M::Tag",{{"value",b.local_id(p),AnnotationValue{std::int64_t{5}}}}},{p});
    b.define_annotation_node(marker,marker_node,AnnotationSpec{"M::Marker",{}});
    b.leave(m);
    const auto types=b.freeze(); const auto second=b.freeze();
    const auto foreign=other.declare_annotation("Tag");
    const auto arena=types->arena_ref();
    const auto make=[&](std::string name,NodeId type,std::optional<AnnotationValue> value) {
        return std::make_shared<const AnnotationDeclaration>(arena,std::move(name),
            std::vector<AnnotationParameter>{{"value",type,std::move(value)}});
    };
    const AnnotationValue five=std::int64_t{5};
    const auto first=std::make_shared<const AnnotationDeclaration>(arena,b.local_id(tag_node));
    const auto same=make("M::Tag",b.local_id(a),five);
    const auto different=make("M::Tag",b.local_id(p),AnnotationValue{std::int64_t{6}});
    const auto empty=std::make_shared<const AnnotationDeclaration>(arena,b.local_id(marker_node));
    ScopedAnnotationDeclarationBuilder bindings(types);
    rejects<std::logic_error>([&]{bindings.freeze();});
    rejects<std::invalid_argument>([&]{bindings.bind(foreign,first);});
    rejects<std::invalid_argument>([&]{bindings.bind(tag,{});});
    rejects<std::invalid_argument>([&]{bindings.bind(tag,empty);});
    auto wrong=std::make_shared<const AnnotationDeclaration>(second->arena_ref(),"M::Tag",first->parameters());
    rejects<std::invalid_argument>([&]{bindings.bind(tag,wrong);});
    rejects<std::invalid_argument>([&]{bindings.bind(tag,make("M::Tag",b.local_id(p),five));});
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
    check(model->types().arena().size()==6);
    check(model->type_ref(tag).same_snapshot(model->type_ref(t).related(b.local_id(tag_node))));
    const auto param_site=model->annotation_site(tag,AnnotationSiteKind::AnnotationParameter,0);
    check(param_site.node==b.local_id(tag_node) && param_site.index==0);
    rejects<std::invalid_argument>([&]{model->annotation_site(tag,AnnotationSiteKind::AnnotationParameter,1);});
    rejects<std::invalid_argument>([&]{model->annotation_site(foreign,AnnotationSiteKind::Type);});
    // A lexical symbol-only scope can be inspected, but cannot be published
    // as a resolved source annotation catalog without its canonical node.
    ScopeArenaBuilder incomplete(al,sl,4);
    const auto missing=incomplete.declare_annotation("Missing");
    const auto incomplete_types=incomplete.freeze();
    ScopedAnnotationDeclarationBuilder incomplete_bindings(incomplete_types);
    const auto stand_alone=std::make_shared<const AnnotationDeclaration>(incomplete_types->arena_ref(),"Missing",std::vector<AnnotationParameter>{});
    rejects<std::invalid_argument>([&]{incomplete_bindings.bind(missing,stand_alone);});
    rejects<std::invalid_argument>([&]{incomplete_bindings.bind_canonical(missing);});
    rejects<std::logic_error>([&]{incomplete_bindings.freeze();});

    // Distinct occurrences must each be validated; replaying a prior handle
    // cannot satisfy an unchecked later definition. First source object wins.
    ScopeArenaBuilder source(al,sl,4);
    const auto n=source.reserve_node(); source.define_node(n,PrimitiveSpec{Kind::Int32});
    const auto d0=source.declare_annotation_definition("Tag");
    const auto root=source.reserve_node();
    source.define_annotation_node(d0.annotation(),root,AnnotationSpec{"Tag",{{"value",source.local_id(n),AnnotationValue{std::int64_t{5}},42}}},{n});
    const auto prior=source.freeze();
    const auto d1=source.declare_annotation_definition("Tag");
    const auto d2=source.declare_annotation_definition("Tag");
    const auto final_types=source.freeze();
    check(d0.ordinal()==0 && d1.ordinal()==1 && d2.ordinal()==2);
    const auto make_for=[&](const ScopedTypeModel::Ref& target,std::int64_t value) {
        return std::make_shared<const AnnotationDeclaration>(target->arena_ref(),"Tag",
            std::vector<AnnotationParameter>{{"value",0,AnnotationValue{value},42}});
    };
    const auto canonical=std::make_shared<const AnnotationDeclaration>(final_types->arena_ref(),source.local_id(root));
    const auto equivalent=make_for(final_types,5), mismatch=make_for(final_types,6);
    ScopedAnnotationDeclarationBuilder old_bindings(prior);
    rejects<std::invalid_argument>([&]{old_bindings.bind_definition(d1,make_for(prior,5));});
    old_bindings.bind_canonical(d0.annotation());
    check(old_bindings.freeze()->at(d0.annotation())->name()=="Tag");
    ScopedAnnotationDeclarationBuilder occurrences(final_types);
    rejects<std::logic_error>([&]{occurrences.bind_definition(d1,equivalent);});
    check(occurrences.bind_definition(d0,canonical)==canonical);
    check(occurrences.bind_definition(d0,equivalent)==canonical);
    check(occurrences.bind(d0.annotation(),equivalent)==canonical);
    rejects<std::logic_error>([&]{occurrences.freeze();});
    rejects<std::logic_error>([&]{occurrences.bind_definition(d2,equivalent);});
    rejects<std::invalid_argument>([&]{occurrences.bind_definition(d1,mismatch);});
    rejects<std::logic_error>([&]{occurrences.freeze();});
    check(occurrences.bind_definition(d1,equivalent)==canonical);
    check(occurrences.bind_definition(d1,equivalent)==canonical);
    rejects<std::logic_error>([&]{occurrences.freeze();});
    check(occurrences.bind_definition(d2,equivalent)==canonical);
    const auto complete=occurrences.freeze();
    check(complete->at(d0.annotation())==canonical);
    check(ScopedDeclarationModel::create(final_types,{}, {},100,100,complete)->annotations()==complete);

    // Native known identity must not be lost during canonical binding.
    const auto id_decl=[&](std::optional<std::uint32_t> id) {
        return std::make_shared<const AnnotationDeclaration>(final_types->arena_ref(),"Tag",
            std::vector<AnnotationParameter>{{"value",0,AnnotationValue{std::int64_t{5}},id}});
    };
    ScopedAnnotationDeclarationBuilder identified(final_types);
    const auto known=canonical;identified.bind_definition(d0,known);
    rejects<std::invalid_argument>([&]{identified.bind_definition(d1,id_decl(43));});
    rejects<std::invalid_argument>([&]{identified.bind_definition(d1,id_decl({}));});
    check(identified.bind_definition(d1,id_decl(42))==known);
    check(identified.bind_definition(d2,id_decl(42))==known);
    check(identified.freeze()->at(d0.annotation())->parameters()[0].member_id==42u);

    // Resolved floating constants must have reflexive, width-consistent
    // redefinition equality, without modifying retained values.
    ScopeArenaBuilder floats(al,sl,4);
    auto f32=floats.reserve_node(), f64=floats.reserve_node(), f128=floats.reserve_node();
    floats.define_node(f32,PrimitiveSpec{Kind::Float32});
    floats.define_node(f64,PrimitiveSpec{Kind::Float64});
    floats.define_node(f128,PrimitiveSpec{Kind::Float128});
    auto fd0=floats.declare_annotation_definition("FloatTag");
    auto fd1=floats.declare_annotation_definition("FloatTag");
    auto zd0=floats.declare_annotation_definition("ZeroTag");
    auto zd1=floats.declare_annotation_definition("ZeroTag");
    const auto float_root=floats.reserve_node(), zero_root=floats.reserve_node();
    using Bits=std::array<std::uint8_t,16>;
    Bits zero{}, negative_zero{}, nan128{}, different_nan128{};
    negative_zero[0]=0x80; nan128[0]=0x7f; nan128[1]=0xff; nan128[2]=0x80;
    different_nan128=nan128; different_nan128[15]=1;
    const auto params=[&](float x,double y,Bits z) {
        return std::vector<AnnotationParameter>{{"a",floats.local_id(f32),AnnotationValue{x}},
                {"b",floats.local_id(f64),AnnotationValue{y}},
                {"c",floats.local_id(f128),AnnotationValue{z}}};
    };
    const auto n32=std::numeric_limits<float>::quiet_NaN();
    const auto n64=std::numeric_limits<double>::quiet_NaN();
    floats.define_annotation_node(fd0.annotation(),float_root,AnnotationSpec{"FloatTag",params(n32,n64,nan128)},{f32,f64,f128});
    floats.define_annotation_node(zd0.annotation(),zero_root,AnnotationSpec{"ZeroTag",params(0.0f,0.0,zero)},{f32,f64,f128});
    auto ft=floats.freeze();
    const auto fdecl=[&](float x,double y,Bits z) {
        return std::make_shared<const AnnotationDeclaration>(ft->arena_ref(),"FloatTag",params(x,y,z));
    };
    const auto nf=std::make_shared<const AnnotationDeclaration>(ft->arena_ref(),floats.local_id(float_root));
    ScopedAnnotationDeclarationBuilder nbind(ft);
    nbind.bind_definition(fd0,nf);
    check(nbind.bind_definition(fd0,nf)==nf);
    rejects<std::invalid_argument>([&]{nbind.bind_definition(fd1,fdecl(n32,n64,different_nan128));});
    rejects<std::invalid_argument>([&]{nbind.bind_definition(fd1,fdecl(1.0f,n64,nan128));});
    check(nbind.bind_definition(fd1,fdecl(n32,n64,nan128))==nf);
    auto zf=nbind.bind_canonical(zd0.annotation());
    const auto zero_repeat=std::make_shared<const AnnotationDeclaration>(ft->arena_ref(),"ZeroTag",params(-0.0f,-0.0,negative_zero));
    check(nbind.bind_definition(zd1,zero_repeat)==zf);
    const auto float_catalog=nbind.freeze();
    check(float_catalog->at(fd0.annotation())==nf && float_catalog->at(zd0.annotation())==zf);


    // Canonical source path: same spelling in the separate data namespace,
    // no second retained schema, and source snapshot/metadata ownership.
    ScopeArenaBuilder canonical_source(al,sl,4);
    auto scalar=canonical_source.reserve_node();
    canonical_source.define_node(scalar,PrimitiveSpec{Kind::Int32});
    const auto old=canonical_source.freeze();
    const auto mod=canonical_source.enter_module("Canonical");
    const auto def=canonical_source.declare_annotation_definition("Tag");
    auto node=canonical_source.reserve_node(), data=canonical_source.reserve_node();
    const auto sid=canonical_source.begin_aggregate("Tag",K::Structure,data);
    canonical_source.define_node(data,StructSpec{"Canonical::Tag",AggregateExt::Final,{},{{0,"v",canonical_source.local_id(scalar)}}},{scalar});
    rejects<std::logic_error>([&]{canonical_source.define_annotation_node(def.annotation(),node,AnnotationSpec{"Canonical::Tag",{}});});
    canonical_source.leave(sid);
    const auto scalar_id=canonical_source.local_id(scalar);
    const AnnotationSpec spec{"Canonical::Tag",{{"value",scalar_id,AnnotationValue{std::int64_t{7}},17}}};
    rejects<std::invalid_argument>([&]{canonical_source.define_annotation_node(def.annotation(),node,spec,{});});
    rejects<std::invalid_argument>([&]{canonical_source.define_annotation_node(foreign,node,spec,{scalar});});
    auto bad=spec;bad.parameters[0].default_value=AnnotationValue{std::string("invalid")};
    rejects<std::invalid_argument>([&]{canonical_source.define_annotation_node(def.annotation(),node,bad,{scalar});});
    canonical_source.define_annotation_node(def.annotation(),node,spec,{scalar});
    const auto repeat_def=canonical_source.declare_annotation_definition("Tag");
    canonical_source.leave(mod);
    const auto canonical_types=canonical_source.freeze();
    rejects<std::invalid_argument>([&]{old->annotation_node(def.annotation());});
    check(canonical_types->annotation_node(def.annotation())==canonical_source.local_id(node));
    check(canonical_types->local_id(canonical_types->lookup_type(mod,"Tag"))==canonical_source.local_id(data));
    ScopedAnnotationDeclarationBuilder canonical_bindings(canonical_types);
    auto temporary=std::make_shared<const AnnotationDeclaration>(canonical_types->arena_ref(),spec.name,spec.parameters);
    rejects<std::invalid_argument>([&]{canonical_bindings.bind_definition(def,temporary);});
    const auto canonical_decl=canonical_bindings.bind_canonical(def.annotation());
    check(canonical_bindings.bind_canonical(def.annotation())==canonical_decl);
    check(canonical_decl->annotation_node()==canonical_types->annotation_node(def.annotation()));
    check(&canonical_decl->parameters()==&std::get<AnnotationSpec>(canonical_types->at(node)).parameters);
    rejects<std::logic_error>([&]{canonical_bindings.freeze();});
    check(canonical_bindings.bind_definition(repeat_def,temporary)==canonical_decl);
    const auto canonical_catalog=canonical_bindings.freeze();
    AnnotationAttachmentBuilder canonical_apps(canonical_types->arena_ref());
    canonical_apps.add_custom_bare({canonical_types->local_id(data),AnnotationSiteKind::Type},canonical_decl);
    DeclarationMetadataParts canonical_parts{};canonical_parts.custom=canonical_apps.freeze();
    auto canonical_model=ScopedDeclarationModel::create(canonical_types,canonical_parts,{},100,100,canonical_catalog);
    auto annotation=canonical_model->type_ref(def.annotation());
    auto data_ref=canonical_model->type_ref(data);
    check(annotation.same_snapshot(data_ref.related(*canonical_decl->annotation_node())));
    check(binding_kind(annotation.spec())==Kind::Annotation);
    check(data_ref.custom_annotations({data_ref.node(),AnnotationSiteKind::Type})[0].declaration==canonical_decl);
    canonical_model.reset();
    check(std::get<AnnotationSpec>(annotation.spec()).parameters[0].member_id==17u);
    check(model->type_ref(tag).node()==b.local_id(tag_node));

}
