# Common — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [Common.tsv](../source/Common.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/Common.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## COMMON

Shared value types, profile and budget; no model dependency. Direct dependencies: none. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: MemberId.hpp; KeyHash.hpp
- 잔여 구현 계약: OperationBudget/DepthGuard, profile validation, diagnostics, typed threshold adapter
- 검토 차단: A08/A13/S03/S07
- [계약 헤더](../../../../r2/contracts/COMMON.hpp), blob `4d434276516e6ee12f8926dd630feba862e6bcd4` (manifest body match).

```mermaid
classDiagram
  class C1["ByteView"]
  class C1 {
    <<struct>>
  }
  class C2["MutableByteView"]
  class C2 {
    <<struct>>
  }
  class C3["Status"]
  class C3 {
    <<enumeration>>
  }
  class C4["Limits"]
  class C4 {
    <<struct>>
  }
  class C5["Binary128"]
  class C5 {
    <<struct>>
  }
  class C6["ErrorStage"]
  class C6 {
    <<enumeration>>
  }
  class C7["ErrorContext"]
  class C7 {
    <<struct>>
  }
  class C8["DiagnosticSink"]
  class C8 {
    <<struct>>
  }
  class C9["OperationBudget"]
  class C9 {
    <<design>>
  }
  class C10["DepthGuard"]
  class C10 {
    <<design>>
  }
  class C11["CoreDecodeAllowance"]
  class C11 {
    <<struct>>
  }
  class C12["Encoding"]
  class C12 {
    <<enumeration>>
  }
  class C13["Endian"]
  class C13 {
    <<enumeration>>
  }
  class C14["Framing"]
  class C14 {
    <<enumeration>>
  }
  class C15["MapProfile"]
  class C15 {
    <<enumeration>>
  }
  class C16["HeaderEdition"]
  class C16 {
    <<enumeration>>
  }
  class C17["WireFormat"]
  class C17 {
    <<enumeration>>
  }
  class C18["RootExtensibility"]
  class C18 {
    <<enumeration>>
  }
  class C19["SampleProjection"]
  class C19 {
    <<enumeration>>
  }
  class C20["SampleProfile"]
  class C20 {
    <<struct>>
  }
  class C21["Xcdr1HeaderPolicy"]
  class C21 {
    <<enumeration>>
  }
  class C22["ReceiveCompatibility"]
  class C22 {
    <<struct>>
  }
  class C23["DecodePolicy"]
  class C23 {
    <<struct>>
  }
  class C24["FramedExtent"]
  class C24 {
    <<struct>>
  }
  class C25["ValidatedProfile"]
  class C25 {
    <<design>>
  }
  class C26["FrameInfo"]
  class C26 {
    <<struct>>
  }
  class C27["SizeKind"]
  class C27 {
    <<enumeration>>
  }
  class C28["SizeBound"]
  class C28 {
    <<struct>>
  }
  class C29["FailureGuarantee"]
  class C29 {
    <<enumeration>>
  }
  class C30["Digest128"]
  class C30 {
    <<struct>>
  }
  class C31["KeyHashMode"]
  class C31 {
    <<enumeration>>
  }
  class C32["KeySizeProofKind"]
  class C32 {
    <<enumeration>>
  }
  class C33["KeySizeDecision"]
  class C33 {
    <<struct>>
  }

```

### Exact contract declarations (design only)

```cpp
using MemberId = std::uint32_t;
using Bytes = std::vector<std::uint8_t>;
using KeyHash = std::array<std::uint8_t,16>; // relocate existing alias; not new hash algorithm
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
enum class [[nodiscard]] Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded, LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error };
// steps: logical operations; items: visited element/record positions;
// bytes: charged byte-processing/allocation work, not RSS; depth: active semantic depth.
// steps/items/bytes are cumulative within one operation; depth is a scoped limit.
struct Limits { std::size_t steps, items, depth, bytes; };
struct Binary128 { std::array<std::uint8_t,16> bits; };
using ScalarValue = std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128,char,char16_t,std::string,std::u16string>;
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
struct DecodePolicy { std::uint32_t allowed_header_ids; HeaderEdition edition; MapProfile map; SampleProjection projection; ReceiveCompatibility compatibility; };
struct FramedExtent { std::size_t sample_bytes; }; // known by transport, never guessed from header
class ValidatedProfile final {
public:
    ValidatedProfile() noexcept = default;
    static Status validate(SampleProfile, RootExtensibility, bool has_nonprimitive_map, ValidatedProfile&) noexcept;
    explicit operator bool() const noexcept;
    SampleProfile value() const noexcept;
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
Status validate_decode_policy(const DecodePolicy&, const ValidatedProfile&) noexcept;
enum class SizeKind { Finite, Unbounded, Unknown };
struct SizeBound { SizeKind kind; std::size_t bytes; };
enum class FailureGuarantee { Strong, Basic };
struct Digest128 { std::array<std::uint8_t,16> bytes; };
Status digest_md5(ByteView, OperationBudget&, Digest128&) noexcept;
enum class KeyHashMode { Inline16, Md5 };
enum class KeySizeProofKind { ExactMaximum, ProvenUnbounded, LegalValueExceeds16 };
// Witness is a measured legal canonical shape, not a user sample or guessed upper bound.
struct KeySizeDecision { SizeBound maximum; KeyHashMode mode; KeySizeProofKind proof = KeySizeProofKind::ExactMaximum; std::size_t witness_bytes = 0; };
Status finish_key_hash(ByteView canonical, const KeySizeDecision&, OperationBudget&, KeyHash&) noexcept;
```

## Boundary links

0 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
