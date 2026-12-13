#pragma once

#include "WireLeafAssignment.hpp"
#include "WireSchema.hpp"

namespace dds::xtypes::detail {

enum class WireAssignmentVerdict {Assignable,NotAssignable,Indeterminate};
struct WireAssignment {
    WireAssignmentVerdict verdict=WireAssignmentVerdict::Indeterminate;
    // false는 어떤 source 문자열 값에 target bound 검사가 필요하다는 의미다.
    std::optional<bool> all_source_string_lengths_fit;
};

class WireAssignability final {
public:
    static Status compare(const WireSchema& target,const WireSchema& source,
                          OperationBudget& budget,WireAssignment& out) noexcept {
        if(!target || !source)return Status::InvalidArgument;
        const auto* target_nodes=target.nodes();const auto* source_nodes=source.nodes();
        auto to=target.root(),from=source.root();
        auto st=resolve(*target_nodes,to,budget);if(st!=Status::Ok)return st;
        st=resolve(*source_nodes,from,budget);if(st!=Status::Ok)return st;
        const auto& reader=(*target_nodes)[to];const auto& writer=(*source_nodes)[from];
        const auto matches=wire_leaf_assignment(reader.kind,writer.kind);
        WireAssignment next;
        if(matches){
            next.verdict=*matches?WireAssignmentVerdict::Assignable:WireAssignmentVerdict::NotAssignable;
            if(*matches && (reader.kind==Kind::String8 || reader.kind==Kind::String16) && reader.bound){
                if(*reader.bound==0)next.all_source_string_lengths_fit=true;
                else if(writer.bound)next.all_source_string_lengths_fit=*writer.bound!=0 && *writer.bound<=*reader.bound;
            }
        }
        out=next;return Status::Ok;
    }

private:
    static Status resolve(const std::vector<WireSchemaNode>& nodes,std::uint32_t& index,
                          OperationBudget& budget) noexcept {
        for(;;){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            const auto& node=nodes[index];
            if(!node.related)return Status::Ok;
            index=*node.related;
        }
    }
};

} // namespace dds::xtypes::detail
