#pragma once
// R2 DESIGN ONLY: Host-generated typed direct CDR; no TypeRef
#include "COMMON.hpp"
#include "CDR.hpp"
namespace dds::xtypes::design_r2 {
template<class T> struct TypeTraits;
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status decode_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_with_staging(ByteView, const DecodePolicy&, T&, T&, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
}
