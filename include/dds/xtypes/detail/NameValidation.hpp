// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace dds::xtypes::detail {
// ASCII case-insensitive matching for IDL names and standard language tokens.
// Preserve original spelling; bytes outside ASCII compare literally.
inline constexpr char ascii_lower(char c) noexcept {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
}
inline std::string ascii_fold(std::string_view s) {
    std::string result(s);
    for (auto& c : result) c = ascii_lower(c);
    return result;
}
inline bool ascii_iequals(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (ascii_lower(a[i]) != ascii_lower(b[i])) return false;
    return true;
}
// UTF-8 scalar validation; reject embedded NUL, overlong encodings,
// surrogate code points and values above U+10FFFF. Empty text is valid.
inline bool next_utf8_no_nul(std::string_view s,std::size_t& i,std::uint32_t& scalar) noexcept {
    if(i>=s.size())return false;
    const auto c = static_cast<unsigned char>(s[i++]);
    if (c == 0) return false;
    if (c < 0x80) {scalar=c;return true;}
    unsigned n, cp, minimum;
    if (c >= 0xc2 && c <= 0xdf) { n=1; cp=c&0x1f; minimum=0x80; }
    else if (c >= 0xe0 && c <= 0xef) { n=2; cp=c&0x0f; minimum=0x800; }
    else if (c >= 0xf0 && c <= 0xf4) { n=3; cp=c&0x07; minimum=0x10000; }
    else return false;
    if (n > s.size()-i) return false;
    while (n--) {
        const auto b=static_cast<unsigned char>(s[i++]);
        if ((b&0xc0)!=0x80) return false;
        cp=(cp<<6)|(b&0x3f);
    }
    if (cp<minimum || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff)) return false;
    scalar=cp;
    return true;
}
inline bool valid_utf8_no_nul(std::string_view s) noexcept {
    std::uint32_t scalar=0;
    for(std::size_t i=0;i<s.size();)if(!next_utf8_no_nul(s,i,scalar))return false;
    return true;
}
// Caller has checked scalar range and excluded surrogate code points.
inline void append_utf8_scalar(std::string& out,std::uint32_t cp) {
    if (cp<0x80) out.push_back(static_cast<char>(cp));
    else if (cp<0x800) {out.push_back(static_cast<char>(0xc0|(cp>>6)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
    else if (cp<0x10000) {out.push_back(static_cast<char>(0xe0|(cp>>12)));out.push_back(static_cast<char>(0x80|((cp>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
    else {out.push_back(static_cast<char>(0xf0|(cp>>18)));out.push_back(static_cast<char>(0x80|((cp>>12)&0x3f)));
        out.push_back(static_cast<char>(0x80|((cp>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
}
// UTF-16 scalar validation for resolved string constants. A surrogate pair
// is one scalar, isolated surrogates are invalid. Keep the existing local
// no-NUL policy; length bounds are checked separately in code units.
inline bool valid_utf16_no_nul(std::u16string_view s) noexcept {
    for (std::size_t i = 0; i < s.size();) {
        const auto c = s[i++];
        if (c == 0) return false;
        if (c >= 0xd800 && c <= 0xdbff) {
            if (i == s.size()) return false;
            const auto low = s[i++];
            if (low < 0xdc00 || low > 0xdfff) return false;
        } else if (c >= 0xdc00 && c <= 0xdfff) return false;
    }
    return true;
}
// Local complete-name profile: cap UTF-8 octets before wire conversion.
// IDL identifier grammar and scope resolution belong to the frontend.
inline constexpr std::size_t max_name_bytes = 256;
// AnnotationDescriptor lexical bounds are distinct from identifier syntax,
// parser source limits, and the CDR string length including its terminator.
inline constexpr std::size_t max_annotation_literal_bytes = 256;
inline constexpr std::size_t max_annotation_descriptor_entries = 1024;
inline bool valid_complete_name(std::string_view s) noexcept {
    return !s.empty() && s.size()<=max_name_bytes && valid_utf8_no_nul(s);
}
} // namespace dds::xtypes::detail
