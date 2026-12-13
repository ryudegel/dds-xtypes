# Common — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## COMMON

Direct includes: none

```cpp
using MemberId = std::uint32_t;
// Strict 1.3 application range and 28-bit wire field are different.
// Existing detail::valid_member_id is the implementation authority; do not duplicate its policy.
inline constexpr MemberId application_member_id_max = 0x0fffbfffu;
inline constexpr MemberId wire_member_id_max = 0x0fffffffu;
// Missing ID is represented by optional internally. Public sentinel is mapping-owned (S05/S08).
using Bytes = std::vector<std::uint8_t>;
using KeyHash = std::array<std::uint8_t,16>; // relocate existing alias; not new hash algorithm
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
enum class [[nodiscard]] Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded, LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error };
// steps: logical operations; items: visited element/record positions;
// bytes: charged byte-processing/allocation work, not RSS; depth: active semantic depth.
// steps/items/bytes are cumulative within one operation; depth is a scoped limit.
struct Limits { std::size_t steps, items, depth, bytes; };
struct Binary128 { std::array<std::uint8_t,16> bits; }; // MSB-first canonical binary128 bits, not host long double
// Char8/Char16 values use validated unsigned code units in uint64_t, distinguished by Kind at the access/schema boundary.
using ScalarValue = std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128,std::string,std::u16string>;
// Fixed diagnostic storage avoids allocation while reporting failure.
enum class ErrorStage { Validation, Binding, Encoding, Decoding, Publication };
struct ErrorContext { Status code; ErrorStage stage; std::optional<std::size_t> offset; std::array<MemberId,32> path; std::size_t path_size; bool path_truncated; };
struct DiagnosticSink { ErrorContext* output; }; // optional non-owning call-local sink
class OperationBudget final {
public:
    explicit OperationBudget(Limits, DiagnosticSink = {nullptr}) noexcept;
    OperationBudget(const OperationBudget&) = delete;
    OperationBudget& operator=(const OperationBudget&) = delete;
    // All three counters are checked before any debit; failed charge changes none.
    // Successful debit is not refunded by stream/data rollback.
    Status charge(std::size_t steps, std::size_t items, std::size_t bytes) noexcept;
    Status enter() noexcept;
    void leave() noexcept;
    Limits remaining() const noexcept; // depth = remaining semantic nesting slots
    void record_failure(const ErrorContext&) noexcept; // first causal TERMINAL failure only; recovered alternatives are not errors
private:
    Limits remaining_;
    DiagnosticSink diagnostic_; bool failure_recorded_ = false;
    std::size_t active_depth_ = 0;
};
class DepthGuard final {
public:
    explicit DepthGuard(OperationBudget&) noexcept;
    ~DepthGuard() noexcept;
    DepthGuard(const DepthGuard&) = delete;
    DepthGuard& operator=(const DepthGuard&) = delete;
    Status status() const noexcept;
private:
    OperationBudget* entered_ = nullptr;
    Status status_;
};
// Pinned Core has local transactional counters, not a shared consumption callback.
// One allowance per top-level decode attempt; reserve conservatively, never refund.
// guard_depth is independent of semantic depth and must be 1..128.
struct CoreDecodeAllowance { std::size_t callback_elements, bulk_bytes, guard_depth; };
Status reserve_core_decode(OperationBudget&, CoreDecodeAllowance, std::size_t input_bytes) noexcept; // input_bytes = admitted extent, not remaining buffer capacity
enum class Encoding { Xcdr1, Xcdr2 };
enum class Endian { Little, Big };
enum class Framing { BarePayload, RtpsEncapsulation };
enum class MapProfile { NotApplicable, PrintedV13, Counted };
// XTypes13 denotes the RTPS identifier table common to 1.3 Table 60 and 1.4 beta Table 57.
// Default send selection is XTypes13 when RTPS framing is requested; bare requires None.
// This is a header policy only, not a claim of support for all 1.4 encoding rules.
enum class HeaderEdition { None, XTypes13, Rtps25 };
enum class WireFormat { Plain, Delimited, ParameterList };
enum class RootExtensibility { Final, Appendable, Mutable };
enum class SampleProjection { FullSample, KeyHolder, KeyErased, CanonicalKeyHash };
struct SampleProfile { Encoding encoding; Endian endian; WireFormat format; Framing framing; MapProfile map; HeaderEdition edition; SampleProjection projection; };
enum class Xcdr1HeaderPolicy { Strict, OpenDdsLegacyUserType };
// Receive-only, explicitly configured. Padded-length relaxation applies only to
// supported fully decoded known XCDR1 member paths, not arbitrary trailing bytes.
struct ReceiveCompatibility { Xcdr1HeaderPolicy xcdr1_header; bool allow_padded_length; bool ignore_unassigned_rtps_options; };
// Bounded explicit 16-bit IDs; sorted, unique, count <= capacity. No bit-shift by wire ID.
struct HeaderIdSet { std::array<std::uint16_t,32> values{}; std::uint8_t count = 0; };
// Bare receive profiles are explicit, independent of framed IDs and TX; bounded, unique, count <= capacity.
// Each raw SampleProfile is validated against the actual schema before binding. Empty means no bare receive.
struct BareProfileSet { std::array<SampleProfile,32> values{}; std::uint8_t count = 0; };
struct DecodePolicy { HeaderIdSet allowed_header_ids; HeaderEdition edition; MapProfile map; SampleProjection projection; ReceiveCompatibility compatibility; BareProfileSet allowed_bare_profiles{}; }; // edition/map/projection apply to framed admission; bare uses its own profile. Empty sets disable their respective RX.
struct FramedExtent { std::size_t sample_bytes; }; // known by transport, never guessed from header
class ValidatedProfile final {
public:
    ValidatedProfile() noexcept = default;
    static Status validate(SampleProfile, RootExtensibility, bool has_nonprimitive_map, ValidatedProfile&) noexcept;
    explicit operator bool() const noexcept;
    SampleProfile value() const noexcept; // precondition: nonempty validated handle
private:
    std::optional<SampleProfile> profile_;
};
struct FrameInfo { std::uint16_t identifier; std::uint8_t padding; std::size_t payload_offset, payload_size; ValidatedProfile profile; };
// Table lookup is not evidence of executable Core support.
Status resolve_header_id(const ValidatedProfile&, std::uint16_t&) noexcept;
// Required at static/dynamic binding and framed adapter admission before any CDR call.
// Pinned Core RTPS supports XTypes13 Table 60, not RTPS2.5 XCDR2 Table 10.3.
// XTYPES Core context is a distinct four-octet non-RTPS framing, not an alias.
Status validate_core_profile_support(const ValidatedProfile&) noexcept;
// Structural validation independent of TX; empty framed and bare sets permit TX-only support.
Status validate_decode_policy(const DecodePolicy&) noexcept;
// Actual schema-validated RX candidate, never TX; checks exact framed ID or explicit bare membership and Core support.
Status validate_decode_policy(const DecodePolicy&, const ValidatedProfile& receive_candidate) noexcept;
enum class SizeKind { Finite, Unbounded, Unknown };
struct SizeBound { SizeKind kind; std::size_t bytes; };
enum class FailureGuarantee { Strong, Basic };
struct Digest128 { std::array<std::uint8_t,16> bytes; };
Status digest_md5(ByteView, OperationBudget&, Digest128&) noexcept;
enum class KeyHashMode { Inline16, Md5 };
enum class KeySizeProofKind { ExactMaximum, ProvenUnbounded, LegalValueExceeds16 };
// Witness is a measured legal canonical shape, not a user sample or guessed upper bound.
struct KeySizeDecision { SizeBound maximum; KeyHashMode mode; KeySizeProofKind proof = KeySizeProofKind::ExactMaximum; std::size_t witness_bytes = 0; };
// KeyHash byte finishing is private to codec implementation; no free execution seam accepting unbound decisions.
```

~~~mermaid
classDiagram
namespace COMMON {
 class COMMON_ByteView
 class COMMON_MutableByteView
 class COMMON_Status
 class COMMON_Limits
 class COMMON_Binary128
 class COMMON_ErrorStage
 class COMMON_ErrorContext
 class COMMON_DiagnosticSink
 class COMMON_OperationBudget
 class COMMON_DepthGuard
 class COMMON_CoreDecodeAllowance
 class COMMON_Encoding
 class COMMON_Endian
 class COMMON_Framing
 class COMMON_MapProfile
 class COMMON_HeaderEdition
 class COMMON_WireFormat
 class COMMON_RootExtensibility
 class COMMON_SampleProjection
 class COMMON_SampleProfile
 class COMMON_Xcdr1HeaderPolicy
 class COMMON_ReceiveCompatibility
 class COMMON_HeaderIdSet
 class COMMON_BareProfileSet
 class COMMON_DecodePolicy
 class COMMON_FramedExtent
 class COMMON_ValidatedProfile
 class COMMON_FrameInfo
 class COMMON_SizeKind
 class COMMON_SizeBound
 class COMMON_FailureGuarantee
 class COMMON_Digest128
 class COMMON_KeyHashMode
 class COMMON_KeySizeProofKind
 class COMMON_KeySizeDecision
}
~~~

