#pragma once

#include "SampleStorageAllocator.hpp"
#include "TypeView.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

namespace dds::xtypes::detail {

struct Int32MapLimits {
    std::size_t entries=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

class Int32MapSample final {
    struct Owner {};
    struct Entry { std::uint64_t serial; std::int32_t value; };
    using Item=std::pair<const std::int32_t,Entry>;
    using Entries=std::map<std::int32_t,Entry,std::less<std::int32_t>,SampleStorageAllocator<Item>>;

public:
    class EntryHandle final {
    private:
        friend class Int32MapSample;
        EntryHandle(const std::shared_ptr<const Owner>& owner,std::int32_t key,std::uint64_t serial) noexcept
            : owner_(owner),key_(key),serial_(serial) {}

        std::weak_ptr<const Owner> owner_;
        std::int32_t key_;
        std::uint64_t serial_;
    };

    explicit Int32MapSample(TypeRef type,Int32MapLimits limits={})
        : type_(std::move(type)),limit_(validated_limit(type_,limits)),owner_(std::make_shared<const Owner>()),
          entries_(std::less<std::int32_t>{},SampleStorageAllocator<Item>(limits.storage_bytes)) {}

    Int32MapSample(const Int32MapSample&)=delete;
    Int32MapSample& operator=(const Int32MapSample&)=delete;

    TypeRef model_type() const { return type_; }
    std::size_t size() const noexcept { return entries_.size(); }

    std::optional<EntryHandle> find(std::int32_t key) const {
        const auto found=entries_.find(key);
        if (found==entries_.end()) return std::nullopt;
        return EntryHandle(owner_,found->first,found->second.serial);
    }

    EntryHandle insert(std::int32_t key,std::int32_t value) {
        const auto hint=entries_.lower_bound(key);
        if (hint!=entries_.end() && hint->first==key) throw std::invalid_argument("duplicate Int32 map key");
        if (entries_.size()>=limit_ || entries_.size()>=entries_.max_size())
            throw std::length_error("Int32 map element limit");
        if (last_serial_==(std::numeric_limits<std::uint64_t>::max)())
            throw std::length_error("Int32 map entry serial");
        const auto serial=last_serial_+1;
        const auto added=entries_.emplace_hint(hint,key,Entry{serial,value});
        last_serial_=serial;
        return EntryHandle(owner_,added->first,serial);
    }

    std::int32_t read(const EntryHandle& handle) const {
        return checked_entry(entries_,owner_,handle)->second.value;
    }
    void write(const EntryHandle& handle,std::int32_t value) {
        checked_entry(entries_,owner_,handle)->second.value=value;
    }
    void erase(const EntryHandle& handle) {
        entries_.erase(checked_entry(entries_,owner_,handle));
    }

private:
    static std::size_t validated_limit(const TypeRef& type,Int32MapLimits limits) {
        const VariableCollectionIndexLayout layout(type,0,limits.entries,limits.type_steps);
        const auto descriptor=layout.descriptor();
        if (descriptor.kind()!=Kind::Map ||
                TypeView(descriptor.key_element_type().resolve_alias(limits.type_steps)).get_kind()!=Kind::Int32 ||
                TypeView(descriptor.element_type().resolve_alias(limits.type_steps)).get_kind()!=Kind::Int32)
            throw std::invalid_argument("Int32 map key and value types required");
        return static_cast<std::size_t>(layout.element_limit());
    }

    template<class Map>
    static auto checked_entry(Map& entries,const std::shared_ptr<const Owner>& owner,
                              const EntryHandle& handle) -> decltype(entries.begin()) {
        if (handle.owner_.lock()!=owner) throw std::invalid_argument("Int32 map handle owner");
        const auto found=entries.find(handle.key_);
        if (found==entries.end() || found->second.serial!=handle.serial_)
            throw std::out_of_range("Int32 map stale handle");
        return found;
    }

    TypeRef type_;
    std::size_t limit_;
    std::shared_ptr<const Owner> owner_;
    Entries entries_;
    std::uint64_t last_serial_=0;
};

} // namespace dds::xtypes::detail
