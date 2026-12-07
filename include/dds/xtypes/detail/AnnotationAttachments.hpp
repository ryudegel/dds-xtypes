#pragma once
#include "Annotation.hpp"
#include <map>
#include <tuple>

namespace dds::xtypes::detail {
// Local declaration sites, not wire member IDs. Inherited members are
// addressed at their original declaring node.
enum class AnnotationSiteKind {
    Type, StructMember, UnionBranch, Discriminator, CollectionElement,
    MapKey, AliasBase, EnumLiteral, BitFlag, Bitfield
};
struct AnnotationSite {
    NodeId node;
    AnnotationSiteKind kind;
    std::size_t index = 0;
    bool operator<(const AnnotationSite& other) const noexcept {
        return std::tie(node,kind,index)<std::tie(other.node,other.kind,other.index);
    }
};
inline void validate_annotation_site(const TypeArena& arena, AnnotationSite site) {
    const auto& spec=arena.at(site.node);
    bool ok=false;
    switch(site.kind) {
    case AnnotationSiteKind::Type: ok=site.index==0; break;
    case AnnotationSiteKind::StructMember:
        if (const auto* s=std::get_if<StructSpec>(&spec)) ok=site.index<s->members.size();
        break;
    case AnnotationSiteKind::UnionBranch:
        if (const auto* u=std::get_if<UnionSpec>(&spec)) ok=site.index<u->branches.size();
        break;
    case AnnotationSiteKind::Discriminator:
        ok=site.index==0 && std::holds_alternative<UnionSpec>(spec); break;
    case AnnotationSiteKind::CollectionElement:
        ok=site.index==0 && (std::holds_alternative<ArraySpec>(spec) ||
            std::holds_alternative<SequenceSpec>(spec) || std::holds_alternative<MapSpec>(spec)); break;
    case AnnotationSiteKind::MapKey:
        ok=site.index==0 && std::holds_alternative<MapSpec>(spec); break;
    case AnnotationSiteKind::AliasBase:
        ok=site.index==0 && std::holds_alternative<AliasSpec>(spec); break;
    case AnnotationSiteKind::EnumLiteral:
        if (const auto* e=std::get_if<EnumSpec>(&spec)) ok=site.index<e->literals.size();
        break;
    case AnnotationSiteKind::BitFlag:
        if (const auto* b=std::get_if<BitmaskSpec>(&spec)) ok=site.index<b->flags.size();
        break;
    case AnnotationSiteKind::Bitfield:
        if (const auto* b=std::get_if<BitsetSpec>(&spec)) ok=site.index<b->fields.size();
        break;
    }
    if (!ok) throw std::invalid_argument("invalid annotation site");
}
struct AppliedAnnotation {
    std::shared_ptr<const AnnotationDeclaration> declaration;
    std::vector<AnnotationValue> values;
};
struct AttachmentLimits {
    std::size_t applications=100000;
    std::size_t parameters=1000000;
    std::size_t value_bytes=64u*1024u*1024u;
};
// Separate immutable metadata snapshot. No reverse ownership from TypeArena.
class AnnotationAttachments final {
public:
    using Ref=std::shared_ptr<const AnnotationAttachments>;
    using List=std::vector<AppliedAnnotation>;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    template<class Visitor> void visit_applications(Visitor&& visitor) const {
        for (const auto& entry : entries_)
            for (const auto& applied : entry.second) visitor(entry.first, applied);
    }
    const List& at(AnnotationSite site) const {
        validate_annotation_site(*arena_,site);
        const auto it=entries_.find(site);
        static const List empty;
        return it==entries_.end()?empty:it->second;
    }
private:
    friend class AnnotationAttachmentBuilder;
    using Entries=std::map<AnnotationSite,List>;
    AnnotationAttachments(TypeArena::Ref arena, Entries entries)
        : arena_(std::move(arena)),entries_(std::move(entries)) {}
    const TypeArena::Ref arena_;
    const Entries entries_;
};
class AnnotationAttachmentBuilder final {
public:
    explicit AnnotationAttachmentBuilder(TypeArena::Ref arena, AttachmentLimits limits={})
        : arena_(std::move(arena)),remaining_(limits) {
        if (!arena_) throw std::invalid_argument("null annotation target arena");
    }
    AnnotationAttachmentBuilder(const AnnotationAttachmentBuilder&)=delete;
    AnnotationAttachmentBuilder& operator=(const AnnotationAttachmentBuilder&)=delete;
    // Resolved custom metadata only. Built-in semantics belong to the frontend;
    // this operation cannot change TypeArena flags.
    void add_custom(AnnotationSite site, std::shared_ptr<const AnnotationDeclaration> declaration,
                    const std::vector<AnnotationArgument>& arguments={},
                    AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply(arguments,policy);});
    }
    void add_custom_named(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
        const std::vector<NamedAnnotationArgument>& arguments,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply_named(arguments,policy);});
    }
    void add_custom_bare(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply_bare(policy);});
    }
    void add_custom_positional(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,
        const AnnotationValue& value,AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) {
        add_custom_impl(site,std::move(declaration),[&](const AnnotationDeclaration& d){return d.apply_positional(value,policy);});
    }
private:
    template<class Apply>
    void add_custom_impl(AnnotationSite site,std::shared_ptr<const AnnotationDeclaration> declaration,Apply apply) {
        validate_annotation_site(*arena_,site);
        if (!declaration) throw std::invalid_argument("null annotation declaration");
        auto budget=remaining_;
        debit(budget.applications,1);
        debit(budget.parameters,declaration->parameters().size());
        auto values=apply(*declaration);
        // Declaration-local limits bound temporary apply() allocations; the
        // cumulative limits below bound retained logical values, not RSS.
        for (const auto& value:values) {
            if (const auto* s=std::get_if<std::string>(&value)) debit(budget.value_bytes,s->size());
            else if (const auto* w=std::get_if<std::u16string>(&value)) {
                if (w->size()>budget.value_bytes/2) throw std::length_error("attachment value budget");
                debit(budget.value_bytes,w->size()*2);
            } else debit(budget.value_bytes,16);
        }
        AppliedAnnotation item{std::move(declaration),std::move(values)};
        static_assert(std::is_nothrow_move_constructible_v<AppliedAnnotation>);
        auto it=entries_.find(site);
        if (it==entries_.end()) {
            AnnotationAttachments::List list;
            list.push_back(std::move(item));
            entries_.emplace(site,std::move(list));
        } else it->second.push_back(std::move(item));
        remaining_=budget;
    }
public:
    AnnotationAttachments::Ref freeze() const {
        AnnotationAttachments::Entries snapshot;
        for (const auto& entry : entries_) {
            AnnotationAttachments::List list;
            list.reserve(entry.second.size());
            for (const auto& applied : entry.second) {
                AppliedAnnotation copy{applied.declaration,{}};
                copy.values.reserve(applied.values.size());
                for (const auto& value : applied.values)
                    copy.values.push_back(clone_annotation_value(value));
                list.push_back(std::move(copy));
            }
            snapshot.emplace(entry.first,std::move(list));
        }
        return AnnotationAttachments::Ref(new AnnotationAttachments(arena_,std::move(snapshot)));
    }
private:
    static void debit(std::size_t& remaining,std::size_t n) {
        if (n>remaining) throw std::length_error("annotation attachment budget");
        remaining-=n;
    }
    const TypeArena::Ref arena_;
    AttachmentLimits remaining_;
    AnnotationAttachments::Entries entries_;
};
} // namespace dds::xtypes::detail
