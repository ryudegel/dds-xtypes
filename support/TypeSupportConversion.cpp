// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "CollectionTypeSupportConversion.hpp"
#include "StructureTypeSupportConversion.hpp"

namespace dds::xtypes::detail {

// Shared admission and path traversal for typed conversions.
Status ScalarTypeSupportConversion::check_root(const ValueLayout& layout,Kind kind,OperationBudget& budget) noexcept {
        auto root=layout.root();
        const auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
        return (*layout.nodes())[root].kind==kind?Status::Ok:Status::InvalidArgument;
    }

Status CollectionTypeSupportConversion::check_collection(const ValueLayout& layout,Kind shape,Kind kind,std::size_t extent,
                                   OperationBudget& budget) noexcept {
        auto root=layout.root();
        auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
        const auto& nodes=*layout.nodes();
        const auto& collection=nodes[root];
        if(collection.kind!=shape || !collection.element)return Status::InvalidArgument;
        if(shape==Kind::Array && (collection.dimensions.size()!=1 || collection.dimensions.front()!=extent))
            return Status::InvalidArgument;
        auto element=*collection.element;
        st=layout.resolve_alias(element,budget);if(st!=Status::Ok)return st;
        return nodes[element].kind==kind?Status::Ok:Status::InvalidArgument;
    }

Status StructureTypeSupportConversion::resolve_member(const ValueLayout& layout,std::uint32_t node,MemberId member,
                                 OperationBudget& budget,LayoutAddress& address,
                                 LayoutMemberDeclaration& declaration,const StructSpec*& owner) noexcept {
        LayoutAddress candidate{};
        auto st=layout.resolve_structure_member(node,member,budget,candidate);
        if(st!=Status::Ok)return st;
        LayoutMemberDeclaration site;
        st=layout.structure_member_declaration(candidate,budget,site);
        if(st!=Status::Ok)return st;
        const auto* definition=std::get_if<StructSpec>(&site.owner.spec());
        if(!definition || site.index>=definition->members.size() ||
           definition->members[site.index].id!=member)return Status::Error;
        address=candidate;
        declaration=std::move(site);
        owner=definition;
        return Status::Ok;
    }

Status StructureTypeSupportConversion::select_child(const ValueLayout& layout,std::uint32_t parent_node,MemberId member,
                               OperationBudget& budget,SelectedChild& out) noexcept {
        LayoutAddress address{};
        LayoutMemberDeclaration declaration;
        const StructSpec* owner=nullptr;
        auto st=resolve_member(layout,parent_node,member,budget,address,declaration,owner);
        if(st!=Status::Ok)return st;
        const auto& parent=owner->members[declaration.index];
        if(parent.key || parent.non_serialized)return Status::Unsupported;
        auto type=declaration.owner.related(parent.type);
        auto node=(*layout.nodes())[address.node].slots[address.slot].child;
        st=resolve_declared_node(layout,type,node,budget);if(st!=Status::Ok)return st;
        if(!std::holds_alternative<StructSpec>(type.spec()) ||
           (*layout.nodes())[node].kind!=Kind::Structure)return Status::Unsupported;
        out={address,std::move(type),node,parent.optional};
        return Status::Ok;
    }

Status StructureTypeSupportConversion::walk_edit_path(StagedWrite& candidate,const SelectedChild* selected,std::size_t count,
                                 bool create_terminal,OperationBudget& budget,std::uint64_t& out) noexcept {
        if(count && !selected)return Status::InvalidArgument;
        std::uint64_t instance=0;
        auto st=candidate.root_instance(instance);if(st!=Status::Ok)return st;
        for(std::size_t i=0;i<count;++i){
            const auto& step=selected[i];
            std::uint64_t child=0;
            st=candidate.prepare_structure_child(instance,step.address,step.node,child,budget,
                                                 create_terminal && i+1==count);
            if(st!=Status::Ok)return st;
            instance=child;
        }
        out=instance;return Status::Ok;
    }

Status StructureTypeSupportConversion::clear_and_commit(StagedWrite& candidate,const SelectedChild* selected,
                                   std::size_t count,OperationBudget& budget) noexcept {
        if(!selected || !count)return Status::InvalidArgument;
        const auto& leaf=selected[count-1];
        if(!leaf.optional)return Status::Precondition;
        std::uint64_t parent=0;
        auto st=walk_edit_path(candidate,selected,count-1,false,budget,parent);
        if(st!=Status::Ok)return st;
        st=candidate.clear_structure_child(parent,leaf.address,leaf.node,budget);
        return st==Status::Ok?candidate.commit_checked(budget):st;
    }

Status StructureTypeSupportConversion::read_path_instance(const ConstBoundAccess& access,const SelectedChild* selected,
                                     std::size_t count,bool allow_absent_terminal,OperationBudget& budget,
                                     std::optional<std::uint64_t>& out) noexcept {
        if(!selected || !count)return Status::InvalidArgument;
        std::uint64_t instance=0;
        auto st=access.root_instance(instance);if(st!=Status::Ok)return st;
        for(std::size_t i=0;i<count;++i){
            const auto& step=selected[i];
            std::optional<ConstBoundAccess::ChildLocation> child;
            st=access.resolve_child_location(instance,step.address,child,budget);if(st!=Status::Ok)return st;
            if(!child){
                if(!step.optional)return Status::Error;
                if(!allow_absent_terminal || i+1!=count)return Status::NotFound;
                out.reset();return Status::Ok;
            }
            if(step.node!=child->node)return Status::Error;
            instance=child->instance;
        }
        out=instance;return Status::Ok;
    }

Status StructureTypeSupportConversion::select_path(const ValueLayout& layout,const std::vector<MemberId>& path,
                              OperationBudget& budget,std::vector<SelectedChild>& out) noexcept {
        if(path.empty())return Status::InvalidArgument;
        if(path.size()>budget.remaining().depth)return Status::BudgetExceeded;
        if(path.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(SelectedChild))return Status::LimitExceeded;
        auto st=budget.charge(path.size(),path.size(),path.size()*sizeof(SelectedChild));
        if(st!=Status::Ok)return st;
        try{
            std::vector<SelectedChild> candidate;
            candidate.reserve(path.size());
            auto node=layout.root();
            for(auto member:path){
                SelectedChild step;
                st=select_child(layout,node,member,budget,step);
                if(st!=Status::Ok)return st;
                node=step.node;
                candidate.push_back(std::move(step));
            }
            out.swap(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status StructureTypeSupportConversion::resolve_declared_node(const ValueLayout& layout,TypeRef& type,std::uint32_t& resolved,
                                        OperationBudget& budget) noexcept {
        if(!layout || !type)return Status::InvalidArgument;
        const auto& nodes=*layout.nodes();
        auto node=resolved;
        auto declared=type;
        // 각 alias edge의 두 좌표계가 실제 원본 선언을 가리키는지 확인한다.
        // 실패 시 호출자의 type/node는 변경하지 않는다.
        for(;;){
            if(node>=nodes.size() || !layout.matches_declared_node(node,declared) ||
                nodes[node].kind!=binding_kind(declared.spec()))return Status::Error;
            const auto* alias=std::get_if<AliasSpec>(&declared.spec());
            if(!alias){
                if(nodes[node].related)return Status::Error;
                type=std::move(declared);
                resolved=node;
                return Status::Ok;
            }
            const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok)return debit;
            if(!nodes[node].related)return Status::Error;
            node=*nodes[node].related;
            declared=declared.related(alias->base);
        }
    }

bool StructureTypeSupportConversion::matching_profile(AggregateExt ext,StaticAggregateFraming framing,bool native_graph) noexcept {
        switch(framing){
        // Preserve the existing rejection until a mutable conversion plan is bound.
        case StaticAggregateFraming::Mutable:return false;
        case StaticAggregateFraming::Bare:return ext==AggregateExt::Final;
        case StaticAggregateFraming::PlainAppendableExact:
        case StaticAggregateFraming::DelimitedExact:return ext==AggregateExt::Appendable && native_graph;
        }
        return false;
    }

} // namespace dds::xtypes::detail
