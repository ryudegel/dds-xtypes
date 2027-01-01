// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/KeyHash.hpp>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace dds::xtypes::detail {

// Canonical PLAIN_CDR2 BE output for an already-lowered fixed scalar KeyHolder.
// The caller supplies exact schema size and values in canonical MemberId order.
class FixedScalarKeyWriter final {
public:
    explicit FixedScalarKeyWriter(std::size_t schema_size)
        : size_(schema_size),buffer_(cdr::CdrVersion::XCDR2,cdr::Endianness::BIG,schema_size) {
        if (!buffer_.reserve_output(size_)) throw std::length_error("key output reserve");
    }

    FixedScalarKeyWriter(const FixedScalarKeyWriter&)=delete;
    FixedScalarKeyWriter& operator=(const FixedScalarKeyWriter&)=delete;

    void write_bool(bool value) {
        if (!cdr::ValueCodec::write_bool(buffer_,value)) throw std::length_error("key output write");
    }

    void write_int32(std::int32_t value) {
        if (!buffer_.write_scalar(&value,sizeof(value))) throw std::length_error("key output write");
    }

    KeyHash finish() const {
        const auto extent=buffer_.input_size();
        if (extent!=size_) throw std::logic_error("fixed key size mismatch");
        const auto data=extent?std::string_view(reinterpret_cast<const char*>(buffer_.input_data()),extent)
                              :std::string_view{};
        return finish_key_hash(data,size_,size_);
    }

private:
    const std::size_t size_;
    cdr::CdrBuffer buffer_;
};

} // namespace dds::xtypes::detail
