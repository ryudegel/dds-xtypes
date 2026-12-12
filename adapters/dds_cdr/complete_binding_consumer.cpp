#include <dds/xtypes/extensions/CompleteTypeObjectBinding.hpp>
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
    auto classic=verified.traditional_type();
    auto modern=verified.modern_struct();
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
    auto wrong=sid;wrong.bytes[0]^=1;
    rejects([&]{(void)x::VerifiedCompleteType::receive(wrong,body(seq_bytes),limits,deps);});
    seq_bytes.pop_back();
    rejects([&]{(void)x::VerifiedCompleteType::receive(sid,body(seq_bytes),limits,deps);});
}
