// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/Psm2012UnionAnnotation.hpp>
#include <dds/xtypes/detail/BindingMapping.hpp>
#include <stdexcept>
using namespace dds::xtypes::detail;
namespace p=dds::xtypes::detail::psm2012;
namespace bc=dds::xtypes::detail::binding_candidate;
static void check(bool value) {if (!value) throw std::runtime_error("PSM union annotation test");}
template<class Exception,class F> static void rejects(F&& f) {try {f();} catch(const Exception&) {return;} check(false);}
int main() {
    const ArenaLimits limits{{64,256},1000000};
    const auto i=p::primitive_type<std::int32_t>(limits),u=p::primitive_type<std::uint64_t>(limits);
    using U=p::UnionReference<std::int32_t>;
    const U a("Choice",i,{{-3,{"negative",i}},{2,{"positive",u}}},limits);
    check(a.cases().size()==2 && a.cases()[0].discriminator==-3 && a.member("positive").get_id()==1u);
    check(a.discriminator_type().compare_projection(i)==EqualityDecision::Equal);
    const auto extended=a.add_member({4,{"extra",i}},limits);
    check(a.cases().size()==2 && extended.cases().size()==3);
    rejects<std::invalid_argument>([&]{(void)a.add_member({2,{"other",i}},limits);});
    rejects<std::invalid_argument>([&]{(void)a.add_member({5,{"positive",i}},limits);});
    rejects<std::invalid_argument>([&]{(void)U("Invalid",u,{{1,{"a",i}}},limits);});
    rejects<std::invalid_argument>([&]{(void)U("Invalid",i,{{1,{"discriminator",i}}},limits);});
    rejects<std::invalid_argument>([&]{(void)U("Empty",i,{},limits);});
    const p::UnionReference<std::uint64_t> wide("Wide",u,{{(std::numeric_limits<std::uint64_t>::max)(),{"max",i}}},limits);
    check(wide.cases()[0].discriminator==(std::numeric_limits<std::uint64_t>::max)());
    const auto b=p::primitive_type<bool>(limits);
    const p::UnionReference<bool> flags("Flags",b,{{false,{"off",i}},{true,{"on",u}}},limits);
    check(!flags.cases()[0].discriminator && flags.cases()[1].discriminator);
    // The historical single-label case cannot represent these native branches.
    TypeBuilderCore native(limits);const auto disc=native.import_type(i.model_type());
    const auto id=native.local_id(disc);
    native.define_type(UnionSpec{"Multi",AggregateExt::Appendable,id,{{0,"multi",id,{{std::int64_t{1},std::int64_t{2}},false}},{1,"fallback",id,{{},true}}}},{disc,disc,disc});
    const U multi(native.build().model_type());check(multi.member(1).get_name()=="fallback");
    rejects<p::UnsupportedProjection>([&]{(void)multi.cases();});
    const auto saved=[&]{const U tmp("Temp",i,{{1,{"value",u}}},limits);return tmp.member(0);}();
    const auto saved_type=saved.get_type();check(saved.get_name()=="value" && binding_kind(saved_type.spec())==Kind::UInt64);
    // Annotations apply via the same retained builtin transaction as Annex C.
    const p::StructureReference st("Record",{{"count",i},{"data",u}},limits);
    const auto key=p::with_member_annotation(st,0,p::AnnotationInput::key(),limits);
    check(p::StructureReference(key.model_type()).member(0).is_key() && !st.member(0).is_key());
    const auto renumber=p::with_member_annotation(key,1,p::AnnotationInput::id(7),limits);
    check(p::StructureReference(renumber.model_type()).member(7).name()=="data");
    rejects<std::invalid_argument>([&]{(void)p::with_member_annotation(key,1,p::AnnotationInput::id(0),limits);});
    rejects<std::invalid_argument>([&]{(void)p::with_annotation(st,p::AnnotationInput::key(),limits);});
    const U annotated_case(p::with_member_annotation(a,1,p::AnnotationInput::id(7),limits).model_type());
    check(annotated_case.cases()[1].member.get_id()==7u);
    const auto annotated_member=annotated_case.cases()[1].member;
    check(annotated_member.builtin_occurrences().size()==1);
    const auto final=p::with_annotation(a,p::AnnotationInput::final_type(),limits);
    const auto final_ref=final.model_type();
    check(std::get<UnionSpec>(final_ref.spec()).ext==AggregateExt::Final);
    const auto a_ref=a.model_type();
    check(std::get<UnionSpec>(a_ref.spec()).ext==AggregateExt::Appendable);
    const auto ann=p::with_member_annotation(st,1,p::AnnotationInput::must_understand(),limits);
    const auto ann_ref=ann.model_type();
    check(std::get<StructSpec>(ann_ref.spec()).members[1].must_understand);
    const auto nested=p::with_annotation(st,p::AnnotationInput::nested(),limits);
    const auto nested_ref=nested.model_type();
    check(std::get<StructSpec>(nested_ref.spec()).nested);
    const auto mut=p::with_annotation(st,p::AnnotationInput::mutable_type(),limits);
    const auto mut_ref=mut.model_type();
    check(std::get<StructSpec>(mut_ref.spec()).ext==AggregateExt::Mutable);
    TypeBuilderCore en(limits);en.define_type(EnumSpec{"Numbers",32,Extensibility::Appendable,{{"A",0}}});
    const p::TypeReference e(en.build().model_type());
    const auto bound=p::with_annotation(e,p::AnnotationInput::bit_bound(8),limits);
    const auto bound_ref=bound.model_type();
    check(std::get<EnumSpec>(bound_ref.spec()).bound==8u);
    rejects<std::invalid_argument>([&]{(void)p::with_annotation(e,p::AnnotationInput::bit_bound(33),limits);});
    const bc::modern::TypeReference modern(std::make_shared<const bc::DynamicType>(final.model_type()));
    check(modern.annotation_count()==1 && modern.member_count()==2);
    bool eq=false;check(bc::traditional::return_code(modern.native()->equal_to(modern.native().get(),&eq))==0 && eq);
    check(final_ref.builtin_occurrences({final_ref.node(),AnnotationSiteKind::Type,0}).size()==1);
}
