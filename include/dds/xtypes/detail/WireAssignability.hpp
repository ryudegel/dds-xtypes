#pragma once

#include "WireLeafAssignment.hpp"
#include "WireSchema.hpp"
#include <algorithm>
#include <array>

namespace dds::xtypes::detail {

enum class WireAssignmentVerdict {Assignable,NotAssignable,Indeterminate};
struct WireAssignment {
    WireAssignmentVerdict verdict=WireAssignmentVerdict::Indeterminate;
    // false는 어떤 source 문자열 값에 target bound 검사가 필요하다는 의미다.
    std::optional<bool> all_source_string_lengths_fit;
    std::optional<bool> all_source_collection_lengths_fit;
};

class WireAssignability final {
public:
    static Status compare(const WireSchema& target,const WireSchema& source,
                          OperationBudget& budget,WireAssignment& out) noexcept {
        if(!target || !source)return Status::InvalidArgument;
        WireAssignability comparison(*target.nodes(),*source.nodes(),budget);
        WireAssignment next;
        const auto st=comparison.node(target.root(),source.root(),0,next);
        if(st==Status::Ok)out=next;
        return st;
    }

private:
    using Verdict=WireAssignmentVerdict;
    using Pair=std::pair<std::uint32_t,std::uint32_t>;

    WireAssignability(const std::vector<WireSchemaNode>& target,const std::vector<WireSchemaNode>& source,
                      OperationBudget& budget) noexcept : target_(target),source_(source),budget_(budget) {}

    static bool collection(Kind kind) noexcept {
        return kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map;
    }

    static std::optional<bool> all_lengths_fit(const WireSchemaNode& target,const WireSchemaNode& source) noexcept {
        if(!target.bound)return std::nullopt;
        if(*target.bound==0)return true;
        if(!source.bound)return std::nullopt;
        return *source.bound!=0 && *source.bound<=*target.bound;
    }

    Status node(std::uint32_t to,std::uint32_t from,std::size_t depth,WireAssignment& out) noexcept {
        if(depth>=path_.size() || depth>=budget_.remaining().depth)return Status::BudgetExceeded;
        auto st=resolve(target_,to,budget_);if(st!=Status::Ok)return st;
        st=resolve(source_,from,budget_);if(st!=Status::Ok)return st;
        const auto& reader=target_[to];const auto& writer=source_[from];
        const auto matches=wire_leaf_assignment(reader.kind,writer.kind);
        if(matches){
            out.verdict=*matches?Verdict::Assignable:Verdict::NotAssignable;
            if(*matches && (reader.kind==Kind::String8 || reader.kind==Kind::String16))
                out.all_source_string_lengths_fit=all_lengths_fit(reader,writer);
            return Status::Ok;
        }
        const auto tc=collection(reader.kind),sc=collection(writer.kind);
        if(!tc || !sc){
            if((tc && wire_leaf_kind(writer.kind)) || (sc && wire_leaf_kind(reader.kind)))
                out.verdict=Verdict::NotAssignable;
            return Status::Ok;
        }
        if(reader.kind!=writer.kind){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        const auto end=path_.begin()+depth;
        st=budget_.charge(depth,0,0);if(st!=Status::Ok)return st;
        const Pair current{to,from};
        // 순환 자체가 strong compatibility의 증거가 되지 않는다.
        if(std::find(path_.begin(),end,current)!=end)return Status::Ok;
        *end=current;

        if(reader.kind==Kind::Array){
            st=budget_.charge(reader.dimensions.size(),0,0);if(st!=Status::Ok)return st;
            if(reader.dimensions!=writer.dimensions){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        }
        // 현재 양의 nested 결과는 delimited primitive/text, 또는 그 요소만
        // 포함한 유한 collection 경로에 한정한다. 재귀와 증거 부족은 보류한다.
        WireAssignment child;
        st=node(*reader.element,*writer.element,depth+1,child);if(st!=Status::Ok)return st;
        if(child.verdict==Verdict::NotAssignable){out.verdict=child.verdict;return Status::Ok;}
        if(reader.kind==Kind::Map){
            WireAssignment key;
            st=node(*reader.key,*writer.key,depth+1,key);if(st!=Status::Ok)return st;
            if(key.verdict!=Verdict::Assignable){out.verdict=key.verdict;return Status::Ok;}
        }
        out.verdict=child.verdict;
        if(out.verdict==Verdict::Assignable && reader.kind!=Kind::Array)
            out.all_source_collection_lengths_fit=all_lengths_fit(reader,writer);
        return Status::Ok;
    }

    static Status resolve(const std::vector<WireSchemaNode>& nodes,std::uint32_t& index,
                          OperationBudget& budget) noexcept {
        for(;;){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            const auto& node=nodes[index];
            if(!node.related)return Status::Ok;
            index=*node.related;
        }
    }

    const std::vector<WireSchemaNode>& target_;
    const std::vector<WireSchemaNode>& source_;
    OperationBudget& budget_;
    std::array<Pair,32> path_{};
};

} // namespace dds::xtypes::detail
