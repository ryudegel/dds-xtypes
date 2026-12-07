#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};
    auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto string=TypeBuilderFactoryCore::create_string_type(Kind::String8,128,limits);
    auto annotation=std::make_shared<const AnnotationDeclaration>(string.arena(),"Tag",
        std::vector<AnnotationParameter>{{"value",string.node(),AnnotationValue{std::string("default text")}}});
    auto builder=TypeBuilderFactoryCore::create_type(limits);
    rejects<std::logic_error>([&]{(void)builder->descriptor();});
    auto p=builder->import_type(primitive);
    builder->define_type(StructSpec{"Record",AggregateExt::Final,{},{} });
    const auto before=builder->descriptor();
    check(builder->get_kind()==Kind::Structure && builder->get_name()=="Record" && builder->declared_member_count()==0);
    builder->apply_annotation(annotation);
    builder->add_member(StructMember{7,"value",builder->local_id(p)},p);
    check(std::get<StructSpec>(*before).members.empty() && builder->declared_member_count()==1);
    rejects<std::invalid_argument>([&]{builder->apply_annotation_to_member(AnnotationSiteKind::StructMember,1,annotation);});
    rejects<std::invalid_argument>([&]{builder->apply_annotation(annotation,{{0,std::int64_t{2}}});});
    builder->apply_annotation_to_member(AnnotationSiteKind::StructMember,0,annotation,{{0,std::string("member text")}});
    rejects<std::invalid_argument>([&]{builder->remove_last_member();});
    builder->set_member_default(0,std::int64_t{42});
    auto first=builder->build();
    check(first.model_type().arena()->size()==3 && first.custom_annotations().size()==1);
    auto member=first.get_member(7).value();
    check(member.custom_annotations().size()==1 && member.custom_annotations()[0].declaration==first.custom_annotations()[0].declaration);
    check(std::get<std::string>(member.custom_annotations()[0].values[0])=="member text");
    check(std::get<std::int64_t>(*member.default_selection().value)==42);
    builder->set_member_default(0,std::string("invalid"));
    rejects<std::invalid_argument>([&]{builder->build();});
    builder->set_member_default(0,std::int64_t{43});
    check(std::get<std::int64_t>(*builder->build().get_member(7)->default_selection().value)==43);
    check(std::get<std::int64_t>(*member.default_selection().value)==42);
    auto copy=TypeBuilderFactoryCore::create_type_copy(first.model_type(),limits);
    copy->set_member_default(0,std::int64_t{44});
    copy->apply_annotation(annotation,{{0,std::string("extra")}});
    auto second=copy->build();
    check(second.custom_annotations().size()==2);
    check(std::get<std::int64_t>(*second.get_member(7)->default_selection().value)==44);
    TypeGraphDraft graph(limits);auto root=graph.reserve_type(),other=graph.reserve_type();
    graph.define_type(root,PrimitiveSpec{Kind::Boolean});
    graph.define_type(other,StructSpec{"Other",AggregateExt::Final,{},{} });
    graph.apply_custom(other,AnnotationSiteKind::Type,0,annotation);
    check(graph.build(root).arena()->size()==1 && !graph.build(root).metadata());
    ArenaLimits tight{{2,8},10000};tight.name_bytes=25;
    TypeGraphDraft limited(tight);auto keep=limited.reserve_type();
    limited.define_type(keep,PrimitiveSpec{Kind::Int32});
    rejects<std::length_error>([&]{limited.apply_custom(keep,AnnotationSiteKind::Type,0,annotation);});
    check(limited.size()==1 && !limited.build(keep).metadata());
}
