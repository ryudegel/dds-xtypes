// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "TypeObjectDto.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string_view>

namespace dds::xtypes::detail {

// Complete DTO의 구조체·유니온 로컬 제약을 공유한다. 타입 참조/상속 및
// 정규화한 discriminator 도메인은 native graph 검증에서 확인한다.
class CompleteAggregateValidation final {
public:
    static void validate(const type_object_preview::CompleteStructType& object,
            MemberIdRange id_range,std::size_t& steps) {
        validate_flags(object.flags);
        debit(steps,object.members.size());
        MemberIdentity identities;
        for (const auto& member:object.members)
            identities.add(member,id_range,0x3fu);
    }

    static void validate(const type_object_preview::CompleteUnionType& object,
            MemberIdRange id_range,std::size_t& steps) {
        validate_flags(object.flags);
        // 기존 native 경로는 discriminator의 TryConstruct를 Discard 또는
        // UseDefault로 제한한다. 타입의 실제 값 범위는 아래에서 추정하지 않는다.
        const auto action=object.discriminator_flags&3u;
        if ((object.discriminator_flags & ~0x23u) || action==0 || action==3 ||
            object.has_discriminator_annotations || object.members.empty())
            throw std::invalid_argument("invalid Complete union discriminator or branches");
        debit(steps,object.members.size());
        MemberIdentity identities;
        std::set<std::int32_t> labels;
        bool has_default=false;
        for (const auto& member:object.members) {
            identities.add(member,id_range,0x47u);
            const bool is_default=(member.flags & 0x40u)!=0;
            if ((member.labels.empty() && !is_default) || (is_default && has_default))
                throw std::invalid_argument("invalid Complete union default branch");
            has_default=has_default || is_default;
            debit(steps,member.labels.size());
            if (!std::is_sorted(member.labels.begin(),member.labels.end()))
                throw std::invalid_argument("unordered Annex B union labels");
            for (const auto label:member.labels)
                if (!labels.insert(label).second)
                    throw std::invalid_argument("duplicate Complete union label");
        }
    }

    // DTO를 이동하거나 순서를 바꾸지 않는다. caller의 누적 steps를
    // 실제 로컬 멤버/라벨 검사 전에 차감하며 그 외 타입에는 비용을 추가하지 않는다.
    static void validate(const type_object_preview::CompleteTypeObject& object,
            MemberIdRange id_range,std::size_t& steps) {
        if (const auto* structure=std::get_if<type_object_preview::CompleteStructType>(&object))
            validate(*structure,id_range,steps);
        if (const auto* variant=std::get_if<type_object_preview::CompleteUnionType>(&object))
            validate(*variant,id_range,steps);
    }

private:
    // 이름은 검사 중에만 원본 DTO를 빌린다. 상속된 멤버는 이 집합에 넣지 않는다.
    struct MemberIdentity {
        template<class Member>
        void add(const Member& member,MemberIdRange id_range,std::uint16_t allowed_flags) {
            if (!valid_member_id(member.id,id_range) || !valid_complete_name(member.name) ||
                member.has_annotations || (member.flags & ~allowed_flags) || (member.flags & 3u)==0 ||
                !ids.insert(member.id).second || !names.insert(member.name).second)
                throw std::invalid_argument("invalid or duplicate Complete aggregate member");
        }
        std::set<std::uint32_t> ids;
        std::set<std::string_view> names;
    };

    static void validate_flags(std::uint16_t flags) {
        const auto extensibility=flags&7u;
        if ((flags&~0x1fu) || (extensibility!=1 && extensibility!=2 && extensibility!=4))
            throw std::invalid_argument("invalid Complete aggregate flags");
    }

    static void debit(std::size_t& steps,std::size_t amount) {
        if (amount>steps) throw std::length_error("Complete aggregate validation work limit");
        steps-=amount;
    }
};

} // namespace dds::xtypes::detail
