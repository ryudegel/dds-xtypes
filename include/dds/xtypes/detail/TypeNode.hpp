#pragma once
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {
// Internal kind, not the public DynamicType API or a wire TypeIdentifier.
// Values follow DDS-XTypes 1.3 Annex B, including INT8 and UINT8.
enum class Kind : std::uint8_t {
    Boolean=0x01, Byte=0x02, Int16=0x03, Int32=0x04, Int64=0x05,
    UInt16=0x06, UInt32=0x07, UInt64=0x08, Float32=0x09, Float64=0x0A,
    Float128=0x0B, Int8=0x0C, UInt8=0x0D, Char8=0x10, Char16=0x11,
    String8=0x20, String16=0x21, Sequence=0x60, Array=0x61
};
constexpr bool is_primitive(Kind kind) noexcept {
    const auto k = static_cast<std::uint8_t>(kind);
    return (k >= 1 && k <= 0x0D) || k == 0x10 || k == 0x11;
}

class TypeNode final {
public:
    using Ref = std::shared_ptr<const TypeNode>;
    TypeNode(const TypeNode&) = delete;
    TypeNode& operator=(const TypeNode&) = delete;
    Kind kind() const noexcept { return kind_; }
    const std::vector<std::uint32_t>& bounds() const noexcept { return bounds_; }
    const Ref& element() const noexcept { return element_; }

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
    TypeNode(Kind kind, std::vector<std::uint32_t> bounds, Ref element)
        : kind_(kind), bounds_(std::move(bounds)), element_(std::move(element)) {}
    const Kind kind_;
    const std::vector<std::uint32_t> bounds_;
    const Ref element_;
};
} // namespace dds::xtypes::detail
