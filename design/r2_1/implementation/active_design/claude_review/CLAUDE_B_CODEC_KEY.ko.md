# Claude B — 정적·동적 직렬화 / KeyHash / 실패 출력

## 제한형 독립 리뷰 요청

기준: ryudegel/dds-xtypes, xtypes-redesign-r2-1-impl-wire, commit `fbb717b409a18e82e2a1084d59729aac79108b22`. dds-cdr pin `f9363e7a68124da5746da2ca1a2cc6383116c353`. C++17, Windows/Linux, DDS-XTypes 1.3. 이 파일 하나의 설계·기존 코드 대조만 수행. 전체 저장소/ZIP/컴파일/시험/수정 불필요. 선정 함수와 선언만 포함하며 생략된 의존 코드가 있음. 근거 부족은 명시하고 필요한 파일/함수만 추가 요청.

1. Static/Dynamic 독립성, 동일 dds-cdr 호출 재사용 및 typed sequence 경로의 복사/할당/예외 안전성.
2. decode_to callback의 수명과 publish 순서, trailing bytes/범위, typed static codec의 no-throw commit 조건.
3. encode_direct written=0, prefix 실패 consumed 기존 값 보존, staging 변경 허용 범위의 정합성.
4. fixed key 경로의 지원 subset과 일반 KeyHash 최대 크기 증명으로 확장 시 재사용 위험. 표준 원문과 dds-cdr 전체 구현이 제공되지 않았으므로 규범/전체 엔진 적합성 확정 금지.

결과는 중요한 5~8건 중심으로 P0~P3, 실제 파일/함수, 증거와 발생 조건, 최소 수정, 검증 방법, 판정(GO/CONDITIONAL GO/NO-GO). 확정 기존 결함 / 기존 preview와 목표 차이 / 신규 구현 위험 / 근거 부족을 구분. 전체 표준·ABI·성능 및 D1 통과 판정 금지.

## 1. 목표 설계 원문

### design/r2/contracts/DYN.hpp — L44–54 (발췌)

Blob `9d92c6920188a96ce18eb7402e2493623704cb6c`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class DynamicEncoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, OperationBudget&, DynamicEncoder&) noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    Status encode_atomic(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    // Failure: written=0, bytes unspecified. External-buffer direct write requires Core support.
    Status encode_direct(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
private:
    struct State { WirePlan plan; ValueLayout layout; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
````

### design/r2/contracts/DYN.hpp — L55–65 (발췌)

Blob `9d92c6920188a96ce18eb7402e2493623704cb6c`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class DynamicDecoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) noexcept;
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_with_staging(ByteView, NativeData&, NativeData& staging, OperationBudget&) const noexcept;
private:
    struct State { WirePlan writer_plan; ValueLayout reader_layout; std::optional<ConversionPlan> conversion; ReceiveCompatibility compatibility; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
````

### design/r2/contracts/DYN.hpp — L67–77 (발췌)

Blob `9d92c6920188a96ce18eb7402e2493623704cb6c`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class BoundKeyHash final {
public:
    BoundKeyHash() noexcept = default;
    explicit operator bool() const noexcept;
    static Status bind(const KeyProjection&, const ValueLayout&, OperationBudget&, BoundKeyHash&) noexcept;
    KeySizeDecision decision() const noexcept; // valid handle precondition
    Status calculate(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
private:
    struct State { KeyProjection projection; ValueLayout layout; KeySizeDecision decision; DynamicEncoder encoder; };
    std::shared_ptr<const State> state_;
};
````

### design/r2/contracts/STAT.hpp — L7–17 (발췌)

Blob `6716363772cc5928864288dff658291ecc3801eb`. 설계 후보 원문. 제품 구현이 아님.

````cpp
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
````

### design/r2_1/implementation/SERIALIZATION_DETAIL.ko.md — L73–86 (발췌)

Blob `9c0a0400b1dd792d4c6f6ddae19f8da0e8b4904e`. 설계 후보 원문. 제품 구현이 아님.

````text
## 4. Canonical KeyHash

KeyProjection은 semantic KeyHolder/KeyErased와 별개. keyed root, aggregate FINAL projection, key filtering 및 nested aggregation, MemberId ascending, bare PLAIN_CDR2 BE, zero padding은 기존 §7.6.8 감사 후보. inheritance, nested collection/union 등 S07 미결 shape는 지원 확대 금지. unkeyed root Precondition 후보, DDS instance policy는 Core 담당. TypeObject EquivalenceHash와 별개.

| 증명 | mode |
|---|---|
| Finite exact <=16 | Inline16, actual <= maximum, zero fill |
| Finite exact >16 | MD5, actual이 16 이하라도 |
| Proven Unbounded | MD5 |
| exact Unknown + 독립적으로 합법적인 canonical shape >16 증명 | MD5, witness_bytes 기록 |
| Unknown, witness 없음 | InsufficientInformation |

KeySizeDecision proof kind/witness_bytes 명시 및 COMMON finish_key_hash 조합 일치 검사. witness는 같은 projection/profile에서 Core 계산기로 검증한 합법 shape, 현재 표본/추정 상한 아님. SIZE 내부 발행만 허용. GEN은 검증 metadata 생성, static runtime은 IR/SIZE 링크 없음. 기존 KeyHash.hpp helper의 nullopt=Unbounded를 Unknown+witness와 혼용 금지, digest 중복 금지. key bytes는 operation-local scratch, streaming MD5는 측정/API 근거 후.

````

### design/r2_1/implementation/SERIALIZATION_DETAIL.ko.md — L106–116 (발췌)

Blob `9c0a0400b1dd792d4c6f6ddae19f8da0e8b4904e`. 설계 후보 원문. 제품 구현이 아님.

````text
## 6. COMP/DAT binding 및 DDS buffer 계약

- SlotBinding은 conversion node+step, access kind 고정. writer encoding, context, exact source schema/target snapshot/layout, edge kind/action/failure policy 일치 검사. policy-only legacy plan이 encoding-dependent proof 대체 불가.
- Decoder는 DAT stage에서만 mutation. Core success+exact/bounded framing+conversion/target validation 후 commit. malformed/budget/allocation 실패를 try_construct로 복구 금지. decode_with_staging 외부 후보는 동일 account/alias 계약 전 지원 확대 금지.
- encode_atomic은 owned output strong guarantee. encode_direct 실패 written=0, bytes unspecified(DCR-017; 기존 success-only는 유효 길이 발행 의미). DDS 미발행 buffer 사용. pinned CdrBuffer 헤더에서 owned append/reserve/exchange 및 borrowed input 확인, 일반 caller-memory writable output view 미확인. zero-copy로 주장하지 않는다. 초기 후보는 owned output→span checked copy 또는 Unsupported; vector exchange로 DDS 소유권 전달은 S05 실제 allocator/ABI 검토. 외부 output writer 확장은 dds-cdr 변경 별도 승인 전 금지. caller pointer retain 금지.
- exact framed=전체 transport extent, framed prefix=명시 extent>=4 및 범위 검사. bare prefix는 writer schema로 소비 범위를 확정할 수 있을 때만, XCDR1 appendable evolution 경계를 추측 금지. consumed success only. DDS 표본/Instance/HistoryCache는 DDS Core 소유.

```mermaid
sequenceDiagram
 participant G as Host GEN
 participant I as IR / SIZE
````

### design/r2_1/implementation/RESOURCE_FAILURE_CONTRACT.ko.md — L83–86 (발췌)

Blob `c9d4eac1401443eb4d4665a872755877d969faf1`. 설계 후보 원문. 제품 구현이 아님.

````text
| DYN/STAT encode_atomic | owning Bytes unchanged, private CDR append rollback; capacity of private scratch may remain |
| DYN/STAT encode_direct / SUP serialize_into | written=0 on any failure; caller bytes unspecified, never published to DDS history |
| DYN/STAT decode_exact/prefix | destination unchanged on failure; consumed unchanged on failure; successful exact consumes required extent; external staging may change under explicit contract |
| KeyHash/SizeProof/ConversionPlan | primary output unchanged on failure, no fabricated zero/default/positive relation |
````

## 2. 실제 기존 소스 원문

### adapters/dds_cdr/Int32SequenceXcdr2Binding.hpp — L1–41 (전체)

Blob `c1dba499c2fc79b6d84c8fcc7d40e3134d2c4f25`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
#pragma once

#include "Int32SequenceXcdr2.hpp"
#include <dds/xtypes/detail/Int32SequenceSample.hpp>

namespace dds::xtypes::detail {

// Bound dynamic encoding for one immutable Int32 sequence snapshot/profile.
class Int32SequenceXcdr2Binding final {
public:
    Int32SequenceXcdr2Binding(const Int32SequenceSample& sample,
            cdr::Endianness endian,std::size_t max_bytes)
        : type_(sample.model_type()),codec_(endian,sample.element_limit(),max_bytes) {}

    std::vector<std::uint8_t> encode(const Int32SequenceSample& sample) const {
        require_sample(sample);
        return Int32SequenceReadAccess::apply(sample,
            [this](const std::int32_t* values,std::size_t count) {
                return codec_.encode(values,count);
            });
    }

    void decode_exact(const std::uint8_t* input,std::size_t size,Int32SequenceSample& sample) const {
        require_sample(sample);
        codec_.decode_to(input,size,[&sample](std::size_t count,const auto& read) {
            Int32SequenceWriteAccess::replace(sample,count,read);
        });
    }

private:
    void require_sample(const Int32SequenceSample& sample) const {
        if (!type_.same_snapshot(sample.model_type()))
            throw std::invalid_argument("Int32 sequence XCDR2 schema mismatch");
    }

    TypeRef type_;
    Int32SequenceXcdr2 codec_;
};

} // namespace dds::xtypes::detail

````

### adapters/dds_cdr/PrimitiveSequenceXcdr2.hpp — L1–87 (전체)

Blob `2b5fb148116838c6e780a02ec8eb20058317311b`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
#pragma once

#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/CanonicalBoolean.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// Static, headerless XCDR2 sample payload for a supported primitive sequence. The caller
// owns the typed input span for the duration of the encode call.
template<class Element>
class PrimitiveSequenceXcdr2 final {
    static_assert(std::is_same_v<Element,std::int32_t> || std::is_same_v<Element,std::uint8_t>,
                  "Supported primitive sequence is Int32 or canonical Boolean octets.");
public:
    PrimitiveSequenceXcdr2(cdr::Endianness endian,std::size_t max_elements,std::size_t max_bytes)
        : endian_(endian),max_elements_(max_elements),max_bytes_(max_bytes) {
        if (endian!=cdr::Endianness::BIG && endian!=cdr::Endianness::LITTLE)
            throw std::invalid_argument("primitive sequence XCDR2 endianness");
    }

    std::size_t encoded_size(std::size_t count) const {
        if (count>max_elements_ || count>(std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("primitive sequence XCDR2 element limit");
        cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,max_bytes_);
        if (!size.sequence(count,sizeof(Element)))
            throw std::length_error("primitive sequence XCDR2 byte limit");
        return size.size();
    }

    std::vector<std::uint8_t> encode(const Element* input,std::size_t count) const {
        if (count && !input) throw std::invalid_argument("primitive sequence XCDR2 input");
        const auto size=encoded_size(count);
        if constexpr (std::is_same_v<Element,std::uint8_t>) require_boolean_octets(input,count);
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,max_bytes_);
        if (!buffer.reserve_output(size) ||
                !cdr::ValueCodec::write_primitive_sequence(buffer,input,count,sizeof(*input),max_elements_))
            throw std::length_error("primitive sequence XCDR2 write");
        if (buffer.input_size()!=size) throw std::logic_error("primitive sequence XCDR2 size mismatch");
        std::vector<std::uint8_t> output;
        if (!buffer.exchange_output(output)) throw std::logic_error("primitive sequence XCDR2 output state");
        return output;
    }

    // The owner stages a typed range, calls the reader within this call, and
    // only publishes after it returns. It must not retain the reader callback.
    template<class OutputOwner>
    auto decode_to(const std::uint8_t* input,std::size_t size,OutputOwner&& owner) const {
        if (size>max_bytes_) throw std::length_error("primitive sequence XCDR2 byte limit");
        if (!input || size<sizeof(std::uint32_t))
            throw std::invalid_argument("primitive sequence XCDR2 payload extent");
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,max_bytes_);
        std::uint32_t count=0;
        if (!buffer.borrow_input(input,size) || !buffer.read_scalar(&count,sizeof(count)) ||
                encoded_size(count)!=size)
            throw std::invalid_argument("primitive sequence XCDR2 payload");
        return std::forward<OutputOwner>(owner)(static_cast<std::size_t>(count),[&](Element* out) {
            if (!cdr::ValueCodec::read_primitive_array(buffer,out,count,sizeof(Element)) ||
                    buffer.remaining()!=0)
                throw std::invalid_argument("primitive sequence XCDR2 values");
            if constexpr (std::is_same_v<Element,std::uint8_t>) require_boolean_octets(out,count);
        });
    }

    std::vector<Element> decode_exact(const std::uint8_t* input,std::size_t size) const {
        return decode_to(input,size,[](std::size_t count,const auto& read) {
            std::vector<Element> values(count);
            read(values.data());
            return values;
        });
    }

private:
    cdr::Endianness endian_;
    std::size_t max_elements_;
    std::size_t max_bytes_;
};

} // namespace dds::xtypes::detail

````

### adapters/dds_cdr/FixedScalarKeyHash.hpp — L1–38 (전체)

Blob `3f7641bc728c8246888d0abdb93cfc7539480b81`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
#pragma once
#include <dds/cdr/CdrSizeCalculator.h>
#include "FixedScalarKeyWriter.hpp"
#include <dds/xtypes/detail/FixedScalarKeyLayout.hpp>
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
        FixedScalarKeyWriter writer(size_);
        for (const auto& entry:layout_.entries()) {
            const auto value=sample.read_slot(layout_.model_type(),entry.slot);
            if (!value) throw std::logic_error("key value absent");
            if (entry.kind==Kind::Boolean) writer.write_bool(std::get<bool>(*value));
            else writer.write_int32(std::get<std::int32_t>(*value));
        }
        return writer.finish();
    }
private:
    FixedScalarKeyLayout layout_;
    std::size_t size_=0;
};
} // namespace dds::xtypes::detail

````

### adapters/dds_cdr/FixedScalarKeyWriter.hpp — L1–46 (전체)

Blob `0ade021f253b0b22225014b8d81f1959b1560744`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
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

````

