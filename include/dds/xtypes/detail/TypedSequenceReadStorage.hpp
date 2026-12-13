#pragma once

#include "TypedCollectionReadStorage.hpp"
#include "TypedSequenceLayout.hpp"

namespace dds::xtypes::detail {

// Retain the existing internal sequence name and its distinct index domain.
template<class Stored,class Value=Stored>
using TypedSequenceReadStorage=TypedCollectionReadStorage<Stored,Value,SampleIndex>;

class Int32SequenceWriteAccess;
class BooleanSequenceAccess;
class Int32SequenceXcdr2Binding;
class BooleanSequenceXcdr2Binding;

// 정확한 sequence payload를 읽는 두 binding의 호출 중에만 사용하는 후보.
// reader가 성공해야 생성되며 원래 저장 owner와 같은 allocator를 유지한다.
template<class Stored,class Value=Stored>
class TypedSequenceDecodeStage final {
public:
    ~TypedSequenceDecodeStage()=default;
    TypedSequenceDecodeStage(const TypedSequenceDecodeStage&)=delete;
    TypedSequenceDecodeStage& operator=(const TypedSequenceDecodeStage&)=delete;

private:
    friend class Int32SequenceWriteAccess;
    friend class BooleanSequenceAccess;
    friend class Int32SequenceXcdr2Binding;
    friend class BooleanSequenceXcdr2Binding;

    using Storage=TypedSequenceReadStorage<Stored,Value>;
    using Values=typename Storage::Values;

    template<class Reader>
    TypedSequenceDecodeStage(Storage& target,const TypedSequenceLayout& layout,
            std::size_t count,Reader&& read)
        : target_(&target),candidate_(prepare(target,layout,count,std::forward<Reader>(read))) {}

    template<class Reader>
    static Values prepare(Storage& target,const TypedSequenceLayout& layout,
            std::size_t count,Reader&& read) {
        const auto& current=target.mutable_values();
        layout.check_size(count,current.max_size());
        return prepare_sample_storage(current,count,std::forward<Reader>(read));
    }

    // 전체 decode가 반환된 뒤만 호출한다. 대여를 다시 확인하고 같은
    // allocator의 저장을 한 번 교체한다. 교체 후 추가 할당은 없다.
    void commit() & {
        if (!target_) throw std::logic_error("sequence decode stage already committed");
        target_->mutable_values().swap(candidate_);
        target_=nullptr;
    }

    Storage* target_;
    Values candidate_;
};

} // namespace dds::xtypes::detail
