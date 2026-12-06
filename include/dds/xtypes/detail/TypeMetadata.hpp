#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace dds::xtypes::detail {
enum class Kind : std::uint8_t {
    Boolean=0x01, Byte=0x02, Int16=0x03, Int32=0x04, Int64=0x05,
    UInt16=0x06, UInt32=0x07, UInt64=0x08, Float32=0x09, Float64=0x0A,
    Float128=0x0B, Int8=0x0C, UInt8=0x0D, Char8=0x10, Char16=0x11,
    String8=0x20, String16=0x21, Alias=0x30, Enum=0x40, Bitmask=0x41,
    Sequence=0x60, Array=0x61, Map=0x62
};
constexpr bool is_primitive(Kind kind) noexcept {
    const auto k = static_cast<std::uint8_t>(kind);
    return (k >= 1 && k <= 0x0D) || k == 0x10 || k == 0x11;
}

// Explicit metadata only; parser-level identifier and annotation rules are separate.
enum class Extensibility { Final, Appendable };
struct EnumLiteral { std::string name; std::int32_t value; bool is_default = false; };
struct BitFlag { std::string name; std::uint32_t position; };

inline bool valid_ext(Extensibility ext) noexcept {
    return ext == Extensibility::Final || ext == Extensibility::Appendable;
}
inline void validate_enum(const std::string& name, std::uint32_t bit_bound,
                          Extensibility ext, const std::vector<EnumLiteral>& literals) {
        if (name.empty() || bit_bound == 0 || bit_bound > 32 || literals.empty() || !valid_ext(ext))
            throw std::invalid_argument("invalid enum descriptor");
        std::unordered_set<std::string> names;
        std::unordered_set<std::int32_t> values;
        bool seen_default = false;
        for (const auto& l : literals) {
            if (l.name.empty() || !names.insert(l.name).second || !values.insert(l.value).second ||
                (l.is_default && seen_default))
                throw std::invalid_argument("invalid enum literal");
            seen_default = seen_default || l.is_default;
        }
        // Literal/bit_bound range policy remains a separate semantic gate.
}
inline void validate_bitmask(const std::string& name, std::uint32_t bit_bound,
                             Extensibility ext, const std::vector<BitFlag>& flags) {
        if (name.empty() || bit_bound == 0 || bit_bound > 64 || !valid_ext(ext))
            throw std::invalid_argument("invalid bitmask descriptor");
        std::unordered_set<std::string> names;
        std::uint64_t positions = 0;
        for (const auto& f : flags) {
            if (f.position >= bit_bound || f.name.empty() || !names.insert(f.name).second)
                throw std::invalid_argument("invalid bit flag");
            const auto bit = std::uint64_t{1} << f.position;
            if (positions & bit) throw std::invalid_argument("duplicate bit position");
            positions |= bit;
        }
}
} // namespace dds::xtypes::detail
