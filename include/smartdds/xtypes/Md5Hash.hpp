#pragma once

#include "XTypesCommon.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

namespace smartdds::xtypes {

using Md5Digest       = std::array<uint8_t, 16>;
using EquivalenceHash = std::array<uint8_t, 14>; // First 14 bytes of MD5 (Annex B)
using NameHash        = std::array<uint8_t, 4>;  // First 4 bytes of MD5 of UTF-8 name

class Md5Hasher {
public:
    static Md5Digest compute(const uint8_t* data, size_t len) {
        const uint64_t bit_len = static_cast<uint64_t>(len) * 8ULL;
        size_t padded_len = len + 1;
        while ((padded_len % 64) != 56) {
            ++padded_len;
        }
        std::vector<uint8_t> buf(padded_len + 8, 0x00);
        if (len > 0 && data != nullptr) {
            std::memcpy(buf.data(), data, len);
        }
        buf[len] = 0x80;
        for (size_t i = 0; i < 8; ++i) {
            buf[padded_len + i] = static_cast<uint8_t>((bit_len >> (8 * i)) & 0xFFu);
        }

        uint32_t h0 = 0x67452301u;
        uint32_t h1 = 0xEFCDAB89u;
        uint32_t h2 = 0x98BADCFEu;
        uint32_t h3 = 0x10325476u;

        const auto& k_table = sine_constants();
        static constexpr uint32_t shift_table[4][4] = {
            {7, 12, 17, 22},
            {5,  9, 14, 20},
            {4, 11, 16, 23},
            {6, 10, 15, 21}
        };

        for (size_t offset = 0; offset < buf.size(); offset += 64) {
            uint32_t words[16];
            for (size_t w = 0; w < 16; ++w) {
                const size_t idx = offset + w * 4;
                words[w] = static_cast<uint32_t>(buf[idx]) |
                           (static_cast<uint32_t>(buf[idx + 1]) << 8) |
                           (static_cast<uint32_t>(buf[idx + 2]) << 16) |
                           (static_cast<uint32_t>(buf[idx + 3]) << 24);
            }

            uint32_t a = h0, b = h1, c = h2, d = h3;
            for (uint32_t step = 0; step < 64; ++step) {
                uint32_t f = 0;
                uint32_t g = 0;
                const uint32_t round = step / 16;

                if (round == 0) {
                    f = (b & c) | ((~b) & d);
                    g = step;
                } else if (round == 1) {
                    f = (d & b) | ((~d) & c);
                    g = (5u * step + 1u) & 15u;
                } else if (round == 2) {
                    f = b ^ c ^ d;
                    g = (3u * step + 5u) & 15u;
                } else {
                    f = c ^ (b | (~d));
                    g = (7u * step) & 15u;
                }

                const uint32_t s = shift_table[round][step & 3u];
                const uint32_t next_d = c;
                const uint32_t next_c = b;
                const uint32_t sum = a + f + k_table[step] + words[g];
                const uint32_t next_b = b + rotate_left(sum, s);
                a = d;
                b = next_b;
                c = next_c;
                d = next_d;
            }

            h0 += a;
            h1 += b;
            h2 += c;
            h3 += d;
        }

        Md5Digest out{};
        const uint32_t states[4] = {h0, h1, h2, h3};
        for (size_t i = 0; i < 4; ++i) {
            out[i * 4 + 0] = static_cast<uint8_t>(states[i] & 0xFFu);
            out[i * 4 + 1] = static_cast<uint8_t>((states[i] >> 8) & 0xFFu);
            out[i * 4 + 2] = static_cast<uint8_t>((states[i] >> 16) & 0xFFu);
            out[i * 4 + 3] = static_cast<uint8_t>((states[i] >> 24) & 0xFFu);
        }
        return out;
    }

    static Md5Digest compute(const std::vector<uint8_t>& bytes) {
        return compute(bytes.data(), bytes.size());
    }

    static NameHash compute_name_hash(std::string_view member_name) {
        const auto digest = compute(
            reinterpret_cast<const uint8_t*>(member_name.data()),
            member_name.size());
        return {digest[0], digest[1], digest[2], digest[3]};
    }

    static MemberId compute_hash_member_id(std::string_view name) {
        const auto nh = compute_name_hash(name);
        const uint32_t le_val = static_cast<uint32_t>(nh[0]) |
                                (static_cast<uint32_t>(nh[1]) << 8) |
                                (static_cast<uint32_t>(nh[2]) << 16) |
                                (static_cast<uint32_t>(nh[3]) << 24);
        return le_val & 0x0FFFFFFFu;
    }

    static EquivalenceHash compute_equivalence_hash(const std::vector<uint8_t>& xcdr2_le_bytes) {
        const auto digest = compute(xcdr2_le_bytes);
        EquivalenceHash eq{};
        std::memcpy(eq.data(), digest.data(), eq.size());
        return eq;
    }

private:
    static uint32_t rotate_left(uint32_t value, uint32_t bits) {
        return (value << bits) | (value >> (32u - bits));
    }

    static const std::array<uint32_t, 64>& sine_constants() {
        static const std::array<uint32_t, 64> table = [] {
            std::array<uint32_t, 64> t{};
            for (size_t i = 0; i < 64; ++i) {
                const double v = std::fabs(std::sin(static_cast<double>(i + 1))) * 4294967296.0;
                t[i] = static_cast<uint32_t>(std::floor(v));
            }
            return t;
        }();
        return table;
    }
};

} // namespace smartdds::xtypes
