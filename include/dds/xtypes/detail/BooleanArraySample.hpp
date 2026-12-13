#pragma once

#include "CanonicalBoolean.hpp"
#include "TypedCollectionReadStorage.hpp"
#include "ScalarSample.hpp"
#include "TypedArrayLayout.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class BooleanArrayAccess;
class BooleanArrayXcdr2Binding;

class BooleanArraySample final {
    using Storage=TypedCollectionReadStorage<std::uint8_t,bool,TypedArrayLayout::FlatIndex>;

public:
    using FlatIndex=TypedArrayLayout::FlatIndex;
    using ReadLease=Storage::ReadLease;

    BooleanArraySample(TypeRef type,const bool* initial,std::size_t count,TypedArrayLimits limits={})
        : layout_(std::move(type),Kind::Boolean,limits),
          storage_(limits.storage_bytes,limits.account_control_block) {
        if (!initial || count!=layout_.extent())
            throw std::invalid_argument("Boolean array initialization extent");
        auto& values=storage_.mutable_values();
        values.resize(count);
        for (std::size_t i=0;i<count;++i) values[i]=static_cast<std::uint8_t>(initial[i]);
    }

    explicit BooleanArraySample(TypeRef type,TypedArrayLimits limits={})
        : layout_(std::move(type),Kind::Boolean,limits),
          storage_(limits.storage_bytes,limits.account_control_block) {
        const auto value=std::get<bool>(ScalarSample(layout_.element_type(),{},limits.type_steps).read());
        storage_.mutable_values().assign(layout_.extent(),static_cast<std::uint8_t>(value));
    }

    BooleanArraySample(const BooleanArraySample&)=delete;
    BooleanArraySample& operator=(const BooleanArraySample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return storage_.values().size(); }

    FlatIndex flatten(const std::vector<std::uint32_t>& coordinates,std::size_t steps=1000000) const {
        return layout_.flatten(coordinates,steps);
    }

    bool read_at(FlatIndex index) const { return storage_.values()[layout_.position(index)]!=0; }
    void write_at(FlatIndex index,bool value) {
        storage_.mutable_values()[layout_.position(index)]=static_cast<std::uint8_t>(value);
    }

    void copy_into(bool* out,std::size_t count) const {
        if (!out || count!=storage_.values().size()) throw std::invalid_argument("Boolean array output extent");
        for (std::size_t i=0;i<count;++i) out[i]=storage_.values()[i]!=0;
    }

    ReadLease loan_read(FlatIndex first,std::size_t count) { return storage_.loan_read(first,count); }
    void return_loan(ReadLease& lease) { storage_.return_loan(lease); }

private:
    friend class BooleanArrayAccess;

    TypedArrayLayout layout_;
    Storage storage_;
};

class BooleanArrayAccess final {
public:
    template<class Consumer>
    static auto read(const BooleanArraySample& sample,Consumer&& consume) {
        using Result=std::invoke_result_t<Consumer,const std::uint8_t*,std::size_t>;
        static_assert(!std::is_pointer_v<Result> && !std::is_reference_v<Result>,
                      "Boolean array access must return an owned result");
        return std::forward<Consumer>(consume)(sample.storage_.values().data(),sample.storage_.values().size());
    }

private:
    friend class BooleanArrayXcdr2Binding;

    // 불변 layout의 전체 flat extent로만 후보를 준비한다. decoder가 실패하면
    // 원래 저장은 유지되며 종류별 검사 및 loan 검사를 우회할 수 없다.
    template<class Reader>
    static auto prepare(BooleanArraySample& sample,std::size_t count,Reader&& read) {
        if (count!=sample.layout_.extent()) throw std::invalid_argument("Boolean array staging extent");
        using Stage=TypedCollectionDecodeStage<BooleanArraySample::Storage,BooleanArrayAccess,BooleanArrayXcdr2Binding>;
        return Stage(sample.storage_,count,[&](std::uint8_t* out) {
            std::forward<Reader>(read)(out);
            require_boolean_octets(out,count);
        });
    }
};

} // namespace dds::xtypes::detail
