#pragma once

#include "TypedCollectionReadStorage.hpp"
#include "ScalarSample.hpp"
#include "TypedArrayLayout.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class Int32ArrayAccess;
class Int32ArrayXcdr2Binding;

using Int32ArrayLimits=TypedArrayLimits;

// Fixed explicit initialization of an Int32 array. Source and destination
// pointer ranges are caller-owned and are used only during the call.
class Int32ArraySample final {
    using Storage=TypedCollectionReadStorage<std::int32_t,std::int32_t,TypedArrayLayout::FlatIndex>;

public:
    using FlatIndex=TypedArrayLayout::FlatIndex;
    using ReadLease=Storage::ReadLease;

    Int32ArraySample(TypeRef type,const std::int32_t* initial,std::size_t count,Int32ArrayLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          storage_(limits.storage_bytes,limits.account_control_block) {
        if (!initial || count!=layout_.extent())
            throw std::invalid_argument("Int32 array initialization extent");
        storage_.mutable_values().assign(initial,initial+count);
    }

    explicit Int32ArraySample(TypeRef type,Int32ArrayLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          storage_(limits.storage_bytes,limits.account_control_block) {
        const auto value=std::get<std::int32_t>(ScalarSample(layout_.element_type(),{},limits.type_steps).read());
        storage_.mutable_values().assign(layout_.extent(),value);
    }

    Int32ArraySample(const Int32ArraySample&)=delete;
    Int32ArraySample& operator=(const Int32ArraySample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return storage_.values().size(); }

    FlatIndex flatten(const std::vector<std::uint32_t>& coordinates,std::size_t steps=1000000) const {
        return layout_.flatten(coordinates,steps);
    }

    std::int32_t read_at(FlatIndex index) const { return storage_.values()[layout_.position(index)]; }
    void write_at(FlatIndex index,std::int32_t value) { storage_.mutable_values()[layout_.position(index)]=value; }

    void copy_into(std::int32_t* out,std::size_t count) const {
        if (!out || count!=storage_.values().size()) throw std::invalid_argument("Int32 array output extent");
        std::copy(storage_.values().begin(),storage_.values().end(),out);
    }

    ReadLease loan_read(FlatIndex first,std::size_t count) { return storage_.loan_read(first,count); }
    void return_loan(ReadLease& lease) { storage_.return_loan(lease); }

private:
    friend class Int32ArrayAccess;

    TypedArrayLayout layout_;
    Storage storage_;
};

// Scoped internal access. Consumers must not retain values across the call.
class Int32ArrayAccess final {
public:
    template<class Consumer>
    static auto read(const Int32ArraySample& sample,Consumer&& consume) {
        using Result=std::invoke_result_t<Consumer,const std::int32_t*,std::size_t>;
        static_assert(!std::is_pointer_v<Result> && !std::is_reference_v<Result>,
                      "Array access must return an owned result");
        return std::forward<Consumer>(consume)(sample.storage_.values().data(),sample.storage_.values().size());
    }

private:
    friend class Int32ArrayXcdr2Binding;

    // 불변 layout의 전체 flat extent로만 후보를 준비한다. decoder가 실패하면
    // 원래 저장은 유지되며 종류별 검사 및 loan 검사를 우회할 수 없다.
    template<class Reader>
    static auto prepare(Int32ArraySample& sample,std::size_t count,Reader&& read) {
        if (count!=sample.layout_.extent()) throw std::invalid_argument("Int32 array staging extent");
        using Stage=TypedCollectionDecodeStage<Int32ArraySample::Storage,Int32ArrayAccess,Int32ArrayXcdr2Binding>;
        return Stage(sample.storage_,count,std::forward<Reader>(read));
    }
};

} // namespace dds::xtypes::detail
