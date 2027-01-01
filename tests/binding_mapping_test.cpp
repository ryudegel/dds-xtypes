// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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
    // Exercise both paths of each callable, including the normal return.
    const auto exercise_value=[](auto error) {
        const auto operation=[&](bool fail) {
            return m::value<int>([&] { if(fail) throw error; return 42; });
        };
        check(operation(false)==42);
        return operation(true);
    };
    using S=bc::Status;using C=DescriptorComparisonResult;
    static_assert(t::return_code(S::Ok)==0 && t::return_code(S::Error)==1 && t::return_code(S::Unsupported)==2 && t::return_code(S::BadParameter)==3);
    static_assert(t::return_code(S::Precondition)==4 && t::return_code(S::OutOfResources)==5 && t::return_code(S::NoData)==11);
    static_assert(t::member_lookup_code(S::NoData)==3);
    static_assert(t::failure_status(t::return_code(S::Unsupported))==S::Unsupported);
    static_assert(t::failure_status(t::return_code(S::BadParameter))==S::BadParameter);
    static_assert(t::failure_status(t::return_code(S::Precondition))==S::Precondition);
    static_assert(t::failure_status(t::return_code(S::OutOfResources))==S::OutOfResources);
    static_assert(t::failure_status(t::return_code(S::NoData))==S::NoData);
    static_assert(t::failure_status(0)==S::Error && t::failure_status(99)==S::Error);
    static_assert(bc::common_status(Status::Ok)==S::Ok && bc::common_status(Status::Error)==S::Error);
    static_assert(bc::common_status(Status::InvalidArgument)==S::BadParameter &&
                  bc::common_status(Status::Malformed)==S::BadParameter);
    static_assert(bc::common_status(Status::NotFound)==S::NoData &&
                  bc::common_status(Status::Precondition)==S::Precondition);
    static_assert(bc::common_status(Status::Unsupported)==S::Unsupported &&
                  bc::common_status(Status::InsufficientInformation)==S::Unsupported);
    static_assert(bc::common_status(Status::BudgetExceeded)==S::OutOfResources &&
                  bc::common_status(Status::LimitExceeded)==S::OutOfResources &&
                  bc::common_status(Status::NoMemory)==S::OutOfResources);
    static_assert(bc::classify_operation(S::NoData,bc::BindingOperation::General)==S::NoData);
    static_assert(bc::classify_operation(S::NoData,bc::BindingOperation::MemberLookup)==S::BadParameter);
    // 같은 NoData도 선언 lookup인지 표본의 값 부재인지에 따라 다르게 매핑된다.
    rejects<m::InvalidArgumentError>([]{m::require(S::NoData,bc::BindingOperation::MemberLookup);});
    bool absent=false;
    try{m::require(S::NoData,bc::BindingOperation::General);}
    catch(const m::InvalidArgumentError&){check(false);}
    catch(const m::Error&){absent=true;}
    check(absent);
    check(t::invoke([]()->S{throw std::bad_alloc();})==5);
    check(bc::boundary([]{return S::NoData;})==S::NoData);
    check(bc::boundary([]()->S{throw UnsupportedDescriptorConstruction();})==S::Unsupported);
    check(bc::boundary([]()->S{throw UnsupportedAnnotationLiteral();})==S::Unsupported);
    check(bc::boundary([]()->S{throw std::length_error("limit");})==S::OutOfResources);
    check(bc::boundary([]()->S{throw std::invalid_argument("argument");})==S::BadParameter);
    check(bc::boundary([]()->S{throw std::out_of_range("range");})==S::BadParameter);
    check(bc::boundary([]()->S{throw std::logic_error("state");})==S::Precondition);
    check(bc::boundary([]()->S{throw 42;})==S::Error);
    rejects<m::InvalidArgumentError>([&]{(void)exercise_value(std::invalid_argument("argument"));});
    rejects<m::UnsupportedError>([&]{(void)exercise_value(UnsupportedAnnotationLiteral());});
    const ArenaLimits limits{{64,256},1000000};
    auto primitive=m::ReferenceFactory::get_primitive_type(Kind::Int32,limits);
    m::TypeDescriptorValue td;td.properties.kind=Kind::Structure;td.properties.name="Mapped";
    check(td.check_subset());auto b=m::ReferenceFactory::create_type(td,limits);auto alias=b;check(alias.same_reference(b));
    m::MemberDescriptorValue md;md.properties.name="field";md.properties.id=7;md.properties.type.type=primitive.native()->model_type();
    check(md.check_subset(Kind::Structure,true));b.add_member(md);
    auto live=alias.member(7);check(live.name()=="field" && live.id()==7u && live.descriptor().compare(md)==C::EqualSubset);
    auto before=b.build();check(before.member_count()==1 && before.all_members().at(7).name()=="field" && before.all_members_by_name().at("field").id()==7u);
    AnnotationStringDescriptor nested(make_builtin_declaration("nested",limits));b.apply_annotation(nested);
    AnnotationStringDescriptor id(make_builtin_declaration("id",limits));id.set_value("value","10");b.apply_annotation_to_member(7,id);
    check(b.annotation_count()==1 && alias.annotation(0).type()->name()=="nested");
    auto after=alias.build();const auto applied=after.member(10).annotation(0);check(applied.values().at("value")=="10" && before.member(7).annotation_count()==0);
    check(after.descriptor().options.nested && !before.descriptor().options.nested);
    check(after.descriptor().compare(before.descriptor())==C::NotEqual);
    check(!after.same_reference(before));auto copy=m::ReferenceFactory::create_type_copy(after,limits).build();check(copy.native()->same_resolved_type(*after.native()));
    {
        bc::BuilderHandle candidate;
        OperationBudget work({limits.validation_steps,100,64,1024*1024});
        check(bc::FactoryCore::create_type_copy(after.native()->model_type(),candidate,limits,work)==S::Ok && candidate);
        const auto used=limits.validation_steps-work.remaining().steps;
        check(used>0);
        const auto saved=candidate;
        OperationBudget insufficient({used-1,100,64,1024*1024});
        check(bc::FactoryCore::create_type_copy(after.native()->model_type(),candidate,limits,insufficient)==S::OutOfResources);
        check(candidate==saved);
        const auto items=100-work.remaining().items;
        const auto bytes=1024*1024-work.remaining().bytes;
        check(items>0 && bytes>0);
        OperationBudget exact({used,items,64,bytes});
        check(bc::FactoryCore::create_type_copy(after.native()->model_type(),candidate,limits,exact)==S::Ok);
        check(exact.remaining().items==0 && exact.remaining().bytes==0);
        const auto exact_saved=candidate;
        ErrorContext item_failure{};
        OperationBudget short_items({used,items-1,64,bytes},{&item_failure});
        check(bc::FactoryCore::create_type_copy(after.native()->model_type(),candidate,limits,short_items)==S::OutOfResources);
        check(candidate==exact_saved);
        check(item_failure.code==Status::BudgetExceeded && item_failure.stage==ErrorStage::Binding);
        ErrorContext byte_failure{};
        OperationBudget short_bytes({used,items,64,bytes-1},{&byte_failure});
        check(bc::FactoryCore::create_type_copy(after.native()->model_type(),candidate,limits,short_bytes)==S::OutOfResources);
        check(candidate==exact_saved);
        check(byte_failure.code==Status::BudgetExceeded && byte_failure.stage==ErrorStage::Binding);
    }
    rejects<m::InvalidArgumentError>([&]{(void)after.member(7);});
    rejects<m::InvalidArgumentError>([&]{(void)after.member_by_name("unknown");});
    rejects<m::InvalidArgumentError>([&]{(void)after.member_by_index(9);});
    rejects<m::InvalidArgumentError>([&]{(void)after.annotation(9);});
    rejects<m::PreconditionNotMetError>([]{(void)m::TypeReference{}.name();});
    rejects<m::PreconditionNotMetError>([]{(void)m::BuilderReference{}.build();});
    rejects<m::UnsupportedError>([]{m::require(S::Unsupported);});
    rejects<m::OutOfResourcesError>([&]{(void)exercise_value(std::bad_alloc());});
    rejects<m::InvalidArgumentError>([&]{(void)m::ReferenceFactory::create_sequence_type({},5,limits);});
    auto seq=m::ReferenceFactory::create_sequence_type(primitive,12,limits).build();check(seq.descriptor().properties.bound.at(0)==12);
    check(m::ReferenceFactory::create_array_type(primitive,{2,3},limits).build().descriptor().properties.bound.size()==2);
    check(m::ReferenceFactory::create_map_type(primitive,seq,7,limits).build().descriptor().properties.bound.at(0)==7);
    check(m::ReferenceFactory::create_string_type(20,limits).build().kind()==Kind::String8);
    check(m::ReferenceFactory::create_wstring_type(20,limits).build().kind()==Kind::String16);
    check(seq.equals(m::ReferenceFactory::create_sequence_type(primitive,12,limits).build()));
    check(!seq.equals(m::ReferenceFactory::create_sequence_type(primitive,13,limits).build()));
    auto arr=m::ReferenceFactory::create_array_type(primitive,{2,3},limits).build();
    check(arr.equals(m::ReferenceFactory::create_array_type(primitive,{2,3},limits).build()));
    auto collection_map=m::ReferenceFactory::create_map_type(primitive,seq,7,limits).build();
    check(collection_map.equals(m::ReferenceFactory::create_map_type(primitive,seq,7,limits).build()));
    using Ops=t::AnnotationDescriptorOperations;
    std::string lexical="unchanged";AnnotationStringDescriptor::Values explicit_map{{"old","value"}};
    check(Ops::get_value(&nested,&lexical,"value")==11 && lexical=="unchanged");
    check(Ops::get_value(&applied,&lexical,"value")==0 && lexical=="10");
    check(Ops::get_value(nullptr,&lexical,"value")==3 && lexical=="10");
    check(Ops::get_value(&applied,nullptr,"value")==3);
    check(Ops::get_all_value(&nested,&explicit_map)==0 && explicit_map.empty());
    check(Ops::get_all_value(&applied,&explicit_map)==0 && explicit_map.at("value")=="10");
    check(Ops::get_all_value(nullptr,&explicit_map)==3 && explicit_map.at("value")=="10");
    AnnotationStringDescriptor detached;check(Ops::copy_from(&detached,&applied)==0);
    check(Ops::copy_from(&detached,nullptr)==3 && detached.values().at("value")=="10");
    check(Ops::set_value(&detached,"value","11")==0 && applied.values().at("value")=="10");
    check(Ops::set_value(&detached,"value",std::string(257,'x'))==5 && detached.values().at("value")=="11");
    check(Ops::set_value(&detached,"value",std::string(1,'\0'))==3 && detached.values().at("value")=="11");
    m::AnnotationDescriptorValue annotation_value{applied},annotation_copy;
    annotation_copy.copy_from(annotation_value);
    check(annotation_copy.equals(annotation_value) && annotation_copy.check_subset());
    check(annotation_copy.get_value("value")=="10" && annotation_copy.get_all_value().at("value")=="10");
    rejects<m::Error>([&]{(void)annotation_copy.get_value("omitted");});
    annotation_copy.set_value("value","11");check(!annotation_copy.equals(annotation_value));
    check(annotation_value.get_value("value")=="10");
    annotation_copy.set_value("value","bad");check(!annotation_copy.check_subset());
    AnnotationStringDescriptor long_value(make_builtin_declaration("unit",limits));long_value.set_value("value",std::string(128,'v'));
    const auto map_failures=sweep([&](std::size_t n){
        AnnotationStringDescriptor::Values out{{"prior","saved"}};S status=S::Ok;
        const auto failed=fail_at(n,[&]{status=bc::get_all_annotation_values(&long_value,&out);if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(out.size()==1 && out.at("prior")=="saved");check(bc::get_all_annotation_values(&long_value,&out)==S::Ok);}
        else check(status==S::Ok);
        check(out==long_value.values());return failed;
    });
    const auto copy_failures=sweep([&](std::size_t n){
        AnnotationStringDescriptor out=applied;S status=S::Ok;
        const auto failed=fail_at(n,[&]{status=bc::copy_annotation_descriptor(&out,&long_value);if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(out.compare(&applied)==AnnotationStringComparison::Equal);check(bc::copy_annotation_descriptor(&out,&long_value)==S::Ok);}
        else check(status==S::Ok);
        check(out.compare(&long_value)==AnnotationStringComparison::Equal);return failed;
    });
    std::cout<<"annotation descriptor map/copy allocation sites: "<<map_failures<<"/"<<copy_failures<<'\n';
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
    using VO=t::VerbatimDescriptorOperations;
    bool verbatim_valid=false;
    check(VO::check_subset(&text,&verbatim_valid)==0 && verbatim_valid);
    check(m::check_verbatim_subset(text));
    for (const auto placement:{"begin-declaration-file","BEFORE-DECLARATION","Begin-Declaration",
            "END-DECLARATION","After-Declaration","END-DECLARATION-FILE"}) {
        const bc::VerbatimDescriptorValue descriptor{placement,""};
        check(m::check_verbatim_subset(descriptor));
    }
    const bc::VerbatimDescriptorValue extension{"implementation-specific","// retained"};
    check(VO::check_subset(&extension,&verbatim_valid)==2 && verbatim_valid);
    rejects<m::UnsupportedError>([&]{(void)m::check_verbatim_subset(extension);});
    const bc::VerbatimDescriptorValue empty_placement{"",""};
    check(VO::check_subset(&empty_placement,&verbatim_valid)==2 && verbatim_valid);
    const bc::VerbatimDescriptorValue bad_text{"before-declaration",std::string(1,'\0')};
    check(VO::check_subset(&bad_text,&verbatim_valid)==0 && !verbatim_valid);
    const bc::VerbatimDescriptorValue invalid_utf8{"before-declaration",std::string(1,static_cast<char>(0xff))};
    check(!m::check_verbatim_subset(invalid_utf8));
    check(VO::check_subset(&text,&verbatim_valid,0)==5 && !verbatim_valid);
    rejects<m::OutOfResourcesError>([&]{(void)m::check_verbatim_subset(text,0);});
    check(VO::check_subset(nullptr,&verbatim_valid)==3 && !verbatim_valid);
    check(VO::check_subset(&text,nullptr)==3);
    bc::VerbatimDescriptorValue copied_text;check(VO::copy_from(&copied_text,&text)==0 && copied_text.equals(text));
    check(VO::copy_from(&copied_text,nullptr)==3 && copied_text.equals(text));
    check(VO::equals(&copied_text,nullptr,&verbatim_valid)==0 && !verbatim_valid);
    check(VO::equals(&copied_text,&text,&verbatim_valid)==0 && verbatim_valid);
    const bc::VerbatimDescriptorValue upper{"BEGIN-DECLARATION-FILE",text.text};
    check(m::check_verbatim_subset(upper) && !upper.equals(text)); // exact field equality, case-insensitive placement interpretation
    const bc::VerbatimDescriptorValue large_verbatim{"before-declaration",std::string(128,'v')};
    const auto verbatim_copy_sites=sweep([&](std::size_t n){
        auto out=text;S status=S::Ok;
        const bool failed=fail_at(n,[&]{status=bc::copy_verbatim_descriptor(&out,&large_verbatim);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(out.equals(text));check(bc::copy_verbatim_descriptor(&out,&large_verbatim)==S::Ok);}
        else check(status==S::Ok);
        check(out.equals(large_verbatim));return failed;
    });
    std::cout<<"verbatim copy allocation sites: "<<verbatim_copy_sites<<'\n';
    check(text_type.native()->get_verbatim_text(&text,1)==S::BadParameter && text.text=="// record");
    rejects<m::InvalidArgumentError>([&]{(void)text_type.member(10).verbatim_text(1);});
    b.reset();check(live.name()=="field");alias.reset();rejects<m::PreconditionNotMetError>([&]{(void)live.name();});
    check(before.member(7).name()=="field" && after.member(10).name()=="field");
    auto flags_builder=m::ReferenceFactory::create_type(td,limits);
    check(flags_builder.equals_builder(flags_builder));
    auto invalid_flags=md;invalid_flags.options.key=true;invalid_flags.options.optional=true;
    check(!invalid_flags.check_subset(Kind::Structure,true));
    rejects<m::InvalidArgumentError>([&]{flags_builder.add_member(invalid_flags);});
    invalid_flags=md;invalid_flags.options.try_construct=static_cast<TryConstruct>(99);
    check(!invalid_flags.check_subset(Kind::Structure,true));
    rejects<m::InvalidArgumentError>([&]{flags_builder.add_member(invalid_flags);});
    auto invalid_type=td;invalid_type.options.extensibility=static_cast<AggregateExt>(99);check(!invalid_type.check_subset());
    rejects<m::InvalidArgumentError>([&]{(void)m::ReferenceFactory::create_type(invalid_type,limits);});
    auto unsupported_type=primitive.descriptor();unsupported_type.options.nested=true;
    rejects<m::UnsupportedError>([&]{(void)unsupported_type.check_subset();});
    // A derived structure must match its base's extensibility.
    m::TypeDescriptorValue derived;derived.properties.kind=Kind::Structure;derived.properties.name="DerivedConsistency";
    derived.properties.base_type.type=before.native()->model_type();
    check(derived.check_subset());
    derived.options.extensibility=AggregateExt::Final;
    bool base_consistent=true;
    check(t::TypeDescriptorOperations::check_subset(&derived.properties,&derived.options,&base_consistent)==0 && !base_consistent);
    check(!derived.check_subset());
    rejects<m::InvalidArgumentError>([&]{(void)m::ReferenceFactory::create_type(derived,limits);});
    derived.options.extensibility=AggregateExt::Appendable;
    auto derived_builder=m::ReferenceFactory::create_type(derived,limits);
    check(derived_builder.build().member_count()==1);
    auto derived_key=md;derived_key.properties.name="new_key";derived_key.properties.id=8;
    derived_key.properties.index=1;derived_key.options.key=true;
    rejects<m::InvalidArgumentError>([&]{derived_builder.add_member(derived_key);});
    check(derived_builder.native()->add_member(&derived_key.properties,derived_key.options)==S::BadParameter);
    check(derived_builder.build().member_count()==1);
    // Invalid flags win over an unsupported default projection in both bindings.
    auto optional_default=md;optional_default.options.optional=true;optional_default.properties.default_value="42";
    bool local_ok=true;
    check(t::MemberDescriptorOperations::check_subset(&optional_default.properties,&optional_default.options,Kind::Structure,true,&local_ok)==0 && !local_ok);
    check(!optional_default.check_subset(Kind::Structure,true));
    rejects<m::InvalidArgumentError>([&]{flags_builder.add_member(optional_default);});
    check(flags_builder.native()->add_member(&optional_default.properties,optional_default.options)==S::BadParameter);
    check(flags_builder.member_count()==0);
    m::MemberDescriptorValue reserved=md;reserved.properties.name="Discriminator";reserved.properties.label={1};
    check(!reserved.check_subset(Kind::Union,true));
    m::MemberDescriptorValue bit_default;bit_default.properties.name="Flag";bit_default.properties.type.implicit=Kind::Boolean;
    bit_default.properties.default_value="TRUE";
    check(t::MemberDescriptorOperations::check_subset(&bit_default.properties,&bit_default.options,Kind::Bitmask,true,&local_ok)==2 && !local_ok);
    rejects<m::UnsupportedError>([&]{(void)bit_default.check_subset(Kind::Bitmask,true);});
    auto bit_default_builder=m::ReferenceFactory::create_bitmask_type(8,limits);
    rejects<m::UnsupportedError>([&]{bit_default_builder.add_member(bit_default);});
    check(bit_default_builder.native()->add_member(&bit_default.properties,bit_default.options)==S::Unsupported);
    check(bit_default_builder.member_count()==0);
    // Unsupported options cannot hide a definite property inconsistency.
    auto inconsistent_type=unsupported_type;inconsistent_type.properties.name="WrongPrimitive";
    check(!inconsistent_type.check_subset());
    bool consistency=true;
    check(bc::check_type_descriptor(inconsistent_type.properties,inconsistent_type.options,consistency)==S::Ok && !consistency);
    consistency=true;check(bc::check_type_descriptor(unsupported_type.properties,unsupported_type.options,consistency)==S::Unsupported && consistency);
    m::MemberDescriptorValue unsupported_member;unsupported_member.properties.name="flag";
    unsupported_member.properties.type.implicit=Kind::Boolean;unsupported_member.options.shared=true;
    rejects<m::UnsupportedError>([&]{(void)unsupported_member.check_subset(Kind::Bitmask,true);});
    auto inconsistent_member=unsupported_member;inconsistent_member.properties.type={};
    check(!inconsistent_member.check_subset(Kind::Bitmask,true));
    check(bc::check_member_descriptor(inconsistent_member.properties,inconsistent_member.options,Kind::Bitmask,true,consistency)==S::Ok && !consistency);
    rejects<m::UnsupportedError>([&]{(void)m::ReferenceFactory::create_type(unsupported_type,limits);});
    flags_builder.add_member(md);check(flags_builder.equals(before));
    auto flags_copy=m::ReferenceFactory::create_type_copy(before,limits);check(flags_builder.equals_builder(flags_copy));
    check(!flags_builder.equals_builder({}));
    // Descriptor copies through the Traditional common boundary do not alter
    // the output on null or allocation failure.
    TypeDescriptorProperties dest;DescriptorConstructionOptions dest_flags;
    check(bc::copy_descriptor_value(&dest,&dest_flags,&td.properties,&td.options)==S::Ok);
    check(dest.name==td.properties.name);
    check(bc::copy_descriptor_value(&dest,&dest_flags,static_cast<const TypeDescriptorProperties*>(nullptr),&td.options)==S::BadParameter);
    check(dest.name==td.properties.name);

    // Traditional descriptor operations use the same candidate semantics as
    // Modern; errors must preserve caller-owned output and source values.
    using TO=t::TypeDescriptorOperations;using MO=t::MemberDescriptorOperations;
    bool parity=false;
    check(TO::copy_from(&dest,&dest_flags,&td.properties,&td.options)==0);
    check(TO::equals(&dest,&dest_flags,&td.properties,&td.options,&parity)==0 && parity==td.equals(td));
    check(TO::equals(&dest,&dest_flags,nullptr,nullptr,&parity)==0 && !parity);
    check(TO::equals(&dest,&dest_flags,&td.properties,nullptr,&parity)==3 && !parity);
    check(TO::check_subset(&td.properties,&td.options,&parity)==0 && parity==td.check_subset());
    check(TO::check_subset(&unsupported_type.properties,&unsupported_type.options,&parity)==2 && parity);
    check(TO::check_subset(&inconsistent_type.properties,&inconsistent_type.options,&parity)==0 && !parity);
    check(TO::check_subset(nullptr,&td.options,&parity)==3 && !parity);
    for (auto collection:{seq,arr,collection_map}) {
        auto d=collection.descriptor();
        check(TO::check_subset(&d.properties,&d.options,&parity)==0 && parity && d.check_subset());
        const auto recreated=m::ReferenceFactory::create_type(d,limits).build();
        check(recreated.equals(collection));
        for (const auto* name:{"","M::Lookup"}) {
            d.properties.name=name;parity=true;
            check(TO::check_subset(&d.properties,&d.options,&parity)==0 && !parity && !d.check_subset());
        }
        d.properties.name="bad-name";
        check(TO::check_subset(&d.properties,&d.options,&parity)==0 && !parity && !d.check_subset());
    }
    MemberDescriptorProperties member_dest;MemberConstructionOptions member_flags;
    check(MO::copy_from(&member_dest,&member_flags,&md.properties,&md.options)==0);
    check(MO::equals(&member_dest,&member_flags,&md.properties,&md.options,&parity)==0 && parity==md.equals(md));
    check(MO::equals(&member_dest,&member_flags,nullptr,nullptr,&parity)==0 && !parity);
    check(MO::check_subset(&md.properties,&md.options,Kind::Structure,true,&parity)==0 && parity);
    check(MO::check_subset(&unsupported_member.properties,&unsupported_member.options,Kind::Bitmask,true,&parity)==2 && parity);
    check(MO::check_subset(&inconsistent_member.properties,&inconsistent_member.options,Kind::Bitmask,true,&parity)==0 && !parity);
    check(MO::copy_from(&member_dest,&member_flags,nullptr,&md.options)==3 && member_dest.name==md.properties.name);
    auto typed=m::ReferenceFactory::create_type_copy(before,limits);
    typed.apply_annotation(m::AnnotationDescriptorValue{nested});
    typed.apply_annotation_to_member(7,m::AnnotationDescriptorValue{id});
    check(typed.annotation_descriptor(0).equals(m::AnnotationDescriptorValue{nested}));
    const auto typed_result=typed.build();
    check(typed_result.equals(after) && typed_result.annotation_descriptor(0).equals(m::AnnotationDescriptorValue{nested}));
    auto typed_member=typed_result.member(10).annotation_descriptor(0);
    check(typed_member.equals(annotation_value));typed_member.set_value("value","12");
    check(typed_result.member(10).annotation_descriptor(0).get_value("value")=="10");
    rejects<m::InvalidArgumentError>([&]{(void)typed_result.annotation_descriptor(10);});

    // Deep equality cannot be inferred from member-local fields, reference
    // identity, or an unsupported descriptor projection.
    // A descriptor lacking comparable evidence must not publish false.
    {
        TypeArenaBuilder raw(limits);
        const auto scalar=raw.reserve_node();
        raw.define_node(scalar,PrimitiveSpec{Kind::Int32});
        const auto snap=raw.freeze();
        TypeUsageBuilder usage(snap);usage.add(scalar,{{},{all_representations,5u}});
        auto meta=std::make_shared<const DeclarationMetadata>(snap,DeclarationMetadataParts{{},{},{},usage.freeze(),{}});
        m::MemberDescriptorValue left,right;
        left.properties.name=right.properties.name="first";
        left.properties.type.type=TypeRef(snap,scalar,meta);
        right.properties.type.type=TypeRef(snap,scalar);
        for(bool initial:{false,true}){
            bool result=initial;
            check(MO::equals(&left.properties,&left.options,&right.properties,&right.options,&result)==t::return_code(S::Unsupported));
            check(result==initial);
        }
        rejects<m::UnsupportedError>([&]{(void)left.equals(right);});
        right.properties.name="other";
        check(!left.equals(right));
    }
    auto p2=m::ReferenceFactory::get_primitive_type(Kind::Int32,limits);
    check(primitive.equals(p2) && !primitive.equals({}));
    check(before.equals(before) && before.member(7).equals(before.member_by_name("field")));
    check(!before.member(7).equals(after.member(10)) && !before.member(7).equals({}));
    auto other_td=td;other_td.properties.name="Different";
    auto other_builder=m::ReferenceFactory::create_type(other_td,limits);other_builder.add_member(md);
    const auto other_type=other_builder.build();
    check(before.member(7).compare_properties(other_type.member(7))==C::EqualSubset);
    check(!before.member(7).equals(other_type.member(7)));
    auto plain_copy=m::ReferenceFactory::create_type_copy(before,limits).build();
    check(before.equals(plain_copy) && before.member(7).equals(plain_copy.member(7)));
    check(after.equals(copy) && after.member(10).equals(copy.member(10)));
    check(other_builder.member(7).equals(other_builder.member_by_name("field")));
    bool equal=false;check(after.native()->equal_to(copy.native().get(),equal)==S::Ok && equal);
    check(before.native()->equal_to(nullptr,&equal)==S::Ok && !equal);
    check(before.native()->equal_to(before.native().get(),&equal,0)==S::OutOfResources && !equal);
    check(before.native()->equal_to(before.native().get(),static_cast<bool*>(nullptr))==S::BadParameter);
    check(t::return_code(frozen->get_member(&missing,7))==3 && !missing);
    auto kept=frozen->get_member_count();check(kept==1);
    bc::MemberRef existing;check(frozen->get_member(&existing,10)==S::Ok);auto saved=existing;
    check(frozen->get_member_by_name(&existing,"missing")==S::BadParameter && existing==saved);
    check(traditional->get_member(&existing,7)==S::BadParameter && existing==saved);
    m::TypeDescriptorValue td_copy;td_copy.copy_from(td);check(td_copy.equals(td));td_copy.properties.name="changed";check(!td_copy.equals(td));
    m::MemberDescriptorValue md_copy;md_copy.copy_from(md);check(md_copy.equals(md));md_copy.options.optional=true;check(!md_copy.equals(md));
    AnnotationStringDescriptor nested_copy(make_builtin_declaration("nested",limits));
    check(bc::equal_annotation_descriptors(nested,&nested_copy,equal)==S::Ok && equal);
    nested_copy.set_value("value","TRUE");check(bc::equal_annotation_descriptors(nested,&nested_copy,equal)==S::Ok && !equal);
    check(bc::equal_annotation_descriptors(nested,nullptr,equal)==S::Ok && !equal);
    // Missing IDs on aggregated annotation types cannot silently shrink an ID map.
    TypeArenaBuilder arena(limits);const auto annotation=arena.reserve_node(),scalar=arena.reserve_node();
    arena.define_node(scalar,PrimitiveSpec{Kind::Int32});arena.define_node(annotation,AnnotationSpec{"UnresolvedId",{{"value",scalar,{},{}}}});
    auto unresolved=std::make_shared<const bc::DynamicType>(TypeRef(arena.freeze(),annotation));
    bc::MembersById map;map.emplace(10,saved);check(unresolved->get_all_members(map)==S::Unsupported && map.at(10)==saved);
    bc::MembersByName names;check(unresolved->get_all_members_by_name(names)==S::Ok && names.size()==1);
    // Table 51/55 exclude bitset fields from the standard dynamic member
    // surface. Native TypeView keeps them for the IDL/type model.
    TypeArenaBuilder bitset_arena(limits);auto bitset=bitset_arena.reserve_node(),alias_node=bitset_arena.reserve_node();
    bitset_arena.define_node(bitset,BitsetSpec{"Bits",8,{{"flag",0,1,Kind::Boolean}}});
    bitset_arena.define_node(alias_node,AliasSpec{"BitAlias",bitset});const auto bitset_snapshot=bitset_arena.freeze();
    for (const auto node:{bitset,alias_node}) {
        TypeRef raw(bitset_snapshot,node);check(TypeView(raw).get_member_count()==1);
        m::TypeReference bits(std::make_shared<const bc::DynamicType>(raw));
        check(bits.member_count()==0 && bits.all_members().empty() && bits.all_members_by_name().empty());
        rejects<m::InvalidArgumentError>([&]{(void)bits.member_by_index(0);});
        rejects<m::InvalidArgumentError>([&]{(void)bits.member_by_name("flag");});
        auto builder=m::ReferenceFactory::create_type_copy(bits,limits);
        check(builder.member_count()==0 && builder.all_members_by_name().empty());
        rejects<m::InvalidArgumentError>([&]{(void)builder.member_by_index(0);});
        rejects<m::PreconditionNotMetError>([&]{builder.add_member(md);});
    }
    auto scalar_builder=m::ReferenceFactory::create_type(primitive.descriptor(),limits);
    rejects<m::PreconditionNotMetError>([&]{scalar_builder.add_member(md);});
    check(t::return_code(scalar_builder.native()->add_member(&md.properties))==4);
    // Alias delegation uses the same common engine on both call paths,
    // even when the base is a union or a resolved enumerated declaration.
    m::TypeDescriptorValue union_desc;union_desc.properties.kind=Kind::Union;union_desc.properties.name="Choice";
    union_desc.properties.discriminator_type.type=primitive.native()->model_type();
    auto union_builder=m::ReferenceFactory::create_type(union_desc,limits);
    const auto draft_union=union_builder.descriptor();check(draft_union.properties.kind==Kind::Union && union_builder.member_count()==0);
    // §7.5.2.9.2/.3: current member maps are readable even before the
    // builder has enough members to publish an immutable DynamicType.
    const auto check_empty_builder_maps=[&](const m::BuilderReference& builder) {
        bc::MembersById ids;ids.emplace(10,saved);
        bc::MembersByName named;named.emplace("prior",saved);
        check(builder.member_count()==0);
        check(builder.native()->get_all_members(&ids)==S::Ok && ids.empty());
        check(builder.native()->get_all_members_by_name(&named)==S::Ok && named.empty());
        check(builder.all_members().empty() && builder.all_members_by_name().empty());
        bc::TypeHandle output=frozen;
        check(builder.native()->build(&output)!=S::Ok && output==frozen);
        check(builder.native()->get_all_members(static_cast<bc::MembersById*>(nullptr))==S::BadParameter);
        check(builder.native()->get_all_members_by_name(static_cast<bc::MembersByName*>(nullptr))==S::BadParameter);
    };
    check_empty_builder_maps(union_builder);
    auto query_allocations=sweep([&](std::size_t index){
        auto output=td;S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=union_builder.native()->get_descriptor(&output.properties,&output.options);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(output.equals(td));output=union_builder.descriptor();}
        else check(status==S::Ok);
        check(output.properties.kind==Kind::Union && output.properties.name=="Choice" && output.properties.discriminator_type.kind()==Kind::Int32);
        check(union_builder.member_count()==0);return failed;
    });
    std::cout<<"incomplete descriptor query allocation sites="<<query_allocations<<"\n";
    auto branch=md;branch.properties.name="A";branch.properties.label={1};union_builder.add_member(branch);
    check(union_builder.all_members().at(7).name()=="A" && union_builder.all_members_by_name().at("A").id()==7u);
    const auto union_source=union_builder.build();
    auto empty_union=m::ReferenceFactory::create_type(union_desc,limits);
    check(!empty_union.equals(union_source) && !empty_union.equals(primitive));
    check(!empty_union.equals_builder(union_builder) && !union_builder.equals_builder(empty_union));
    bool empty_equal=true;
    check(empty_union.native()->equal_to(union_source.native().get(),&empty_equal,0)==S::OutOfResources && empty_equal);
    check(empty_union.native()->equal_to(union_source.native().get(),&empty_equal)==S::Ok && !empty_equal);
    auto independent_empty=m::ReferenceFactory::create_type(union_desc,limits);
    empty_equal=true;check(empty_union.native()->equal_builder(independent_empty.native().get(),empty_equal)==S::Unsupported && empty_equal);
    auto renamed_empty_desc=union_desc;renamed_empty_desc.properties.name="OtherChoice";
    auto renamed_empty=m::ReferenceFactory::create_type(renamed_empty_desc,limits);
    check(!empty_union.equals_builder(renamed_empty));
    const auto make_alias=[&](std::string name,const m::TypeReference& base_type) {
        m::TypeDescriptorValue d;d.properties.kind=Kind::Alias;d.properties.name=std::move(name);
        d.properties.base_type.type=base_type.native()->model_type();return m::ReferenceFactory::create_type(d,limits);
    };
    auto alias_union=make_alias("ChoiceAlias",union_source);branch.properties.name="B";branch.properties.id=8;branch.properties.label={2};
    check(alias_union.native()->add_member(&branch.properties,branch.options)==S::Ok);
    const auto alias_union_type=alias_union.build();check(alias_union_type.kind()==Kind::Alias && alias_union_type.member_count()==2 && union_source.member_count()==1);
    check(alias_union_type.member(8).descriptor().properties.label==std::vector<std::int64_t>{2});
    m::TypeDescriptorValue enum_desc;enum_desc.properties.kind=Kind::Enum;enum_desc.properties.name="Colors";
    auto enum_builder=m::ReferenceFactory::create_type(enum_desc,limits);
    check_empty_builder_maps(enum_builder);
    enum_builder.add_enum_literal(EnumLiteral{"Red",4},0);
    check(enum_builder.all_members().empty() && enum_builder.all_members_by_name().at("Red").name()=="Red");
    const auto enum_source=enum_builder.build();auto enum_alias=make_alias("ColorAlias",enum_source);
    auto empty_enum=m::ReferenceFactory::create_type(enum_desc,limits);
    check(!empty_enum.equals(enum_source) && !empty_enum.equals(union_source));
    check(!empty_enum.equals_builder(enum_builder) && !empty_enum.equals_builder(empty_union));
    check(empty_enum.equals_builder(empty_enum));
    m::MemberDescriptorValue enum_member;enum_member.properties.name="Blue";enum_member.properties.type.type=enum_source.native()->model_type();enum_member.properties.index=10;
    enum_alias.add_member(enum_member);const auto enum_result=enum_alias.build();
    check(enum_result.kind()==Kind::Alias && enum_result.member_by_name("Blue").enum_literal().value==5 && enum_source.member_count()==1);
    m::TypeDescriptorValue bit_desc;bit_desc.properties.kind=Kind::Bitmask;bit_desc.properties.name="Flags";bit_desc.properties.bound={8};bit_desc.properties.element_type.implicit=Kind::Boolean;
    auto bit_builder=m::ReferenceFactory::create_type(bit_desc,limits);bit_builder.add_bit_flag(BitFlag{"Existing",3},0);
    const auto bit_source=bit_builder.build();auto bit_alias=make_alias("FlagsAlias",bit_source);
    m::MemberDescriptorValue bit_member;bit_member.properties.name="Added";bit_member.properties.type.implicit=Kind::Boolean;bit_member.properties.index=10;
    bit_alias.add_member(bit_member);const auto bit_result=bit_alias.build();
    check(bit_result.kind()==Kind::Alias && bit_result.member_by_name("Added").bit_flag().position==4 && bit_source.member_count()==1);
    auto primitive_alias=make_alias("ScalarAlias",primitive);rejects<m::PreconditionNotMetError>([&]{primitive_alias.add_member(md);});
    // Resolve annotation sites through aliases, not by confusing the alias
    // root with its members. Type and AliasBase annotations stay on the alias.
    auto first_alias=make_alias("FirstAlias",before);
    const auto first_alias_source=first_alias.build();
    auto chained=make_alias("SecondAlias",first_alias_source);
    auto chained_before=chained.build();
    auto live_alias=chained.member(7);
    auto tag_decl=std::make_shared<const AnnotationDeclaration>(primitive.native()->model_type().arena(),"AliasTag",
        std::vector<AnnotationParameter>{{"value",primitive.native()->model_type().node(),{}}});
    AnnotationStringDescriptor tag(tag_decl);tag.set_value("value","0xA");
    AnnotationStringDescriptor unit(make_builtin_declaration("unit",limits));unit.set_value("value","m");
    check(chained.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
    chained.apply_annotation_to_member(7,unit);
    check(live_alias.annotation_count()==2 && live_alias.annotation(0).type()->name()=="AliasTag");
    const auto alias_unit=live_alias.annotation(1);check(alias_unit.values().at("value")=="m");
    auto default_decl=make_contextual_builtin_declaration("default",primitive.native()->model_type(),limits);
    AnnotationStringDescriptor def(default_decl);def.set_value("value","15");
    chained.apply_annotation_to_member(7,def);
    const auto alias_default=live_alias.annotation(2);check(alias_default.values().at("value")=="15");
    check(chained.native()->apply_annotation_to_member(7,&id)==S::Ok);
    check(live_alias.id()==10u && live_alias.annotation_count()==4);
    check(chained.native()->apply_annotation_to_member(7,&tag)==S::BadParameter);
    chained.apply_annotation(tag);
    const auto chained_after=chained.build();
    check(chained_after.annotation_count()==1 && chained_after.annotation(0).type()->name()=="AliasTag");
    check(chained_after.member(10).annotation_count()==4 && chained_before.member(7).annotation_count()==0);
    check(first_alias_source.member(7).annotation_count()==0 && before.member(7).annotation_count()==0);
    auto native_alias=TypeBuilderFactoryCore::create_type_copy(chained_after.native()->model_type(),limits);
    apply_builtin_lexical_annotation(*native_alias,AnnotationSiteKind::StructMember,0,"min",{{"value","-5"}},limits);
    apply_builtin_lexical_annotation(*native_alias,AnnotationSiteKind::StructMember,0,"max",{{"value","20"}},limits);
    native_alias->apply_annotation_to_member(AnnotationSiteKind::AliasBase,0,tag_decl,{{0,std::int64_t(11)}});
    auto native_alias_type=native_alias->build();
    check(native_alias->effective_member_by_id(10)->declared_range()->min==AnnotationValue(std::int64_t(-5)));
    const auto native_alias_member=native_alias_type.get_member(10);check(native_alias_member->builtin_occurrences().size()==5);
    const auto native_alias_ref=native_alias_type.model_type();
    check(native_alias_ref.custom_annotations({native_alias_ref.node(),AnnotationSiteKind::AliasBase,0}).size()==1);
    // Validation failure after staging (duplicate ID) rolls back the edit and occurrence.
    auto second=md;second.properties.name="second";second.properties.id=11;second.properties.index=1;
    chained.add_member(second);const auto two_members=chained.build();
    auto collision=id;collision.set_value("value","11");
    check(chained.native()->apply_annotation_to_member(10,&collision)==S::BadParameter);
    const auto after_collision=chained.build();check(after_collision.native()->same_resolved_type(*two_members.native()));
    check(chained.member(10).annotation_count()==4);
    // Same path for aliases of unions and native index-addressed enum/bitmask extensions.
    alias_union.apply_annotation_to_member(8,tag);
    check(alias_union.build().member(8).annotation_count()==1 && alias_union_type.member(8).annotation_count()==0);
    AnnotationStringDescriptor default_literal(make_builtin_declaration("default_literal",limits));
    enum_alias.apply_annotation_to_enumerated_member(1,default_literal);
    check(enum_alias.build().member_by_name("Blue").annotation_count()==1);
    AnnotationStringDescriptor position(make_builtin_declaration("position",limits));position.set_value("value","6");
    bit_alias.apply_annotation_to_enumerated_member(1,position);
    const auto bit_updated=bit_alias.build();check(bit_updated.member_by_name("Added").bit_flag().position==6);
    check(bit_updated.member_by_name("Added").annotation_count()==1 && bit_result.member_by_name("Added").bit_flag().position==4);
    auto alias_annotation_allocations=sweep([&](std::size_t index){
        auto attempt=m::ReferenceFactory::create_type_copy(chained_before,limits);
        S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=attempt.native()->apply_annotation_to_member(7,&id);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {
            const auto after_failure=attempt.build();check(after_failure.native()->same_resolved_type(*chained_before.native()));
            check(attempt.native()->apply_annotation_to_member(7,&id)==S::Ok);
        } else check(status==S::Ok);
        check(attempt.build().member(10).annotation_count()==1);return failed;
    });
    std::cout<<"alias annotation allocation sites="<<alias_annotation_allocations<<"\n";
    auto alias_custom_allocations=sweep([&](std::size_t index){
        auto attempt=m::ReferenceFactory::create_type_copy(chained_before,limits);
        S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=attempt.native()->apply_custom_annotation_to_member(7,&tag);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {
            const auto after_failure=attempt.build();check(after_failure.native()->same_resolved_type(*chained_before.native()));
            check(attempt.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
        } else check(status==S::Ok);
        const auto applied_custom=attempt.build().member(7).annotation(0);
        check(applied_custom.values().at("value")=="0xA" && applied_custom.type()->name()=="AliasTag");
        return failed;
    });
    std::cout<<"alias custom annotation allocation sites="<<alias_custom_allocations<<"\n";
    // Inherited MemberIds refer to the actual declaring node, not the
    // derived declaration's local index. Test both struct and union paths,
    // multiple inheritance levels, alias roots and original immutable bases.
    for (bool is_union:{false,true}) {
        TypeArenaBuilder inheritance(limits);
        const auto scalar_id=inheritance.reserve_node(),base_id=inheritance.reserve_node(),
            mid_id=inheritance.reserve_node(),derived_id=inheritance.reserve_node(),alias_id=inheritance.reserve_node();
        inheritance.define_node(scalar_id,PrimitiveSpec{Kind::Int32});
        const auto ext=AggregateExt::Mutable;
        if (is_union) {
            inheritance.define_node(base_id,UnionSpec{"RootUnion",ext,scalar_id,{{7,"inherited",scalar_id,{{std::int64_t{1}}}}}});
            inheritance.define_node(mid_id,UnionSpec{"MidUnion",ext,scalar_id,{{8,"middle",scalar_id,{{std::int64_t{2}}}}},false,false,AutoId::Sequential,TryConstruct::Discard,base_id});
            inheritance.define_node(derived_id,UnionSpec{"LeafUnion",ext,scalar_id,{{11,"local",scalar_id,{{std::int64_t{3}}}}},false,false,AutoId::Sequential,TryConstruct::Discard,mid_id});
        } else {
            inheritance.define_node(base_id,StructSpec{"RootStruct",ext,{},{{7,"inherited",scalar_id}}});
            inheritance.define_node(mid_id,StructSpec{"MidStruct",ext,base_id,{{8,"middle",scalar_id}}});
            inheritance.define_node(derived_id,StructSpec{"LeafStruct",ext,mid_id,{{11,"local",scalar_id}}});
        }
        inheritance.define_node(alias_id,AliasSpec{"LeafAlias",derived_id});
        const auto inherited_arena=inheritance.freeze();
        const m::TypeReference source_base(std::make_shared<const bc::DynamicType>(TypeRef(inherited_arena,base_id)));
        const m::TypeReference source_leaf(std::make_shared<const bc::DynamicType>(TypeRef(inherited_arena,derived_id)));
        const m::TypeReference source_alias(std::make_shared<const bc::DynamicType>(TypeRef(inherited_arena,alias_id)));
        for (const auto& source:{source_leaf,source_alias}) {
            auto editing=m::ReferenceFactory::create_type_copy(source,limits);
            auto live_inherited=editing.member(7);
            check(editing.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
            editing.apply_annotation_to_member(7,unit);
            check(live_inherited.annotation_count()==2 && live_inherited.annotation(0).type()->name()=="AliasTag" && live_inherited.annotation(1).type()->name()=="unit");
            editing.apply_annotation_to_member(7,def);
            const auto inherited_default=live_inherited.annotation(2);check(inherited_default.values().at("value")=="15");
            auto duplicate=id;duplicate.set_value("value","11");
            const auto prior=editing.build();
            check(editing.native()->apply_annotation_to_member(7,&duplicate)==S::BadParameter);
            const auto after_failure=editing.build();check(after_failure.native()->same_resolved_type(*prior.native()));
            check(live_inherited.annotation_count()==3 && live_inherited.id()==7u);
            check(t::return_code(editing.native()->apply_annotation_to_member(7,&id))==0);
            check(live_inherited.id()==10u && live_inherited.annotation_count()==4);
            check(editing.native()->apply_annotation_to_member(7,&tag)==S::BadParameter);
            check(editing.native()->apply_annotation_to_member(10,static_cast<const AnnotationStringDescriptor*>(nullptr))==S::BadParameter);
            editing.apply_annotation_to_member(8,tag);
            const auto updated_inherited=editing.build();
            check(updated_inherited.member(10).annotation(3).type()->name()=="id");
            check(updated_inherited.member(8).annotation_count()==1 && updated_inherited.member(11).annotation_count()==0);
            check(source_base.member(7).annotation_count()==0 && source.member(7).annotation_count()==0);
            check(prior.member(7).annotation_count()==3 && source_leaf.member(8).annotation_count()==0);
            const auto imported_inherited=m::ReferenceFactory::create_type_copy(updated_inherited,limits).build();
            check(imported_inherited.native()->same_resolved_type(*updated_inherited.native()));
        }
        const auto inherited_custom=sweep([&](std::size_t index){
            auto attempt=m::ReferenceFactory::create_type_copy(source_alias,limits);S status=S::Ok;
            const bool failed=fail_at(index,[&]{status=attempt.native()->apply_custom_annotation_to_member(7,&tag);
                if (status==S::OutOfResources) throw std::bad_alloc();});
            if (failed) {
                const auto after_failure=attempt.build();check(after_failure.native()->same_resolved_type(*source_alias.native()));
                check(attempt.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
            } else check(status==S::Ok);
            check(attempt.build().member(7).annotation_count()==1);return failed;
        });
        const auto inherited_builtin=sweep([&](std::size_t index){
            auto attempt=m::ReferenceFactory::create_type_copy(source_alias,limits);S status=S::Ok;
            const bool failed=fail_at(index,[&]{status=attempt.native()->apply_annotation_to_member(7,&id);
                if (status==S::OutOfResources) throw std::bad_alloc();});
            if (failed) {
                const auto after_failure=attempt.build();check(after_failure.native()->same_resolved_type(*source_alias.native()));
                check(attempt.native()->apply_annotation_to_member(7,&id)==S::Ok);
            } else check(status==S::Ok);
            check(attempt.build().member(10).annotation_count()==1);return failed;
        });
        std::cout<<(is_union?"union":"struct")<<" inherited annotation allocation sites: custom="<<inherited_custom<<", builtin="<<inherited_builtin<<'\n';
    }
    // Fully projected mixed annotations on both type and member sites.
    auto known_tag=AnnotationStringDescriptor(std::make_shared<const AnnotationDeclaration>(primitive.native()->model_type().arena(),
        "KnownMixedTag",std::vector<AnnotationParameter>{{"value",primitive.native()->model_type().node(),AnnotationValue{std::int64_t{5}},0}}));
    known_tag.set_value("value","5");
    AnnotationStringDescriptor mixed_key(make_builtin_declaration("key",limits));
    const auto mixed_builder=[&](bool reversed_type,bool reversed_member) {
        auto result=m::ReferenceFactory::create_type_copy(before,limits);
        if (reversed_type) {result.apply_annotation(known_tag);result.apply_annotation(nested);}
        else {result.apply_annotation(nested);result.apply_annotation(known_tag);}
        if (reversed_member) {result.apply_annotation_to_member(7,known_tag);result.apply_annotation_to_member(7,mixed_key);}
        else {result.apply_annotation_to_member(7,mixed_key);result.apply_annotation_to_member(7,known_tag);}
        return result;
    };
    const auto mixed_left=mixed_builder(false,false),mixed_right=mixed_builder(false,false);
    const auto mixed_frozen=mixed_left.build(),mixed_other=mixed_right.build();
    check(mixed_left.equals_builder(mixed_right) && mixed_frozen.equals(mixed_other));
    check(mixed_frozen.member(7).equals(mixed_other.member(7)));
    check(!mixed_frozen.equals(mixed_builder(true,false).build()));
    check(!mixed_frozen.equals(mixed_builder(false,true).build()));
    equal=false;check(t::return_code(mixed_frozen.native()->equal_to(mixed_other.native().get(),&equal))==0 && equal);
    // Cross-category order: common builder, both candidate conventions, live
    // member, frozen snapshot, imported snapshot and unknown legacy prefix.
    auto ordered=m::ReferenceFactory::create_type_copy(before,limits);
    ordered.apply_annotation(nested);
    check(ordered.native()->apply_annotation(&tag)==S::Ok);
    check(ordered.annotation(0).type()->name()=="nested" && ordered.annotation(1).type()->name()=="AliasTag");
    ordered.apply_annotation_to_member(7,unit);
    check(ordered.native()->apply_custom_annotation_to_member(7,&tag)==S::Ok);
    auto ordered_member=ordered.member(7);
    check(ordered_member.annotation(0).type()->name()=="unit" && ordered_member.annotation(1).type()->name()=="AliasTag");
    const auto ordered_frozen=ordered.build();
    auto ordered_import=m::ReferenceFactory::create_type_copy(ordered_frozen,limits);
    ordered_import.apply_annotation(nested);
    ordered_import.apply_annotation_to_member(7,def);
    const auto ordered_new=ordered_import.build();
    check(ordered_new.annotation(0).type()->name()=="nested" && ordered_new.annotation(1).type()->name()=="AliasTag" &&
        ordered_new.annotation(2).type()->name()=="nested");
    check(ordered_new.member(7).annotation(2).type()->name()=="default");
    check(ordered_frozen.annotation_count()==2 && ordered_frozen.member(7).annotation_count()==2);
    const auto ordered_ref=ordered_new.native()->model_type();
    const AnnotationSite ordered_site{ordered_ref.node(),AnnotationSiteKind::Type,0};
    check(ordered_ref.custom_annotations(ordered_site).at(0).order==1);
    check(ordered_ref.builtin_occurrences(ordered_site).at(0)->order==0);
    check(ordered_ref.builtin_occurrences(ordered_site).at(1)->order==2);
    const auto legacy_base=after.native()->model_type();
    const AnnotationSite legacy_site{legacy_base.node(),AnnotationSiteKind::Type,0};
    AnnotationAttachmentBuilder legacy_custom(legacy_base.arena());
    legacy_custom.add_lexical(legacy_site,tag.resolve_application());
    BuiltinSiteBuilder legacy_builtin(legacy_base.arena());
    legacy_builtin.add_occurrence(legacy_site,std::make_shared<const BuiltinOccurrence>("nested",AnnotationLexicalValues{}));
    auto legacy_parts=legacy_base.metadata()->parts();
    legacy_parts.custom=legacy_custom.freeze();legacy_parts.builtin=legacy_builtin.freeze();
    const TypeRef legacy_ref(legacy_base.arena(),legacy_base.node(),
        std::make_shared<const DeclarationMetadata>(legacy_base.arena(),std::move(legacy_parts)));
    auto legacy_ordered=std::make_shared<bc::DynamicTypeBuilder>(TypeBuilderFactoryCore::create_type_copy(legacy_ref,limits),limits);
    check(legacy_ordered->apply_annotation(&nested)==S::Ok);
    check(legacy_ordered->apply_annotation(&tag)==S::Ok);
    bc::TypeHandle legacy_new;check(legacy_ordered->build(&legacy_new)==S::Ok);
    const auto legacy_new_ref=legacy_new->model_type();
    const AnnotationSite new_site{legacy_new_ref.node(),AnnotationSiteKind::Type,0};
    const auto& legacy_custom_list=legacy_new_ref.custom_annotations(new_site);
    const auto& legacy_builtin_list=legacy_new_ref.builtin_occurrences(new_site);
    check(legacy_custom_list.size()==2 && !legacy_custom_list[0].order && legacy_custom_list[1].order==3);
    check(legacy_builtin_list.size()==2 && !legacy_builtin_list[0]->order && legacy_builtin_list[1]->order==2);
    AnnotationStringDescriptor order_out;
    check(legacy_new->get_annotation(&order_out,0)==S::Ok && order_out.type()->name()=="AliasTag");
    check(legacy_new->get_annotation(&order_out,1)==S::Ok && order_out.type()->name()=="nested");
    check(legacy_new->get_annotation(&order_out,2)==S::Ok && order_out.type()->name()=="nested");
    check(legacy_new->get_annotation(&order_out,3)==S::Ok && order_out.type()->name()=="AliasTag");
    check(legacy_new->get_annotation(&order_out,4)==S::BadParameter && order_out.type()->name()=="AliasTag");

    m::TypeDescriptorValue large=td;large.properties.name=std::string(128,'x');
    auto allocations=sweep([&](std::size_t index){
        m::TypeDescriptorValue target=td;S status=S::Ok;
        const bool failed=fail_at(index,[&]{status=bc::copy_descriptor_value(&target.properties,&target.options,&large.properties,&large.options);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(target.equals(td));target.copy_from(large);}
        check(target.properties.name==large.properties.name);return failed;
    });
    std::cout<<"descriptor copy allocation sites="<<allocations<<"\n";


}
