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

// 기존 문자열 표본과 NativeData가 공유하는 실제 저장/검증 연산.
// 소유자 allocator의 요청량은 old+candidate가 동시에 살아 있는 동안 합산된다.
template<class Char>
struct StringSampleStorage {
    static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
    using View=std::basic_string_view<Char>;
    using Value=std::basic_string<Char>;
    using Storage=std::basic_string<Char,std::char_traits<Char>,SampleStorageAllocator<Char>>;

    // 길이와 UTF 인코딩 검사 후 같은 allocator 후보를 준비하고 성공 시 교체한다.
    static void assign(Storage& storage,View input,std::size_t limit) {
        if (input.size()>limit || input.size()>storage.max_size())
            throw std::length_error("string sample unit limit");
        if constexpr (std::is_same_v<Char,char>) {
            if (!valid_utf8_no_nul(input)) throw std::invalid_argument("invalid string sample text");
        } else {
            if (!valid_utf16_no_nul(input)) throw std::invalid_argument("invalid string sample text");
        }
        Storage candidate(storage.get_allocator());
        if (!input.empty()) candidate.assign(input.data(),input.size());
        storage.swap(candidate);
    }

    // 기본값 view는 원본 불변 TypeRef가 보유한 metadata에 귀속된다.
    // ref steps를 사용해 상위 누적 작업량에도 소비를 반영할 수 있게 한다.
    static std::optional<View> default_for(const TypeRef& type,std::size_t& steps) {
        const auto metadata=type.metadata();
        if (std::holds_alternative<AliasSpec>(type.spec()) && metadata && metadata->parts().defaults) {
            const auto selected=metadata->parts().defaults->lookup_alias_with_budget(type.node(),steps);
            if (selected.kind==MemberDefaultKind::Unknown) return std::nullopt;
            if (selected.kind==MemberDefaultKind::AliasDefault)
                return View(std::get<Value>(*selected.value));
        }
        return View{};
    }
};

// 불변 타입이 기본값 view의 수명을 보장하며 읽기는 소유 값을 반환한다.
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
        : type_(std::move(type)),limit_(validated_limit(type_,limits)),default_(StringSampleStorage<Char>::default_for(type_,limits.type_steps)),
          value_(SampleStorageAllocator<Char>(limits.storage_bytes)) {
        assign(initial?*initial:require_default());
    }

    BasicStringSample(const BasicStringSample&)=delete;
    BasicStringSample& operator=(const BasicStringSample&)=delete;

    TypeRef model_type() const { return type_; }
    std::size_t size() const noexcept { return value_.size(); }
    Value read() const { return Value(value_.data(),value_.size()); }

    void assign(View input) {
        StringSampleStorage<Char>::assign(value_,input,limit_);
    }

    void clear() { assign(require_default()); }

private:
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
