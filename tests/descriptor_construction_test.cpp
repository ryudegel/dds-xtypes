#include <dds/xtypes/detail/DescriptorConstruction.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};
    using Site=AnnotationSiteKind;
    TypeDescriptorProperties td;td.kind=Kind::Int32;td.name="Int32";
    auto i=create_descriptor_builder(td,limits)->build().model_type();
    TypeDescriptorProperties sd;sd.kind=Kind::Structure;sd.name="Record";
    auto b=create_descriptor_builder(sd,limits,{AggregateExt::Mutable,true});
    MemberDescriptorProperties m;m.name="a";m.type.type=i;m.index=0;m.default_value="10";
    add_descriptor_member(*b,m,limits);
    m.name="b";m.index=99;m.default_value="20";add_descriptor_member(*b,m,limits);
    auto ann=std::make_shared<const AnnotationDeclaration>(i.arena(),"Tag",std::vector<AnnotationParameter>{{"x",i.node(),AnnotationValue{std::int64_t{1}}}});
    b->apply_annotation_to_member(Site::StructMember,1,ann);
    BuiltinTextBuilder text;text.set_unit("m");b->set_builtin_text(Site::StructMember,1,text.freeze());
    b->set_member_range(1,{AnnotationValue{std::int64_t{15}},AnnotationValue{std::int64_t{25}}});
    const auto old=b->build();auto copy=TypeBuilderFactoryCore::create_type_copy(old.model_type(),limits);
    copy->set_member_default(1,std::int64_t{21});
    copy->apply_annotation_to_member(Site::StructMember,0,ann);
    auto handle=copy->effective_member_by_index(1).value();
    m.name="middle";m.index=1;m.default_value="30";add_descriptor_member(*copy,m,limits);
    check(!handle.valid());
    auto inserted=copy->build();check(inserted.get_member_count()==3);
    check(inserted.get_member_by_index(1)->get_name()=="middle" && inserted.get_member_by_index(2)->get_name()=="b");
    auto last=inserted.get_member_by_index(2).value();check(last.builtin_text()->unit()=="m" && last.custom_annotations().size()==1);
    check(std::get<std::int64_t>(*copy->effective_member_by_index(2)->explicit_default())==21);
    check(copy->effective_member_by_index(2)->declared_range() && copy->effective_member_by_index(0)->custom_annotations().size()==1);
    check(!copy->effective_member_by_index(1)->declared_range() && copy->effective_member_by_index(1)->custom_annotations().empty());
    check(old.get_member_count()==2 && old.get_member_by_index(1)->get_name()=="b");
    m.name="first";m.index=0;m.default_value.reset();add_descriptor_member(*copy,m,limits);
    auto final=copy->build();check(final.get_member_by_index(3)->builtin_text()->unit()=="m");
    check(std::get<std::int64_t>(*copy->effective_member_by_index(3)->explicit_default())==21);
    m.name="bad";m.index=0;m.default_value="not_a_number";
    rejects<std::invalid_argument>([&]{add_descriptor_member(*copy,m,limits);});
    check(copy->build().same_resolved_type(final));
    m.default_value="10";rejects<std::invalid_argument>([&]{add_descriptor_member(*copy,m,limits,{false,true});});
    check(copy->build().same_resolved_type(final));
    TypeDescriptorProperties ud;ud.kind=Kind::Union;ud.name="Choice";ud.discriminator_type.type=i;
    auto u=create_descriptor_builder(ud,limits);check(u->effective_member_count()==0);
    m.name="one";m.default_value.reset();m.label={1};add_descriptor_member(*u,m,limits);
    m.name="two";m.label={2};m.index=0;add_descriptor_member(*u,m,limits);
    auto choice=u->build();check(choice.get_member_by_index(0)->get_name()=="two");
    m.name="duplicate";rejects<std::invalid_argument>([&]{add_descriptor_member(*u,m,limits);});
    check(u->build().same_resolved_type(choice));
    const auto positions=sweep([&](std::size_t n){
        auto target=TypeBuilderFactoryCore::create_type_copy(old.model_type(),limits);
        MemberDescriptorProperties item;item.name="new_member";item.type.type=i;item.index=0;item.default_value="5";
        const bool failed=fail_at(n,[&]{add_descriptor_member(*target,item,limits);});
        if (failed) {check(target->build().same_resolved_type(old));add_descriptor_member(*target,item,limits);}
        auto result=target->build();check(result.get_member_count()==3 && result.get_member_by_index(2)->builtin_text()->unit()=="m");
        return failed;
    });
    std::cout<<"descriptor insertion allocation positions: "<<positions<<'\n';
}
