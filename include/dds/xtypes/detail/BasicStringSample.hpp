#pragma once

#include "SampleStorageAllocator.hpp"
#include "TypeView.hpp"
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace dds::xtypes::detail {

struct String8SampleLimits {
    std::size_t octets=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

struct String16SampleLimits {
    std::size_t code_units=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

// The immutable type keeps any borrowed default alive. Reads return owned data.
template<class Char,class Limits>
class BasicStringSample final {
    static constexpr bool narrow=std::is_same_v<Char,char>;
    static_assert((narrow && std::is_same_v<Limits,String8SampleLimits>) ||
                  (std::is_same_v<Char,char16_t> && std::is_same_v<Limits,String16SampleLimits>),
                  "Native string sample supports String8 and String16.");
    using View=std::basic_string_view<Char>;
    using Value=std::basic_string<Char>;
    using Storage=std::basic_string<Char,std::char_traits<Char>,SampleStorageAllocator<Char>>;

public:
    explicit BasicStringSample(TypeRef type,std::optional<View> initial={},Limits limits={})
        : type_(std::move(type)),limit_(validated_limit(type_,limits)),default_(default_for(type_,limits.type_steps)),
          value_(SampleStorageAllocator<Char>(limits.storage_bytes)) {
        assign(initial?*initial:require_default());
    }

    BasicStringSample(const BasicStringSample&)=delete;
    BasicStringSample& operator=(const BasicStringSample&)=delete;

    TypeRef model_type() const { return type_; }
    std::size_t size() const noexcept { return value_.size(); }
    Value read() const { return Value(value_.data(),value_.size()); }

    void assign(View input) {
        if (input.size()>limit_ || input.size()>value_.max_size())
            throw std::length_error("string sample unit limit");
        if (!valid_text(input)) throw std::invalid_argument("invalid string sample text");
        Storage candidate(value_.get_allocator());
        if (!input.empty()) candidate.assign(input.data(),input.size());
        value_.swap(candidate);
    }

    void clear() { assign(require_default()); }

private:
    static bool valid_text(View input) noexcept {
        if constexpr (narrow) return valid_utf8_no_nul(input);
        else return valid_utf16_no_nul(input);
    }

    static std::size_t max_units(const Limits& limits) noexcept {
        if constexpr (narrow) return limits.octets;
        else return limits.code_units;
    }

    static std::size_t validated_limit(const TypeRef& type,Limits limits) {
        const VariableCollectionIndexLayout layout(type,0,max_units(limits),limits.type_steps);
        if (layout.descriptor().kind()!=(narrow?Kind::String8:Kind::String16))
            throw std::invalid_argument("string sample type");
        return static_cast<std::size_t>(layout.element_limit());
    }

    static std::optional<View> default_for(const TypeRef& type,std::size_t steps) {
        const auto metadata=type.metadata();
        if (std::holds_alternative<AliasSpec>(type.spec()) && metadata && metadata->parts().defaults) {
            const auto selected=metadata->parts().defaults->lookup_alias(type.node(),steps);
            if (selected.kind==MemberDefaultKind::Unknown) return std::nullopt;
            if (selected.kind==MemberDefaultKind::AliasDefault)
                return View(std::get<Value>(*selected.value));
        }
        return View{};
    }

    View require_default() const {
        if (!default_) throw std::domain_error("string sample default is unknown");
        return *default_;
    }

    TypeRef type_;
    std::size_t limit_;
    std::optional<View> default_;
    Storage value_;
};

} // namespace dds::xtypes::detail
