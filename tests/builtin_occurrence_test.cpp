#include <dds/xtypes/detail/BindingFacade.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace {
using Site=AnnotationSiteKind;using S=bc::Status;using C=DescriptorComparisonResult;
const ArenaLimits limits{{64,256},1000000};
std::unique_ptr<TypeBuilderCore> record(const TypeRef& type) {
    auto builder=std::make_unique<TypeBuilderCore>(limits);auto p=builder->import_type(type);
    builder->define_type(StructSpec{"Record",AggregateExt::Appendable,{},{{7,"value",builder->local_id(p)}}},{p});
    return builder;
}
template<class E,class F> void rejects(F&& f) {try {f();} catch (const E&) {return;}check(false);}
}
int main() {
    const auto p=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto b=record(p);const auto old=b->build();
    apply_builtin_annotation(*b,Site::Type,0,"nested",{},limits);
    apply_builtin_lexical_annotation(*b,Site::StructMember,0,"id",{{"value","0xA"}},limits);
    apply_builtin_lexical_annotation(*b,Site::StructMember,0,"default",{{"value","0xF"}},limits);
    auto native=b->builtin_occurrences(Site::StructMember,0);
    check(native.size()==2 && native[0]->lexical->at("value")=="0xA" && native[1]->lexical->at("value")=="0xF");
    const auto snapshot=b->build();
    check(old.builtin_occurrences().empty() && snapshot.builtin_occurrences().size()==1);
    auto member=snapshot.get_member(10).value();check(member.builtin_occurrences().size()==2);
    check(snapshot.builtin_occurrences()[0]->lexical->empty());
    auto copied=TypeBuilderFactoryCore::create_type_copy(snapshot.model_type(),limits);
    copied->insert_aggregate_member(0,StructMember{11,"first",0},p);
    check(copied->builtin_occurrences(Site::StructMember,0).empty());
    check(copied->builtin_occurrences(Site::StructMember,1).size()==2);
    const auto shifted=copied->build();auto shifted_member=shifted.get_member(10).value();
    check(shifted_member.index()==1 && shifted_member.builtin_occurrences()[0]->lexical->at("value")=="0xA");
    check(!copied->build().same_resolved_type(snapshot));
    const auto clone=TypeBuilderFactoryCore::create_type_copy(snapshot.model_type(),limits)->build();
    check(clone.same_resolved_type(snapshot));
    auto other=record(p);apply_builtin_annotation(*other,Site::Type,0,"nested",{{0,true}},limits);
    apply_builtin_lexical_annotation(*other,Site::StructMember,0,"id",{{"value","10"}},limits);
    apply_builtin_lexical_annotation(*other,Site::StructMember,0,"default",{{"value","15"}},limits);
    check(!other->build().same_resolved_type(snapshot));
    check(DescriptorComparison().types(snapshot.model_type(),other->build().model_type())==C::NotEqual);
    // Both candidate C++ call conventions share the same descriptor pipeline.
    bc::TypeHandle type=std::make_shared<const bc::DynamicType>(snapshot.model_type());
    AnnotationStringDescriptor d;check(type->get_annotation_count()==1 && type->get_annotation(&d,0)==S::Ok);
    check(d.type()->name()=="nested" && d.values().empty());
    bc::MemberRef ref;check(type->get_member(&ref,10)==S::Ok);
    std::size_t count=0;check(ref->get_annotation_count(&count)==S::Ok && count==2);
    check(ref->get_annotation(d,0)==S::Ok && d.type()->name()=="id" && d.values().at("value")=="0xA");
    check(ref->get_annotation(&d,1)==S::Unsupported && d.type()->name()=="id");
    check(ref->get_annotation(d,2)==S::BadParameter && ref->get_annotation(nullptr,0)==S::BadParameter);
    bc::BuilderHandle traditional,modern;
    TypeDescriptorProperties td;td.kind=Kind::Structure;td.name="Candidate";
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&td,&traditional,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_type(td,modern,limits)==S::Ok);
    MemberDescriptorProperties md;md.name="field";md.type.type=p;md.id=7;
    check(traditional->add_member(&md)==S::Ok && modern->add_member(md)==S::Ok);
    check(traditional->apply_annotation_to_member(7,&d)==S::Ok && modern->apply_annotation_to_member(7,d)==S::Ok);
    auto nested=make_builtin_declaration("nested",limits);AnnotationStringDescriptor nd(nested);
    check(traditional->apply_annotation(&nd)==S::Ok && modern->apply_annotation(nd)==S::Ok);
    auto forged=std::make_shared<const AnnotationDeclaration>(p.arena(),"nested",std::vector<AnnotationParameter>{});
    AnnotationStringDescriptor fake(forged);check(modern->apply_annotation(fake)==S::BadParameter);
    check(modern->get_annotation_count(count)==S::Ok && count==1);
    bc::TypeHandle l,r;check(traditional->build(&l)==S::Ok && modern->build(r)==S::Ok && l->same_resolved_type(*r));
    bc::MemberRef a,c;check(l->get_member(a,10)==S::Ok && r->get_member(c,10)==S::Ok);
    C compare=C::NotEqual;check(a->compare_properties(*c,compare)==S::Ok && compare==C::Unavailable);
    AnnotationStringDescriptor n1,n2;
    check(l->get_annotation(n1,0)==S::Ok && r->get_annotation(&n2,0)==S::Ok);
    check(bc::compare_annotation_descriptors(n1,n2,compare)==S::Ok && compare==C::EqualSubset);
    n2.set_value("value","TRUE");check(bc::compare_annotation_descriptors(n1,n2,compare)==S::Ok && compare==C::NotEqual);
    bool consistent=false;check(bc::check_annotation_descriptor(n1,consistent)==S::Ok && consistent);
    n2.set_value("unknown","TRUE");check(bc::check_annotation_descriptor(n2,consistent)==S::Ok && !consistent);
    check(bc::check_type_descriptor(td,consistent)==S::Ok && consistent);
    check(bc::check_member_descriptor(md,Kind::Structure,true,consistent)==S::Ok && consistent);
    // Actual standard mask type, not a uint32 substitute; retained descriptor
    // can be reapplied through both call conventions without losing spelling.
    auto representation=make_builtin_declaration("data_representation",limits);
    AnnotationStringDescriptor rep(representation);rep.set_value("allowed_kinds","XCDR2");
    check(bc::check_annotation_descriptor(rep,consistent)==S::Ok && consistent);
    check(traditional->apply_annotation(&rep)==S::Ok && modern->apply_annotation(rep)==S::Ok);
    AnnotationStringDescriptor restored;
    check(modern->get_annotation(restored,1)==S::Ok && restored.values().at("allowed_kinds")=="XCDR2");
    const auto rt=restored.type_ref();const auto rm=TypeView(rt).get_member_by_name("allowed_kinds")->get_type();
    check(binding_kind(rm.spec())==Kind::Bitmask && std::get<BitmaskSpec>(rm.spec()).bound==32);
    check(traditional->build(&l)==S::Ok && modern->build(r)==S::Ok && l->same_resolved_type(*r));
    check(r->get_annotation(restored,1)==S::Ok && restored.values().at("allowed_kinds")=="XCDR2");
    auto other_rep=record(p);bc::DynamicTypeBuilder copy_builder(std::move(other_rep),limits);
    check(copy_builder.apply_annotation(restored)==S::Ok);
    bc::TypeHandle copied_rep;check(copy_builder.build(copied_rep)==S::Ok);
    check(copied_rep->model_type().metadata()->parts().usage->at(copied_rep->model_type().node()).representations.declared==4u);
    rep.set_value("allowed_kinds","0xffffffff");check(modern->apply_annotation(rep)==S::Ok);
    check(modern->get_annotation(restored,2)==S::Ok && restored.values().at("allowed_kinds")=="0xffffffff");
    rep.set_value("allowed_kinds","0x100000000");
    check(bc::check_annotation_descriptor(rep,consistent)==S::Ok && !consistent);
    check(modern->apply_annotation(rep)==S::BadParameter);
    rep.set_value("allowed_kinds","XCDR1 | XCDR2");check(modern->apply_annotation(rep)==S::BadParameter);
    check(modern->get_annotation_count(count)==S::Ok && count==3);
    // XTypes descriptor omission differs from IDL4.2 source syntax. A missing
    // allowed_kinds attribute takes the native zero mask but is not invented
    // as an explicit lexical key. The source adapter still rejects omission.
    AnnotationStringDescriptor empty_rep(representation);
    check(bc::check_annotation_descriptor(empty_rep,consistent)==S::Ok && consistent);
    check(modern->apply_annotation(empty_rep)==S::Ok);
    check(modern->get_annotation(restored,3)==S::Ok && restored.values().empty());
    bool same=false;check(bc::equal_annotation_descriptors(empty_rep,&restored,same)==S::Ok && same);
    check(modern->build(r)==S::Ok);
    check(r->model_type().metadata()->parts().usage->at(r->model_type().node()).representations.declared==0u);
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(*b,Site::Type,0,"data_representation",{},limits);});
    // An omitted id value also uses its XTypes type default, not the stricter source requirement.
    AnnotationStringDescriptor implicit_id(make_builtin_declaration("id",limits));
    check(modern->apply_annotation_to_member(10,implicit_id)==S::Ok);
    check(modern->get_member(c,0)==S::Ok && c->get_annotation(restored,1)==S::Ok && restored.values().empty());

    // Fail every allocation, including failures after semantic lowering but
    // before occurrence publication. A retry yields exactly one occurrence.
    const AnnotationLexicalValues args{{"value","TRUE"}};
    const auto allocations=sweep([&](std::size_t index){
        auto attempt=record(p);const auto before=attempt->build();
        const bool failed=fail_at(index,[&]{apply_builtin_lexical_annotation(*attempt,Site::StructMember,0,"key",args,limits);});
        if (failed) {
            check(attempt->same_resolved_type(before));
            check(attempt->builtin_occurrences(Site::StructMember,0).empty());
            apply_builtin_lexical_annotation(*attempt,Site::StructMember,0,"key",args,limits);
        }
        const auto after=attempt->build();auto m=after.get_member(7).value();
        check(m.builtin_occurrences().size()==1 && std::get<StructMember>(m.get_descriptor().definition).key);
        return failed;
    });
    std::cout<<"builtin occurrence allocation sites="<<allocations<<"\n";
    // Resource limit failure after semantic lowering is also transactional.
    auto limited=limits;limited.metadata_items=4;
    TypeBuilderCore tiny(limited);tiny.define_type(StructSpec{"Tiny",AggregateExt::Final,{}, {}});
    const auto before=tiny.build();
    // Force metadata quota exhaustion with repeated zero-argument annotation applications.
    std::size_t successful=0;
    for (;;) {
        const auto prior=tiny.build();
        try {apply_builtin_lexical_annotation(tiny,Site::Type,0,"nested",{},limits);++successful;}
        catch (const std::length_error&) {check(tiny.same_resolved_type(prior));break;}
        check(successful<=4);
    }
    check(successful>0 && tiny.builtin_occurrences().size()==successful && !before.get_descriptor().name().empty());
}
