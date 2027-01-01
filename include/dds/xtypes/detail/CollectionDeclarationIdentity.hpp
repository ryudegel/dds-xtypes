// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "TypeArena.hpp"
#include "OperationBudget.hpp"
#include <map>
#include <new>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Transient validation/view value, not a second immutable metadata owner.
struct CollectionIdentityEntry {
    NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};

// Sparse retained records. Every stored record requires a TypeObject;
// an empty stored name represents an explicitly anonymous nonplain form.
// No record means infer eligibility from semantics, NOT proof of plainness.
class CollectionDeclarationIdentity final {
public:
    using Ref=std::shared_ptr<const CollectionDeclarationIdentity>;
    using Names=std::map<NodeId,std::string>;
    struct RetainedFormsTag {};

    // Legacy named-only import contract: empty names remain invalid.
    CollectionDeclarationIdentity(TypeArena::Ref arena,Names names,
            std::size_t count_limit,std::size_t name_bytes)
        : arena_(std::move(arena)),names_(std::move(names)) {
        validate(count_limit,name_bytes,false);
    }
    // Explicit forms from native declarations or received Complete collection objects.
    CollectionDeclarationIdentity(TypeArena::Ref arena,Names forms,
            std::size_t count_limit,std::size_t name_bytes,RetainedFormsTag)
        : arena_(std::move(arena)),names_(std::move(forms)) {
        validate(count_limit,name_bytes,true);
    }

    static bool is_collection(const TypeSpec& shape) noexcept {
        return std::holds_alternative<SequenceSpec>(shape) ||
               std::holds_alternative<ArraySpec>(shape) ||
               std::holds_alternative<MapSpec>(shape);
    }
    static void require_collection(const TypeSpec& shape) {
        if (!is_collection(shape)) throw std::invalid_argument("collection identity node");
    }
    static void require_name(std::string_view name) {
        if (!valid_complete_name(name))
            throw std::invalid_argument("collection declaration name");
    }
    static void require_form(const TypeSpec& shape,const std::optional<std::string>& name,
                             CollectionIdentityRequirement requirement) {
        require_collection(shape);
        switch (requirement) {
        case CollectionIdentityRequirement::InferFromSemantics:
            if (name) throw std::invalid_argument("named collection requires TypeObject");
            break;
        case CollectionIdentityRequirement::RequireTypeObject:
            if (name) require_name(*name);
            break;
        default: throw std::invalid_argument("collection identity requirement");
        }
    }

    const TypeArena::Ref& arena() const noexcept { return arena_; }
    std::size_t size() const noexcept { return names_.size(); }
    // Engaged empty view is anonymous RequireTypeObject; disengaged is absent.
    std::optional<std::string_view> record(NodeId node) const {
        const auto found=names_.find(node);
        if (found==names_.end()) return {};
        return std::string_view(found->second);
    }
    std::string_view name(NodeId node) const {
        return record(node).value_or(std::string_view{});
    }

    // Legacy name visitors never receive an empty declaration name.
    template<class Visitor>
    void visit(Visitor&& visit_name) const {
        for (const auto& item:names_)
            if (!item.second.empty()) visit_name(item.first,item.second);
    }
    template<class Visitor>
    void visit_records(Visitor&& visitor) const {
        for (const auto& item:names_) visitor(item.first,item.second);
    }

private:
    void validate(std::size_t count_limit,std::size_t name_bytes,bool anonymous_allowed) const {
        if (!arena_) throw std::invalid_argument("collection identity arena");
        if (names_.size()>count_limit) throw std::length_error("collection identity count");
        for (const auto& item:names_) {
            require_collection(arena_->at(item.first));
            if (item.second.size()>name_bytes) throw std::length_error("collection identity names");
            name_bytes-=item.second.size();
            if (!anonymous_allowed || !item.second.empty()) require_name(item.second);
        }
    }
    const TypeArena::Ref arena_;
    const Names names_;
};

// Each input entry is inspected once; charge name bytes and bounded logical
// ordered-set lookup allowance before validating/inserting the transient NodeId.
// NodeId bytes count the retained validation key, not allocator overhead/RSS.
inline Status validate_collection_identities(const TypeArena& arena,
        const std::vector<CollectionIdentityEntry>& entries,OperationBudget& budget) noexcept {
    try {
        std::set<NodeId> seen;
        for (const auto& entry:entries) {
            auto status=budget.charge(2*binary_lookup_steps(seen.size()),1,sizeof(NodeId));
            if (status!=Status::Ok) return status;
            if (entry.declared_name) {
                const auto length=entry.declared_name->size();
                status=budget.charge(length,0,length);
                if (status!=Status::Ok) return status;
            }
            if (entry.node>=arena.size()) return Status::InvalidArgument;
            CollectionDeclarationIdentity::require_form(arena.at(entry.node),entry.declared_name,entry.requirement);
            if (!seen.insert(entry.node).second) return Status::InvalidArgument;
        }
        return Status::Ok;
    } catch (const std::invalid_argument&) { return Status::InvalidArgument; }
      catch (const std::bad_alloc&) { return Status::NoMemory; }
      catch (const std::length_error&) { return Status::LimitExceeded; }
      catch (...) { return Status::Error; }
}

} // namespace dds::xtypes::detail
