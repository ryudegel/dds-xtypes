// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "OperationBudget.hpp"
#include "MemberId.hpp"
#include "TypeMetadata.hpp"
#include "BitsetLayout.hpp"
#include "UnionMemberIds.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dds::xtypes::type_object_preview { class OrdinaryRemoteSchema; }

namespace dds::xtypes::detail {

struct WireCollectionFlags {
    std::optional<bool> external;
    std::optional<TryConstruct> try_construct;
};
enum class WireAggregateExt {Final,Appendable,Mutable};
struct WireAggregateMember {
    MemberId id;
    std::uint32_t child;
    std::string name;
    bool key,optional,external;
    TryConstruct try_construct;
    std::vector<std::uint64_t> labels{};
    bool default_branch=false,reachable=true;
    bool must_understand=false;
    // 원래 aggregate의 base-first 선언 순번. non_serialized 제외 전의 순번이며
    // wire member 배열 위치/MemberId/LayoutAddress가 아니다. 원격 정규 목록에서 추정 금지.
    std::optional<std::uint32_t> source_declaration_index{};
};
// Enum의 signed literal value 또는 Bitmask의 bit position과 wire flags.
// canonical 순서는 선언 순서나 기본값 선택의 증거가 아니다.
struct WireEnumeratedEntry {
    std::int32_t value;
    std::uint16_t flags;
    std::string name;
};
struct WireSchemaNode {
    Kind kind=Kind::None;
    // 값 없음은 Unknown이다. 알려진 0은 sequence/map/text의 unbounded 선언이다.
    std::optional<std::uint32_t> bound;
    std::optional<std::uint32_t> element,key,related,discriminator;
    bool discriminator_key=false;
    std::vector<std::uint32_t> dimensions;
    WireCollectionFlags element_flags,key_flags;
    std::optional<WireAggregateExt> extensibility;
    // 검증된 native 또는 원격 source의 직렬화 멤버만 수용한다.
    std::vector<WireAggregateMember> members;
    std::optional<std::uint16_t> bit_bound;
    std::vector<WireEnumeratedEntry> enumerated;
    // Native 선언에서만 확정되는 의미 정보. Annex B 정규 목록에서 추정 금지.
    std::optional<Extensibility> enumerated_ext;
    std::optional<std::int32_t> enum_default_value;
    // Annex B에서 관찰 가능한 logical bitfield만 저장한다.
    // 원격 Annex B에서는 전체 extent가 Unknown이다. native만 선언 extent를 보존.
    // 절대 bit position은 sample CDR offset이나 C++ ABI가 아니다.
    std::vector<BitfieldSpec> bitfields;
    std::optional<std::uint32_t> bitset_extent;
    // 검증된 NativeSchema의 enum 선언만 이름 무시 opt-in을 증명할 수 있다.
    bool enum_ignore_literal_names=false;
    // Union discriminator의 선언 action과 source ID 정책은 독립 evidence다.
    // 원격 TypeObject에 없는 ID 정책은 Unknown으로 남긴다.
    std::optional<TryConstruct> discriminator_try_construct{};
    std::optional<UnionIdPolicy> union_id_policy{};
};

class WireSchema final {
public:
    explicit operator bool() const noexcept {return bool(state_);}
    bool same_snapshot(const WireSchema& other) const noexcept {return state_ && state_==other.state_;}
    // 단순 graph shape 검사와 검증된 TypeArena의 재귀 의미 증거를 구분한다.
    bool has_verified_component_evidence() const noexcept {return state_ && state_->verified_components;}
    bool has_native_graph_evidence() const noexcept {return state_ && state_->native_graph;}
    std::uint32_t root() const noexcept {return state_?state_->root:0;}
    const std::vector<WireSchemaNode>* nodes() const & noexcept {return state_?&state_->nodes:nullptr;}
    const std::vector<WireSchemaNode>* nodes() const && =delete;

    // CDR, TypeArena와 독립인 불변 projection. 이 검사는 표현/인덱스 구조만 확정한다.
    static Status validate_graph(const std::vector<WireSchemaNode>& nodes,std::uint32_t root,
                                 OperationBudget& budget,WireSchema& out) noexcept {
        try{
            auto st=validate(nodes,root,budget);if(st!=Status::Ok)return st;
            st=charge_nodes(nodes.size(),budget);if(st!=Status::Ok)return st;
            for(const auto& node:nodes){
                st=budget.charge(node.dimensions.size(),0,node.dimensions.size()*sizeof(std::uint32_t));
                if(st!=Status::Ok)return st;
            }
            out.state_=std::make_shared<State>(State{root,nodes});return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

private:
    friend class NativeSchema;
    friend class ::dds::xtypes::type_object_preview::OrdinaryRemoteSchema;
    struct State {std::uint32_t root;std::vector<WireSchemaNode> nodes;bool native_graph=false,verified_components=false;};

    static Status charge_nodes(std::size_t count,OperationBudget& budget) noexcept {
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count>(max-sizeof(State))/sizeof(WireSchemaNode))return Status::LimitExceeded;
        return budget.charge(count,count,sizeof(State)+count*sizeof(WireSchemaNode));
    }

    // Unknown은 허용하되, 알려진 flag의 enum 범위와 적용 위치는 검증한다.
    static bool valid_action(TryConstruct action) noexcept {
        return action==TryConstruct::Discard || action==TryConstruct::UseDefault || action==TryConstruct::Trim;
    }
    static bool valid_flags(const WireCollectionFlags& flags,bool admitted) noexcept {
        if(!admitted)return !flags.external && !flags.try_construct;
        return !flags.try_construct || valid_action(*flags.try_construct);
    }
    static bool valid_aggregate_ext(WireAggregateExt ext) noexcept {
        return ext==WireAggregateExt::Final || ext==WireAggregateExt::Appendable || ext==WireAggregateExt::Mutable;
    }
    static Status validate(const std::vector<WireSchemaNode>& nodes,std::uint32_t root,
                           OperationBudget& budget,bool native_members=false,bool remote_enumerated=false) {
        const auto count=nodes.size();
        if(root>=count || count>(std::numeric_limits<std::uint32_t>::max)())return Status::InvalidArgument;
        auto st=budget.charge(count,count,count);if(st!=Status::Ok)return st;
        const auto edge=[count](const auto& item){return !item || *item<count;};
        for(const auto& node:nodes){
            // Only trusted native and verified remote projections can supply this policy.
            if(!remote_enumerated && node.enum_ignore_literal_names)return Status::Malformed;
            const auto kind=node.kind;
            const bool collection=kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map;
            const bool text=kind==Kind::String8 || kind==Kind::String16;
            const bool aggregate=(kind==Kind::Structure || kind==Kind::Union) && native_members;
            const bool enumerated=(kind==Kind::Enum || kind==Kind::Bitmask) && remote_enumerated;
            const bool bitset=kind==Kind::Bitset && remote_enumerated;
            if(!is_primitive(kind) && !text && !collection && !aggregate && !enumerated && !bitset && kind!=Kind::Alias)
                return Status::Unsupported;
            if(bitset){
                st=budget.charge(node.bitfields.size(),0,0);if(st!=Status::Ok)return st;
                std::uint32_t end=0;
                for(const auto& field:node.bitfields){
                    if(!valid_wire_bitfield(field.holder,field.width) ||
                       field.position>(std::numeric_limits<std::uint16_t>::max)() || field.position<end)
                        return Status::Malformed;
                    end=field.position+field.width;
                }
                if(node.bitset_extent && end>*node.bitset_extent)return Status::Malformed;
            }else if(!node.bitfields.empty() || node.bitset_extent)return Status::Malformed;
            if(enumerated){
                if(!node.bit_bound || !*node.bit_bound || *node.bit_bound>(kind==Kind::Enum?32u:64u) ||
                   (kind==Kind::Enum && node.enumerated.empty()))return Status::Malformed;
                st=budget.charge(node.enumerated.size(),0,0);if(st!=Status::Ok)return st;
                if(node.enumerated_ext && !valid_ext(*node.enumerated_ext))return Status::Malformed;
                if(kind!=Kind::Enum && (node.enum_default_value || node.enum_ignore_literal_names))
                    return Status::Malformed;
                bool default_found=!node.enum_default_value,explicit_default=false;
                std::optional<std::int32_t> previous;
                for(const auto& entry:node.enumerated){
                    if(previous && entry.value<=*previous)return Status::Malformed;
                    if(kind==Kind::Enum){
                        if(!enum_fits_holder(*node.bit_bound,entry.value) || (entry.flags&~0x40u))
                            return Status::Malformed;
                        if(entry.flags&0x40u){
                            if(explicit_default || (node.enum_default_value && *node.enum_default_value!=entry.value))
                                return Status::Malformed;
                            explicit_default=true;
                        }
                        if(node.enum_default_value==entry.value)default_found=true;
                    }else if(entry.value<0 || entry.value>=*node.bit_bound || entry.flags)
                        return Status::Malformed;
                    previous=entry.value;
                }
                if(!default_found)return Status::Malformed;
            }else if(node.bit_bound || !node.enumerated.empty() || node.enumerated_ext ||
                     node.enum_default_value || node.enum_ignore_literal_names)
                return Status::Malformed;
            if(aggregate!=node.extensibility.has_value() || (!aggregate && !node.members.empty()) ||
               (node.extensibility && !valid_aggregate_ext(*node.extensibility)) ||
               node.discriminator.has_value()!=(kind==Kind::Union) || !edge(node.discriminator) ||
               (kind!=Kind::Union && (node.discriminator_key || node.discriminator_try_construct || node.union_id_policy)) ||
               (node.discriminator_try_construct &&
                *node.discriminator_try_construct!=TryConstruct::Discard &&
                *node.discriminator_try_construct!=TryConstruct::UseDefault) ||
               (node.union_id_policy && *node.union_id_policy!=UnionIdPolicy::SeparateDiscriminator &&
                *node.union_id_policy!=UnionIdPolicy::ReserveZero) ||
               !valid_flags(node.element_flags,collection) || !valid_flags(node.key_flags,kind==Kind::Map))
                return Status::Malformed;
            if(aggregate){
                st=budget.charge(node.members.size(),0,0);if(st!=Status::Ok)return st;
                bool default_seen=false;
                std::optional<std::uint32_t> previous_declaration;
                for(const auto& m:node.members){
                    if(m.child>=count || !valid_action(m.try_construct))return Status::Malformed;
                    if(m.source_declaration_index){
                        if(previous_declaration && *m.source_declaration_index<=*previous_declaration)
                            return Status::Malformed;
                        previous_declaration=m.source_declaration_index;
                    }
                    if(node.union_id_policy==UnionIdPolicy::ReserveZero && m.id==0)
                        return Status::Malformed;
                    if(kind==Kind::Structure){
                        if(!m.labels.empty() || m.default_branch || !m.reachable ||
                           (m.key && (m.optional || !m.must_understand)))return Status::Malformed;
                    }else{
                        if(m.key || m.optional || (!m.default_branch && m.labels.empty()) ||
                           (m.default_branch && default_seen) || (!m.labels.empty() && !m.reachable))
                            return Status::Malformed;
                        default_seen=default_seen || m.default_branch;
                    }
                }
            }
            if(!edge(node.related) || !edge(node.element) || !edge(node.key) ||
               node.related.has_value()!=(kind==Kind::Alias) ||
               node.element.has_value()!=collection || node.key.has_value()!=(kind==Kind::Map) ||
               (node.bound && !text && kind!=Kind::Sequence && kind!=Kind::Map))
                return Status::Malformed;
            if(kind==Kind::Array){
                if(node.dimensions.empty() || node.dimensions.size()>32)return Status::Malformed;
                st=budget.charge(node.dimensions.size(),0,0);if(st!=Status::Ok)return st;
                for(auto extent:node.dimensions)if(!extent)return Status::Malformed;
            }else if(!node.dimensions.empty())return Status::Malformed;
        }

        // Alias-only 순환은 의미 정보를 얻지 못하는 경로다. 실제 collection
        // edge는 결합된 snapshot에 보존하여 후속 호환성 검사가 사용할 수 있게 한다.
        std::vector<std::uint8_t> marks(count,0);
        for(std::size_t i=0;i<count;++i){
            auto node=static_cast<std::uint32_t>(i);
            while(nodes[node].related && marks[node]!=2){
                st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                if(marks[node]==1)return Status::Malformed;
                marks[node]=1;node=*nodes[node].related;
            }
            node=static_cast<std::uint32_t>(i);
            while(marks[node]==1){
                st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                marks[node]=2;node=*nodes[node].related;
            }
        }
        return Status::Ok;
    }

    std::shared_ptr<const State> state_;
};

} // namespace dds::xtypes::detail
