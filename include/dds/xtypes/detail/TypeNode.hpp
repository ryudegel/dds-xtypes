#pragma once
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {
// Internal kind, not the public DynamicType API or a wire TypeIdentifier.
// Values follow DDS-XTypes 1.3 Annex B, including INT8 and UINT8.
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

class TypeNode final {
public:
    using Ref = std::shared_ptr<const TypeNode>;
    TypeNode(const TypeNode&) = delete;
    TypeNode& operator=(const TypeNode&) = delete;
    Kind kind() const noexcept { return kind_; }
    const std::vector<std::uint32_t>& bounds() const noexcept { return bounds_; }
    const Ref& element() const noexcept { return element_; }

    const std::string& name() const noexcept { return name_; }
    const Ref& key() const noexcept { return key_; }
    const Ref& base() const noexcept { return base_; }
    const std::vector<EnumLiteral>& literals() const noexcept { return literals_; }
    const std::vector<BitFlag>& flags() const noexcept { return flags_; }
    std::uint32_t bit_bound() const noexcept { return bit_bound_; }
    Extensibility extensibility() const noexcept { return extensibility_; }

    static Ref resolve_alias(Ref type) {
        // Current factories can only refer to already immutable nodes: no cycles.
        while (type && type->kind() == Kind::Alias) type = type->base();
        return type;
    }
    static Ref alias(std::string name, Ref base) {
        if (name.empty() || !base) throw std::invalid_argument("invalid alias");
        return Ref(new TypeNode(Kind::Alias, {}, {}, std::move(name), {}, std::move(base)));
    }
    static Ref map(Ref key, Ref element, std::uint32_t bound = 0) {
        const auto resolved = resolve_alias(key);
        if (!element || !resolved || !portable_map_key(resolved->kind()))
            throw std::invalid_argument("unsupported map key or missing element");
        return Ref(new TypeNode(Kind::Map, {bound}, std::move(element), {}, std::move(key)));
    }
    static Ref enumeration(std::string name, std::uint32_t bit_bound,
                           Extensibility ext, std::vector<EnumLiteral> literals) {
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
        return Ref(new TypeNode(Kind::Enum, {}, {}, std::move(name), {}, {},
                                bit_bound, ext, std::move(literals)));
    }
    static Ref bitmask(std::string name, std::uint32_t bit_bound,
                       Extensibility ext, std::vector<BitFlag> flags) {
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
        return Ref(new TypeNode(Kind::Bitmask, {}, {}, std::move(name), {}, {},
                                bit_bound, ext, {}, std::move(flags)));
    }
    static Ref primitive(Kind kind) {
        if (!is_primitive(kind)) throw std::invalid_argument("not a primitive");
        return Ref(new TypeNode(kind, {}, {}));
    }
    // Zero encodes an unbounded string/sequence in this internal model.
    static Ref string(Kind kind, std::uint32_t bound = 0) {
        if (kind != Kind::String8 && kind != Kind::String16)
            throw std::invalid_argument("not a string kind");
        return Ref(new TypeNode(kind, {bound}, primitive(
            kind == Kind::String8 ? Kind::Char8 : Kind::Char16)));
    }
    static Ref sequence(Ref element, std::uint32_t bound = 0) {
        if (!element) throw std::invalid_argument("missing sequence element");
        return Ref(new TypeNode(Kind::Sequence, {bound}, std::move(element)));
    }
    static Ref array(Ref element, std::vector<std::uint32_t> bounds) {
        if (!element || bounds.empty()) throw std::invalid_argument("invalid array");
        for (auto n : bounds)
            if (n == 0) throw std::invalid_argument("zero array dimension");
        return Ref(new TypeNode(Kind::Array, std::move(bounds), std::move(element)));
    }
    // Local storage planning only; overflow is not a wire/type validity rule.
    std::uint64_t array_extent() const {
        if (kind_ != Kind::Array) throw std::logic_error("not an array");
        std::uint64_t count = 1;
        for (auto n : bounds_) {
            if (count > (std::numeric_limits<std::uint64_t>::max)() / n)
                throw std::overflow_error("array extent overflow");
            count *= n;
        }
        return count;
    }
private:
    static bool valid_ext(Extensibility ext) noexcept {
        return ext == Extensibility::Final || ext == Extensibility::Appendable;
    }
    static bool portable_map_key(Kind k) noexcept {
        switch (k) {
            case Kind::Int8: case Kind::Int16: case Kind::Int32: case Kind::Int64:
            case Kind::UInt8: case Kind::UInt16: case Kind::UInt32: case Kind::UInt64:
            case Kind::String8: case Kind::String16: return true;
            default: return false;
        }
    }
    TypeNode(Kind kind, std::vector<std::uint32_t> bounds, Ref element,
             std::string name = {}, Ref key = {}, Ref base = {},
             std::uint32_t bit_bound = 0, Extensibility ext = Extensibility::Final,
             std::vector<EnumLiteral> literals = {}, std::vector<BitFlag> flags = {})
        : kind_(kind), bounds_(std::move(bounds)), element_(std::move(element)),
          name_(std::move(name)), key_(std::move(key)), base_(std::move(base)),
          bit_bound_(bit_bound), extensibility_(ext), literals_(std::move(literals)), flags_(std::move(flags)) {}
    const Kind kind_;
    const std::vector<std::uint32_t> bounds_;
    const Ref element_;
    const std::string name_;
    const Ref key_;
    const Ref base_;
    const std::uint32_t bit_bound_;
    // Applicable only to Enum/Bitmask in this checkpoint.
    const Extensibility extensibility_;
    const std::vector<EnumLiteral> literals_;
    const std::vector<BitFlag> flags_;
};
} // namespace dds::xtypes::detail
