#pragma once
// R2 DESIGN ONLY: Host-generated typed direct CDR; no TypeRef
#include "COMMON.hpp"
#include "CDR.hpp"
namespace dds::xtypes::design_r2 {
template<class T> struct TypeTraits;
// Opt-in only: a generated or reviewed specialization proves the concrete candidate/publication pair.
// A specialization provides Status preflight(const T&, const T&) noexcept and
// void publish(T& target, T& candidate) noexcept; no allocation, no alias, compatible allocators.
// noexcept expression is necessary, not sufficient; unsupported T rejected before target mutation.
// First concrete candidates: bool/int32_t, independent local scalar, no-throw assignment and trivial destruction.
// Bare scalar decode uses borrowed Core input and validates complete extent before assignment.
// Extend by type-specific construction, destruction,
// allocation domain, internal nonalias and no-throw publish evidence; no arbitrary T or staging.
// Candidate only until full framing and semantic checks; publish before consumed/output success.
// Generated composite preflight validates all members and allocator domains before any target write.
// Publish uses only reviewed nonthrowing swaps/assignments; optional/union transitions require
// nonthrowing move/destruction of all participating alternatives. No generic arbitrary T swap.
template<class T> struct StaticPublishTraits { static constexpr bool supported = false; };
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status decode_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t&) noexcept;
    // Optional reusable typed staging only for reviewed same-account, independent candidate traits.
    // Unsupported until preflight proves allocator compatibility and no alias; target unchanged.
    static Status decode_with_staging(ByteView, const DecodePolicy&, T& target, T& staging, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
}
