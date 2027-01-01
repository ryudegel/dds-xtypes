// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "WireLeafAssignment.hpp"
#include "WireSchema.hpp"
#include "Representation.hpp"
#include "UnionCases.hpp"
#include <algorithm>
#include <array>

namespace dds::xtypes::type_object_preview { class MinimalAssignability; }
namespace dds::xtypes::detail {

enum class WireAssignmentVerdict {Assignable,NotAssignable,Indeterminate};
struct WireAssignment {
    WireAssignmentVerdict verdict=WireAssignmentVerdict::Indeterminate;
    // false는 어떤 source 문자열 값에 target bound 검사가 필요하다는 의미다.
    std::optional<bool> all_source_string_lengths_fit;
    std::optional<bool> all_source_collection_lengths_fit;
};

// 정책을 graph 전체의 실제 대응 member/element 검사에 전달한다.
struct WireAssignmentOptions {
    bool ignore_sequence_bounds=true;
    bool ignore_string_bounds=true;
    bool ignore_member_names=false;
    bool prevent_type_widening=false;
};

template<bool Target> struct SchemaRole final {
    const WireSchema& ref;
    explicit SchemaRole(const WireSchema& schema) noexcept:ref(schema){}
    SchemaRole(const WireSchema&&)=delete;
};
using TargetSchema=SchemaRole<true>;
using SourceSchema=SchemaRole<false>;

class WireAssignability final {
public:
    // 타입 선언의 길이 포함 관계를 비교하며 런타임 예산은 별도로 적용한다.
    static std::optional<bool> all_lengths_fit(const WireSchemaNode& target,const WireSchemaNode& source) noexcept {
        if(!target.bound)return std::nullopt;
        if(*target.bound==0)return true;
        if(!source.bound)return std::nullopt;
        return *source.bound!=0 && *source.bound<=*target.bound;
    }

    static Status compare(TargetSchema target,SourceSchema source,OperationBudget& budget,
                          WireAssignment& out,std::optional<RepresentationId> encoding={},
                          WireAssignmentOptions options={}) noexcept {
        return compare(target.ref,source.ref,budget,out,encoding,options);
    }
    static Status compare(const WireSchema& target,const WireSchema& source,
                          OperationBudget& budget,WireAssignment& out,
                          std::optional<RepresentationId> encoding={},
                          WireAssignmentOptions options={}) noexcept {
        if(!target || !source)return Status::InvalidArgument;
        if(encoding && *encoding!=RepresentationId::Xcdr1 && *encoding!=RepresentationId::Xcdr2)
            return Status::Unsupported;
        const bool native_pair=target.has_native_graph_evidence() && source.has_native_graph_evidence();
        WireAssignability comparison(*target.nodes(),*source.nodes(),budget,encoding,options,native_pair);
        WireAssignment next;
        auto st=comparison.node(target.root(),source.root(),0,next);
        // Raw graph validation alone never authorizes recursive inference.
        // A verified remote component may discharge graph obligations, but
        // cannot opt into native conversion or enum declaration privileges.
        const bool recursive_pair=(target.has_native_graph_evidence() || target.has_verified_component_evidence()) &&
                                  (source.has_native_graph_evidence() || source.has_verified_component_evidence());
        if(st==Status::Ok && next.verdict==WireAssignmentVerdict::Indeterminate && recursive_pair)
            st=comparison.prove_recursive_subset(target.root(),source.root(),next);
        if(st==Status::Ok)out=next;
        return st;
    }

private:
    // A defaulted discriminator may select a pair outside the label overlap.
    // Check it at its real nesting depth, with the same encoding and evidence.
    friend class NativeConversionPlan;
    friend class type_object_preview::MinimalAssignability;
    // Private decoded-input evidence. Compact names are opaque and must
    // never be exposed as source names or native conversion authority.
    struct CompactInput {
        std::vector<std::string> verified_ids;
        std::vector<bool> collisions;
    };
    const CompactInput* compact_r_=nullptr;
    const CompactInput* compact_w_=nullptr;
    bool compact_order_=false,compact_defaults_=false;
    bool same_identity(std::uint32_t to,std::uint32_t from) const noexcept {
        return compact_r_ && !compact_r_->verified_ids[to].empty() &&
            compact_r_->verified_ids[to]==compact_w_->verified_ids[from];
    }
    static Status compare_branch(const WireSchema& target,const WireSchema& source,
                                 std::uint32_t to,std::uint32_t from,std::size_t depth,
                                 std::optional<RepresentationId> encoding,OperationBudget& budget,
                                 WireAssignment& result) noexcept {
        if(!depth || !target.has_native_graph_evidence() || !source.has_native_graph_evidence())
            return Status::Unsupported;
        WireAssignability comparison(*target.nodes(),*source.nodes(),budget,encoding,{},true);
        return comparison.node(to,from,depth,result);
    }
    using Verdict=WireAssignmentVerdict;
    using Pair=std::pair<std::uint32_t,std::uint32_t>;
    enum class RelatedView {Normal,Data,Holder};
    struct ActivePair {Pair pair;RelatedView view;};
    // 재귀의 현재 경로만 유지한다. 형제 분기나 이전 실패한 related
    // 비교의 slot이 남아 다음 KeyHolder를 순환으로 오인하지 않게 한다.
    struct ActiveScope {
        std::optional<ActivePair>& slot;
        ~ActiveScope(){slot.reset();}
    };
    bool active(Pair pair,RelatedView view,std::size_t depth) const noexcept {
        for(std::size_t i=0;i<depth;++i)
            if(path_[i] && path_[i]->pair==pair && path_[i]->view==view)return true;
        return false;
    }

    WireAssignability(const std::vector<WireSchemaNode>& target,const std::vector<WireSchemaNode>& source,
                      OperationBudget& budget,std::optional<RepresentationId> encoding,
                      WireAssignmentOptions options,bool native_pair) noexcept
        : target_(target),source_(source),budget_(budget),encoding_(encoding),options_(options),
          native_pair_(native_pair) {}

    // 검증된 타입 그래프의 제한적 coinductive graph 검증: 각 pair는 한 번만
    // 조사하고, 다시 나타난 pair는 미해결 obligation으로 취급한다.
    // 전체 worklist가 성공할 때만 양의 결과를 발행한다. key,
    // union, 비-delimited nested aggregate 등의 미지원 규칙은 우회하지 않는다.
    Status prove_recursive_subset(std::uint32_t root_r,std::uint32_t root_w,WireAssignment& out) noexcept {
        struct Item {Pair pair;std::size_t depth;};
        std::array<Item,128> queue{};
        std::size_t count=0;
        bool repeated=false;
        const auto enqueue=[&](std::uint32_t r,std::uint32_t w,std::size_t depth){
            auto st=resolve(target_,r,budget_);if(st!=Status::Ok)return st;
            st=resolve(source_,w,budget_);if(st!=Status::Ok)return st;
            st=budget_.charge(count,0,0);if(st!=Status::Ok)return st;
            const Pair pair{r,w};
            // nested로 재방문한 root에도 strong writer 조건을 적용한다.
            const auto& source=source_[w];
            if(depth && source.kind==Kind::Structure && !delimited_aggregate(source))
                return Status::Unsupported;
            for(std::size_t i=0;i<count;++i)if(queue[i].pair==pair){repeated=true;return Status::Ok;}
            if(depth>=budget_.remaining().depth)return Status::BudgetExceeded;
            if(count==queue.size())return Status::LimitExceeded;
            st=budget_.charge(1,1,sizeof(Item));if(st!=Status::Ok)return st;
            queue[count++]={pair,depth};return Status::Ok;
        };
        auto st=enqueue(root_r,root_w,0);if(st!=Status::Ok)return st;
        for(std::size_t i=0;i<count;++i){
            const auto item=queue[i];
            const auto& r=target_[item.pair.first];const auto& w=source_[item.pair.second];
            st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
            if(r.kind!=w.kind)return Status::Ok;
            if(is_primitive(w.kind))continue;
            if(w.kind==Kind::String8 || w.kind==Kind::String16){
                if(!r.bound || r.bound!=w.bound)return Status::Ok;
                continue;
            }
            if(w.kind==Kind::Structure){
                if(!r.extensibility || r.extensibility!=w.extensibility ||
                   r.members.empty() || r.members.size()!=w.members.size())return Status::Ok;
                if(item.depth && !delimited_aggregate(w))return Status::Ok;
                for(std::size_t j=0;j<w.members.size();++j){
                    const auto& rm=r.members[j];const auto& wm=w.members[j];
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                    st=budget_.charge((std::min)(rm.name.size(),wm.name.size()),0,0);if(st!=Status::Ok)return st;
                    if(rm.key || wm.key || rm.id!=wm.id ||
                       rm.optional!=wm.optional || rm.must_understand!=wm.must_understand ||
                       rm.try_construct!=wm.try_construct ||
                       (!options_.ignore_member_names && rm.name!=wm.name))return Status::Ok;
                    st=enqueue(rm.child,wm.child,item.depth+1);
                    if(st==Status::Unsupported)return Status::Ok;
                    if(st!=Status::Ok)return st;
                }
            }else if(w.kind==Kind::Sequence || w.kind==Kind::Array){
                if((!native_pair_ && (!r.element_flags.external.has_value() || !w.element_flags.external.has_value())) ||
                   !r.element_flags.try_construct || r.element_flags.try_construct!=w.element_flags.try_construct)
                    return Status::Ok;
                if(w.kind==Kind::Sequence && (!r.bound || r.bound!=w.bound))return Status::Ok;
                if(w.kind==Kind::Array){
                    st=budget_.charge(r.dimensions.size(),0,0);if(st!=Status::Ok)return st;
                    if(r.dimensions!=w.dimensions)return Status::Ok;
                }
                st=enqueue(*r.element,*w.element,item.depth+1);
                if(st==Status::Unsupported)return Status::Ok;
                if(st!=Status::Ok)return st;
            }else return Status::Ok;
        }
        if(repeated)out.verdict=Verdict::Assignable;
        return Status::Ok;
    }

    static bool collection(Kind kind) noexcept {
        return kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map;
    }

    // Unknown bound는 strict QoS의 양의 근거가 아니다.
    Verdict string_policy(const WireSchemaNode& reader,const WireSchemaNode& writer) const noexcept {
        if(options_.ignore_string_bounds || (writer.kind!=Kind::String8 && writer.kind!=Kind::String16))
            return Verdict::Assignable;
        const auto fit=all_lengths_fit(reader,writer);
        return !fit?Verdict::Indeterminate:*fit?Verdict::Assignable:Verdict::NotAssignable;
    }

    // §7.2.4.2/3: MUTABLE은 양쪽 CDR에서 delimited; APPENDABLE은
    // XCDR2에서만 delimited이다. 표현 미선택은 XCDR2로 추정하지 않는다.
    bool delimited_aggregate(const WireSchemaNode& source) const noexcept {
        return source.extensibility==WireAggregateExt::Mutable ||
            (source.extensibility==WireAggregateExt::Appendable && encoding_==RepresentationId::Xcdr2);
    }
    Status keyless_pair(const WireSchemaNode& reader,const WireSchemaNode& writer,bool& keyless) noexcept {
        keyless=true;
        for(const auto* n:{&reader,&writer}){
            for(const auto& member:n->members){
                const auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(member.key){keyless=false;return Status::Ok;}
            }
        }
        return Status::Ok;
    }
    Status node(std::uint32_t to,std::uint32_t from,std::size_t depth,WireAssignment& out,
                bool allow_nested_aggregate=true) noexcept {
        if(depth>=path_.size() || depth>=budget_.remaining().depth)return Status::BudgetExceeded;
        auto st=resolve(target_,to,budget_);if(st!=Status::Ok)return st;
        st=resolve(source_,from,budget_);if(st!=Status::Ok)return st;
        const auto& reader=target_[to];const auto& writer=source_[from];
        if(compact_r_){
            if(same_identity(to,from)){out.verdict=Verdict::Assignable;return Status::Ok;}
            if(reader.kind==Kind::None || writer.kind==Kind::None ||
               compact_r_->collisions[to] || compact_w_->collisions[from])return Status::Ok;
            if(reader.kind==Kind::Structure && writer.kind==Kind::Structure &&
               reader.extensibility==writer.extensibility && !compact_order_ &&
               reader.extensibility!=WireAggregateExt::Mutable)return Status::Ok;
            if(reader.kind==Kind::Union && writer.kind==Kind::Union && !compact_defaults_)return Status::Ok;
        }
        const auto matches=wire_leaf_assignment(reader.kind,writer.kind);
        if(matches){
            out.verdict=*matches?Verdict::Assignable:Verdict::NotAssignable;
            if(*matches && (reader.kind==Kind::String8 || reader.kind==Kind::String16)){
                out.all_source_string_lengths_fit=all_lengths_fit(reader,writer);
                out.verdict=string_policy(reader,writer);
            }
            return Status::Ok;
        }
        // Table 15/18: bitmask끼리는 선언 bound가 동일해야 하며,
        // unsigned integer와는 bound의 holder bucket이 일치해야 한다.
        // key/nested loss 및 conversion 실행 계약은 별도 근거가 필요하다.
        // Enum의 wire literal 목록만으로 extensibility/ignore_literal_names를
        // 추정하지 않으므로 이 경로에서 양의 enum 판정을 만들지 않는다.
        if(reader.kind==Kind::Bitmask || writer.kind==Kind::Bitmask){
            if(compact_r_ || depth==0 || (reader.kind==Kind::Bitmask && writer.kind==Kind::Bitmask))
                return bitmask(reader,writer,out);
            return Status::Ok;
        }
        if(reader.kind==Kind::Enum || writer.kind==Kind::Enum){
            if(reader.kind==Kind::Enum && writer.kind==Kind::Enum)
                return enumeration(reader,writer,out);
            return Status::Ok;
        }
        // aggregate와 collection 모두 동일한 active-pair 경계를 쓴다.
        // 재귀 재방문은 MINIMAL equivalence의 증거가 아니다.
        st=budget_.charge(depth,0,0);if(st!=Status::Ok)return st;
        const Pair current{to,from};
        if(active(current,RelatedView::Normal,depth)){
            // Only close the back edge. The outer comparison still has to
            // prove the discriminator and every intersecting partition.
            if(native_pair_ && allow_nested_aggregate && reader.kind==Kind::Union &&
               writer.kind==Kind::Union && reader.discriminator_key==writer.discriminator_key &&
               // union_partitions proves equal enum domains for keyed discriminators.
               delimited_aggregate(writer))out.verdict=Verdict::Assignable;
            return Status::Ok;
        }
        path_[depth]=ActivePair{current,RelatedView::Normal};
        const ActiveScope scope{path_[depth]};
        if(reader.kind==Kind::Structure || writer.kind==Kind::Structure){
            if(reader.kind!=writer.kind){out.verdict=Verdict::NotAssignable;return Status::Ok;}
            if(depth!=0){
                if(!allow_nested_aggregate || !delimited_aggregate(writer))return Status::Ok;
                bool keyless=false;st=keyless_pair(reader,writer,keyless);if(st!=Status::Ok)return st;
                if(!keyless){
                    if(!native_pair_ && !compact_r_)return Status::Ok;
                    WireAssignment data;
                    st=related_structure(to,from,false,depth,data);
                    if(st!=Status::Ok || data.verdict!=Verdict::Assignable)return st;
                    return related_structure(to,from,true,depth,out);
                }
            }
            return final_structure(reader,writer,depth,out);
        }
        if(reader.kind==Kind::Union || writer.kind==Kind::Union){
            if(reader.kind!=writer.kind){out.verdict=Verdict::NotAssignable;return Status::Ok;}
            // A nested keyed discriminator additionally needs the native domain proof.
            if(depth!=0 && (!allow_nested_aggregate || !delimited_aggregate(writer) ||
                            (!native_pair_ && !compact_r_ && (reader.discriminator_key || writer.discriminator_key))))return Status::Ok;
            return final_union(reader,writer,depth,out);
        }
        const auto tc=collection(reader.kind),sc=collection(writer.kind);
        if(!tc || !sc){
            if((tc && wire_leaf_kind(writer.kind)) || (sc && wire_leaf_kind(reader.kind)))
                out.verdict=Verdict::NotAssignable;
            return Status::Ok;
        }
        if(reader.kind!=writer.kind){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(reader.kind==Kind::Array){
            st=budget_.charge(reader.dimensions.size(),0,0);if(st!=Status::Ok)return st;
            if(reader.dimensions!=writer.dimensions){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        }
        // element의 강한 조건은 재귀적으로 검증한다. key 경로에서
        // composite aggregate의 양의 판정은 일반 KeyHolder 구현까지 보류한다.
        WireAssignment child;
        st=node(*reader.element,*writer.element,depth+1,child,allow_nested_aggregate);if(st!=Status::Ok)return st;
        if(child.verdict==Verdict::NotAssignable){out.verdict=child.verdict;return Status::Ok;}
        if(reader.kind==Kind::Map){
            WireAssignment key;
            st=node(*reader.key,*writer.key,depth+1,key,false);if(st!=Status::Ok)return st;
            if(key.verdict==Verdict::NotAssignable){out.verdict=key.verdict;return Status::Ok;}
            if(key.verdict!=Verdict::Assignable)child.verdict=Verdict::Indeterminate;
        }
        // External changes storage ownership only. The wire carries the referenced value.
        out.verdict=child.verdict;
        if(out.verdict==Verdict::Assignable && reader.kind!=Kind::Array){
            out.all_source_collection_lengths_fit=all_lengths_fit(reader,writer);
            if(reader.kind==Kind::Sequence && !options_.ignore_sequence_bounds){
                const auto fit=out.all_source_collection_lengths_fit;
                out.verdict=!fit?Verdict::Indeterminate:*fit?Verdict::Assignable:Verdict::NotAssignable;
            }
        }
        return Status::Ok;
    }

    // XTypes 1.3 Table 18의 enum domain 검사를 유지한다. 양쪽 native opt-in이
    // 확인된 경우에만 literal-name 비교를 건너뛰고, 나머지 이름 충돌은 기존 Indeterminate다.
    Status enumeration(const WireSchemaNode& r,const WireSchemaNode& w,WireAssignment& out) noexcept {
        if(!r.enumerated_ext || !w.enumerated_ext || !r.bit_bound || !w.bit_bound)return Status::Ok;
        if(r.enumerated_ext!=w.enumerated_ext){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(r.bit_bound!=w.bit_bound)return Status::Ok;
        const bool final=r.enumerated_ext==Extensibility::Final;
        if(final && r.enumerated.size()!=w.enumerated.size()){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(!((native_pair_ || compact_r_) && r.enum_ignore_literal_names && w.enum_ignore_literal_names)){
            for(const auto& re:r.enumerated)for(const auto& we:w.enumerated){
                auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                st=budget_.charge((std::min)(re.name.size(),we.name.size()),0,0);if(st!=Status::Ok)return st;
                if(compact_r_ && re.value==we.value && re.name!=we.name){
                    out.verdict=Verdict::NotAssignable;return Status::Ok;
                }
                if((re.name==we.name)!=(re.value==we.value))return Status::Ok;
            }
        }
        if(final){
            for(std::size_t i=0;i<r.enumerated.size();++i){
                const auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(r.enumerated[i].value!=w.enumerated[i].value){
                    out.verdict=Verdict::NotAssignable;return Status::Ok;
                }
            }
        }
        out.verdict=Verdict::Assignable;return Status::Ok;
    }

    static std::optional<unsigned> unsigned_width(Kind kind) noexcept {
        switch(kind){
        case Kind::UInt8:return 8;case Kind::UInt16:return 16;
        case Kind::UInt32:return 32;case Kind::UInt64:return 64;
        default:return std::nullopt;
        }
    }
    static unsigned bitmask_holder(unsigned bound) noexcept {
        return bound<=8?8u:bound<=16?16u:bound<=32?32u:64u;
    }
    Status bitmask(const WireSchemaNode& reader,const WireSchemaNode& writer,WireAssignment& out) noexcept {
        const auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
        if(reader.kind==Kind::Bitmask && writer.kind==Kind::Bitmask){
            if(reader.bit_bound && writer.bit_bound)
                out.verdict=*reader.bit_bound==*writer.bit_bound?Verdict::Assignable:Verdict::NotAssignable;
        }else if(reader.kind==Kind::Bitmask){
            const auto width=unsigned_width(writer.kind);
            if(reader.bit_bound && width)
                out.verdict=bitmask_holder(*reader.bit_bound)==*width?Verdict::Assignable:Verdict::NotAssignable;
        }else{
            const auto width=unsigned_width(reader.kind);
            if(writer.bit_bound && width)
                out.verdict=bitmask_holder(*writer.bit_bound)==*width?Verdict::Assignable:Verdict::NotAssignable;
        }
        return Status::Ok;
    }

    // Related key view는 원본 WireSchema를 복제하지 않는다.
    // 구조체의 data 관계(KeyErased)와 writer key 관계(KeyHolder)를
    // 분리하여 검사한다. 모든 문자열/collection key의 bound를 보존한다.
    Status key_holder(std::uint32_t to,std::uint32_t from,std::size_t depth,WireAssignment& out) noexcept {
        if(depth>=path_.size() || depth>=budget_.remaining().depth)return Status::BudgetExceeded;
        auto st=resolve(target_,to,budget_);if(st!=Status::Ok)return st;
        st=resolve(source_,from,budget_);if(st!=Status::Ok)return st;
        const auto& r=target_[to];const auto& w=source_[from];
        if(r.kind!=w.kind){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(is_primitive(w.kind)){out.verdict=Verdict::Assignable;return Status::Ok;}
        if(w.kind==Kind::String8 || w.kind==Kind::String16){
            const auto fit=all_lengths_fit(r,w);
            out.verdict=!fit?Verdict::Indeterminate:*fit?Verdict::Assignable:Verdict::NotAssignable;
            return Status::Ok;
        }
        if(w.kind==Kind::Bitmask)return bitmask(r,w,out);
        if(w.kind==Kind::Enum){
            // 모든 writer
            // literal이 reader에 존재해야 한다. 일반 enum 관계도 별도로 확인.
            if(!r.enumerated_ext || !w.enumerated_ext || r.bit_bound!=w.bit_bound)return Status::Ok;
            WireAssignment ordinary;
            st=enumeration(r,w,ordinary);if(st!=Status::Ok)return st;
            if(ordinary.verdict==Verdict::NotAssignable){out.verdict=ordinary.verdict;return Status::Ok;}
            std::size_t i=0;bool names_match=true;
            for(const auto& literal:w.enumerated){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                while(i<r.enumerated.size() && r.enumerated[i].value<literal.value){
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                    ++i;
                }
                if(i==r.enumerated.size() || r.enumerated[i].value!=literal.value){
                    out.verdict=Verdict::NotAssignable;return Status::Ok;
                }
                st=budget_.charge((std::min)(r.enumerated[i].name.size(),literal.name.size()),0,0);
                if(st!=Status::Ok)return st;
                if(r.enumerated[i].name!=literal.name)names_match=false;
            }
            if(names_match && ordinary.verdict==Verdict::Assignable)out.verdict=Verdict::Assignable;
            return Status::Ok;
        }
        if(w.kind==Kind::Structure)return related_structure(to,from,true,depth,out);
        st=budget_.charge(depth,0,0);if(st!=Status::Ok)return st;
        const Pair current{to,from};
        if(active(current,RelatedView::Holder,depth))return Status::Ok;
        path_[depth]=ActivePair{current,RelatedView::Holder};
        const ActiveScope scope{path_[depth]};
        if(w.kind==Kind::Union){
            if(r.extensibility!=w.extensibility || r.discriminator_key!=w.discriminator_key)
                {out.verdict=Verdict::NotAssignable;return Status::Ok;}
            if(!delimited_aggregate(w))return Status::Ok;
            if(!w.discriminator_key)return union_key_coverage(r,w,depth,out);
            return key_holder(*r.discriminator,*w.discriminator,depth+1,out);
        }
        // Minimal 비교는 이미 element/key의 strong 판정을 통과했다.
        // bound 관계는 native map key projection 권한을 부여하지 않는다.
        if(compact_r_ && w.kind==Kind::Map){
            const auto fit=all_lengths_fit(r,w);
            if(fit)out.verdict=*fit?Verdict::Assignable:Verdict::NotAssignable;
            return Status::Ok;
        }
        if(!collection(w.kind) || w.kind==Kind::Map)return Status::Ok;
        if(!native_pair_ && (!r.element_flags.external.has_value() || !w.element_flags.external.has_value()))return Status::Ok;
        if(w.kind==Kind::Array){
            st=budget_.charge(r.dimensions.size(),0,0);if(st!=Status::Ok)return st;
            if(r.dimensions!=w.dimensions){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        }else{
            const auto fit=all_lengths_fit(r,w);
            if(!fit)return Status::Ok;
            if(!*fit){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        }
        WireAssignment element;
        st=key_holder(*r.element,*w.element,depth+1,element);if(st!=Status::Ok)return st;
        if(element.verdict!=Verdict::Assignable){out.verdict=element.verdict;return Status::Ok;}
        out.verdict=Verdict::Assignable;return Status::Ok;
    }

    // 정규 label의 명시 branch 조회를 data/KeyHolder 양쪽에서 재사용한다.
    Status find_label(const WireSchemaNode& u,std::uint64_t label,
                      const WireAggregateMember*& found) noexcept {
        found=nullptr;
        for(const auto& m:u.members){
            auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
            st=budget_.charge(m.labels.size(),0,0);if(st!=Status::Ok)return st;
            if(std::find(m.labels.begin(),m.labels.end(),label)!=m.labels.end()){found=&m;break;}
        }
        return Status::Ok;
    }

    // Table 19 related KeyHolder: writer가 선택할 모든 branch 영역에
    // reader branch가 존재하고 key holder가 lossless인지 검사한다.
    // 전체 domain 열거 대신 명시 label 합집합과 남은 default 영역을 사용.
    Status union_key_coverage(const WireSchemaNode& r,const WireSchemaNode& w,
                              std::size_t depth,WireAssignment& out) noexcept {
        auto ri=*r.discriminator,wi=*w.discriminator;
        auto st=resolve(target_,ri,budget_);if(st!=Status::Ok)return st;
        st=resolve(source_,wi,budget_);if(st!=Status::Ok)return st;
        const auto kind=source_[wi].kind;
        if(target_[ri].kind!=kind){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(!is_primitive(kind) && kind!=Kind::Enum)return Status::Ok;
        try{
            const WireAggregateMember* rd=nullptr;const WireAggregateMember* wd=nullptr;
            for(const auto& b:r.members){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(b.default_branch)rd=&b;
            }
            for(const auto& b:w.members){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(b.default_branch)wd=&b;
            }
            bool unknown=false,rejected=false;
            const auto compare_branch=[&](const WireAggregateMember* rb,const WireAggregateMember* wb){
                if(!wb)return Status::Ok;
                if(!rb){rejected=true;return Status::Ok;}
                WireAssignment child;
                const auto result=key_holder(rb->child,wb->child,depth+1,child);
                if(result!=Status::Ok)return result;
                if(child.verdict==Verdict::NotAssignable)rejected=true;
                else if(child.verdict!=Verdict::Assignable)unknown=true;
                return Status::Ok;
            };
            if(kind==Kind::Enum){
                // writer의 실제 enum literal만 선택 영역이다. 확정된 두 enum의
                // KeyHolder 관계부터 확인하며 원격 Unknown ext로 양의 판정을 만들지 않는다.
                WireAssignment discriminator;
                st=key_holder(ri,wi,depth+1,discriminator);if(st!=Status::Ok)return st;
                if(discriminator.verdict!=Verdict::Assignable){out.verdict=discriminator.verdict;return Status::Ok;}
                for(const auto& literal:source_[wi].enumerated){
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                    const auto label=static_cast<std::uint64_t>(literal.value);
                    const WireAggregateMember* rb=nullptr;const WireAggregateMember* wb=nullptr;
                    st=find_label(w,label,wb);if(st!=Status::Ok)return st;
                    if(!wb && !wd)continue;
                    st=find_label(r,label,rb);if(st!=Status::Ok)return st;
                    st=compare_branch(rb?rb:rd,wb?wb:wd);if(st!=Status::Ok)return st;
                    if(rejected)break;
                }
                out.verdict=rejected?Verdict::NotAssignable:unknown?Verdict::Indeterminate:Verdict::Assignable;
                return Status::Ok;
            }
            const auto domain=DiscriminatorDomain::primitive(kind);
            std::size_t distinct=0;
            const auto add_label=[&](){
                if(distinct==(std::numeric_limits<std::size_t>::max)())return Status::LimitExceeded;
                ++distinct;return budget_.charge(1,0,0);
            };
            for(const auto& wb:w.members)for(auto label:wb.labels){
                st=add_label();if(st!=Status::Ok)return st;
                const WireAggregateMember* rb=nullptr;
                st=find_label(r,label,rb);if(st!=Status::Ok)return st;
                st=compare_branch(rb?rb:rd,&wb);if(st!=Status::Ok)return st;
                if(rejected){out.verdict=Verdict::NotAssignable;return Status::Ok;}
            }
            for(const auto& rb:r.members)for(auto label:rb.labels){
                const WireAggregateMember* wb=nullptr;
                st=find_label(w,label,wb);if(st!=Status::Ok)return st;
                if(wb)continue;
                st=add_label();if(st!=Status::Ok)return st;
                st=compare_branch(&rb,wd);if(st!=Status::Ok)return st;
                if(rejected){out.verdict=Verdict::NotAssignable;return Status::Ok;}
            }
            if(!domain.all_values_covered(distinct)){
                st=compare_branch(rd,wd);if(st!=Status::Ok)return st;
            }
            out.verdict=rejected?Verdict::NotAssignable:unknown?Verdict::Indeterminate:Verdict::Assignable;
            return Status::Ok;
        }catch(const std::invalid_argument&){return Status::Ok;}
         catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    Status related_structure(std::uint32_t to,std::uint32_t from,bool holder,
                             std::size_t depth,WireAssignment& out) noexcept {
        if(depth>=path_.size() || depth>=budget_.remaining().depth)return Status::BudgetExceeded;
        const Pair current{to,from};
        const auto view=holder?RelatedView::Holder:RelatedView::Data;
        auto st=budget_.charge(depth,0,0);if(st!=Status::Ok)return st;
        if(active(current,view,depth))return Status::Ok;
        path_[depth]=ActivePair{current,view};
        const ActiveScope scope{path_[depth]};
        const auto& r=target_[to];const auto& w=source_[from];
        if(r.extensibility!=w.extensibility || !delimited_aggregate(w) ||
           r.members.empty() || w.members.empty())return Status::Ok;
        bool rk=false,wk=false;
        for(const auto& member:r.members){st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;rk=rk||member.key;}
        for(const auto& member:w.members){st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;wk=wk||member.key;}
        const auto selected=[holder](const WireAggregateMember& m,bool explicit_key){
            return !holder || !explicit_key || m.key;
        };
        std::size_t rcount=0,wcount=0;
        for(const auto& m:r.members){st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;if(selected(m,rk))++rcount;}
        for(const auto& m:w.members){st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;if(selected(m,wk))++wcount;}
        // 동일 관련 멤버 집합의 재배치(MUTABLE)까지 지원. 다른 크기의
        // APPENDABLE/MUTABLE key view는 아직 전체 MU/ordering 규칙을 증명하지 않는다.
        if(!rcount || rcount!=wcount){
            if(compact_r_ && holder)out.verdict=Verdict::NotAssignable;
            return Status::Ok;
        }
        std::size_t cursor=0;
        for(const auto& wm:w.members){
            if(!selected(wm,wk))continue;
            const WireAggregateMember* rm=nullptr;
            if(w.extensibility==WireAggregateExt::Mutable){
                for(const auto& item:r.members){
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                    if(selected(item,rk) && item.id==wm.id){rm=&item;break;}
                }
            }else{
                while(cursor<r.members.size() && !selected(r.members[cursor],rk)){
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;++cursor;
                }
                if(cursor<r.members.size())rm=&r.members[cursor++];
            }
            if(compact_r_ && holder && (!rm || rm->id!=wm.id)){
                out.verdict=Verdict::NotAssignable;return Status::Ok;
            }
            if(!rm || rm->id!=wm.id || rm->optional || wm.optional ||
               (!holder && rm->must_understand!=wm.must_understand))return Status::Ok;
            st=budget_.charge((std::min)(rm->name.size(),wm.name.size()),0,0);if(st!=Status::Ok)return st;
            if(!options_.ignore_member_names && rm->name!=wm.name)return Status::Ok;
            WireAssignment child;
            if(holder)st=key_holder(rm->child,wm.child,depth+1,child);
            else st=member_data(rm->child,wm.child,depth+1,child);
            if(st!=Status::Ok)return st;
            if(child.verdict!=Verdict::Assignable){out.verdict=child.verdict;return Status::Ok;}
        }
        out.verdict=Verdict::Assignable;return Status::Ok;
    }

    Status member_data(std::uint32_t to,std::uint32_t from,std::size_t depth,WireAssignment& out) noexcept {
        if(depth>=path_.size() || depth>=budget_.remaining().depth)return Status::BudgetExceeded;
        auto st=resolve(target_,to,budget_);if(st!=Status::Ok)return st;
        st=resolve(source_,from,budget_);if(st!=Status::Ok)return st;
        if(compact_r_){
            const auto& r=target_[to];const auto& w=source_[from];
            if(compact_r_->collisions[to] || compact_w_->collisions[from])return Status::Ok;
            if(r.kind==w.kind && (w.kind==Kind::Structure || w.kind==Kind::Union)){
                if(r.extensibility!=w.extensibility){out.verdict=Verdict::NotAssignable;return Status::Ok;}
                if(!delimited_aggregate(w))return node(to,from,depth,out);
                if(active({to,from},RelatedView::Data,depth))return Status::Ok;
                path_[depth]=ActivePair{{to,from},RelatedView::Data};
                const ActiveScope scope{path_[depth]};
                if(w.kind==Kind::Union)
                    return compact_defaults_?union_partitions(r,w,depth,out,true):Status::Ok;
                if(!compact_order_ && w.extensibility!=WireAggregateExt::Mutable)return Status::Ok;
                return extensible_structure(r,w,w.extensibility!=WireAggregateExt::Mutable,depth,out,true);
            }
        }
        if(target_[to].kind==Kind::Structure && source_[from].kind==Kind::Structure &&
           delimited_aggregate(source_[from])){
            st=related_structure(to,from,false,depth,out);
            if(st!=Status::Ok || out.verdict!=Verdict::Indeterminate)return st;
        }
        return node(to,from,depth,out);
    }

    Status structure_member(const WireAggregateMember& r,const WireAggregateMember& w,
                            std::size_t depth,WireAssignment& out) noexcept {
        auto st=member_data(r.child,w.child,depth,out);
        if(st!=Status::Ok || out.verdict!=Verdict::Assignable || !w.key)return st;
        WireAssignment holder;
        st=key_holder(r.child,w.child,depth,holder);if(st!=Status::Ok)return st;
        out.verdict=holder.verdict;return Status::Ok;
    }

    Status final_structure(const WireSchemaNode& reader,const WireSchemaNode& writer,
                           std::size_t depth,WireAssignment& out) noexcept {
        if(reader.extensibility!=writer.extensibility){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(reader.extensibility==WireAggregateExt::Appendable)
            return extensible_structure(reader,writer,true,depth,out);
        // MUTABLE은 공통 member index가 아니라 ID/name 대응으로 비교한다.
        if(reader.extensibility==WireAggregateExt::Mutable)
            return extensible_structure(reader,writer,false,depth,out);
        if(reader.extensibility!=WireAggregateExt::Final)return Status::Ok;
        if(reader.members.size()!=writer.members.size()){out.verdict=Verdict::NotAssignable;return Status::Ok;}
        if(reader.members.empty())return Status::Ok;
        bool all_proven=true;
        for(std::size_t i=0;i<reader.members.size();++i){
            const auto& r=reader.members[i];const auto& w=writer.members[i];
            auto st=budget_.charge(1,1,0);if(st!=Status::Ok)return st;
            if(r.id!=w.id || r.optional!=w.optional){out.verdict=Verdict::NotAssignable;return Status::Ok;}
            // 다른 key/MU 선정은 현재 projection의 양의 FINAL 증거에 포함되지 않는다.
            if(r.key!=w.key || r.must_understand!=w.must_understand)all_proven=false;
            st=budget_.charge((std::min)(r.name.size(),w.name.size()),0,0);if(st!=Status::Ok)return st;
            if(!options_.ignore_member_names && r.name!=w.name){out.verdict=Verdict::NotAssignable;return Status::Ok;}
            WireAssignment child;
            st=structure_member(r,w,depth+1,child);if(st!=Status::Ok)return st;
            if(child.verdict==Verdict::NotAssignable){out.verdict=child.verdict;return Status::Ok;}
            if(child.verdict!=Verdict::Assignable)all_proven=false;
            // writer key bound/related holder는 structure_member에서 검사했다.
        }
        if(all_proven)out.verdict=Verdict::Assignable;
        return Status::Ok;
    }

    // Table 19: 공통 ID/name 관계, 필수 MU/key의 양쪽 존재, APPENDABLE의
    // 공통 index/optional 조건을 검사한다. 양의 강한 호환성은 검증된
    // primitive/string 멤버만 증명한다. 복합 KeyErased/KeyHolder는 보류한다.
    Status extensible_structure(const WireSchemaNode& reader,const WireSchemaNode& writer,
                                bool ordered,std::size_t depth,WireAssignment& out,bool erase_keys=false) noexcept {
        bool all_proven=true,common=false;
        const auto reject=[&](){out.verdict=Verdict::NotAssignable;return Status::Ok;};
        if(ordered){
            const auto prefix=(std::min)(reader.members.size(),writer.members.size());
            for(std::size_t i=0;i<prefix;++i){
                auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(reader.members[i].id!=writer.members[i].id ||
                   reader.members[i].optional!=writer.members[i].optional)return reject();
            }
        }
        // 어느 쪽이든 key 및 non-optional MU가 사라지면 타입 조건 위반이다.
        for(const auto& r:reader.members){
            bool found=false;
            for(const auto& w:writer.members){
                auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                st=budget_.charge((std::min)(r.name.size(),w.name.size()),0,0);if(st!=Status::Ok)return st;
                const bool same_id=r.id==w.id,same_name=r.name==w.name;
                if(!options_.ignore_member_names && same_id!=same_name){
                    if(compact_r_ && !same_id)return Status::Ok;
                    return reject();
                }
                if(same_id){found=true;if(!compact_r_)break;}
            }
            if(!found){
                // §7.6.3.4: reader에만 있는 필수 필드의 widening을 금지한다.
                if((options_.prevent_type_widening && !r.optional) ||
                   (!erase_keys && r.key) || (r.must_understand && !r.optional))return reject();
            }
        }
        for(const auto& w:writer.members){
            const WireAggregateMember* matched=nullptr;
            for(const auto& r:reader.members){
                const auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(r.id==w.id){matched=&r;break;}
            }
            if(!matched){
                if((!erase_keys && w.key) || (w.must_understand && !w.optional))return reject();
                if(w.must_understand && !native_pair_ && !compact_r_)all_proven=false;
                continue;
            }
            common=true;const auto& r=*matched;
            if((!erase_keys && r.key!=w.key) || r.optional!=w.optional)all_proven=false;
            auto to=r.child,from=w.child;
            auto st=resolve(target_,to,budget_);if(st!=Status::Ok)return st;
            st=resolve(source_,from,budget_);if(st!=Status::Ok)return st;
            const auto& rn=target_[to];const auto& wn=source_[from];
            const auto leaf=wire_leaf_assignment(rn.kind,wn.kind);
            if(!leaf){
                WireAssignment child;
                st=erase_keys?member_data(r.child,w.child,depth+1,child):structure_member(r,w,depth+1,child);if(st!=Status::Ok)return st;
                if(child.verdict==Verdict::NotAssignable)return reject();
                if(child.verdict!=Verdict::Assignable)all_proven=false;
                continue;
            }
            if(!*leaf)return reject();
            const auto policy=string_policy(rn,wn);
            if(policy==Verdict::NotAssignable)return reject();
            if(policy!=Verdict::Assignable)all_proven=false;
            if(!erase_keys && w.key && (wn.kind==Kind::String8 || wn.kind==Kind::String16)){
                const auto fits=all_lengths_fit(rn,wn);
                if(fits==false)return reject();
                if(!fits)all_proven=false;
            }
        }
        if(!common)return reject();
        if(all_proven)out.verdict=Verdict::Assignable;
        return Status::Ok;
    }

    Status final_union(const WireSchemaNode& reader,const WireSchemaNode& writer,std::size_t depth,WireAssignment& out) noexcept {
        if(reader.extensibility!=writer.extensibility || reader.discriminator_key!=writer.discriminator_key){
            out.verdict=Verdict::NotAssignable;return Status::Ok;
        }
        if(!reader.extensibility)return Status::Ok;
        return union_partitions(reader,writer,depth,out);
    }

    // Table 19의 규칙을 공통 wire
    // projection에도 적용한다. FINAL은 양쪽 명시 label 집합/default 존재가
    // 동일해야 하고 extensible은 공통 명시 label을 요구한다.
    Status union_partitions(const WireSchemaNode& reader,const WireSchemaNode& writer,
                            std::size_t depth,WireAssignment& out,bool erase_keys=false) noexcept {
        WireAssignment discriminator;
        auto st=node(*reader.discriminator,*writer.discriminator,depth+1,discriminator);
        if(st!=Status::Ok)return st;
        if(discriminator.verdict!=Verdict::Assignable){out.verdict=discriminator.verdict;return Status::Ok;}
        // Native non-key discriminator의 domain 차이는 변환 시 reader 정책으로 처리한다.
        // 원격 또는 key는 기존 동일 domain 증명을 유지한다.
        auto rd_index=*reader.discriminator,wd_index=*writer.discriminator;
        st=resolve(target_,rd_index,budget_);if(st!=Status::Ok)return st;
        st=resolve(source_,wd_index,budget_);if(st!=Status::Ok)return st;
        const auto& rdomain=target_[rd_index];const auto& wdomain=source_[wd_index];
        if(rdomain.kind==Kind::Enum || wdomain.kind==Kind::Enum){
            if(rdomain.kind!=wdomain.kind)return Status::Ok;
            const bool runtime_domain=native_pair_ && !reader.discriminator_key &&
                reader.discriminator_try_construct.has_value() && writer.discriminator_try_construct.has_value();
            if(!runtime_domain && rdomain.enumerated.size()!=wdomain.enumerated.size())return Status::Ok;
            for(std::size_t i=0;!runtime_domain && i<rdomain.enumerated.size();++i){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(rdomain.enumerated[i].value!=wdomain.enumerated[i].value)return Status::Ok;
            }
        }
        const bool final=reader.extensibility==WireAggregateExt::Final;
        const auto reject=[&](){out.verdict=Verdict::NotAssignable;return Status::Ok;};
        const WireAggregateMember* rd=nullptr;
        const WireAggregateMember* wd=nullptr;
        for(const auto& r:reader.members){
            st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
            if(r.default_branch)rd=&r;
            for(const auto& w:writer.members){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                st=budget_.charge((std::min)(r.name.size(),w.name.size()),0,0);if(st!=Status::Ok)return st;
                if(!options_.ignore_member_names && (r.id==w.id)!=(r.name==w.name)){
                    if(compact_r_ && r.id!=w.id)return Status::Ok;
                    return reject();
                }
            }
        }
        for(const auto& w:writer.members){
            st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
            if(w.default_branch)wd=&w;
        }
        bool all_proven=true,common=false,invalid=false;
        const auto match=[&](const WireAggregateMember& r,const WireAggregateMember& w){
            WireAssignment child;
            // Preserve the KeyErased view through branch dispatch. The enclosing
            // key member checks KeyHolder separately via union_key_coverage.
            const auto result=erase_keys?member_data(r.child,w.child,depth+1,child)
                                        :node(r.child,w.child,depth+1,child);
            if(result!=Status::Ok)return result;
            if(child.verdict==Verdict::NotAssignable)invalid=true;
            if(child.verdict!=Verdict::Assignable)all_proven=false;
            return Status::Ok;
        };
        for(const auto& w:writer.members){
            for(const auto label:w.labels){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                const WireAggregateMember* r=nullptr;
                st=find_label(reader,label,r);if(st!=Status::Ok)return st;
                if(r)common=true;
                else if(final)return reject();
                else {
                    if(options_.prevent_type_widening)all_proven=false;
                    if(rd)r=rd;
                }
                if(r){st=match(*r,w);if(st!=Status::Ok)return st;if(invalid)return reject();}
            }
        }
        if(!final && !common)return reject();
        for(const auto& r:reader.members){
            for(const auto label:r.labels){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                const WireAggregateMember* w=nullptr;
                st=find_label(writer,label,w);if(st!=Status::Ok)return st;
                if(!w && final)return reject();
                if(!w && options_.prevent_type_widening)all_proven=false;
                if(!w && wd){st=match(r,*wd);if(st!=Status::Ok)return st;if(invalid)return reject();}
            }
        }
        if(final && bool(rd)!=bool(wd))return reject();
        if(options_.prevent_type_widening && bool(rd)!=bool(wd))all_proven=false;
        // 표준 관련 타입의 default designation 자체도 비교한다.
        if(rd && wd){st=match(*rd,*wd);if(st!=Status::Ok)return st;if(invalid)return reject();}
        if(all_proven)out.verdict=Verdict::Assignable;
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
    std::optional<RepresentationId> encoding_;
    WireAssignmentOptions options_;
    bool native_pair_;
    std::array<std::optional<ActivePair>,64> path_{};
};

} // namespace dds::xtypes::detail
