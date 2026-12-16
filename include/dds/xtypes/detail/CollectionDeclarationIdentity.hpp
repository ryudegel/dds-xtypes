#pragma once

#include "TypeArena.hpp"
#include <map>
#include <string>
#include <string_view>
#include <utility>

namespace dds::xtypes::detail {

// A retained, nonempty declaration name requires a TypeObject. The existing
// arena remains the authority for collection kind, element types and bounds.
class CollectionDeclarationIdentity final {
public:
    using Ref=std::shared_ptr<const CollectionDeclarationIdentity>;
    using Names=std::map<NodeId,std::string>;

    CollectionDeclarationIdentity(TypeArena::Ref arena,Names names,
            std::size_t count_limit,std::size_t name_bytes)
        : arena_(std::move(arena)),names_(std::move(names)) {
        if (!arena_) throw std::invalid_argument("collection identity arena");
        if (names_.size()>count_limit) throw std::length_error("collection identity count");
        for (const auto& item:names_) {
            const auto& shape=arena_->at(item.first);
            require_collection(shape);
            if (item.second.size()>name_bytes) throw std::length_error("collection identity names");
            name_bytes-=item.second.size();
            require_name(item.second);
        }
    }

    static void require_collection(const TypeSpec& shape) {
        if (!std::holds_alternative<SequenceSpec>(shape) &&
            !std::holds_alternative<ArraySpec>(shape) &&
            !std::holds_alternative<MapSpec>(shape))
            throw std::invalid_argument("collection identity node");
    }
    static void require_name(std::string_view name) {
        if (!valid_complete_name(name))
            throw std::invalid_argument("collection declaration name");
    }

    const TypeArena::Ref& arena() const noexcept { return arena_; }
    std::string_view name(NodeId node) const {
        const auto found=names_.find(node);
        return found==names_.end()?std::string_view{}:std::string_view(found->second);
    }

    template<class Visitor>
    void visit(Visitor&& visit_name) const {
        for (const auto& item:names_) visit_name(item.first,item.second);
    }

private:
    const TypeArena::Ref arena_;
    const Names names_;
};

} // namespace dds::xtypes::detail
