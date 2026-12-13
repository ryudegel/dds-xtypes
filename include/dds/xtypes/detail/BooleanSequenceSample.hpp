#pragma once

#include "CanonicalBoolean.hpp"
#include "ScalarSample.hpp"
#include "TypedSequenceReadStorage.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace dds::xtypes::detail {

class BooleanSequenceAccess;
class BooleanSequenceXcdr2Binding;

// A typed Boolean sequence with a contiguous canonical 0/1 byte block.
class BooleanSequenceSample final {
    using Storage=TypedSequenceReadStorage<std::uint8_t,bool>;

public:
    using ReadLease=Storage::ReadLease;

    explicit BooleanSequenceSample(TypeRef type,TypedSequenceLimits limits={})
        : layout_(std::move(type),Kind::Boolean,limits),
          storage_(limits.storage_bytes,limits.account_control_block) {}

    BooleanSequenceSample(const BooleanSequenceSample&)=delete;
    BooleanSequenceSample& operator=(const BooleanSequenceSample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return storage_.values().size(); }
    std::size_t element_limit() const noexcept { return layout_.element_limit(); }

    void read_into(SampleIndex first,bool* out,std::size_t count) const {
        const auto pos=layout_.range(first,count,storage_.values().size());
        require_buffer(out,count);
        for (std::size_t i=0;i<count;++i) out[i]=storage_.values()[pos+i]!=0;
    }

    void write_from(SampleIndex first,const bool* input,std::size_t count) {
        auto& values=storage_.mutable_values();
        const auto pos=layout_.range(first,count,values.size());
        require_buffer(input,count);
        assign(values,pos,input,count);
    }

    void append_from(const bool* input,std::size_t count) {
        auto& values=storage_.mutable_values();
        require_buffer(input,count);
        const auto old=values.size();
        values.resize(layout_.grown_size(old,count,values.max_size()));
        assign(values,old,input,count);
    }

    void resize(std::size_t size,std::size_t steps=1000000) {
        auto& values=storage_.mutable_values();
        layout_.check_size(size,values.max_size());
        if (size<=values.size()) {
            values.resize(size);
            return;
        }
        const auto value=std::get<bool>(ScalarSample(layout_.element_type(),{},steps).read());
        values.resize(size,static_cast<std::uint8_t>(value));
    }

    ReadLease loan_read(SampleIndex first,std::size_t count) { return storage_.loan_read(first,count); }
    void return_loan(ReadLease& lease) { storage_.return_loan(lease); }

private:
    friend class BooleanSequenceAccess;

    static void require_buffer(const bool* data,std::size_t count) {
        if (count && !data) throw std::invalid_argument("Boolean sequence buffer");
    }

    static void assign(Storage::Values& values,std::size_t offset,const bool* input,std::size_t count) noexcept {
        for (std::size_t i=0;i<count;++i) values[offset+i]=static_cast<std::uint8_t>(input[i]);
    }

    TypedSequenceLayout layout_;
    Storage storage_;
};

// Canonical Boolean octets stay under the sample's ownership.
class BooleanSequenceAccess final {
public:
    template<class Consumer>
    static auto read(const BooleanSequenceSample& sample,Consumer&& consume) {
        using Result=std::invoke_result_t<Consumer,const std::uint8_t*,std::size_t>;
        static_assert(!std::is_pointer_v<Result> && !std::is_reference_v<Result>,
                      "Boolean access must return an owned result");
        return std::forward<Consumer>(consume)(sample.storage_.values().data(),sample.storage_.values().size());
    }

private:
    friend class BooleanSequenceXcdr2Binding;

    // 후보는 reader와 canonical 0/1 검사를 마친 뒤에만 binding으로 돌아간다.
    template<class Reader>
    static auto prepare(BooleanSequenceSample& sample,std::size_t count,Reader&& read) {
        sample.layout_.check_size(count,sample.storage_.mutable_values().max_size());
        using Stage=TypedCollectionDecodeStage<BooleanSequenceSample::Storage,
            BooleanSequenceAccess,BooleanSequenceXcdr2Binding>;
        return Stage(sample.storage_,count,[&](std::uint8_t* out) {
                std::forward<Reader>(read)(out);
                require_boolean_octets(out,count);
            });
    }
};

} // namespace dds::xtypes::detail
