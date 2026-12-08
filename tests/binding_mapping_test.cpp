#include <dds/xtypes/detail/BindingMapping.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace m=bc::modern;
namespace t=bc::traditional;
namespace {
template<class E,class F> void rejects(F&& f) {try {f();}catch (const E&) {return;}check(false);}
}
int main() {
    using S=bc::Status;using C=DescriptorComparisonResult;
    static_assert(t::return_code(S::Ok)==0 && t::return_code(S::Error)==1 && t::return_code(S::Unsupported)==2 && t::return_code(S::BadParameter)==3);
    static_assert(t::return_code(S::Precondition)==4 && t::return_code(S::OutOfResources)==5 && t::return_code(S::NoData)==11);
    static_assert(t::member_lookup_code(S::NoData)==3);
    check(t::invoke([]()->S{throw std::bad_alloc();})==5);
    const ArenaLimits limits{{64,256},1000000};
    auto primitive=m::ReferenceFactory::get_primitive_type(Kind::Int32,limits);
    m::TypeDescriptorValue td;td.properties.kind=Kind::Structure;td.properties.name="Mapped";
    check(td.check_subset());auto b=m::ReferenceFactory::create_type(td,limits);auto alias=b;check(alias.same_reference(b));
    m::MemberDescriptorValue md;md.properties.name="field";md.properties.id=7;md.properties.type.type=primitive.native()->model_type();
    check(md.check_subset(Kind::Structure,true));b.add_member(md);
    auto live=alias.member(7);check(live.name()=="field" && live.id()==7 && live.descriptor().compare(md)==C::EqualSubset);
    auto before=b.build();check(before.member_count()==1 && before.all_members().at(7).name()=="field" && before.all_members_by_name().at("field").id()==7);
    AnnotationStringDescriptor nested(make_builtin_declaration("nested",limits));b.apply_annotation(nested);
    AnnotationStringDescriptor id(make_builtin_declaration("id",limits));id.set_value("value","10");b.apply_annotation_to_member(7,id);
    check(b.annotation_count()==1 && alias.annotation(0).type()->name()=="nested");
    auto after=alias.build();const auto applied=after.member(10).annotation(0);check(applied.values().at("value")=="10" && before.member(7).annotation_count()==0);
    check(after.descriptor().options.nested && !before.descriptor().options.nested);
    check(after.descriptor().compare(before.descriptor())==C::NotEqual);
    check(!after.same_reference(before));auto copy=m::ReferenceFactory::create_type_copy(after,limits).build();check(copy.native()->same_resolved_type(*after.native()));
    rejects<m::InvalidArgumentError>([&]{(void)after.member(7);});
    rejects<m::InvalidArgumentError>([&]{(void)after.member_by_name("unknown");});
    rejects<m::InvalidArgumentError>([&]{(void)after.member_by_index(9);});
    rejects<m::InvalidArgumentError>([&]{(void)after.annotation(9);});
    rejects<m::PreconditionNotMetError>([]{(void)m::TypeReference{}.name();});
    rejects<m::PreconditionNotMetError>([]{(void)m::BuilderReference{}.build();});
    rejects<m::UnsupportedError>([]{m::require(S::Unsupported);});
    rejects<m::OutOfResourcesError>([]{(void)m::value<int>([]()->int{throw std::bad_alloc();});});
    rejects<m::InvalidArgumentError>([&]{(void)m::ReferenceFactory::create_sequence_type({},5,limits);});
    auto seq=m::ReferenceFactory::create_sequence_type(primitive,12,limits).build();check(seq.descriptor().properties.bound.at(0)==12);
    check(m::ReferenceFactory::create_array_type(primitive,{2,3},limits).build().descriptor().properties.bound.size()==2);
    check(m::ReferenceFactory::create_map_type(primitive,seq,7,limits).build().descriptor().properties.bound.at(0)==7);
    check(m::ReferenceFactory::create_string_type(20,limits).build().kind()==Kind::String8);
    check(m::ReferenceFactory::create_wstring_type(20,limits).build().kind()==Kind::String16);
    bc::BuilderHandle traditional;check(t::return_code(t::DynamicTypeBuilderFactory::create_type(&td.properties,&traditional,limits,td.options))==0);
    check(t::return_code(traditional->add_member(&md.properties,md.options))==0);
    check(t::return_code(traditional->apply_annotation(&nested))==0 && t::return_code(traditional->apply_annotation_to_member(7,&id))==0);
    bc::TypeHandle frozen;check(t::return_code(traditional->build(&frozen))==0 && frozen->same_resolved_type(*after.native()));
    bc::MemberRef missing;check(t::member_lookup_code(frozen->get_member(&missing,7))==3 && !missing);
    // Source language metadata is retained even though Annex C projects only placement/text.
    auto native=TypeBuilderFactoryCore::create_type_copy(after.native()->model_type(),limits);
    BuiltinTextBuilder texts;texts.add_verbatim("// record","c++",VerbatimPlacement::BeginFile);
    native->set_builtin_text(AnnotationSiteKind::Type,0,texts.freeze());
    BuiltinTextBuilder member_text;member_text.add_verbatim("// field","*",VerbatimPlacement::AfterDeclaration);
    native->set_builtin_text(AnnotationSiteKind::StructMember,0,member_text.freeze());
    const m::TypeReference text_type(std::make_shared<const bc::DynamicType>(native->build().model_type()));
    check(text_type.verbatim_text_count()==1 && text_type.verbatim_text(0).placement=="begin-declaration-file");
    check(text_type.member(10).verbatim_text_count()==1 && text_type.member(10).verbatim_text(0).text=="// field");
    bc::VerbatimDescriptorValue text;check(text_type.native()->get_verbatim_text(&text,0)==S::Ok);
    check(text.equals(text_type.verbatim_text(0)));
    check(text_type.native()->get_verbatim_text(&text,1)==S::BadParameter && text.text=="// record");
    rejects<m::InvalidArgumentError>([&]{(void)text_type.member(10).verbatim_text(1);});
    b.reset();check(live.name()=="field");alias.reset();rejects<m::PreconditionNotMetError>([&]{(void)live.name();});
    check(before.member(7).name()=="field" && after.member(10).name()=="field");
}
