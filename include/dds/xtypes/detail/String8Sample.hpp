#pragma once

#include "SampleStorageAllocator.hpp"
#include "TypeView.hpp"
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace dds::xtypes::detail {

struct String8SampleLimits {
    std::size_t octets=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

// Native UTF-8 String8 value. The immutable type keeps any borrowed default
// provenance alive. Public data reads return an independent string.
class String8Sample final {
    using Storage=std::basic_string<char,std::char_traits<char>,SampleStorageAllocator<char>>;

public:
    explicit String8Sample(TypeRef type,std::optional<std::string_view> initial={},String8SampleLimits limits={})
        : type_(std::move(type)),limit_(validated_limit(type_,limits)),default_(default_for(type_,limits.type_steps)),
          value_(SampleStorageAllocator<char>(limits.storage_bytes)) {
        assign(initial?*initial:require_default());
    }

    String8Sample(const String8Sample&)=delete;
    String8Sample& operator=(const String8Sample&)=delete;

    TypeRef model_type() const { return type_; }
    std::size_t size() const noexcept { return value_.size(); }
    std::string read() const { return std::string(value_.data(),value_.size()); }

    void assign(std::string_view input) {
        if (input.size()>limit_ || input.size()>value_.max_size())
            throw std::length_error("String8 sample octet limit");
        if (!valid_utf8_no_nul(input)) throw std::invalid_argument("String8 sample UTF-8");
        Storage candidate(value_.get_allocator());
        if (!input.empty()) candidate.assign(input.data(),input.size());
        value_.swap(candidate);
    }

    void clear() { assign(require_default()); }

private:
    static std::size_t validated_limit(const TypeRef& type,String8SampleLimits limits) {
        const VariableCollectionIndexLayout layout(type,0,limits.octets,limits.type_steps);
        if (layout.descriptor().kind()!=Kind::String8) throw std::invalid_argument("String8 sample type");
        return static_cast<std::size_t>(layout.element_limit());
    }

    static std::optional<std::string_view> default_for(const TypeRef& type,std::size_t steps) {
        const auto metadata=type.metadata();
        if (std::holds_alternative<AliasSpec>(type.spec()) && metadata && metadata->parts().defaults) {
            const auto selected=metadata->parts().defaults->lookup_alias(type.node(),steps);
            if (selected.kind==MemberDefaultKind::Unknown) return std::nullopt;
            if (selected.kind==MemberDefaultKind::AliasDefault)
                return std::string_view(std::get<std::string>(*selected.value));
        }
        return std::string_view{};
    }

    std::string_view require_default() const {
        if (!default_) throw std::domain_error("String8 sample default is unknown");
        return *default_;
    }

    TypeRef type_;
    std::size_t limit_;
    std::optional<std::string_view> default_;
    Storage value_;
};

} // namespace dds::xtypes::detail
