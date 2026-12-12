#pragma once
#include "ScalarSample.hpp"
#include <vector>

namespace dds::xtypes::detail {
struct StructureSampleLimits {
    std::size_t slots=100000;
    std::size_t layout_steps=1000000;
    std::size_t value_steps=1000000;
};

// 고정 구조체의 Boolean/Int32 필드와 optional 존재 상태를 보관한다.
class StructureScalarSample final {
public:
    using MemberId=StructureSlotLayout::MemberId;
    struct InitialValue { MemberId member; ScalarSampleValue value; };

    explicit StructureScalarSample(TypeRef type,const std::vector<InitialValue>& initial={},
                                   StructureSampleLimits limits={})
        : layout_(std::move(type),limits.slots,limits.layout_steps) {
        fields_.reserve(layout_.slot_count());
        auto steps=limits.value_steps;
        for (std::size_t slot=0; slot<layout_.slot_count(); ++slot) {
            const auto member=layout_.member_at({slot});
            const auto kind=ScalarSample::value_kind(member.get_type(),steps);
            const auto selected=member.default_selection_with_budget(steps);
            fields_.push_back({kind,selected.kind==MemberDefaultKind::Absent,
                               ScalarSample::declared_default(kind,selected),std::nullopt});
        }
        if (initial.size()>fields_.size()) throw std::invalid_argument("too many initial field values");
        for (const auto& item:initial) {
            auto& field=fields_[slot_of(item.member)];
            if (field.value) throw std::invalid_argument("duplicate initial field value");
            field.value=ScalarSample::validated(field.kind,item.value);
        }
        for (auto& field:fields_)
            if (!field.value) set_default(field);
    }

    TypeRef model_type() const { return layout_.model_type(); }
    std::optional<ScalarSampleValue> read(MemberId id) const { return fields_[slot_of(id)].value; }
    void write(MemberId id,ScalarSampleValue value) {
        auto& field=fields_[slot_of(id)];
        field.value=ScalarSample::validated(field.kind,value);
    }
    void clear(MemberId id) { set_default(fields_[slot_of(id)]); }

    // 이 저장소는 현재 존재하는 값을 슬롯 순서로 노출한다.
    StructureSampleIndexView sample_indices() const {
        std::vector<StructureSlotLayout::SlotIndex> visible;
        for (std::size_t slot=0; slot<fields_.size(); ++slot)
            if (fields_[slot].value) visible.push_back({slot});
        return StructureSampleIndexView(layout_,visible,fields_.size(),fields_.size());
    }
    MemberId member_at(SampleIndex index) const {
        return MemberId{layout_.member_at(sample_indices().slot_at(index)).get_id().value()};
    }

private:
    struct Field {
        Kind kind;
        bool optional;
        std::optional<ScalarSampleValue> initial;
        std::optional<ScalarSampleValue> value;
    };

    std::size_t slot_of(MemberId id) const {
        const auto slot=layout_.find_slot(id);
        if (!slot) throw std::out_of_range("structure sample member");
        return slot->value;
    }
    static void set_default(Field& field) {
        if (field.optional) field.value.reset();
        else field.value=ScalarSample::require_default(field.initial);
    }

    StructureSlotLayout layout_;
    std::vector<Field> fields_;
};
} // namespace dds::xtypes::detail
