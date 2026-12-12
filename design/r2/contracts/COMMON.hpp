#pragma once
// R2 DESIGN ONLY: Shared value types, profile and budget; no model dependency
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
namespace dds::xtypes::design_r2 {
using MemberId = std::uint32_t;
using Bytes = std::vector<std::uint8_t>;
using KeyHash = std::array<std::uint8_t,16>; // relocate existing alias; not new hash algorithm
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
enum class [[nodiscard]] Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded, LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error };
struct Limits { std::size_t steps, items, depth, bytes; };
struct Binary128 { std::array<std::uint8_t,16> bits; };
using ScalarValue = std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128,char,char16_t,std::string,std::u16string>;
struct ErrorContext { Status code; std::size_t offset; std::vector<MemberId> path; };
class OperationBudget final {
public:
    explicit OperationBudget(Limits) noexcept;
    OperationBudget(const OperationBudget&) = delete;
    OperationBudget& operator=(const OperationBudget&) = delete;
    Status charge(std::size_t steps, std::size_t items, std::size_t bytes) noexcept;
    Status enter() noexcept;
    void leave() noexcept;
    Limits remaining() const noexcept;
private:
    Limits remaining_;
};
enum class Encoding { Xcdr1, Xcdr2 };
enum class Endian { Little, Big };
enum class Framing { BarePayload, RtpsEncapsulation };
enum class MapProfile { NotApplicable, PrintedV13, Counted };
enum class HeaderEdition { XTypes13, RtpsEditionProfile };
enum class SampleProjection { FullSample, KeyHolder, KeyErased };
struct SampleProfile { Encoding encoding; Endian endian; Framing framing; MapProfile map; HeaderEdition edition; SampleProjection projection; bool legacy_padded_length; };
struct DecodePolicy { std::uint32_t allowed_representations; HeaderEdition edition; MapProfile map; bool allow_legacy_padded_length; bool strict_options; };
class ValidatedProfile final {
public:
    ValidatedProfile() noexcept = default;
    static Status validate(SampleProfile, ValidatedProfile&) noexcept;
    explicit operator bool() const noexcept;
    SampleProfile value() const noexcept;
private:
    std::optional<SampleProfile> profile_;
};
enum class SizeKind { Finite, Unbounded, Unknown };
struct SizeBound { SizeKind kind; std::size_t bytes; };
enum class FailureGuarantee { Strong, Basic };
}
