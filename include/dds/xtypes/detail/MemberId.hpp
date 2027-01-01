// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NameValidation.hpp"
#include "ScopeDefaults.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace dds::xtypes::detail {
inline constexpr std::uint32_t max_application_member_id = 0x0fffbfffu;
inline constexpr std::uint32_t max_wire_member_id = 0x0fffffffu;
// StrictV13 retains the application range in 1.3 section 7.2.2.4.4.4.
// Full28Bit is explicit opt-in to the DDSXTY14-8 correction, not a 1.3 claim.
enum class MemberIdRange { StrictV13, Full28Bit };
inline constexpr bool valid_member_id_range(MemberIdRange range) noexcept {
    return range == MemberIdRange::StrictV13 || range == MemberIdRange::Full28Bit;
}
inline constexpr bool valid_member_id(std::uint32_t id, MemberIdRange range) noexcept {
    return range == MemberIdRange::StrictV13 ? id <= max_application_member_id :
           range == MemberIdRange::Full28Bit && id <= max_wire_member_id;
}
// MD5 is required for DDS name identity, not for cryptographic security.
using NameHash = std::array<std::uint8_t,4>;
// One MD5 implementation for the DDS NameHash, MemberId and EquivalenceHash.
// The byte range may contain NUL and non-text octets.
using Md5Digest = std::array<std::uint8_t,16>;
inline Md5Digest md5_digest(std::string_view text) noexcept {
    static constexpr std::uint32_t k[64] = {
        0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
        0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
        0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
        0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
        0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
        0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
        0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
        0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
    static constexpr unsigned shifts[4][4] = {{7,12,17,22},{5,9,14,20},{4,11,16,23},{6,10,15,21}};
    std::uint32_t h0=0x67452301u,h1=0xefcdab89u,h2=0x98badcfeu,h3=0x10325476u;
    const auto block = [&](const unsigned char* bytes) {
        std::uint32_t w[16]{};
        for (unsigned j=0;j<64;++j) w[j/4] |= std::uint32_t(bytes[j]) << (8*(j%4));
        auto a=h0,b=h1,c=h2,d=h3;
        for (unsigned i=0;i<64;++i) {
            std::uint32_t f; unsigned g;
            if (i<16) { f=(b&c)|(~b&d); g=i; }
            else if (i<32) { f=(d&b)|(~d&c); g=(5*i+1)%16; }
            else if (i<48) { f=b^c^d; g=(3*i+5)%16; }
            else { f=c^(b|~d); g=(7*i)%16; }
            const auto x=a+f+k[i]+w[g];
            const auto s=shifts[i/16][i%4];
            a=d; d=c; c=b; b+= (x<<s)|(x>>(32-s));
        }
        h0+=a; h1+=b; h2+=c; h3+=d;
    };
    const auto bit_length=std::uint64_t(text.size())*8u;
    while (text.size()>=64) {
        block(reinterpret_cast<const unsigned char*>(text.data())); text.remove_prefix(64);
    }
    std::array<unsigned char,64> tail{};
    for (std::size_t i=0;i<text.size();++i) tail[i]=static_cast<unsigned char>(text[i]);
    tail[text.size()]=0x80;
    if (text.size()>=56) { block(tail.data()); tail.fill(0); }
    for (unsigned i=0;i<8;++i) tail[56+i]=static_cast<unsigned char>(bit_length>>(8*i));
    block(tail.data());
    Md5Digest digest{};
    const std::uint32_t words[]={h0,h1,h2,h3};
    for (unsigned i=0;i<16;++i) digest[i]=static_cast<std::uint8_t>(words[i/4]>>(8*(i%4)));
    return digest;
}
inline NameHash name_hash_bytes(std::string_view text) noexcept {
    const auto digest=md5_digest(text);
    return {digest[0],digest[1],digest[2],digest[3]};
}
inline std::uint32_t name_hash_word(std::string_view text) noexcept {
    const auto bytes = name_hash_bytes(text);
    return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1])<<8) |
           (std::uint32_t(bytes[2])<<16) | (std::uint32_t(bytes[3])<<24);
}
// Raw 28-bit result; application-ID policy is enforced by assignment.
inline std::uint32_t hash_member_id(std::string_view text) noexcept {
    return name_hash_word(text) & 0x0fffffffu;
}
struct MemberIdInput {
    std::string name;
    std::optional<std::uint32_t> id;
    std::optional<std::string> hash_id;
};
// Caller resolves module/type autoid and supplies flattened inherited IDs in
// declaration order. Inherited names and IDL lexical rules are caller-owned.
inline std::vector<std::uint32_t> assign_member_ids(
        AutoId mode, const std::vector<std::uint32_t>& inherited,
        const std::vector<MemberIdInput>& members,
        MemberIdRange range = MemberIdRange::StrictV13) {
    if (!valid_member_id_range(range)) throw std::invalid_argument("member id range policy");
    if (mode != AutoId::Sequential && mode != AutoId::Hash)
        throw std::invalid_argument("autoid mode");
    std::unordered_set<std::uint32_t> used;
    std::unordered_set<std::string_view> names;
    const auto record=[&](std::uint32_t id) {
        if (!valid_member_id(id, range) || !used.insert(id).second)
            throw std::invalid_argument("reserved or duplicate member id");
    };
    for (auto id: inherited) record(id);
    std::uint32_t next=inherited.empty()?0:inherited.back()+1;
    std::vector<std::uint32_t> out;
    out.reserve(members.size());
    for (const auto& m: members) {
        if (!valid_complete_name(m.name) || !names.insert(m.name).second ||
            (m.id && m.hash_id) || (m.hash_id && !valid_utf8_no_nul(*m.hash_id)))
            throw std::invalid_argument("member id input");
        std::uint32_t id;
        if (m.id) id=*m.id;
        else if (m.hash_id) id=hash_member_id(m.hash_id->empty()?m.name:*m.hash_id);
        else if (mode==AutoId::Hash) id=hash_member_id(m.name);
        else id=next;
        record(id);
        out.push_back(id);
        next=id+1;
    }
    return out;
}
} // namespace dds::xtypes::detail
