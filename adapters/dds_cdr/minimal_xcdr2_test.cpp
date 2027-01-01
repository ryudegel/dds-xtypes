// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "../../tests/test_check.hpp"
#include "OrdinaryTypeInformation.hpp"
#include "MinimalXcdr2.hpp"
#include "TypeDiscoveryXcdr2.hpp"
#include "TypeLookupService.hpp"

#include <cstdlib>
#include <iostream>

namespace w=dds::xtypes::type_object_preview;
using dds::xtypes::detail::Kind;

namespace {
using xtypes_test::rejects;
template<class Range> std::string hex(const Range& bytes) {
    std::string result;
    for (const auto byte:bytes) {
        result.push_back("0123456789abcdef"[byte>>4]);
        result.push_back("0123456789abcdef"[byte&15]);
    }
    return result;
}
std::string wire(std::string_view digits) {
    const auto nibble=[](char ch) {return ch<='9'?ch-'0':ch-'a'+10;};
    std::string bytes;
    for (std::size_t i=0;i<digits.size();i+=2)
        bytes.push_back(static_cast<char>((nibble(digits[i])<<4)|nibble(digits[i+1])));
    return bytes;
}
w::MinimalHash check_vector(const w::MinimalTypeObject& object,std::string_view expected_bytes,
        std::string_view expected_hash,const w::MinimalDependencies& dependencies={}) {
    const auto bytes=w::MinimalXcdr2::encode_object(object,dependencies);
    const auto actual=hex(bytes);
    if (actual!=expected_bytes) {
        std::cerr<<"XCDR2 fixture mismatch\nexpected "<<expected_bytes<<"\nactual   "<<actual<<'\n';
        std::abort();
    }
    const std::string_view range(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    const auto hash=w::equivalence_hash_bytes(range);
    check(hex(hash)==expected_hash);
    return {hash};
}
}

int main() {
    // 두 도메인의 공유 하위 본문은 한 번만 조회 저장 후보에 들어간다.
    {
        using namespace dds::xtypes::detail;
        TypeArenaBuilder builder({{5,8},1000});
        for(NodeId i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Leaf",AggregateExt::Final,{},{{1,"value",0}}});
        builder.define_node(2,StructSpec{"Left",AggregateExt::Final,{},{{1,"child",1}}});
        builder.define_node(3,StructSpec{"Right",AggregateExt::Final,{},{{1,"child",1}}});
        builder.define_node(4,StructSpec{"Pair",AggregateExt::Final,{},{{1,"left",2},{2,"right",3}}});
        OperationBudget budget({200000,10000,64,8*1024*1024});
        std::optional<w::OrdinaryTypeInformation> result;
        const TypeRef native(builder.freeze(),4);
        check(w::OrdinaryTypeInformation::from_native(native,4096,1000,budget,result)==Status::Ok);
        check(result && result->complete_dependencies().size()==3 && result->minimal_dependencies().size()==2);

        // 한 도메인이나 root만 등록된 상태에서는 광고 후보를 발행하지 않는다.
        const auto endian=dds::cdr::Endianness::BIG;
        const auto body_view=[](const auto& body){
            return std::string_view(reinterpret_cast<const char*>(body.data()),body.size());
        };
        std::vector<std::uint8_t> advertisement{42};
        TypeLookupStore too_small(6,65536,8);
        TypeLookupStore store(7,65536,8);
        check(w::prepare_native_ordinary_advertisement(native,too_small,endian,4096,1000,budget,advertisement)==
            Status::LimitExceeded && advertisement==std::vector<std::uint8_t>{42});
        TypeObjectReply lookup;
        check(too_small.get_types({{w::TypeIdentifier{result->complete().id}}},budget,lookup)==Status::NotFound);
        check(too_small.get_types({{w::TypeIdentifier{result->minimal().id}}},budget,lookup)==Status::NotFound);
        for(const auto& dep:result->complete_dependencies())
            check(too_small.get_types({{w::TypeIdentifier{dep.id}}},budget,lookup)==Status::NotFound);
        for(const auto& dep:result->minimal_dependencies())
            check(too_small.get_types({{w::TypeIdentifier{dep.id}}},budget,lookup)==Status::NotFound);

        check(w::prepare_native_ordinary_advertisement(native,store,endian,4096,1000,budget,advertisement)==Status::Ok);
        const auto advertised=w::TypeInformationWire::decode(body_view(advertisement),4096,1000,endian);
        check(advertised.complete.advertises_all() && advertised.minimal.advertises_all());
        check(w::TypeInformationWire::check_ordinary_advertisement(advertised,*result,budget)==Status::Ok);
        for(const auto* domain:{&advertised.complete,&advertised.minimal}){
            const auto check_record=[&](const TypeIdentifierWithSize& advertised_record){
                check(store.get_types({{advertised_record.id}},budget,lookup)==Status::Ok);
                check(lookup.objects.size()==1 &&
                      lookup.objects.front().body.size()==advertised_record.serialized_body_size);
                const auto digest=w::equivalence_hash_bytes(body_view(lookup.objects.front().body));
                if(const auto* c=std::get_if<w::CompleteHash>(&advertised_record.id.value))
                    check(digest==c->bytes);
                else check(digest==std::get<w::MinimalHash>(advertised_record.id.value).bytes);
            };
            check_record(domain->root);
            for(const auto& dependency:domain->dependent_typeids)check_record(dependency);
        }
        // 같은 정규 본문으로 저장소가 가득 찬 뒤에도 광고 endian만 바꿔 준비할 수 있다.
        const auto little=dds::cdr::Endianness::LITTLE;
        check(w::prepare_native_ordinary_advertisement(native,store,little,4096,1000,budget,advertisement)==Status::Ok);
        const auto repeated=w::TypeInformationWire::decode(body_view(advertisement),4096,1000,little);
        check(w::TypeInformationWire::check_ordinary_advertisement(repeated,*result,budget)==Status::Ok);
    }
    // 같은 정규 바이트를 만드는 별개 local 노드와 공유 노드의 ordinary 광고는 동일하다.
    {
        using namespace dds::xtypes::detail;
        TypeArenaBuilder builder({{5,8},1000});
        for(NodeId i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Child",AggregateExt::Final,{},{{1,"value",0}}});
        builder.define_node(2,StructSpec{"Child",AggregateExt::Final,{},{{1,"value",0}}});
        builder.define_node(3,StructSpec{"Root",AggregateExt::Final,{},{{1,"left",1},{2,"right",2}}});
        builder.define_node(4,StructSpec{"Root",AggregateExt::Final,{},{{1,"left",1},{2,"right",1}}});
        const auto arena=builder.freeze();
        OperationBudget budget({400000,10000,64,8*1024*1024});
        TypeLookupStore store(4,65536,4);
        const auto endian=dds::cdr::Endianness::LITTLE;
        std::vector<std::uint8_t> separate,shared;
        check(w::prepare_native_ordinary_advertisement(TypeRef(arena,3),store,endian,4096,2000,budget,separate)==Status::Ok);
        check(w::prepare_native_ordinary_advertisement(TypeRef(arena,4),store,endian,4096,2000,budget,shared)==Status::Ok);
        check(separate==shared);
        const auto advertised=w::TypeInformationWire::decode(
            {reinterpret_cast<const char*>(separate.data()),separate.size()},4096,2000,endian);
        check(advertised.complete.advertises_all() && advertised.complete.dependent_typeids.size()==1);
        check(advertised.minimal.advertises_all() && advertised.minimal.dependent_typeids.size()==1);
    }
    using Result=w::MinimalEquivalenceResult;
    const w::TypeIdentifier integer{Kind::Int32},boolean{Kind::Boolean};
    const dds::xtypes::detail::NameHash member_name{0xaa,0xbb,0xcc,0xdd};
    // Annex B 프레임 경계에서 계산한 독립 바이트와 Python hashlib 값.
    const w::MinimalAliasType alias{0,0,integer};
    const auto alias_id=check_vector(alias,"0f000000f13000000000000003000000000004","8ea97f4529a6c07cb8096e567bd3");
    const w::MinimalSequenceType sequence{0,8,1,integer};
    const auto sequence_id=check_vector(sequence,"13000000f1600000040000000800000003000000010004","e0879de94c0edf987d75536688dd");
    const w::MinimalStructType final_leaf{1,{},{{1,1,integer,member_name}}};
    const auto final_leaf_id=check_vector(final_leaf,
        "23000000f1510100010000000000000013000000010000000b00000001000000010004aabbccdd",
        "96d08fce79f15b46ca279c59628c");
    const auto union_id=check_vector(w::MinimalUnionType{1,1,boolean,{{1,1,integer,{1},member_name}}},
        "30000000f15201000000000003000000010001001c000000010000001400000001000000010004000100000001000000aabbccdd",
        "6bf2fa057491c64f333be9c9f3ba");
    const auto array_id=check_vector(w::MinimalArrayType{0,{2,3},1,integer},
        "1b000000f16100000c00000002000000020000000300000003000000010004","d4711d363aceb43ac804fc9a9b70");
    const auto map_id=check_vector(w::MinimalMapType{0,8,1,integer,1,boolean},
        "1b000000f16200000400000008000000030000000100040003000000010001","a83843e487d849844432b13bf162");
    const w::MinimalEnumeratedType enumeration{0,8,{{-1,0,member_name}}};
    const auto enum_id=check_vector(enumeration,
        "26000000f1400000020000000800000016000000010000000e00000006000000ffffffff0000aabbccdd",
        "c16d4a2c5f2318b91bd72266a70f");
    const auto bitmask_id=check_vector(w::MinimalBitmaskType{0,8,{{2,0,member_name}}},
        "28000000f14100002000000000000000020000000800000010000000010000000800000002000000aabbccdd",
        "0cbaebc6b5a1c754ad2d38f9f500");
    const auto bitset_id=check_vector(w::MinimalBitsetType{0,{{2,0,2,Kind::UInt8,member_name}}},
        "26000000f15300001e000000000000000000000012000000010000000a00000002000000020daabbccdd",
        "c0c0f8844d1397c99ce02f00e004");

    const w::MinimalDependencies aliases{{alias_id.bytes,alias}},sequences{{sequence_id.bytes,sequence}};
    const auto check_id=w::MinimalXcdr2::check_equivalence;
    check(check_id({alias_id},aliases,{alias_id},aliases,{},{},100,19)==Result::Equivalent);
    check(check_id({alias_id},aliases,{sequence_id},sequences,{},{},100,23)==Result::NotEquivalent);
    check(check_id(integer,{},boolean,{},{},{},100,0)==Result::NotEquivalent);
    check(w::MinimalEquivalence::check({alias_id},{alias_id},aliases,aliases)==Result::Indeterminate);

    const auto alias_bytes=w::MinimalXcdr2::encode_object(alias);
    const std::string_view alias_wire(reinterpret_cast<const char*>(alias_bytes.data()),alias_bytes.size());
    w::MinimalXcdr2::verify_object_bytes(alias_id,alias,alias_wire);
    check(w::MinimalXcdr2Wire::canonical_hash(alias).bytes==alias_id.bytes);
    rejects<std::length_error>([&]{(void)w::MinimalXcdr2Wire::canonical_hash(alias,{},alias_wire.size(),1);});
    const auto decoded_alias=std::get<w::MinimalAliasType>(w::MinimalXcdr2::decode_object(alias_id,alias_wire));
    check(decoded_alias.flags==0 && std::get<Kind>(decoded_alias.related_type.value)==Kind::Int32);
    const auto decoded_seq=std::get<w::MinimalSequenceType>(w::MinimalXcdr2::decode_object(sequence_id,
        wire("13000000f1600000040000000800000003000000010004")));
    check(decoded_seq.bound==8 && decoded_seq.element_flags==1 && std::get<Kind>(decoded_seq.element.value)==Kind::Int32);
    const auto decoded_array=std::get<w::MinimalArrayType>(w::MinimalXcdr2::decode_object(array_id,
        wire("1b000000f16100000c00000002000000020000000300000003000000010004")));
    check(decoded_array.dimensions==std::vector<std::uint32_t>({2,3}) && decoded_array.element_flags==1);
    const auto decoded_map=std::get<w::MinimalMapType>(w::MinimalXcdr2::decode_object(map_id,
        wire("1b000000f16200000400000008000000030000000100040003000000010001")));
    check(std::get<Kind>(decoded_map.key.value)==Kind::Int32 && std::get<Kind>(decoded_map.element.value)==Kind::Boolean);
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(sequence_id,alias_wire);});
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(alias_id,alias_wire.substr(0,18));});
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(alias_id,wire("0f000000f13000000100000003000000000004"));});
    const auto struct_wire=wire("23000000f1510100010000000000000013000000010000000b00000001000000010004aabbccdd");
    const auto union_wire=wire(
        "30000000f15201000000000003000000010001001c000000010000001400000001000000010004000100000001000000aabbccdd");
    const auto decoded_struct=std::get<w::MinimalStructType>(w::MinimalXcdr2::decode_object(final_leaf_id,struct_wire));
    check(std::get<Kind>(decoded_struct.base.value)==Kind::None && decoded_struct.members.size()==1 &&
        decoded_struct.members.front().id==1 && decoded_struct.members.front().name_hash==member_name);
    const auto decoded_union=std::get<w::MinimalUnionType>(w::MinimalXcdr2::decode_object(union_id,union_wire));
    check(std::get<Kind>(decoded_union.discriminator.value)==Kind::Boolean && decoded_union.members.size()==1 &&
        decoded_union.members.front().labels==std::vector<std::int32_t>{1});
    auto excess_members=struct_wire;
    excess_members[20]=100;
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(final_leaf_id,excess_members);});
    auto wrong_label=union_wire;
    wrong_label[44]=2;
    const w::MinimalHash invalid_label_id{w::equivalence_hash_bytes(wrong_label)};
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(invalid_label_id,wrong_label);});
    const auto decoded_enum=std::get<w::MinimalEnumeratedType>(w::MinimalXcdr2::decode_object(enum_id,
        wire("26000000f1400000020000000800000016000000010000000e00000006000000ffffffff0000aabbccdd")));
    check(decoded_enum.bit_bound==8 && decoded_enum.literals.size()==1 &&
        decoded_enum.literals.front().value==-1 && decoded_enum.literals.front().name_hash==member_name);
    const auto bitmask_wire=wire("28000000f14100002000000000000000020000000800000010000000010000000800000002000000aabbccdd");
    const auto decoded_bitmask=std::get<w::MinimalBitmaskType>(w::MinimalXcdr2::decode_object(bitmask_id,bitmask_wire));
    check(decoded_bitmask.bit_bound==8 && decoded_bitmask.bits.size()==1 && decoded_bitmask.bits.front().position==2);
    const auto decoded_bitset=std::get<w::MinimalBitsetType>(w::MinimalXcdr2::decode_object(bitset_id,
        wire("26000000f15300001e000000000000000000000012000000010000000a00000002000000020daabbccdd")));
    check(decoded_bitset.fields.size()==1 && decoded_bitset.fields.front().bitcount==2 &&
        decoded_bitset.fields.front().holder_type==Kind::UInt8);
    auto invalid_bit_bound=bitmask_wire;
    invalid_bit_bound[20]=0;
    const w::MinimalHash invalid_bound_id{w::equivalence_hash_bytes(invalid_bit_bound)};
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(invalid_bound_id,invalid_bit_bound);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::decode_object(alias_id,alias_wire,{},18);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::decode_object(alias_id,alias_wire,{},19,0);});

    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::verify_object_bytes(sequence_id,alias,alias_wire);});
    std::string wrong_wire(alias_wire);
    wrong_wire.back()=static_cast<char>(Kind::Boolean);
    const w::MinimalHash wrong_wire_id{w::equivalence_hash_bytes(wrong_wire)};
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::verify_object_bytes(wrong_wire_id,alias,wrong_wire);});
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::verify_object_bytes(alias_id,alias,alias_wire.substr(0,18));});
    const std::string trailing=std::string(alias_wire)+std::string(1,'\0');
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::verify_object_bytes(alias_id,alias,trailing);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::verify_object_bytes(alias_id,alias,alias_wire,{},18);});

    const w::TypeIdentifier indirect{w::TypeIdentifier::PlainCollection{0x80,0xf1,1,0,{5},{{alias_id}}}};
    const w::TypeIdentifier shorter{w::TypeIdentifier::PlainCollection{0x80,0xf1,1,0,{4},{{alias_id}}}};
    check(check_id(indirect,aliases,indirect,aliases,{},{},100,19)==Result::Equivalent);
    check(check_id(indirect,aliases,shorter,aliases,{},{},100,19)==Result::NotEquivalent);
    const w::MinimalAliasType transitive{0,0,{alias_id}};
    const auto parent_bytes=w::MinimalXcdr2::encode_object(transitive,aliases);
    const std::string_view parent_range(reinterpret_cast<const char*>(parent_bytes.data()),parent_bytes.size());
    const w::MinimalHash parent{w::equivalence_hash_bytes(parent_range)};
    auto closure=aliases;
    closure.emplace(parent.bytes,transitive);
    const auto bytes_total=parent_bytes.size()+19;
    check(check_id({parent},closure,{parent},closure,{},{},100,bytes_total)==Result::Equivalent);
    rejects<std::length_error>([&] {check_id({parent},closure,{parent},closure,{},{},100,bytes_total-1);});

    auto tampered=closure;
    tampered.at(alias_id.bytes)=w::MinimalAliasType{0,0,boolean};
    w::MinimalXcdr2::verify_object_bytes(parent,transitive,parent_range,aliases,bytes_total);
    // Root 단독 예산의 반복 재사용을 금지한다. 실제 closure 쓰기/비교/hash가 모두 차감된다.
    rejects<std::length_error>([&] {
        (void)w::MinimalXcdr2Wire::decode_ordinary_evidence(parent,parent_range,aliases,bytes_total,bytes_total);
    });
    auto evidence=w::MinimalXcdr2Wire::decode_ordinary_evidence(parent,parent_range,aliases,bytes_total,1024);
    check(evidence.root_id().bytes==parent.bytes && !evidence.dependencies().empty());
    const auto decoded_parent=std::get<w::MinimalAliasType>(
        w::MinimalXcdr2::decode_object(parent,parent_range,aliases,bytes_total));
    check(std::get<w::MinimalHash>(decoded_parent.related_type.value).bytes==alias_id.bytes);
    rejects<std::invalid_argument>([&] {
        w::MinimalXcdr2::decode_object(parent,parent_range,tampered,bytes_total);
    });

    rejects<std::invalid_argument>([&] {
        w::MinimalXcdr2::verify_object_bytes(parent,transitive,parent_range,tampered,bytes_total);
    });
    rejects<std::invalid_argument>([&] {check_id({parent},closure,{parent},tampered,{},{},100,bytes_total);});
    tampered.erase(alias_id.bytes);
    rejects<std::invalid_argument>([&] {check_id({parent},closure,{parent},tampered,{},{},100,bytes_total);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::encode_object(alias,{},18);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::encode_object(alias,{},19,1);});
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::encode_object(w::MinimalAliasType{0,1,integer});});
    check(w::MinimalXcdr2::encode_object(alias).size()==19);

    // 서로 다른 outer 식별자의 비교가 non-delimited FINAL 원소의 strong 검사로 들어간다.
    const w::MinimalDependencies leaves{{final_leaf_id.bytes,final_leaf}};
    const w::TypeIdentifier left_sequence{
        w::TypeIdentifier::PlainCollection{0x80,0xf1,1,0,{8},{{final_leaf_id}}}};
    const w::TypeIdentifier right_sequence{
        w::TypeIdentifier::PlainCollection{0x80,0xf1,1,0,{9},{{final_leaf_id}}}};
    const auto encoding=w::MinimalEncodingVersion::Xcdr2;
    check(check_id(left_sequence,leaves,right_sequence,leaves,{},{},100,64)==Result::NotEquivalent);
    check(w::MinimalAssignability::check_nested(left_sequence,leaves,right_sequence,leaves,encoding)
        ==w::MinimalCompatibility::Indeterminate);
    check(w::MinimalXcdr2::check_nested_assignability(left_sequence,leaves,right_sequence,leaves,encoding)
        ==w::MinimalCompatibility::Assignable);
    check(w::MinimalXcdr2::check_nested_assignability(left_sequence,leaves,right_sequence,leaves,
        w::MinimalEncodingVersion::Xcdr1)==w::MinimalCompatibility::Assignable);
    auto wrong_leaves=leaves;
    std::get<w::MinimalStructType>(wrong_leaves.at(final_leaf_id.bytes)).members[0].type=boolean;
    rejects<std::invalid_argument>([&] {
        w::MinimalXcdr2::check_nested_assignability(left_sequence,leaves,right_sequence,wrong_leaves,encoding);
    });

    const auto annotation=[&](w::TypeIdentifier type,Kind kind,const dds::xtypes::detail::AnnotationValue& value) {
        return w::MinimalAnnotationType{0,{{0,std::move(type),member_name,kind,
            dds::xtypes::detail::clone_annotation_value(value)}}};
    };
    const auto scalar_annotation=[&](Kind kind,const dds::xtypes::detail::AnnotationValue& value,
            std::string_view bytes,std::string_view hash) {
        const auto id=check_vector(annotation({kind},kind,value),bytes,hash);
        const auto decoded=std::get<w::MinimalAnnotationType>(w::MinimalXcdr2::decode_object(id,wire(bytes)));
        check(decoded.parameters.size()==1 && decoded.parameters.front().value_kind==kind &&
            decoded.parameters.front().default_value==value);
    };
    scalar_annotation(Kind::Boolean,true,
        "1d000000f150000000000000110000000100000009000000000001aabbccdd0101","5f0b4ca44a2e0c726f1a034d0003");
    scalar_annotation(Kind::Byte,std::uint64_t{0x81},
        "1d000000f150000000000000110000000100000009000000000002aabbccdd0281","46a8bc5b11fa8cb83b6c48204c9b");
    scalar_annotation(Kind::Int16,std::int64_t{-129},
        "1e000000f15000000000000012000000010000000a000000000003aabbccdd037fff","00b0e444d30720f693f028295242");
    scalar_annotation(Kind::Int32,std::int64_t{-65537},
        "20000000f15000000000000014000000010000000c000000000004aabbccdd04fffffeff","6e431f9384f7410aa73dbe41e66e");
    scalar_annotation(Kind::Int64,std::int64_t{-4294967297},
        "24000000f150000000000000180000000100000010000000000005aabbccdd05fffffffffeffffff","02fbac9621594098516f8c2ca36a");
    scalar_annotation(Kind::UInt16,std::uint64_t{0xfedc},
        "1e000000f15000000000000012000000010000000a000000000006aabbccdd06dcfe","02924bd18fee1f9601fb2e6cb222");
    scalar_annotation(Kind::UInt32,std::uint64_t{0xfedcba98},
        "20000000f15000000000000014000000010000000c000000000007aabbccdd0798badcfe","615383af08dd5bfc2c26f4ecafff");
    scalar_annotation(Kind::UInt64,std::uint64_t{0xfedcba9876543210},
        "24000000f150000000000000180000000100000010000000000008aabbccdd081032547698badcfe","acdfa6bd7d2ea9138f16289eff9c");
    scalar_annotation(Kind::Float32,1.25f,
        "20000000f15000000000000014000000010000000c000000000009aabbccdd090000a03f","c622bb38861eb15325b003fc82b2");
    scalar_annotation(Kind::Float64,-1.25,
        "24000000f15000000000000018000000010000001000000000000aaabbccdd0a000000000000f4bf","11aba954735d763d7c70f0735374");
    scalar_annotation(Kind::Float128,std::array<std::uint8_t,16>{0x3f,0xff},
        "2c000000f15000000000000020000000010000001800000000000baabbccdd0b0000000000000000000000000000ff3f",
        "0e1a6f1a108c22fa657f135b2af2");
    scalar_annotation(Kind::Int8,std::int64_t{-2},
        "1d000000f15000000000000011000000010000000900000000000caabbccdd0cfe","cf1c166cba81f88591f23fc5e0aa");
    scalar_annotation(Kind::UInt8,std::uint64_t{0xf9},
        "1d000000f15000000000000011000000010000000900000000000daabbccdd0df9","4fef20cb80275d9c532ee2e3aa6b");
    scalar_annotation(Kind::Char8,std::uint64_t{65},
        "1d000000f150000000000000110000000100000009000000000010aabbccdd1041","509bd957eb71aab20e650fa90c04");
    scalar_annotation(Kind::Char16,std::uint64_t{0x03a9},
        "1e000000f15000000000000012000000010000000a000000000011aabbccdd11a903","de70502b9d1a02174aa8d1ae16db");
    const auto string_wire=wire("28000000f1500000000000001c000000010000001400000000007000aabbccdd200000000400000061626300");
    const auto wide_wire=wire("28000000f1500000000000001c000000010000001400000000007200aabbccdd21000000040000004100a903");
    const w::MinimalHash string_hash{w::equivalence_hash_bytes(string_wire)},wide_hash{w::equivalence_hash_bytes(wide_wire)};
    check(hex(string_hash.bytes)=="df1f988a71b61a0c881c86b198e8" && hex(wide_hash.bytes)=="89530409e2f44820df8c061c5830");
    const auto decoded_string=std::get<w::MinimalAnnotationType>(w::MinimalXcdr2::decode_object(string_hash,string_wire));
    const auto decoded_wide=std::get<w::MinimalAnnotationType>(w::MinimalXcdr2::decode_object(wide_hash,wide_wire));
    check(std::get<std::string>(decoded_string.parameters.at(0).default_value)=="abc" &&
        std::get<std::u16string>(decoded_wide.parameters.at(0).default_value)==u"A\u03a9");
    auto bad_utf8=string_wire;
    bad_utf8[40]=static_cast<char>(0xff);
    const w::MinimalHash invalid_utf8_id{w::equivalence_hash_bytes(bad_utf8)};
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(invalid_utf8_id,bad_utf8);});
    const auto bad_bool=wire("1d000000f150000000000000110000000100000009000000000001aabbccdd0102");
    const w::MinimalHash invalid_bool_id{w::equivalence_hash_bytes(bad_bool)};
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::decode_object(invalid_bool_id,bad_bool);});
    const auto annotated_enum=annotation({enum_id},Kind::Enum,std::int64_t{-1});
    const w::MinimalDependencies enums{{enum_id.bytes,enumeration}};
    const auto ann_id=check_vector(annotated_enum,
        "30000000f15000000000000024000000010000001c0000000000f1c16d4a2c5f2318b91bd72266a70faabbccdd400000ffffffff",
        "e54ac0c65048abd1a927ec49d8b3",enums);
    const auto decoded_enum_annotation=std::get<w::MinimalAnnotationType>(w::MinimalXcdr2::decode_object(ann_id,
        wire("30000000f15000000000000024000000010000001c0000000000f1c16d4a2c5f2318b91bd72266a70faabbccdd400000ffffffff"),enums));
    check(std::get<std::int64_t>(decoded_enum_annotation.parameters.at(0).default_value)==-1);
    auto annotation_closure=enums;
    annotation_closure.emplace(ann_id.bytes,annotated_enum);
    check(check_id({ann_id},annotation_closure,{ann_id},annotation_closure,{},{},100,128)==Result::Equivalent);
    check(w::MinimalXcdr2::check_nested_assignability({ann_id},annotation_closure,{ann_id},annotation_closure,encoding)
        ==w::MinimalCompatibility::Indeterminate);
    rejects<std::invalid_argument>([&] {
        w::MinimalXcdr2::encode_object(annotation({w::StringIdentifier{0x72,0}},Kind::String16,std::u16string(u"\ufeffA")));
    });
    rejects<std::invalid_argument>([&] {
        w::MinimalXcdr2::encode_object(annotation({w::StringIdentifier{0x70,0}},Kind::String8,std::string(129,'a')));
    });
    // canonical writer의 strict UTF-16이 올바른 supplementary scalar를 보존한다.
    const auto wide_object=annotation({w::StringIdentifier{0x72,4}},Kind::String16,std::u16string(u"\U0001f642"));
    const auto wide_bytes=w::MinimalXcdr2Wire::encode_object(wide_object);
    const std::string_view supplementaryWire(reinterpret_cast<const char*>(wide_bytes.data()),wide_bytes.size());
    const w::MinimalHash wide_id{w::equivalence_hash_bytes(supplementaryWire)};
    const auto supplementaryDecoded=w::MinimalXcdr2Wire::decode_object(wide_id,supplementaryWire);
    check(w::MinimalXcdr2Wire::encode_object(supplementaryDecoded)==wide_bytes);
    rejects<std::invalid_argument>([&] {
        (void)w::MinimalXcdr2Wire::encode_object(annotation({w::StringIdentifier{0x72,4}},
            Kind::String16,std::u16string(1,static_cast<char16_t>(0xd800u))));
    });
    const w::TypeIdentifier large_small{w::StringIdentifier{0x71,255}};
    rejects<std::invalid_argument>([&] {check_id(large_small,{},large_small,{},{},{},100,128);});

    using Collection=w::TypeIdentifier::PlainCollection;
    const auto decode=[](std::string_view digits) {return w::MinimalXcdr2::decode_identifier(wire(digits));};
    check(std::get<Kind>(decode("04").value)==Kind::Int32);
    const auto large_wide=std::get<w::StringIdentifier>(decode("7300000000010000").value);
    check(large_wide.discriminator==0x73 && large_wide.bound==256);
    const auto sequence_identifier=std::get<Collection>(decode("80f301000804").value);
    check(sequence_identifier.bounds==std::vector<std::uint32_t>{8} &&
        std::get<Kind>(sequence_identifier.children.at(0).value)==Kind::Int32);
    const auto hashed_array=std::get<Collection>(
        decode("91f10100020000000100000000010000f18ea97f4529a6c07cb8096e567bd3").value);
    check(hashed_array.bounds==std::vector<std::uint32_t>({1,256}) &&
        std::get<w::MinimalHash>(hashed_array.children.at(0).value).bytes==alias_id.bytes);
    const auto map_identifier=std::get<Collection>(decode("a0f3010002700800010004").value);
    check(std::get<w::StringIdentifier>(map_identifier.children.at(0).value).bound==8 &&
        map_identifier.key_flags==1 && std::get<Kind>(map_identifier.children.at(1).value)==Kind::Int32);
    const auto member_identifier=std::get<w::MinimalComponentMemberId>(
        decode("b000000018000000f18ea97f4529a6c07cb8096e567bd3000200000001000000").value);
    check(member_identifier.component.bytes==alias_id.bytes && member_identifier.length==2 && member_identifier.index==1);
    rejects<std::invalid_argument>([&] {decode("0400");}); // trailing octet
    rejects<std::invalid_argument>([&] {decode("73000000ff000000");}); // wrong width
    rejects<std::invalid_argument>([&] {decode("a0f3010002700801010004");}); // noncanonical padding
    rejects<std::invalid_argument>([&] {decode("90f3010021000000");}); // too many dimensions
    rejects<std::invalid_argument>([&] {decode("80f101000804");}); // wrong equivalence domain
    rejects<std::invalid_argument>([&] {decode("b000000018000000f18ea97f4529a6c07cb8096e567bd3000200000003000000");});
    rejects<std::invalid_argument>([&] {decode("b000000018000000f10000000000000000000000000000000200000001000000");});
    rejects<std::invalid_argument>([&] {decode("b000000018000000f18ea97f4529a6c07cb8096e567bd30002000000");});
    rejects<std::length_error>([&] {w::MinimalXcdr2::decode_identifier(wire("a0f3010002700800010004"),64,1);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::decode_identifier(wire("a0f3010002700800010004"),6);});

    const auto component=[](w::MinimalHash id) {
        const w::TypeIdentifier first{w::MinimalComponentMemberId{id,2,1}};
        const w::TypeIdentifier second{w::MinimalComponentMemberId{id,2,2}};
        return w::MinimalComponents{{id.bytes,{w::MinimalSequenceType{0,8,1,second},
            w::MinimalSequenceType{0,9,1,first}}}};
    };
    const auto component_bytes=w::MinimalXcdr2::encode_ordered_component_for_hash(
        {alias_id,2,1},{},component(alias_id),112);
    check(hex(component_bytes)==
        "6c0000000200000030000000f16000000400000008000000200000000100b00018000000f10000000000000000000000000000000200000002000000"
        "30000000f16000000400000009000000200000000100b00018000000f10000000000000000000000000000000200000001000000");
    const std::string_view component_range(reinterpret_cast<const char*>(component_bytes.data()),component_bytes.size());
    const w::MinimalHash group_id{w::equivalence_hash_bytes(component_range)};
    check(hex(group_id.bytes)=="27389d781f71b4a7d3c88bacf0e2");
    const w::MinimalComponentMemberId first{group_id,2,1};
    auto recursive=component(group_id);
    check(w::MinimalXcdr2::encode_ordered_component_for_hash(first,{},recursive,112)==component_bytes);
    w::MinimalXcdr2::verify_ordered_component(first,{},recursive,100,112);
    check(check_id({first},{},{first},{},recursive,recursive,100,112)==Result::Indeterminate);
    rejects<std::length_error>([&] {w::MinimalXcdr2::verify_ordered_component(first,{},recursive,100,111);});
    // The old two-sequence fixture is an encoding/hash graph, not a legal
    // recursive type: no aggregate vertex. Strict receive must reject it.
    const auto sequence_cycle=wire(
        "6c0000000200000030000000f16000000400000008000000200000000100b00018000000f127389d781f71b4a7d3c88bacf0e2000200000002000000"
        "30000000f16000000400000009000000200000000100b00018000000f127389d781f71b4a7d3c88bacf0e2000200000001000000");
    w::MinimalComponents received_components;
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::receive_ordered_component(first,sequence_cycle,{},received_components,112,200);});
    check(received_components.empty());
    // Independent fixture: one struct and one sequence, in resolved form.
    const auto zero=wire("7c0000000200000040000000f15101000100000000000000300000000100000028000000010000000100b00018000000f10000000000000000000000000000000200000002000000aabbccdd30000000f16000000400000008000000200000000100b00018000000f10000000000000000000000000000000200000001000000");
    const auto resolved=wire("7c0000000200000040000000f15101000100000000000000300000000100000028000000010000000100b00018000000f18d009b29a698a411b3656bad4429000200000002000000aabbccdd30000000f16000000400000008000000200000000100b00018000000f18d009b29a698a411b3656bad4429000200000001000000");
    check(resolved.size()==128);
    const w::MinimalHash legal_group{w::equivalence_hash_bytes(zero)};
    check(hex(legal_group.bytes)=="8d009b29a698a411b3656bad4429");
    const w::MinimalComponentMemberId legal_first{legal_group,2,1};
    const auto receive=[&](std::string_view bytes,std::size_t budget=128,std::size_t work=200) {
        w::MinimalXcdr2::receive_ordered_component(legal_first,bytes,{},received_components,budget,work);
    };
    rejects<std::invalid_argument>([&] {receive(zero);});
    check(received_components.empty());
    for (std::size_t n=0;n<resolved.size();++n) {
        rejects<std::invalid_argument>([&] {receive(std::string_view(resolved).substr(0,n));});
        check(received_components.empty());
    }
    rejects<std::length_error>([&] {receive(resolved,127);});
    rejects<std::length_error>([&] {receive(resolved,128,1);});
    rejects<std::invalid_argument>([&] {receive(resolved+std::string(1,'\0'),129);});
    auto mutated=resolved;
    mutated[4]=3;
    rejects<std::invalid_argument>([&] {receive(mutated);});
    mutated=resolved;
    mutated[88]=10; // sequence bound: valid object, wrong group hash
    rejects<std::invalid_argument>([&] {receive(mutated);});
    mutated=resolved;
    mutated[21]=1; // padding after base kind
    rejects<std::invalid_argument>([&] {receive(mutated);});
    mutated=resolved;
    mutated[68]=1; // first component points to itself
    mutated[124]=2; // second component points to itself
    rejects<std::invalid_argument>([&] {receive(mutated);});
    check(received_components.empty());
    auto existing_id=group_id.bytes;
    received_components.emplace(existing_id,std::vector<w::MinimalTypeObject>{alias});
    mutated=resolved;
    mutated[88]=10;
    rejects<std::invalid_argument>([&] {receive(mutated);});
    check(received_components.size()==1 && received_components.count(existing_id)==1);
    check(std::holds_alternative<w::MinimalAliasType>(received_components.at(existing_id).front()));
    received_components.erase(existing_id);
    // 미리 확인한 같은 wire/목록에서도 수신 작업량이 부족하면 group을 올리지 않는다.
    rejects<std::length_error>([&]{receive(resolved,128,4);});
    check(received_components.empty());
    receive(resolved);
    check(received_components.size()==1 && received_components.at(legal_group.bytes).size()==2);
    // 1.3 TypeInformation은 개별 member가 아니라 index 0 SCC group을 광고한다.
    const auto advertised=wire(
        "68000000011000503400000024000000b000000018000000f18d009b29a698a411b3656bad4429000200000000000000"
        "80000000000000000400000000000000021000502400000014000000f2da50296609906a172b59297a27bf00"
        "22000000000000000400000000000000");
    const auto advertisement=w::TypeInformationWire::decode(advertised);
    const auto group=std::get<w::MinimalComponentMemberId>(advertisement.minimal.root.id.value);
    check(group.index==0 && group.length==2 && group.component.bytes==legal_group.bytes);
    const auto identity=w::MinimalSccIdentityEvidence::verify(advertisement.minimal.root,{},received_components,128,10000);
    check(identity && identity->group_id().index==0 && identity->advertised_size()==128);
    auto individual=advertised;individual[44]=1;
    rejects<std::invalid_argument>([&]{(void)w::TypeInformationWire::decode(individual);});
    auto bad_advertisement=advertisement.minimal.root;
    bad_advertisement.id={w::MinimalComponentMemberId{legal_group,3,0}};
    check(!w::MinimalSccIdentityEvidence::verify(bad_advertisement,{},received_components,128,10000));
    check(hex(w::MinimalXcdr2::encode_ordered_component_for_hash(legal_first,{},received_components,128))=="7c0000000200000040000000f15101000100000000000000300000000100000028000000010000000100b00018000000f10000000000000000000000000000000200000002000000aabbccdd30000000f16000000400000008000000200000000100b00018000000f10000000000000000000000000000000200000001000000");
    rejects<std::invalid_argument>([&] {receive(resolved);});
    check(hex(w::MinimalXcdr2::encode_ordered_component_for_hash(legal_first,{},received_components,128))=="7c0000000200000040000000f15101000100000000000000300000000100000028000000010000000100b00018000000f10000000000000000000000000000000200000002000000aabbccdd30000000f16000000400000008000000200000000100b00018000000f10000000000000000000000000000000200000001000000");
    // Independent MD5(items)[:4] and zero-hash SCC digest. Complete
    // hash is a placeholder under the decoded-only witness contract.
    const auto witness_zero=wire("7c0000000200000040000000f15101000100000000000000300000000100000028000000010000000100b00018000000f10000000000000000000000000000000200000002000000691d502c30000000f16000000400000008000000200000000100b00018000000f10000000000000000000000000000000200000001000000");
    const auto witness_resolved=wire("7c0000000200000040000000f15101000100000000000000300000000100000028000000010000000100b00018000000f16abbe34341f8a7ab2ce9244be50e000200000002000000691d502c30000000f16000000400000008000000200000000100b00018000000f16abbe34341f8a7ab2ce9244be50e000200000001000000");
    const w::MinimalHash witness_hash{w::equivalence_hash_bytes(witness_zero)};
    check(hex(witness_hash.bytes)=="6abbe34341f8a7ab2ce9244be50e");
    const w::MinimalComponentMemberId witness_member{witness_hash,2,1};
    w::MinimalComponents witness_minimal;
    w::MinimalXcdr2::receive_ordered_component(witness_member,witness_resolved,{},witness_minimal);
    w::CompleteHash complete_hash{};complete_hash.bytes[0]=0xaa;
    const w::CompleteComponentMemberId owner_id{complete_hash,2,1},complete_sequence_id{complete_hash,2,2};
    const w::CompleteStructType owner{1,{"M::Owner"},{},{{1,1,{complete_sequence_id},"items"}}};
    const w::CompleteSequenceType complete_sequence{0,8,{},1,{owner_id}};
    const w::CompleteComponents witness_complete{{complete_hash.bytes,{owner,complete_sequence}}};
    const dds::xtypes::detail::ArenaLimits witness_limits{{128,512},10000};
    const auto verify_witness=[&](const w::CompleteComponents& c,const w::MinimalComponents& m,
            w::CompleteComponentMemberId ci,w::MinimalComponentMemberId mi,
            std::size_t budget=128,std::size_t work=10000) {
        w::MinimalXcdr2::verify_closed_component_projection(ci,c,mi,m,witness_limits,budget,work);
    };
    verify_witness(witness_complete,witness_minimal,owner_id,witness_member);
    verify_witness(witness_complete,witness_minimal,complete_sequence_id,{witness_hash,2,2});
    {
        using namespace dds::xtypes::detail;
        const w::CompleteComponentMemberId provisional{complete_hash,2,0};
        const auto zero_bytes=w::CompleteXcdr2Wire::encode_closed_component_for_hash(
            provisional,witness_complete.at(complete_hash.bytes));
        const auto as_range=[](const auto& v){return std::string_view(reinterpret_cast<const char*>(v.data()),v.size());};
        const w::CompleteHash digest{w::equivalence_hash_bytes(as_range(zero_bytes))};
        const w::CompleteComponentMemberId actual{digest,2,0};
        auto actual_owner=owner;actual_owner.members[0].type={w::CompleteComponentMemberId{digest,2,2}};
        auto actual_sequence=complete_sequence;actual_sequence.element={w::CompleteComponentMemberId{digest,2,1}};
        const std::vector<w::CompleteTypeObject> objects{actual_owner,actual_sequence};
        check(w::CompleteXcdr2Wire::encode_closed_component_for_hash(actual,objects)==zero_bytes);
        const auto received=w::CompleteXcdr2Wire::encode_closed_component(actual,objects);
        check(w::CompleteXcdr2Wire::decode_closed_component(actual,as_range(received)).size()==2);
        const TypeIdentifierWithSize ca{{actual},777},ma{{w::MinimalComponentMemberId{witness_hash,2,0}},888};
        std::optional<w::ClosedSccPairEvidence> proof;
        OperationBudget budget({100000,1000,64,1000000});
        check(w::ClosedSccPairEvidence::verify(ca,as_range(received),ma,witness_minimal,
            witness_limits,4096,4096,budget,proof)==Status::Ok);
        check(proof && proof->complete_group().component.bytes==digest.bytes &&
            proof->minimal_group().component.bytes==witness_hash.bytes &&
            proof->complete_advertised_size()==777 && proof->minimal_advertised_size()==888);
        TypeConsistencyPolicy strict;strict.kind=TypeConsistencyKind::DisallowCoercion;
        TypeConsistencyVerdict consistency=TypeConsistencyVerdict::Indeterminate;
        const w::CompleteComponentMemberId owner_member{digest,2,1};
        check(w::assess_verified_scc_members(*proof,owner_member,*proof,owner_member,strict,budget,consistency)==Status::Ok &&
            consistency==TypeConsistencyVerdict::MissingEvidence);
        // 실제 양쪽 group body를 검증하고 index 0 단위로 내부 조회한다.
        OperationBudget lookup_budget({1000000,10000,64,10000000});
        std::optional<w::ClosedSccPairEvidence::LookupPair> lookup;
        check(w::ClosedSccPairEvidence::verify_lookup_objects(ca,as_range(received),ma,witness_resolved,
            witness_limits,4096,4096,lookup_budget,lookup)==Status::Ok && lookup);
        WireSchema recursive_schema;
        check(w::OrdinaryRemoteSchema::project_closed_component(ca,as_range(received),ma,witness_resolved,1,
            witness_limits,4096,4096,lookup_budget,recursive_schema)==Status::Ok);
        check(recursive_schema.has_verified_component_evidence() && !recursive_schema.has_native_graph_evidence());
        const auto& projected_nodes=*recursive_schema.nodes();
        const auto& projected_root=projected_nodes[recursive_schema.root()];
        check(projected_root.kind==Kind::Structure && projected_root.members.size()==1);
        const auto& projected_sequence=projected_nodes[projected_root.members.front().child];
        check(projected_sequence.kind==Kind::Sequence && projected_sequence.element==recursive_schema.root());
        const auto keep_schema=recursive_schema;
        check(w::OrdinaryRemoteSchema::project_closed_component(ca,as_range(received),ma,witness_resolved,0,
            witness_limits,4096,4096,lookup_budget,recursive_schema)==Status::InvalidArgument &&
            recursive_schema.same_snapshot(keep_schema));
        auto damaged=received;damaged.back()^=1;
        check(w::ClosedSccPairEvidence::verify_lookup_objects(ca,as_range(damaged),ma,witness_resolved,
            witness_limits,4096,4096,lookup_budget,lookup)==Status::Malformed && lookup);
        check(w::ClosedSccPairEvidence::verify_lookup_objects(ca,as_range(received),ma,witness_resolved,
            witness_limits,1,4096,lookup_budget,lookup)==Status::LimitExceeded && lookup);
        TypeLookupStore store(2,received.size()+witness_resolved.size(),2,1,
            {{},[](const void*) noexcept -> std::uint64_t{return 1;}});
        LookupDeadline deadline;check(store.deadline_after(10,deadline)==Status::Ok);
        check(store.insert(lookup->first,lookup_budget)==Status::InvalidArgument);
        check(store.insert_component(lookup->first,lookup_budget)==Status::Ok);
        w::TypeInformationAdvertisement pairAdvertisement;
        pairAdvertisement.complete.root=ca;pairAdvertisement.minimal.root=ma;
        std::optional<w::ClosedSccPairEvidence> pairEvidence;
        check(w::resolve_closed_scc_pair(store,deadline,pairAdvertisement,witness_limits,4096,4096,
            lookup_budget,pairEvidence)==Status::NotFound && !pairEvidence);
        // 용량 실패 시 첫 group도 남지 않는다. 기존 single insert와 혼용 가능.
        TypeLookupStore tiny(1,received.size()+witness_resolved.size(),2,2,
            {{},[](const void*) noexcept -> std::uint64_t{return 1;}});
        LookupDeadline tiny_deadline;check(tiny.deadline_after(10,tiny_deadline)==Status::Ok);
        check(tiny.insert_component_pair(lookup->first,lookup->second,lookup_budget)==Status::LimitExceeded);
        SccGroupReply untouched;
        check(tiny.get_components_before({{ca.id}},tiny_deadline,lookup_budget,untouched)==Status::NotFound);
        check(store.insert_component_pair(lookup->second,lookup->first,lookup_budget)==Status::InvalidArgument);
        check(store.insert_component_pair(lookup->first,lookup->second,lookup_budget)==Status::Ok);
        check(store.insert_component_pair(lookup->first,lookup->second,lookup_budget)==Status::Ok);
        check(w::resolve_closed_scc_pair(store,deadline,pairAdvertisement,witness_limits,4096,4096,
            lookup_budget,pairEvidence)==Status::Ok && pairEvidence && pairEvidence->all_received() &&
            pairEvidence->minimal_group().component.bytes==witness_hash.bytes);
        {
            OperationBudget work({1000000,10000,64,10000000});
            VerifiedTypeEvidence paired;
            check(pairEvidence->closed_identity(1,4096,4096,work,paired)==Status::Ok);
            check(paired.scope().selection==EquivalenceSelection::Both && paired.graph()->records.size()==4);
            SccExtentEvidence extent;
            check(paired.scc_extents(ca.id,work,extent)==Status::Ok &&
                  extent.resolved_members.size()==2 && extent.resolved_sequence_size==received.size());
            check(paired.scc_extents(ma.id,work,extent)==Status::Ok &&
                  extent.resolved_sequence_size==witness_resolved.size());
            ParsedTypeObjectSet grouped{*paired.graph(),{{0,2},{1,3}},{}};
            IdentityPolicy profile;profile.profile.idl_edition=TypeObjectIdlEdition::PdfAnnexB13;
            check(verify_closure(grouped,profile,witness_limits,4096,4096,work,paired)==Status::Ok);
            const auto* prior=paired.graph();
            // Two slots for the pair vectors, two canonical bodies and one decode.
            // Reject before Minimal parsing even when its bytes are malformed.
            {
                auto damaged_pair=grouped;
                damaged_pair.graph.records[1].canonical.resize(1);
                OperationBudget single_decode({1000000,5,64,10000000});
                check(verify_closure(damaged_pair,profile,witness_limits,4096,4096,single_decode,paired)
                      ==Status::BudgetExceeded && paired.graph()==prior);
            }
            grouped.graph.records[1].canonical.back()^=1;
            check(verify_closure(grouped,profile,witness_limits,4096,4096,work,paired)==Status::Malformed &&
                  paired.graph()==prior);
            check(pairEvidence->closed_identity(0,4096,4096,work,paired)==Status::InvalidArgument && paired.graph()==prior);
        }
        WireSchema from_lookup;
        const w::CompleteComponentMemberId selected{digest,2,2};
        check(w::OrdinaryRemoteSchema::resolve_closed_component(store,deadline,pairAdvertisement,selected,
            witness_limits,4096,4096,lookup_budget,from_lookup)==Status::Ok);
        check(from_lookup.nodes()->at(from_lookup.root()).kind==Kind::Sequence);
        const auto before_lookup_failure=from_lookup;
        check(w::OrdinaryRemoteSchema::resolve_closed_component(store,tiny_deadline,pairAdvertisement,selected,
            witness_limits,4096,4096,lookup_budget,from_lookup)==Status::Precondition &&
            from_lookup.same_snapshot(before_lookup_failure));
        TypeLookupStore mixed_store(3,received.size()+witness_resolved.size()+alias_wire.size(),3,3,
            {{},[](const void*) noexcept -> std::uint64_t{return 1;}});
        LookupDeadline mixed_deadline;check(mixed_store.deadline_after(10,mixed_deadline)==Status::Ok);
        check(mixed_store.insert_component_pair(lookup->first,lookup->second,lookup_budget)==Status::Ok);
        MixedLookupReply mixed_reply;
        check(mixed_store.get_mixed_before({{ca.id,{alias_id},ma.id}},mixed_deadline,lookup_budget,mixed_reply)
            ==Status::NotFound && mixed_reply.records.empty());
        check(mixed_store.insert(w::MinimalXcdr2Wire::decode_ordinary_evidence(alias_id,alias_wire)
            .take_lookup_object(),lookup_budget)==Status::Ok);
        check(mixed_store.get_mixed_before({{ca.id,{alias_id},ma.id}},mixed_deadline,lookup_budget,mixed_reply)
            ==Status::Ok && mixed_reply.records.size()==3);
        check(std::holds_alternative<w::MinimalHash>(mixed_reply.records[1].id.value));
        w::CompleteToMinimalIds looked_up_ids;
        looked_up_ids.components.emplace(digest.bytes,witness_hash);
        check(w::resolve_mixed_scc_pair(mixed_store,mixed_deadline,{{ca.id,ma.id}},ca,ma,looked_up_ids,
            witness_limits,4096,4096,lookup_budget,pairEvidence)==Status::Ok && pairEvidence->all_received());
        check(w::resolve_mixed_scc_pair(mixed_store,mixed_deadline,{{ca.id,ma.id,{sequence_id}}},ca,ma,looked_up_ids,
            witness_limits,4096,4096,lookup_budget,pairEvidence)==Status::NotFound && pairEvidence->all_received());
        check(w::resolve_mixed_scc_pair(mixed_store,deadline,{{ca.id,ma.id}},ca,ma,looked_up_ids,
            witness_limits,4096,4096,lookup_budget,pairEvidence)==Status::Precondition && pairEvidence->all_received());
        check(mixed_store.get_mixed_before({{ca.id,{sequence_id}}},mixed_deadline,lookup_budget,mixed_reply)
            ==Status::NotFound && mixed_reply.records.size()==3);
        SccGroupReply groups;
        check(store.get_components_before({{ca.id,ma.id}},deadline,lookup_budget,groups)==Status::Ok && groups.groups.size()==2);
        check(store.get_components_before({{{w::CompleteComponentMemberId{digest,2,1}}}},deadline,lookup_budget,groups)
            ==Status::Unsupported && groups.groups.size()==2);
        check(store.get_components_before({{{w::CompleteComponentMemberId{digest,3,0}}}},deadline,lookup_budget,groups)
            ==Status::NotFound && groups.groups.size()==2);
        pairAdvertisement.complete.dependent_typeid_count=-1;
        check(w::resolve_closed_scc_pair(store,deadline,pairAdvertisement,witness_limits,4096,4096,
            lookup_budget,pairEvidence)==Status::InsufficientInformation && pairEvidence);
        auto changed=received;changed.back()^=1;
        check(w::ClosedSccPairEvidence::verify(ca,as_range(changed),ma,witness_minimal,
            witness_limits,4096,4096,budget,proof)==Status::Malformed);
        check(proof && proof->complete_group().component.bytes==digest.bytes);
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_closed_component(actual,as_range(zero_bytes));});
        // 다른 SCC를 참조하는 Complete group의 hash/DAG/정확한 카탈로그 검증.
        // 하위 group은 기존 닫힌 SCC fixture의 실제 digest를 재사용한다.
        const w::CompleteComponents external_groups{{digest.bytes,objects}};
        auto parent_owner=owner;
        parent_owner.detail.type_name="M::Parent";
        parent_owner.members.push_back({2,1,{w::CompleteComponentMemberId{digest,2,1}},"child"});
        // 같은 외부 group의 다른 member 참조도 같은 extent를 공유한다.
        parent_owner.members.push_back({3,1,{w::CompleteComponentMemberId{digest,2,2}},"child_items"});
        const std::vector<w::CompleteTypeObject> parent_provisional{parent_owner,complete_sequence};
        const auto parent_zero=w::CompleteXcdr2Wire::encode_component_with_components(
            provisional,parent_provisional,external_groups,true);
        const w::CompleteHash parent_hash{w::equivalence_hash_bytes(as_range(parent_zero))};
        const w::CompleteComponentMemberId parent_group{parent_hash,2,0};
        parent_owner.members[0].type={w::CompleteComponentMemberId{parent_hash,2,2}};
        auto parent_sequence=complete_sequence;
        parent_sequence.element={w::CompleteComponentMemberId{parent_hash,2,1}};
        const std::vector<w::CompleteTypeObject> parent_objects{parent_owner,parent_sequence};
        const auto parent_body=w::CompleteXcdr2Wire::encode_component_with_components(
            parent_group,parent_objects,external_groups,false);
        check(w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),external_groups).size()==2);
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),{});});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_closed_component(parent_group,as_range(parent_body));});
        auto bad_groups=external_groups;
        std::get<w::CompleteStructType>(bad_groups.at(digest.bytes).front()).members[0].name="changed";
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),bad_groups);});
        auto extra_groups=external_groups;extra_groups.emplace(complete_hash.bytes,objects);
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),extra_groups);});
        rejects<std::length_error>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),external_groups,parent_body.size());});
        // SCC-only 경로의 exact aggregate byte budget, 잘못된 member/length,
        // root 재등록 및 mixed API와의 parity를 확인한다.
        const auto parent_exact=parent_body.size()+received.size();
        check(w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),external_groups,parent_exact).size()==2);
        check(w::CompleteXcdr2Wire::decode_component_with_dependencies(
            parent_group,as_range(parent_body),{},external_groups,parent_exact).size()==2);
        rejects<std::length_error>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),external_groups,parent_exact-1);});
        auto wrong_member=parent_objects;
        std::get<w::CompleteStructType>(wrong_member.front()).members[1].type={w::CompleteComponentMemberId{digest,2,0}};
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::encode_component_with_components(
            parent_group,wrong_member,external_groups,false);});
        std::get<w::CompleteStructType>(wrong_member.front()).members[1].type={w::CompleteComponentMemberId{digest,3,1}};
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::encode_component_with_components(
            parent_group,wrong_member,external_groups,false);});
        auto root_in_catalog=external_groups;root_in_catalog.emplace(parent_hash.bytes,parent_objects);
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_components(
            parent_group,as_range(parent_body),root_in_catalog);});
        // 다중 SCC의 Complete/Minimal pair를 strict importer와 각 group의
        // resolved projection으로 검증한다. root 후보 hash는 먼저 정규 계산한다.
        w::MinimalHash parent_placeholder{};parent_placeholder.bytes[0]=0x7b;
        w::CompleteToMinimalIds parent_ids;
        parent_ids.components.emplace(digest.bytes,witness_hash);
        parent_ids.components.emplace(parent_hash.bytes,parent_placeholder);
        auto parent_mc=witness_minimal;
        parent_mc.emplace(parent_placeholder.bytes,w::MinimalProjection::project_ordered_component(parent_objects,parent_ids));
        const auto parent_min_zero=w::MinimalXcdr2::encode_ordered_component_for_hash(
            {parent_placeholder,2,1},{},parent_mc,4096,10000);
        const w::MinimalHash parent_min_hash{w::equivalence_hash_bytes(as_range(parent_min_zero))};
        parent_ids.components.at(parent_hash.bytes)=parent_min_hash;
        parent_mc.erase(parent_placeholder.bytes);
        parent_mc.emplace(parent_min_hash.bytes,w::MinimalProjection::project_ordered_component(parent_objects,parent_ids));
        const TypeIdentifierWithSize parent_ca{{parent_group},123},parent_ma{{w::MinimalComponentMemberId{parent_min_hash,2,0}},456};
        OperationBudget parent_budget({1000000,10000,64,10000000});
        check(w::ClosedSccPairEvidence::verify_with_dependencies(parent_ca,as_range(parent_body),parent_ma,
            {},external_groups,{},parent_mc,parent_ids,witness_limits,4096,10000,parent_budget,proof)==Status::Ok);
        check(proof && proof->complete_group().component.bytes==parent_hash.bytes);
        // 양쪽 원본 group sequence를 모두 대조할 때만 raw 증거 표시.
        const auto parent_min_body=w::MinimalXcdr2::encode_ordered_component_resolved(
            {parent_min_hash,2,1},{},parent_mc,4096,10000);
        // 혼합 카탈로그의 프레임 해석은 group hash/투영 증거와 별도다.
        auto decode_steps=std::size_t{10000};
        check(w::CompleteXcdr2Wire::decode_component_candidate(
            parent_group,as_range(parent_body),4096,decode_steps).size()==2);
        const w::MinimalComponentMemberId min_group{parent_min_hash,2,0};
        const auto min_raw=as_range(parent_min_body);
        check(w::MinimalXcdr2Wire::decode_component_candidate(min_group,min_raw,4096,decode_steps).size()==2);
        rejects<std::invalid_argument>([&]{(void)w::MinimalXcdr2Wire::decode_component_candidate(
            {parent_min_hash,3,0},min_raw,4096,decode_steps);});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_candidate(
            parent_group,as_range(parent_body).substr(0,parent_body.size()-1),4096,decode_steps);});
        using RawGroups=w::OrdinarySccPairEvidence::ReceivedBodies;
        const RawGroups cr{{digest.bytes,as_range(received)}};
        const RawGroups mr{{witness_hash.bytes,witness_resolved},{parent_min_hash.bytes,as_range(parent_min_body)}};
        check(w::ClosedSccPairEvidence::verify_received_with_dependencies(parent_ca,as_range(parent_body),
            parent_ma,{},external_groups,{},parent_mc,parent_ids,{},cr,{},mr,
            witness_limits,4096,10000,parent_budget,proof)==Status::Ok && proof->all_received());
        const auto snapshot_body=[](std::string_view body) {
            return std::vector<std::uint8_t>(body.begin(),body.end());
        };
        dds::xtypes::detail::MixedLookupReply snapshot{{
            {parent_ca.id,parent_body},
            {{w::CompleteComponentMemberId{digest,2,0}},snapshot_body(as_range(received))},
            {parent_ma.id,parent_min_body},
            {{w::MinimalComponentMemberId{witness_hash,2,0}},snapshot_body(witness_resolved)}}};
        check(w::verify_mixed_scc_snapshot(snapshot,parent_ca,parent_ma,parent_ids,witness_limits,4096,10000,
            parent_budget,proof)==Status::Ok && proof->all_received());
        WireSchema mixed_wire;
        check(w::OrdinaryRemoteSchema::project_mixed_components(snapshot,parent_ca,parent_ma,1,parent_ids,
            witness_limits,4096,10000,parent_budget,mixed_wire)==Status::Ok);
        const auto& mixed_root=mixed_wire.nodes()->at(mixed_wire.root());
        check(mixed_root.kind==Kind::Structure && mixed_root.members.size()==3);
        const auto external_node=mixed_root.members[1].child;
        check(external_node!=mixed_wire.root() && mixed_wire.nodes()->at(external_node).kind==Kind::Structure);
        // ordinary alias는 verified parent와 그 하위 group을 같은 graph로 투영한다.
        auto linked_groups=external_groups;
        linked_groups.emplace(parent_hash.bytes,parent_objects);
        const w::CompleteAliasType parent_alias{{"M::ParentAlias"},{w::CompleteComponentMemberId{parent_hash,2,1}}};
        const auto parent_alias_c=w::CompleteXcdr2Wire::encode_object_with_components(parent_alias,{},linked_groups);
        const auto parent_alias_m=w::MinimalXcdr2Wire::encode_object_with_components(
            w::MinimalProjection::project(parent_alias,parent_ids),{},parent_mc);
        const w::CompleteHash parent_alias_cid{w::equivalence_hash_bytes(as_range(parent_alias_c))};
        const w::MinimalHash parent_alias_mid{w::equivalence_hash_bytes(as_range(parent_alias_m))};
        auto link_snapshot=snapshot;
        link_snapshot.records.push_back({{parent_alias_cid},parent_alias_c});
        link_snapshot.records.push_back({{parent_alias_mid},parent_alias_m});
        WireSchema linked_wire;
        check(w::OrdinaryRemoteSchema::project_mixed_ordinary(link_snapshot,parent_alias_cid,parent_alias_mid,
            parent_ids,witness_limits,4096,10000,parent_budget,linked_wire)==Status::Ok);
        const auto& linked_root=linked_wire.nodes()->at(linked_wire.root());
        check(linked_root.kind==Kind::Alias && linked_root.related);
        const auto& linked_parent=linked_wire.nodes()->at(*linked_root.related);
        check(linked_parent.members.size()==3 &&
            linked_parent.members[1].child!=*linked_root.related &&
            linked_wire.nodes()->at(linked_parent.members[1].child).kind==Kind::Structure);
        TypeLookupStore roundtrip(4,parent_body.size()+parent_min_body.size()+received.size()+witness_resolved.size(),
            4,8,{{},[](const void*) noexcept -> std::uint64_t{return 1;}});
        LookupDeadline roundtrip_deadline;
        check(roundtrip.deadline_after(10,roundtrip_deadline)==Status::Ok);
        TypeLookupStore short_store(3,parent_body.size()+parent_min_body.size()+received.size()+witness_resolved.size(),
            4,9,{{},[](const void*) noexcept -> std::uint64_t{return 1;}});
        LookupDeadline short_deadline;
        check(short_store.deadline_after(10,short_deadline)==Status::Ok);
        auto too_many=snapshot;
        check(w::MixedSccLookupAdmission::insert(short_store,std::move(too_many),parent_ca,parent_ma,parent_ids,
            witness_limits,4096,10000,parent_budget)==Status::LimitExceeded);
        SccGroupReply untouched_groups;
        check(short_store.get_components_before({{ca.id}},short_deadline,parent_budget,untouched_groups)==Status::NotFound);
        auto invalid_snapshot=snapshot;
        invalid_snapshot.records.back().body.pop_back();
        check(w::MixedSccLookupAdmission::insert(roundtrip,std::move(invalid_snapshot),parent_ca,parent_ma,parent_ids,
            witness_limits,4096,10000,parent_budget)==Status::Malformed);
        SccGroupReply absent;
        check(roundtrip.get_components_before({{parent_ca.id}},roundtrip_deadline,parent_budget,absent)==Status::NotFound);
        {
            namespace d=dds::xtypes::detail;
            auto cache=std::make_shared<d::TypeLookupStore>(4,65536,4,101,
                d::LookupClock{{},[](const void*) noexcept -> std::uint64_t{return 1;}});
            w::TypeLookupService service(cache,{2,2,1,4,4,65536,10});
            d::OperationBudget work({5000000,100000,64,16000000});
            const d::LookupPeer origin{{},7};
            const w::AssemblyRequest request{1,{{parent_ca.id,ca.id,parent_ma.id,ma.id}}};
            w::AssemblyTicket ticket;
            check(service.begin_assembly(origin,request.query.roots,request,work,ticket)==Status::Ok);
            check(service.stage_snapshot(ticket,origin,request,snapshot,work)==Status::Ok);
            d::LookupDeadline until;
            check(cache->deadline_after(10,until)==Status::Ok);
            d::MixedLookupReply reply;
            check(service.get_snapshot(request.query,until,work,reply)==Status::NotFound);
            check(service.publish_snapshot(ticket,origin,parent_ca,parent_ma,parent_ids,
                witness_limits,4096,10000,work)==Status::Ok);
            check(service.get_snapshot(request.query,until,work,reply)==Status::Ok && reply.records.size()==4);
        }
        // Use a fresh operation budget for publication and subsequent lookup.
        // Preserve the exact store capacity and the independent short-store rejection.
        OperationBudget lookup_work_budget({5000000,100000,64,16000000});
        auto for_store=snapshot;
        check(w::MixedSccLookupAdmission::insert(roundtrip,std::move(for_store),parent_ca,parent_ma,parent_ids,
            witness_limits,4096,10000,lookup_work_budget)==Status::Ok);
        const dds::xtypes::detail::TypeObjectQuery full_query{{parent_ca.id,ca.id,parent_ma.id,ma.id}};
        check(w::resolve_mixed_scc_pair(roundtrip,roundtrip_deadline,full_query,
            parent_ca,parent_ma,parent_ids,witness_limits,4096,10000,lookup_work_budget,proof)==Status::Ok && proof->all_received());
        WireSchema from_mixed_store;
        check(w::OrdinaryRemoteSchema::resolve_mixed_components(roundtrip,roundtrip_deadline,full_query,
            parent_ca,parent_ma,2,parent_ids,witness_limits,4096,10000,lookup_work_budget,from_mixed_store)==Status::Ok);
        check(from_mixed_store.nodes()->at(from_mixed_store.root()).kind==Kind::Sequence);
        const auto keep_mixed=from_mixed_store;
        check(w::OrdinaryRemoteSchema::resolve_mixed_components(roundtrip,deadline,full_query,
            parent_ca,parent_ma,2,parent_ids,witness_limits,4096,10000,lookup_work_budget,from_mixed_store)==Status::Precondition &&
            from_mixed_store.same_snapshot(keep_mixed));
        snapshot.records.pop_back();
        check(w::verify_mixed_scc_snapshot(snapshot,parent_ca,parent_ma,parent_ids,witness_limits,4096,10000,
            lookup_work_budget,proof)==Status::Malformed && proof->all_received());
        auto missing_raw=mr;missing_raw.erase(witness_hash.bytes);
        check(w::ClosedSccPairEvidence::verify_received_with_dependencies(parent_ca,as_range(parent_body),
            parent_ma,{},external_groups,{},parent_mc,parent_ids,{},cr,{},missing_raw,
            witness_limits,4096,10000,lookup_work_budget,proof)==Status::Malformed && proof->all_received());
        // group identity로 실제 index를 구속하고, index 0 및 외부 group은 거부.
        Result strong=Result::Indeterminate;
        const w::CompleteComponentMemberId member1{parent_hash,2,1},member2{parent_hash,2,2};
        check(w::assess_verified_scc_members(*proof,member1,*proof,member1,strict,lookup_work_budget,consistency,
            RepresentationId::Xcdr2)==Status::Ok && consistency==TypeConsistencyVerdict::Equivalent);
        check(w::assess_verified_scc_members(*proof,member1,*proof,member2,strict,lookup_work_budget,consistency)==Status::Ok &&
            consistency==TypeConsistencyVerdict::Indeterminate);
        check(w::assess_verified_scc_members(*proof,member1,*proof,member1,strict,lookup_work_budget,consistency,
            RepresentationId::Xml)==Status::Unsupported && consistency==TypeConsistencyVerdict::Indeterminate);
        ReaderEndpoint reader_endpoint{{"Parent",AdvertisementState::Advertised,{},{}},{2},strict};
        WriterEndpoint writer_endpoint{{"Parent",AdvertisementState::Advertised,{},{}},2,
            representation_bit(RepresentationId::Xcdr2)};
        MatchDecision endpoint_decision;
        check(w::match_scc_endpoints(reader_endpoint,member1,&*proof,writer_endpoint,member1,&*proof,
            lookup_work_budget,endpoint_decision)==Status::Ok && endpoint_decision.outcome==MatchOutcome::Compatible &&
            endpoint_decision.reason==MatchReason::Equivalent);
        check(w::match_scc_endpoints(reader_endpoint,member1,&*proof,writer_endpoint,member2,&*proof,
            lookup_work_budget,endpoint_decision)==Status::Ok && endpoint_decision.outcome==MatchOutcome::Indeterminate);
        check(w::match_scc_endpoints(reader_endpoint,member1,&*proof,writer_endpoint,member1,nullptr,
            lookup_work_budget,endpoint_decision)==Status::Ok && endpoint_decision.outcome==MatchOutcome::PendingEvidence);
        writer_endpoint.offered=0;
        check(w::match_scc_endpoints(reader_endpoint,member1,&*proof,writer_endpoint,member1,&*proof,
            lookup_work_budget,endpoint_decision)==Status::Ok && endpoint_decision.reason==MatchReason::IncompatibleRepresentation);
        check(proof->strongly_assignable_member(member1,*proof,member1,lookup_work_budget,strong)==Status::Ok &&
              strong==Result::Equivalent);
        check(proof->strongly_assignable_member(member1,*proof,member2,lookup_work_budget,strong)==Status::Ok &&
              strong==Result::Indeterminate);
        check(proof->strongly_assignable_member(parent_group,*proof,member1,lookup_work_budget,strong)==Status::InvalidArgument &&
              strong==Result::Indeterminate);
        auto missing_parent_ids=parent_ids;missing_parent_ids.components.erase(digest.bytes);
        check(w::ClosedSccPairEvidence::verify_with_dependencies(parent_ca,as_range(parent_body),parent_ma,
            {},external_groups,{},parent_mc,missing_parent_ids,witness_limits,4096,10000,lookup_work_budget,proof)==Status::Malformed);
        check(proof && proof->complete_group().component.bytes==parent_hash.bytes);
        // root SCC -> ordinary alias -> 하위 SCC 경로의 공동 폐쇄/한도.
        const w::CompleteAliasType bridge{{"M::Bridge"},{w::CompleteComponentMemberId{digest,2,1}}};
        const auto bridge_bytes=w::CompleteXcdr2Wire::encode_object_with_components(bridge,{},external_groups);
        const w::CompleteHash bridge_hash{w::equivalence_hash_bytes(as_range(bridge_bytes))};
        const w::CompleteDependencies bridge_catalog{{bridge_hash.bytes,bridge}};
        // ordinary root -> SCC: root와 group의 resolved extent를 각각 한 번만 차감.
        const auto bridge_extent=bridge_bytes.size()+received.size();
        check(std::holds_alternative<w::CompleteAliasType>(w::CompleteXcdr2Wire::decode_object_with_components(
            bridge_hash,as_range(bridge_bytes),{},external_groups,bridge_extent)));
        rejects<std::length_error>([&]{(void)w::CompleteXcdr2Wire::decode_object_with_components(
            bridge_hash,as_range(bridge_bytes),{},external_groups,bridge_extent-1);});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_object_with_components(
            bridge_hash,as_range(bridge_bytes),{},{});});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_object_with_components(
            bridge_hash,as_range(bridge_bytes),bridge_catalog,external_groups);});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_wire_object(
            bridge_hash,as_range(bridge_bytes));});
        w::CompleteToMinimalIds bridge_ids;bridge_ids.components.emplace(digest.bytes,witness_hash);
        const auto bridge_min=w::MinimalProjection::project(bridge,bridge_ids);
        const auto bridge_min_bytes=w::MinimalXcdr2Wire::encode_object_with_components(bridge_min,{},witness_minimal);
        const w::MinimalHash bridge_min_hash{w::equivalence_hash_bytes(as_range(bridge_min_bytes))};
        std::optional<w::OrdinarySccPairEvidence> bridge_proof;
        OperationBudget bridge_budget({1000000,10000,64,10000000});
        check(w::OrdinarySccPairEvidence::verify(bridge_hash,as_range(bridge_bytes),bridge_min_hash,
            as_range(bridge_min_bytes),{},external_groups,{},witness_minimal,bridge_ids,
            witness_limits,4096,10000,bridge_budget,bridge_proof)==Status::Ok);
        check(bridge_proof && bridge_proof->minimal().bytes==bridge_min_hash.bytes);
        check(w::OrdinarySccPairEvidence::verify(bridge_hash,as_range(bridge_bytes),bridge_min_hash,
            as_range(bridge_min_bytes),{},external_groups,{},witness_minimal,{},
            witness_limits,4096,10000,bridge_budget,bridge_proof)==Status::Malformed);
        check(bridge_proof && bridge_proof->complete().bytes==bridge_hash.bytes);
        // 원본 외부 SCC resolved bytes까지 검증한 경우만 별도 증거 표시.
        using Bodies=w::OrdinarySccPairEvidence::ReceivedBodies;
        const Bodies c_raw{{digest.bytes,as_range(received)}},m_raw{{witness_hash.bytes,witness_resolved}};
        check(w::OrdinarySccPairEvidence::verify_received(bridge_hash,as_range(bridge_bytes),bridge_min_hash,
            as_range(bridge_min_bytes),{},external_groups,{},witness_minimal,bridge_ids,
            {},c_raw,{},m_raw,witness_limits,4096,10000,bridge_budget,bridge_proof)==Status::Ok);
        check(bridge_proof->all_received() && bridge_proof->complete_received_size()==bridge_bytes.size());
        MixedLookupReply bridge_snapshot{{
            {{bridge_hash},bridge_bytes},{{bridge_min_hash},bridge_min_bytes},
            {{w::CompleteComponentMemberId{digest,2,0}},snapshot_body(as_range(received))},
            {{w::MinimalComponentMemberId{witness_hash,2,0}},snapshot_body(witness_resolved)}}};
        struct BridgeClock {mutable unsigned reads=0;unsigned expire_on_read=0;};
        const auto clock_source=std::make_shared<BridgeClock>();
        WireSchema bridge_schema;
        check(w::OrdinaryRemoteSchema::project_mixed_ordinary(bridge_snapshot,bridge_hash,bridge_min_hash,bridge_ids,
            witness_limits,4096,10000,bridge_budget,bridge_schema)==Status::Ok);
        const auto& bridge_node=bridge_schema.nodes()->at(bridge_schema.root());
        check(bridge_node.kind==Kind::Alias && bridge_node.related &&
            bridge_schema.nodes()->at(*bridge_node.related).kind==Kind::Structure);
        TypeLookupStore bridge_store(4,bridge_bytes.size()+bridge_min_bytes.size()+received.size()+witness_resolved.size(),
            4,10,{clock_source,[](const void* context) noexcept -> std::uint64_t {
                const auto& source=*static_cast<const BridgeClock*>(context);
                ++source.reads;
                return source.expire_on_read && source.reads>=source.expire_on_read?11:1;
            }});
        LookupDeadline bridge_deadline;
        check(bridge_store.deadline_after(10,bridge_deadline)==Status::Ok);
        check(w::MixedSccLookupAdmission::insert_ordinary(bridge_store,std::move(bridge_snapshot),bridge_hash,
            bridge_min_hash,bridge_ids,witness_limits,4096,10000,bridge_budget)==Status::Ok);
        const dds::xtypes::detail::TypeObjectQuery bridge_query{{{bridge_hash},{bridge_min_hash},ca.id,ma.id}};
        check(w::resolve_mixed_ordinary_pair(bridge_store,bridge_deadline,bridge_query,bridge_hash,bridge_min_hash,
            bridge_ids,witness_limits,4096,10000,bridge_budget,bridge_proof)==Status::Ok && bridge_proof->all_received());
        const TypeIdentifierWithSize bridge_complete{{bridge_hash},static_cast<std::uint32_t>(bridge_bytes.size())};
        const TypeIdentifierWithSize bridge_minimal{{bridge_min_hash},static_cast<std::uint32_t>(bridge_min_bytes.size())};
        check(w::resolve_mixed_ordinary_roots(bridge_store,bridge_deadline,bridge_query,bridge_complete,bridge_minimal,
            bridge_ids,witness_limits,4096,10000,bridge_budget,bridge_proof)==Status::Ok);
        // Keep negative admission and expiry checks independent of setup work.
        OperationBudget bridge_query_budget({1000000,10000,64,10000000});
        auto incorrect_extent=bridge_complete;
        ++incorrect_extent.serialized_body_size;
        check(w::resolve_mixed_ordinary_roots(bridge_store,bridge_deadline,bridge_query,incorrect_extent,bridge_minimal,
            bridge_ids,witness_limits,4096,10000,bridge_query_budget,bridge_proof)==Status::InsufficientInformation);
        check(bridge_proof && bridge_proof->complete_received_size()==bridge_bytes.size());
        WireSchema bridge_from_store;
        check(w::OrdinaryRemoteSchema::resolve_mixed_ordinary(bridge_store,bridge_deadline,bridge_query,bridge_hash,
            bridge_min_hash,bridge_ids,witness_limits,4096,10000,bridge_query_budget,bridge_from_store)==Status::Ok);
        check(bridge_from_store.nodes()->at(bridge_from_store.root()).kind==Kind::Alias);
        const auto before_expiration=bridge_from_store;
        // 조회 전후에는 유효하지만 검증물을 발행하기 직전에 만료된다.
        clock_source->expire_on_read=clock_source->reads+3;
        check(w::resolve_mixed_ordinary_pair(bridge_store,bridge_deadline,bridge_query,bridge_hash,bridge_min_hash,
            bridge_ids,witness_limits,4096,10000,bridge_query_budget,bridge_proof)==Status::Precondition &&
            bridge_proof->all_received() && bridge_proof->complete().bytes==bridge_hash.bytes);
        check(w::OrdinaryRemoteSchema::resolve_mixed_ordinary(bridge_store,bridge_deadline,bridge_query,bridge_hash,
            bridge_min_hash,bridge_ids,witness_limits,4096,10000,bridge_query_budget,bridge_from_store)==Status::Precondition &&
            bridge_from_store.same_snapshot(before_expiration));
        auto bad_raw=received;bad_raw.back()^=1;
        const Bodies corrupt_raw{{digest.bytes,as_range(bad_raw)}};
        check(w::OrdinarySccPairEvidence::verify_received(bridge_hash,as_range(bridge_bytes),bridge_min_hash,
            as_range(bridge_min_bytes),{},external_groups,{},witness_minimal,bridge_ids,
            {},corrupt_raw,{},m_raw,witness_limits,4096,10000,bridge_query_budget,bridge_proof)==Status::Malformed);
        check(bridge_proof->all_received());
        auto mixed_owner=owner;
        mixed_owner.detail.type_name="M::MixedOwner";
        mixed_owner.members.push_back({2,1,{bridge_hash},"bridge"});
        const std::vector<w::CompleteTypeObject> mixed_provisional{mixed_owner,complete_sequence};
        const auto mixed_zero=w::CompleteXcdr2Wire::encode_component_with_dependencies(
            provisional,mixed_provisional,bridge_catalog,external_groups,true);
        const w::CompleteHash mixed_hash{w::equivalence_hash_bytes(as_range(mixed_zero))};
        const w::CompleteComponentMemberId mixed_group{mixed_hash,2,0};
        mixed_owner.members[0].type={w::CompleteComponentMemberId{mixed_hash,2,2}};
        auto mixed_sequence=complete_sequence;
        mixed_sequence.element={w::CompleteComponentMemberId{mixed_hash,2,1}};
        const std::vector<w::CompleteTypeObject> mixed_objects{mixed_owner,mixed_sequence};
        const auto mixed_body=w::CompleteXcdr2Wire::encode_component_with_dependencies(
            mixed_group,mixed_objects,bridge_catalog,external_groups,false);
        const auto exact_bytes=mixed_body.size()+bridge_bytes.size()+received.size();
        check(w::CompleteXcdr2Wire::decode_component_with_dependencies(mixed_group,as_range(mixed_body),
            bridge_catalog,external_groups,exact_bytes).size()==2);
        rejects<std::length_error>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_dependencies(
            mixed_group,as_range(mixed_body),bridge_catalog,external_groups,exact_bytes-1);});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_dependencies(
            mixed_group,as_range(mixed_body),bridge_catalog,{});});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_dependencies(
            mixed_group,as_range(mixed_body),{},external_groups);});
        // SCC가 외부 ordinary alias를 참조하는 경우의 양쪽 hash/폐쇄/투영.
        const w::CompleteAliasType external{{"M::External"},integer};
        const auto external_id=w::CompleteXcdr2Wire::canonical_hash(external);
        const w::CompleteDependencies cd{{external_id.bytes,external}};
        auto ext_owner=owner;
        ext_owner.members.push_back({2,1,{external_id},"value"});
        const std::vector<w::CompleteTypeObject> provisional_objects{ext_owner,complete_sequence};
        const auto ext_zero=w::CompleteXcdr2Wire::encode_component_with_ordinary(
            provisional,provisional_objects,cd,true);
        const w::CompleteHash ext_digest{w::equivalence_hash_bytes(as_range(ext_zero))};
        const w::CompleteComponentMemberId ext_group{ext_digest,2,0};
        ext_owner.members[0].type={w::CompleteComponentMemberId{ext_digest,2,2}};
        auto ext_seq=complete_sequence;ext_seq.element={w::CompleteComponentMemberId{ext_digest,2,1}};
        const std::vector<w::CompleteTypeObject> ext_objects{ext_owner,ext_seq};
        const auto ext_body=w::CompleteXcdr2Wire::encode_component_with_ordinary(ext_group,ext_objects,cd,false);
        check(w::CompleteXcdr2Wire::decode_component_with_ordinary(ext_group,as_range(ext_body),cd).size()==2);
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_component_with_ordinary(
            ext_group,as_range(ext_body),{});});
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_closed_component(ext_group,as_range(ext_body));});
        w::CompleteToMinimalIds ext_ids;
        ext_ids.objects.emplace(external_id.bytes,alias_id);
        ext_ids.components.emplace(ext_digest.bytes,witness_hash);
        const auto provisional_minimal=w::MinimalProjection::project_ordered_component(ext_objects,ext_ids,10000);
        const w::MinimalComponents provisional_mc{{witness_hash.bytes,provisional_minimal}};
        const auto min_zero=w::MinimalXcdr2::encode_ordered_component_for_hash(
            {witness_hash,2,1},aliases,provisional_mc,4096,10000);
        const w::MinimalHash ext_min_digest{w::equivalence_hash_bytes(as_range(min_zero))};
        ext_ids.components.at(ext_digest.bytes)=ext_min_digest;
        const w::MinimalComponents ext_mc{{ext_min_digest.bytes,
            w::MinimalProjection::project_ordered_component(ext_objects,ext_ids,10000)}};
        const TypeIdentifierWithSize ext_ca{{ext_group},123},ext_ma{{w::MinimalComponentMemberId{ext_min_digest,2,0}},456};
        OperationBudget ext_budget({300000,3000,64,3000000});
        check(w::ClosedSccPairEvidence::verify_with_ordinary(ext_ca,as_range(ext_body),ext_ma,
            cd,aliases,ext_mc,ext_ids,witness_limits,4096,4096,ext_budget,proof)==Status::Ok);
        check(proof && proof->complete_group().component.bytes==ext_digest.bytes);
        const auto ext_min_body=w::MinimalXcdr2::encode_ordered_component_resolved(
            {ext_min_digest,2,1},aliases,ext_mc,4096,4096);
        const auto ext_ordinary=w::CompleteXcdr2Wire::encode_wire_object(external);
        const MixedLookupReply ext_snapshot{{
            {ext_ca.id,ext_body},{ext_ma.id,ext_min_body},
            {{external_id},ext_ordinary},{{alias_id},snapshot_body(alias_wire)}}};
        WireSchema ext_shape;
        check(w::OrdinaryRemoteSchema::project_mixed_components(ext_snapshot,ext_ca,ext_ma,1,ext_ids,
            witness_limits,4096,4096,ext_budget,ext_shape)==Status::Ok);
        const auto& shape_root=ext_shape.nodes()->at(ext_shape.root());
        check(shape_root.members.size()==2);
        const auto& external_alias=ext_shape.nodes()->at(shape_root.members[1].child);
        check(external_alias.kind==Kind::Alias && external_alias.related &&
            ext_shape.nodes()->at(*external_alias.related).kind==Kind::Int32);
        check(w::ClosedSccPairEvidence::verify_with_ordinary(ext_ca,as_range(ext_body),ext_ma,
            {},aliases,ext_mc,ext_ids,witness_limits,4096,4096,ext_budget,proof)==Status::Malformed);
        check(proof && proof->complete_group().component.bytes==ext_digest.bytes);
    }
    {
        using namespace dds::xtypes::detail;
        const auto body=[](const auto& bytes) {
            return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        };
        w::CompleteUnionType choice{1,{"M::RecursiveChoice"},1,{Kind::Boolean},{{1,1,{complete_sequence_id},{0},"items"}}};
        auto elements=complete_sequence;
        const auto zeroTwo=w::CompleteXcdr2Wire::encode_closed_component_for_hash({complete_hash,2,0},{choice,elements});
        const w::CompleteHash id{w::equivalence_hash_bytes(body(zeroTwo))};
        const w::CompleteComponentMemberId pairGroup{id,2,0};
        choice.members.front().type={w::CompleteComponentMemberId{id,2,2}};
        elements.element={w::CompleteComponentMemberId{id,2,1}};
        const std::vector<w::CompleteTypeObject> objects{choice,elements};
        const auto received=w::CompleteXcdr2Wire::encode_closed_component(pairGroup,objects);
        w::CompleteToMinimalIds ids;
        ids.components.emplace(id.bytes,witness_hash);
        const w::MinimalComponents provisional{{witness_hash.bytes,w::MinimalProjection::project_ordered_component(objects,ids)}};
        const auto min_zero=w::MinimalXcdr2Wire::encode_ordered_component_for_hash({witness_hash,2,1},{},provisional);
        const w::MinimalHash min_hash{w::equivalence_hash_bytes(body(min_zero))};
        ids.components.at(id.bytes)=min_hash;
        const w::MinimalComponents paired{{min_hash.bytes,w::MinimalProjection::project_ordered_component(objects,ids)}};
        const auto min_body=w::MinimalXcdr2Wire::encode_ordered_component_resolved({min_hash,2,1},{},paired);
        const TypeIdentifierWithSize complete{{pairGroup},1},minimal{{w::MinimalComponentMemberId{min_hash,2,0}},1};
        WireSchema schema;
        OperationBudget budget({300000,3000,64,1000000});
        check(w::OrdinaryRemoteSchema::project_closed_component(complete,body(received),minimal,body(min_body),1,
            witness_limits,4096,4096,budget,schema)==Status::Ok);
        const auto& root=schema.nodes()->at(schema.root());
        check(root.kind==Kind::Union && root.members.size()==1 && root.members.front().labels==std::vector<std::uint64_t>{0});
        const auto& sequence_node=schema.nodes()->at(root.members.front().child);
        check(sequence_node.kind==Kind::Sequence && sequence_node.element==schema.root());
    }
    {
        using namespace dds::xtypes::detail;
        const auto body=[](const auto& bytes) {
            return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        };
        // M::AliasCycle < M::Owner < M::Owner.items. 익명 collection은 직접 멤버이므로 정규 이름을 증명할 수 있다.
        w::CompleteAliasType cycle_alias{{"M::AliasCycle"},{w::CompleteComponentMemberId{complete_hash,3,2}}};
        auto aggregate=owner;
        aggregate.members.front().type={w::CompleteComponentMemberId{complete_hash,3,3}};
        auto elements=complete_sequence;
        elements.element={w::CompleteComponentMemberId{complete_hash,3,1}};
        const auto zeroThree=w::CompleteXcdr2Wire::encode_closed_component_for_hash({complete_hash,3,0},{cycle_alias,aggregate,elements});
        const w::CompleteHash id{w::equivalence_hash_bytes(body(zeroThree))};
        const w::CompleteComponentMemberId tripleGroup{id,3,0};
        cycle_alias.related_type={w::CompleteComponentMemberId{id,3,2}};
        aggregate.members.front().type={w::CompleteComponentMemberId{id,3,3}};
        elements.element={w::CompleteComponentMemberId{id,3,1}};
        const std::vector<w::CompleteTypeObject> objects{cycle_alias,aggregate,elements};
        const auto received=w::CompleteXcdr2Wire::encode_closed_component(tripleGroup,objects);
        w::CompleteToMinimalIds ids;
        ids.components.emplace(id.bytes,witness_hash);
        const w::MinimalComponents provisional{{witness_hash.bytes,w::MinimalProjection::project_ordered_component(objects,ids)}};
        const auto min_zero=w::MinimalXcdr2Wire::encode_ordered_component_for_hash({witness_hash,3,1},{},provisional);
        const w::MinimalHash min_hash{w::equivalence_hash_bytes(body(min_zero))};
        ids.components.at(id.bytes)=min_hash;
        const w::MinimalComponents paired{{min_hash.bytes,w::MinimalProjection::project_ordered_component(objects,ids)}};
        const auto min_body=w::MinimalXcdr2Wire::encode_ordered_component_resolved({min_hash,3,1},{},paired);
        const TypeIdentifierWithSize complete{{tripleGroup},1},minimal{{w::MinimalComponentMemberId{min_hash,3,0}},1};
        WireSchema schema;
        OperationBudget budget({300000,3000,64,1000000});
        check(w::OrdinaryRemoteSchema::project_closed_component(complete,body(received),minimal,body(min_body),1,
            witness_limits,4096,4096,budget,schema)==Status::Ok);
        const auto& alias_node=schema.nodes()->at(schema.root());
        check(alias_node.kind==Kind::Alias && alias_node.related);
        const auto& aggregate_node=schema.nodes()->at(*alias_node.related);
        check(aggregate_node.kind==Kind::Structure && aggregate_node.members.size()==1);
        const auto& seq_node=schema.nodes()->at(aggregate_node.members.front().child);
        check(seq_node.kind==Kind::Sequence && seq_node.element==schema.root());
    }
    rejects<std::invalid_argument>([&] {verify_witness(witness_complete,witness_minimal,complete_sequence_id,witness_member);});
    rejects<std::invalid_argument>([&] {verify_witness({},witness_minimal,owner_id,witness_member);});
    rejects<std::length_error>([&] {verify_witness(witness_complete,witness_minimal,owner_id,witness_member,127);});
    rejects<std::length_error>([&] {verify_witness(witness_complete,witness_minimal,owner_id,witness_member,128,1);});
    auto wrong_name=owner;wrong_name.members[0].name="different";
    rejects<std::invalid_argument>([&] {verify_witness({{complete_hash.bytes,{wrong_name,complete_sequence}}},witness_minimal,owner_id,witness_member);});
    auto wrong_bound=complete_sequence;wrong_bound.bound=9;
    rejects<std::invalid_argument>([&] {verify_witness({{complete_hash.bytes,{owner,wrong_bound}}},witness_minimal,owner_id,witness_member);});
    auto relative_sequence=complete_sequence;relative_sequence.element={w::CompleteComponentMemberId{{},2,1}};
    rejects<std::invalid_argument>([&] {verify_witness({{complete_hash.bytes,{owner,relative_sequence}}},witness_minimal,owner_id,witness_member);});
    auto reverse_owner=owner;reverse_owner.members[0].type={owner_id};
    auto reverse_sequence=complete_sequence;reverse_sequence.element={complete_sequence_id};
    rejects<std::invalid_argument>([&] {verify_witness({{complete_hash.bytes,{reverse_sequence,reverse_owner}}},witness_minimal,owner_id,witness_member);});
    const w::CompleteStructType inline_owner{1,{"M::Second"},{},{{1,1,{owner_id},"items"}}};
    rejects<std::invalid_argument>([&] {verify_witness({{complete_hash.bytes,{owner,inline_owner}}},witness_minimal,owner_id,witness_member);});
    auto wrong_minimal=witness_minimal;
    std::get<w::MinimalSequenceType>(wrong_minimal.at(witness_hash.bytes)[1]).bound=9;
    rejects<std::invalid_argument>([&] {verify_witness(witness_complete,wrong_minimal,owner_id,witness_member);});
    verify_witness(witness_complete,witness_minimal,owner_id,witness_member);
    std::get<w::MinimalSequenceType>(recursive.at(group_id.bytes).front()).bound=10;
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::verify_ordered_component(first,{},recursive,100,112);});
}
