#include "MinimalXcdr2.hpp"

#include <cstdlib>
#include <iostream>

namespace w=dds::xtypes::type_object_preview;
using dds::xtypes::detail::Kind;

namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F operation) {
    try {operation();} catch (const E&) {return;}
    std::abort();
}
template<class Range> std::string hex(const Range& bytes) {
    std::string result;
    for (const auto byte:bytes) {
        result.push_back("0123456789abcdef"[byte>>4]);
        result.push_back("0123456789abcdef"[byte&15]);
    }
    return result;
}
w::MinimalHash check_vector(const w::MinimalTypeObject& object,std::string_view expected_bytes,
        std::string_view expected_hash) {
    const auto bytes=w::MinimalXcdr2::encode_object(object);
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
    using Result=w::MinimalEquivalenceResult;
    const w::TypeIdentifier integer{Kind::Int32},boolean{Kind::Boolean};
    const dds::xtypes::detail::NameHash member_name{0xaa,0xbb,0xcc,0xdd};
    // Annex B 프레임 경계에서 계산한 독립 바이트와 Python hashlib 값.
    const w::MinimalAliasType alias{0,0,integer};
    const auto alias_id=check_vector(alias,"0f000000f13000000000000003000000000004","8ea97f4529a6c07cb8096e567bd3");
    const w::MinimalSequenceType sequence{0,8,1,integer};
    const auto sequence_id=check_vector(sequence,"13000000f1600000040000000800000003000000010004","e0879de94c0edf987d75536688dd");
    check_vector(w::MinimalStructType{1,{},{{1,1,integer,member_name}}},
        "23000000f1510100010000000000000013000000010000000b00000001000000010004aabbccdd",
        "96d08fce79f15b46ca279c59628c");
    check_vector(w::MinimalUnionType{1,1,boolean,{{1,1,integer,{1},member_name}}},
        "30000000f15201000000000003000000010001001c000000010000001400000001000000010004000100000001000000aabbccdd",
        "6bf2fa057491c64f333be9c9f3ba");
    check_vector(w::MinimalArrayType{0,{2,3},1,integer},
        "1b000000f16100000c00000002000000020000000300000003000000010004","d4711d363aceb43ac804fc9a9b70");
    check_vector(w::MinimalMapType{0,8,1,integer,1,boolean},
        "1b000000f16200000400000008000000030000000100040003000000010001","a83843e487d849844432b13bf162");
    check_vector(w::MinimalEnumeratedType{0,8,{{-1,0,member_name}}},
        "26000000f1400000020000000800000016000000010000000e00000006000000ffffffff0000aabbccdd",
        "c16d4a2c5f2318b91bd72266a70f");
    check_vector(w::MinimalBitmaskType{0,8,{{2,0,member_name}}},
        "28000000f14100002000000000000000020000000800000010000000010000000800000002000000aabbccdd",
        "0cbaebc6b5a1c754ad2d38f9f500");
    check_vector(w::MinimalBitsetType{0,{{2,0,2,Kind::UInt8,member_name}}},
        "26000000f15300001e000000000000000000000012000000010000000a00000002000000020daabbccdd",
        "c0c0f8844d1397c99ce02f00e004");

    const w::MinimalDependencies aliases{{alias_id.bytes,alias}},sequences{{sequence_id.bytes,sequence}};
    const auto check_id=w::MinimalXcdr2::check_equivalence;
    check(check_id({alias_id},aliases,{alias_id},aliases,{},{},100,19)==Result::Equivalent);
    check(check_id({alias_id},aliases,{sequence_id},sequences,{},{},100,23)==Result::NotEquivalent);
    check(check_id(integer,{},boolean,{},{},{},100,0)==Result::NotEquivalent);
    check(w::MinimalEquivalence::check({alias_id},{alias_id},aliases,aliases)==Result::Indeterminate);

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
    rejects<std::invalid_argument>([&] {check_id({parent},closure,{parent},tampered,{},{},100,bytes_total);});
    tampered.erase(alias_id.bytes);
    rejects<std::invalid_argument>([&] {check_id({parent},closure,{parent},tampered,{},{},100,bytes_total);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::encode_object(alias,{},18);});
    rejects<std::length_error>([&] {w::MinimalXcdr2::encode_object(alias,{},19,1);});
    rejects<std::invalid_argument>([&] {w::MinimalXcdr2::encode_object(w::MinimalAliasType{0,1,integer});});
    check(w::MinimalXcdr2::encode_object(alias).size()==19);

    const w::MinimalDependencies unsupported{{alias_id.bytes,w::MinimalAnnotationType{0,{}}}};
    check(check_id({alias_id},unsupported,{alias_id},unsupported,{},{},100,64)==Result::Indeterminate);
    const w::TypeIdentifier first{w::MinimalComponentMemberId{alias_id,2,1}};
    const w::TypeIdentifier second{w::MinimalComponentMemberId{alias_id,2,2}};
    const w::MinimalComponents recursive{{alias_id.bytes,{w::MinimalSequenceType{0,8,1,second},
        w::MinimalSequenceType{0,8,1,first}}}};
    check(check_id(first,{},first,{},recursive,recursive,100,64)==Result::Indeterminate);
}
