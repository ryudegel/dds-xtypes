#pragma once
#include "TypeRef.hpp"
#include <atomic>
#include <memory>
#include <set>
#include <string>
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
public:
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
    static std::shared_ptr<const ExternalTypeSource>& slot() {
        static std::shared_ptr<const ExternalTypeSource> source;return source;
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
    template<class Acquire,class F> static std::vector<TypeRef> load(std::string_view input,std::size_t input_limit,
            const std::vector<std::string>& paths,const ExternalTypeLimits& limits,Acquire&& acquire,F&& invoke) {
        check_text(input,input_limit);check_paths(paths,limits);
        const auto source=acquire();
        if (!source) throw ExternalTypeSourceUnavailable();
        auto result=invoke(*source,input,paths,limits);
        if (result.size()>limits.type_count) throw std::length_error("external type count");
        // Borrow names from owning immutable handles. Validate the full
        // document before exposing even its first declaration.
        std::set<std::string_view> names;
        for (const auto& type:result) {
            if (!type) throw std::invalid_argument("nil loaded type");
            if (!names.insert(canonical_name(binding_name(type.spec()))).second)
                throw std::invalid_argument("duplicate loaded type name");
        }
        return result;
    }
public:
    // Configuration-only operation for the integrating frontend. The loader
    // is retained during calls; user code runs outside synchronization.
    // Header-only preview: registry is local to the linked C++ image, not a
    // promised cross-DSO ABI. The trusted loader must support concurrent use.
    static std::shared_ptr<const ExternalTypeSource> exchange_source(std::shared_ptr<const ExternalTypeSource> source) {
        return std::atomic_exchange(&slot(),std::move(source));
    }
    static std::vector<TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& paths={},
            const ExternalTypeLimits& limits={}) {
        return load(uri,limits.path_bytes,paths,limits,[]{return std::atomic_load(&slot());},
            [](const auto& source,auto input,const auto& includes,const auto& l){
            return source.load_uri(input,includes,l);});
    }
    static std::vector<TypeRef> load_document(std::string_view document,const std::vector<std::string>& paths={},
            const ExternalTypeLimits& limits={}) {
        return load(document,limits.source_bytes,paths,limits,[]{return std::atomic_load(&slot());},
            [](const auto& source,auto input,const auto& includes,const auto& l){
            return source.load_document(input,includes,l);});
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
    static TypeRef named(const std::vector<TypeRef>& types,std::string_view name) {
        const auto requested=canonical_name(name);
        for (const auto& type:types) if (canonical_name(binding_name(type.spec()))==requested) return type;
        throw std::out_of_range("type not found in document");
    }
    static TypeRef load_named_uri(std::string_view uri,std::string_view name,const std::vector<std::string>& paths={}) {
        (void)canonical_name(name);return named(load_uri(uri,paths),name);
    }
    static TypeRef load_named_document(std::string_view document,std::string_view name,const std::vector<std::string>& paths={}) {
        (void)canonical_name(name);return named(load_document(document,paths),name);
    }
};
} // namespace dds::xtypes::detail
