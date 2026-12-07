#pragma once
#include "AnnotationAttachments.hpp"
#include "BuiltinDetails.hpp"
#include "BuiltinResolver.hpp"

namespace dds::xtypes::detail {
struct BuiltinSiteLimits {
    std::size_t sites = 100000;
    std::size_t applications = 1000000;
    std::size_t text_bytes = 64u * 1024u * 1024u;
};
// Sparse resolved source metadata. The arena is still the only type owner.
// Sites use the same local declaration indices as custom annotations.
class BuiltinSiteDetails final {
public:
    using Ref = std::shared_ptr<const BuiltinSiteDetails>;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    template<class Visitor> void visit_text(Visitor&& v) const {
        for (const auto& e:text_) v(e.first,e.second);
    }
    template<class Visitor> void visit_enums(Visitor&& v) const {
        for (const auto& e:enums_) v(e.first,e.second);
    }
    const BuiltinTextDetails* text_at(AnnotationSite site) const {
        validate_annotation_site(*arena_, site);
        const auto it = text_.find(site);
        return it == text_.end() ? nullptr : &it->second;
    }
    AnnotationSetting<bool> enum_setting(NodeId id) const {
        if (!std::holds_alternative<EnumSpec>(arena_->at(id)))
            throw std::invalid_argument("enum name policy requires enum");
        const auto it = enums_.find(id);
        return it == enums_.end() ? AnnotationSetting<bool>{} : it->second;
    }
    EnumLiteralNamePolicy enum_policy(NodeId id) const {
        const auto setting = enum_setting(id);
        return {setting.present() ? std::optional<bool>{setting.resolve(false, true)} : std::nullopt};
    }
private:
    friend class BuiltinSiteBuilder;
    using Text = std::map<AnnotationSite, BuiltinTextDetails>;
    using Enums = std::map<NodeId, AnnotationSetting<bool>>;
    BuiltinSiteDetails(TypeArena::Ref arena, Text text, Enums enums)
        : arena_(std::move(arena)), text_(std::move(text)), enums_(std::move(enums)) {}
    const TypeArena::Ref arena_;
    const Text text_;
    const Enums enums_;
};
class BuiltinSiteBuilder final {
public:
    explicit BuiltinSiteBuilder(TypeArena::Ref arena, BuiltinSiteLimits limits = {})
        : arena_(std::move(arena)), remaining_(limits) {
        if (!arena_) throw std::invalid_argument("null builtin metadata arena");
    }
    BuiltinSiteBuilder(const BuiltinSiteBuilder&) = delete;
    BuiltinSiteBuilder& operator=(const BuiltinSiteBuilder&) = delete;
    // One complete text snapshot per site. Frontend owns annotation applicability
    // beyond the generic site check, including declaration/file-level syntax.
    void add_text(AnnotationSite site, const BuiltinTextDetails& details) {
        validate_annotation_site(*arena_, site);
        if (text_.count(site)) throw std::invalid_argument("duplicate builtin text site");
        if (!details.unit() && details.verbatim().empty())
            throw std::invalid_argument("empty builtin text site");
        auto budget = remaining_;
        debit(budget.sites, 1);
        debit(budget.applications, details.verbatim().size());
        if (details.unit()) {
            debit(budget.applications, 1);
            debit(budget.text_bytes, details.unit()->size());
        }
        for (const auto& v : details.verbatim()) {
            debit(budget.text_bytes, v.text.size());
            debit(budget.text_bytes, v.language.size());
        }
        text_.emplace(site, details);
        remaining_ = budget;
    }
    // Preserve omission, bare true and explicit true/false. Omission needs
    // no entry, so setting it is a validated no-op, not an overwrite.
    void add_enum_setting(NodeId id, AnnotationSetting<bool> setting) {
        if (!std::holds_alternative<EnumSpec>(arena_->at(id)))
            throw std::invalid_argument("enum name policy requires enum");
        if (enums_.count(id)) throw std::invalid_argument("duplicate enum name policy");
        if (!setting.present()) return;
        auto budget = remaining_;
        debit(budget.sites, 1);
        debit(budget.applications, 1);
        enums_.emplace(id, std::move(setting));
        remaining_ = budget;
    }
    BuiltinSiteDetails::Ref freeze() const {
        return BuiltinSiteDetails::Ref(new BuiltinSiteDetails(arena_, text_, enums_));
    }
private:
    static void debit(std::size_t& remaining, std::size_t amount) {
        if (amount > remaining) throw std::length_error("builtin site metadata budget");
        remaining -= amount;
    }
    const TypeArena::Ref arena_;
    BuiltinSiteLimits remaining_;
    BuiltinSiteDetails::Text text_;
    BuiltinSiteDetails::Enums enums_;
};
} // namespace dds::xtypes::detail
