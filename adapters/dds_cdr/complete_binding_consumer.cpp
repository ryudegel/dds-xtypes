// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/extensions/CompleteTypeObjectBinding.hpp>
#include <dds/xtypes/detail/FullBindingContext.hpp>
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <stdexcept>
namespace t=dds::xtypes::traditional;
namespace x=dds::xtypes::extensions;
namespace w=dds::xtypes::type_object_preview;
namespace d=dds::xtypes::detail;
#define check(value) do {if(!(value)) throw std::runtime_error("Complete binding consumer line " + std::to_string(__LINE__));} while(false)
template<class F> static void rejects(F&& f) {try {f();} catch(const std::invalid_argument&) {return;} check(false);}
static std::string_view body(const std::vector<std::uint8_t>& bytes) {
    return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
}
int main() {
    const d::ArenaLimits limits{{1000,4000},100000};
    const w::CompleteStructType input{1,{"M::Record"},{d::Kind::None},{{7,1,{d::Kind::Int32},"value"}}};
    auto bytes=w::CompleteXcdr2::encode_object(input,limits);
    const w::CompleteHash id{w::equivalence_hash_bytes(body(bytes))};
    auto verified=x::VerifiedCompleteType::receive(id,body(bytes),limits);
    {
        d::IdentityPolicy policy;policy.profile.idl_edition=d::TypeObjectIdlEdition::PdfAnnexB13;
        d::ParsedTypeObjectSet received;
        received.graph.records.push_back({{id},w::CompleteTypeObject{input},bytes});
        received.graph.roots.push_back({id});
        d::OperationBudget work({100000,100000,64,1024*1024});
        x::VerifiedCompleteType exact;
        check(!exact && !exact.evidence() && !exact.traditional_type());
        check(x::VerifiedCompleteType::receive(received,{id},policy,work,exact)==d::Status::Ok);
        check(exact && exact.evidence() && exact.model_type());
        auto classic_exact=exact.traditional_type();auto modern_exact=exact.modern_type();
        check(x::to_modern(classic_exact)==modern_exact);
        const auto before=exact.model_type();
        auto wrong=id;wrong.bytes[0]^=1;
        check(x::VerifiedCompleteType::receive(received,{wrong},policy,work,exact)==d::Status::NotFound);
        check(exact.model_type().same_snapshot(before));
        struct Resolver final : d::TypeSourceResolver {
            d::Status resolve(const d::ParserSourceRequest&,d::OperationBudget&,d::ParserSourceText&) noexcept override {
                return d::Status::NotFound;
            }
        };
        auto parser=std::make_shared<d::TypeParser>(std::make_shared<Resolver>(),std::make_shared<d::IdlTypeParser>(),nullptr);
        d::TypeParseOptions options{d::TypeSyntax::Idl,{}, {256,64,1,4,1,512}};
        options.memory=d::ParserMemoryPolicy::SourceBoundedDom;
        d::BindingContext config{{100000,100000,64,1024*1024},{32,64,4,65536}};
        std::shared_ptr<d::FactoryContext> factory;
        check(d::FactoryContext::create(config,work,factory)==d::Status::Ok);
        d::TraditionalFullContext traditional;d::ModernFullContext modern_context;
        check(d::TraditionalFullContext::create(factory,parser,options,work,traditional)==d::Status::Ok);
        check(d::ModernFullContext::create(factory,parser,options,work,modern_context)==d::Status::Ok);
        d::TypeRef published;
        const auto proof=exact.evidence();
        check(traditional.import_type(proof,{id},work,published)==d::Status::Ok);
        check(d::binding_name(published.spec())=="M::Record");
        d::TypeRef modern_published;
        check(modern_context.import_type(proof,{id},work,modern_published)==d::Status::Ok);
        check(d::binding_name(modern_published.spec())=="M::Record");
        const auto saved=published;
        d::OperationBudget none({0,0,0,0});
        check(traditional.import_type(proof,{id},none,published)==d::Status::BudgetExceeded);
        check(published.same_snapshot(saved));
        check(factory->retire()==d::Status::Ok);
        check(traditional.import_type(proof,{id},work,published)==d::Status::Precondition);
        check(published.same_snapshot(saved) && d::binding_name(saved.spec())=="M::Record");
    }
    const auto generic=verified.modern_type();
    auto modern=verified.modern_struct();
    check(!generic.is_nil() && generic==modern && modern.member(7).name()=="value");
    auto classic=verified.traditional_type();
    check(classic->get_name()=="M::Record" && classic->get_kind()==t::TK_STRUCTURE);
    check(classic->get_member_count()==1 && modern.members().size()==1);
    check(modern.member(7).name()=="value" && modern==verified.modern_type());
    check(x::to_modern(classic)==modern);
    t::DynamicTypeMemberRef member;
    check(classic->get_member(member,7)==t::RETCODE_OK && member->get_name()=="value");
    auto builder=t::DynamicTypeBuilderFactory::create_type_copy(classic);
    t::MemberDescriptor extra;extra.name="extra";extra.id=9;extra.index=100;
    extra.type=t::DynamicTypeBuilderFactory::get_primitive_type(t::TK_INT32);
    check(builder->add_member(&extra)==t::RETCODE_OK);
    check(builder->build()->get_member_count()==2 && classic->get_member_count()==1);
    bytes.clear();classic.reset();builder.reset();
    check(modern.member(7).name()=="value" && member->get_name()=="value");
    rejects([&]{(void)verified.modern_sequence();});
    rejects([&]{(void)verified.modern_map();});
    rejects([&]{(void)verified.modern_union<std::int32_t>();});
    const w::CompleteAliasType alias{{"M::A"},{d::Kind::Int32}};
    auto alias_bytes=w::CompleteXcdr2::encode_object(alias,limits);
    const w::CompleteHash aid{w::equivalence_hash_bytes(body(alias_bytes))};
    const w::CompleteDependencies deps{{aid.bytes,alias}};
    const w::CompleteSequenceType seq{0,5,{},1,{aid}};
    auto seq_bytes=w::CompleteXcdr2::encode_object(seq,limits,deps);
    const w::CompleteHash sid{w::equivalence_hash_bytes(body(seq_bytes))};
    auto sequence=x::VerifiedCompleteType::receive(sid,body(seq_bytes),limits,deps);
    check(sequence.modern_sequence().bounds()==5 && sequence.traditional_type()->get_kind()==t::TK_SEQUENCE);
    rejects([&]{(void)x::VerifiedCompleteType::receive(sid,body(seq_bytes),limits);});
    auto wrong_deps=deps;
    std::get<w::CompleteAliasType>(wrong_deps.begin()->second).detail.type_name="M::Other";
    rejects([&]{(void)x::VerifiedCompleteType::receive(sid,body(seq_bytes),limits,wrong_deps);});
    const w::CompleteMapType map{0,17,{},1,{d::Kind::UInt32},1,{d::Kind::Int32}};
    const auto map_bytes=w::CompleteXcdr2::encode_object(map,limits);
    const auto map_type=x::VerifiedCompleteType::receive({w::equivalence_hash_bytes(body(map_bytes))},body(map_bytes),limits);
    check(map_type.modern_map().bounds()==17 && map_type.traditional_type()->get_kind()==t::TK_MAP);
    const w::CompleteUnionType choice{1,{"M::Choice"},1,{d::Kind::Int32},{{7,1,{d::Kind::Int32},{-2},"value"}}};
    const auto choice_bytes=w::CompleteXcdr2::encode_object(choice,limits);
    const auto choice_type=x::VerifiedCompleteType::receive({w::equivalence_hash_bytes(body(choice_bytes))},body(choice_bytes),limits);
    check(choice_type.modern_union<std::int32_t>().members()[0].discriminator()==-2);
    check(choice_type.traditional_type()->get_kind()==t::TK_UNION);
    const w::CompleteEnumeratedType enumeration{0,8,{"M::Enum"},{{-3,0,"Negative"},{8,0x40,"First"}},
        w::EnumeratedProjection{d::Extensibility::Appendable,{1,0}}};
    const auto enum_bytes=w::CompleteXcdr2::encode_object(enumeration,limits);
    const w::CompleteHash enum_id{w::equivalence_hash_bytes(body(enum_bytes))};
    rejects([&]{(void)x::VerifiedCompleteType::receive(enum_id,body(enum_bytes),limits);});
    auto enum_type=x::VerifiedCompleteType::receive_projected(enum_id,body(enum_bytes),enumeration,limits);
    check(enum_type.traditional_type()->get_kind()==t::TK_ENUM && enum_type.traditional_type()->get_member_count()==2);
    check(enum_type.modern_type().name()=="M::Enum");
    // A verified wire custom annotation is retained through both public views.
    // The Modern typed annotation projection still rejects unsupported custom schemas.
    const w::TypeIdentifier integer{d::Kind::Int32};
    const w::CompleteAnnotationType schema{0,{"M::Tag"},{{0,integer,"value",d::Kind::Int32,std::int64_t{3},true}},std::vector<std::size_t>{0}};
    const auto schema_bytes=w::CompleteXcdr2::encode_object(schema,limits);
    const w::CompleteHash schema_id{w::equivalence_hash_bytes(body(schema_bytes))};
    const w::CompleteDependencies schema_deps{{schema_id.bytes,schema}};
    auto annotated=input;
    annotated.ann_custom={{schema_id,std::vector<w::AppliedAnnotationParameter>{{d::name_hash_bytes("value"),d::Kind::Int32,std::int64_t{42}}}}};
    annotated.members[0].ann_custom={{schema_id,{}}};
    const auto annotated_bytes=w::CompleteXcdr2::encode_object(annotated,limits,schema_deps);
    const auto annotated_type=x::VerifiedCompleteType::receive({w::equivalence_hash_bytes(body(annotated_bytes))},body(annotated_bytes),limits,schema_deps);
    auto annotated_classic=annotated_type.traditional_type();
    t::AnnotationDescriptor descriptor;
    // Lexical source spelling is unavailable on wire; do not invent it.
    check(annotated_classic->get_annotation_count()==1 && annotated_classic->get_annotation(descriptor,0)==t::RETCODE_UNSUPPORTED);
    const auto retained=annotated_type.modern_type();
    auto restored=x::to_traditional(retained);
    check(restored->get_annotation_count()==1 && restored->get_member(member,7)==t::RETCODE_OK);
    check(member->get_annotation_count()==1 && member->get_annotation(descriptor,0)==t::RETCODE_UNSUPPORTED);
    bool unsupported=false;try {(void)retained.annotations();}catch(const std::logic_error&){unsupported=true;}
    check(unsupported);
    auto wrong=sid;wrong.bytes[0]^=1;
    rejects([&]{(void)x::VerifiedCompleteType::receive(wrong,body(seq_bytes),limits,deps);});
    seq_bytes.pop_back();
    rejects([&]{(void)x::VerifiedCompleteType::receive(sid,body(seq_bytes),limits,deps);});
}
