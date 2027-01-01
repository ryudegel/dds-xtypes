// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeRef.hpp"
#include "OperationBudget.hpp"
#include <mutex>
#include <memory>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace dds::xtypes::detail {
// Trusted frontend integration contract, not a parser or public DDS ABI.
// The loader owns URI resolution, include processing, parsing and source
// validation; it must return complete immutable named declarations in
// document order. It must not publish a partially parsed document.
struct ExternalTypeLimits {
    std::size_t source_bytes=16u*1024u*1024u;
    std::size_t path_bytes=4096;
    std::size_t include_count=256;
    std::size_t type_count=4096;
};
class ExternalTypeSource {
protected:
    ExternalTypeSource() noexcept=default;
public:
    ExternalTypeSource(const ExternalTypeSource&)=delete;
    ExternalTypeSource& operator=(const ExternalTypeSource&)=delete;
    virtual ~ExternalTypeSource()=default;
    virtual std::vector<TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& include_paths,
        const ExternalTypeLimits& limits) const=0;
    virtual std::vector<TypeRef> load_document(std::string_view document,const std::vector<std::string>& include_paths,
        const ExternalTypeLimits& limits) const=0;
};
class ExternalTypeSourceUnavailable : public std::logic_error {
public:
    ExternalTypeSourceUnavailable():std::logic_error("external type frontend not configured") {}
};
class ExternalTypeLoading final {
    // Legacy installation only. Never invoke a provider or release its last
    // reference while locked. Parser-injected calls bypass this state entirely.
    struct CompatibilitySource {
        std::mutex lock;
        std::shared_ptr<const ExternalTypeSource> provider;
    };
    static CompatibilitySource& compatibility() {
        static CompatibilitySource source;
        return source;
    }
    static std::shared_ptr<const ExternalTypeSource>& local_source() {
        static thread_local std::shared_ptr<const ExternalTypeSource> source;
        return source;
    }
    static std::shared_ptr<const ExternalTypeSource> acquire_source() {
        if(local_source())return local_source();
        auto& source=compatibility();
        std::lock_guard<std::mutex> guard(source.lock);
        return source.provider;
    }
    static void check_text(std::string_view text,std::size_t limit) {
        if (text.size()>limit) throw std::length_error("external type input limit");
        if (text.empty() || !valid_utf8_no_nul(text)) throw std::invalid_argument("external type input");
    }
    static std::string_view canonical_name(std::string_view name) {
        // Both resolved native names and absolute IDL names can identify
        // the same declaration; do not fold case or match a suffix.
        if (name.substr(0,2)=="::") name.remove_prefix(2);
        if (!valid_complete_name(name) || name.substr(0,2)=="::")
            throw std::invalid_argument("external type name");
        return name;
    }
    static void check_paths(const std::vector<std::string>& paths,const ExternalTypeLimits& limits) {
        if (paths.size()>limits.include_count) throw std::length_error("external type include count");
        for (const auto& path:paths) check_text(path,limits.path_bytes);
    }
    static void validate_loaded_types(const std::vector<TypeRef>& result);
    static std::size_t find_named(const std::vector<TypeRef>& types,std::string_view name);
    static std::size_t find_named(const std::vector<TypeRef>& types,std::string_view name,OperationBudget* budget);
    template<class Acquire,class F> static std::vector<TypeRef> load(std::string_view input,std::size_t input_limit,
            const std::vector<std::string>& paths,const ExternalTypeLimits& limits,Acquire&& acquire,F&& invoke) {
        check_text(input,input_limit);check_paths(paths,limits);
        const auto source=acquire();
        if (!source) throw ExternalTypeSourceUnavailable();
        auto result=invoke(*source,input,paths,limits);
        if (result.size()>limits.type_count) throw std::length_error("external type count");
        validate_loaded_types(result);
        return result;
    }
public:
    // Stack-bound overrides never exchange the process-wide compatibility provider.
    class ScopedSource {
        std::shared_ptr<const ExternalTypeSource> previous_;
    protected:
        explicit ScopedSource(std::shared_ptr<const ExternalTypeSource> source) {
            if(!source)throw std::invalid_argument("empty type source");
            previous_=std::move(local_source());
            local_source()=std::move(source);
        }
        ~ScopedSource(){local_source()=std::move(previous_);}
        ScopedSource(const ScopedSource&)=delete;
        ScopedSource& operator=(const ScopedSource&)=delete;
    };
    // Configuration-only operation for the integrating frontend. The loader
    // is retained during calls; user code runs outside synchronization.
    // Compatibility slot remains local to the linked C++ image, not a
    // promised cross-DSO ABI. The trusted loader must support concurrent use.
    static std::shared_ptr<const ExternalTypeSource> exchange_source(std::shared_ptr<const ExternalTypeSource> source) {
        auto& state=compatibility();
        std::lock_guard<std::mutex> guard(state.lock);
        state.provider.swap(source);
        return source;
    }
    static std::vector<TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& paths={},
            const ExternalTypeLimits& limits={}) {
        return load_uri_from(acquire_source(),uri,paths,limits);
    }
    static std::vector<TypeRef> load_document(std::string_view document,const std::vector<std::string>& paths={},
            const ExternalTypeLimits& limits={}) {
        return load_document_from(acquire_source(),document,paths,limits);
    }
    // Explicit ownership for old provider callers that cannot yet use the
    // injected TypeParser contract. Never consult or mutate the global slot.
    // The old provider's independent-snapshot/name policy remains unchanged.
    static std::vector<TypeRef> load_uri_from(std::shared_ptr<const ExternalTypeSource> provider,
            std::string_view uri,const std::vector<std::string>& paths={},const ExternalTypeLimits& limits={}) {
        return load(uri,limits.path_bytes,paths,limits,[&]{return std::move(provider);},
            [](const auto& source,auto input,const auto& includes,const auto& l){
                return source.load_uri(input,includes,l);});
    }
    static std::vector<TypeRef> load_document_from(std::shared_ptr<const ExternalTypeSource> provider,
            std::string_view document,const std::vector<std::string>& paths={},const ExternalTypeLimits& limits={}) {
        return load(document,limits.source_bytes,paths,limits,[&]{return std::move(provider);},
            [](const auto& source,auto input,const auto& includes,const auto& l){
                return source.load_document(input,includes,l);});
    }
    static TypeRef first(const std::vector<TypeRef>& types) {
        if (types.empty()) throw std::out_of_range("empty type document");
        return types.front();
    }
    // Consumed provider results can transfer the owning reference without
    // a redundant arena/metadata reference-count increment.
    static TypeRef take_first(std::vector<TypeRef>&& types) {
        if (types.empty()) throw std::out_of_range("empty type document");
        return std::move(types.front());
    }
    static TypeRef named(const std::vector<TypeRef>& types,std::string_view name) {
        return types[find_named(types,name)];
    }
    static TypeRef take_named(std::vector<TypeRef>&& types,std::string_view name) {
        return std::move(types[find_named(types,name)]);
    }
    // Explicit parser path: debit traversal/comparison before moving the result.
    // On failure neither the selected output nor the input vector is modified.
    static Status take_named(std::vector<TypeRef>&& types,std::string_view name,
                             OperationBudget& budget,TypeRef& out) noexcept;
    static TypeRef load_named_uri(std::string_view uri,std::string_view name,const std::vector<std::string>& paths={}) {
        (void)canonical_name(name);
        auto types=load_uri(uri,paths);return std::move(types[find_named(types,name)]);
    }
    static TypeRef load_named_document(std::string_view document,std::string_view name,const std::vector<std::string>& paths={}) {
        (void)canonical_name(name);
        auto types=load_document(document,paths);return std::move(types[find_named(types,name)]);
    }
};
} // namespace dds::xtypes::detail
