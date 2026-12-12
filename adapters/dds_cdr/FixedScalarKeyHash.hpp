#pragma once
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/FixedScalarKeyLayout.hpp>
#include <dds/xtypes/detail/KeyHash.hpp>
#include <dds/xtypes/detail/StructureScalarSample.hpp>

namespace dds::xtypes::detail {
// 제한된 dynamic KeyHash adapter. 의미 lowering과 wire 크기를 미리 확정하고
// 실행 시 dense slot을 읽는다. Static runtime은 이 adapter에 의존하지 않는다.
// 일반 serialization plan, nested/collection 및 성능 최종 경로는 아니다.
class FixedScalarKeyHash final {
public:
    explicit FixedScalarKeyHash(TypeRef type,std::size_t max_slots=100000,
            std::size_t steps=1000000,std::size_t byte_limit=64u*1024u*1024u)
        : layout_(std::move(type),max_slots,steps) {
        cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,byte_limit);
        for (const auto& entry:layout_.entries())
            if (!size.scalar(entry.kind==Kind::Boolean?1u:4u)) throw std::length_error("fixed key size limit");
        size_=size.size();
    }
    std::size_t maximum_serialized_size() const noexcept { return size_; }
    KeyHash calculate(const StructureScalarSample& sample) const {
        if (!layout_.matches(sample.model_type())) throw std::invalid_argument("key plan schema mismatch");
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,cdr::Endianness::BIG,size_);
        if (!buffer.reserve_output(size_)) throw std::length_error("key output reserve");
        for (const auto& entry:layout_.entries()) {
            const auto value=sample.read_slot(layout_.model_type(),entry.slot);
            if (!value) throw std::logic_error("key value absent");
            bool ok=false;
            if (entry.kind==Kind::Boolean) ok=cdr::ValueCodec::write_bool(buffer,std::get<bool>(*value));
            else { const auto number=std::get<std::int32_t>(*value); ok=buffer.write_scalar(&number,sizeof(number)); }
            if (!ok) throw std::length_error("key output write");
        }
        if (buffer.input_size()!=size_) throw std::logic_error("fixed key size mismatch");
        return finish_key_hash({reinterpret_cast<const char*>(buffer.input_data()),buffer.input_size()},size_,size_);
    }
private:
    FixedScalarKeyLayout layout_;
    std::size_t size_=0;
};
} // namespace dds::xtypes::detail
