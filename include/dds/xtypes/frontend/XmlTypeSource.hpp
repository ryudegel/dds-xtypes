#pragma once
#include <dds/xtypes/detail/ExternalTypeSource.hpp>

namespace dds::xtypes::frontend {
// Optional local XML frontend. This preview supports the documented subset
// of XTypes 1.3 XML Type Representation; unsupported syntax fails closed.
// The caller explicitly configures ExternalTypeLoading with this backend.
// Construct the first instance on the main thread before starting workers
// for older libxml2 versions; process-global cleanup belongs to the application.
class XmlTypeSource final : public detail::ExternalTypeSource {
public:
    explicit XmlTypeSource(detail::AggregateExt default_ext=detail::AggregateExt::Appendable);
    std::vector<detail::TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& include_paths,
        const detail::ExternalTypeLimits& limits) const override;
    std::vector<detail::TypeRef> load_document(std::string_view document,const std::vector<std::string>& include_paths,
        const detail::ExternalTypeLimits& limits) const override;
private:
    detail::AggregateExt default_ext_;
};
} // namespace dds::xtypes::frontend
