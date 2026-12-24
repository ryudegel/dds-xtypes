#pragma once
#include <dds/cdr/Encapsulation.h>
#include <dds/cdr/CollectionCodec.h>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <dds/xtypes/detail/ByteView.hpp>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {
class ValueLayout;
/**
 * @brief 내부 실행 검증용 bare XCDR1/XCDR2 profile.
 * @note 전체 ValidatedProfile/IR/WirePlan 및 DDS TypeSupport의 대체물이 아니다.
 *       일반 wire admission 완료 전 public PSM/endpoint에 노출하지 않는다.
 */
struct BarePrimitiveProfile {
    cdr::Endianness endian;
    std::size_t max_bytes,max_elements;
    cdr::CdrVersion version=cdr::CdrVersion::XCDR2;

    bool valid() const noexcept {
        return max_bytes && (version==cdr::CdrVersion::XCDR1 || version==cdr::CdrVersion::XCDR2) &&
               (endian==cdr::Endianness::BIG || endian==cdr::Endianness::LITTLE);
    }
    bool same_representation(const BarePrimitiveProfile& other) const noexcept {
        return version==other.version && endian==other.endian;
    }
    bool matches(const BarePrimitiveProfile& other) const noexcept {
        return same_representation(other) && max_bytes==other.max_bytes && max_elements==other.max_elements;
    }
};
// 고정 Core의 실제 four-octet framing 명칭을 명시한다. RTPS 2.5와
// standalone XCDR ENC_HEADER를 동일한 것으로 간주하지 않는다.
enum class SampleFraming { CoreTable60,CoreTable39FourOctet,Rtps25,StandaloneXcdr };
inline std::optional<cdr::WireContext> sample_frame_context(SampleFraming f) noexcept {
        if(f==SampleFraming::CoreTable60)return cdr::WireContext::RTPS;
        if(f==SampleFraming::CoreTable39FourOctet)return cdr::WireContext::XTYPES;
        return std::nullopt;
    }

// Construct nonempty profiles only from successfully bound plans.
class ValidatedProfile final {
    friend class DynamicTypeSupport;
    template<class T,class... Fields> friend class StaticTypeSupport;
    std::shared_ptr<const ValueLayout> layout_;
    std::shared_ptr<const void> static_binding_;
    BarePrimitiveProfile body_{cdr::Endianness::LITTLE,0,0};
    std::optional<SampleFraming> frame_;
    cdr::Encoding encoding_=cdr::Encoding::PLAIN;
    std::optional<cdr::Xcdr2MapProfile> map_;
public:
    ValidatedProfile() noexcept=default;
    explicit operator bool() const noexcept {return body_.valid() && (layout_ || static_binding_);}
    ValueLayout layout() const noexcept;
    BarePrimitiveProfile body() const noexcept {return body_;}
    std::optional<SampleFraming> framing() const noexcept {return frame_;}
    cdr::Encoding encoding() const noexcept {return encoding_;}
    std::optional<cdr::Xcdr2MapProfile> map_profile() const noexcept {return map_;}
};

inline Status validate_core_profile_support(const ValidatedProfile& profile) noexcept {
    if(!profile)return Status::Precondition;
    if(profile.framing() && !sample_frame_context(*profile.framing()))return Status::Unsupported;
    if(profile.body().version==cdr::CdrVersion::XCDR1 && profile.encoding()==cdr::Encoding::DELIMITED)
        return Status::Unsupported;
    return Status::Ok;
}

inline Status resolve_header_id(const ValidatedProfile& profile,std::uint16_t& out) noexcept {
    const auto status=validate_core_profile_support(profile);
    if(status!=Status::Ok)return status;
    if(!profile.framing())return Status::Unsupported;
    if(profile.body().max_bytes<4)return Status::LimitExceeded;
    try{
        cdr::CdrBuffer buffer(profile.body().version,profile.body().endian,4);
        if(!cdr::write_encapsulation(buffer,profile.encoding(),*sample_frame_context(*profile.framing())))
            return Status::Unsupported;
        std::vector<std::uint8_t> bytes;
        if(!buffer.exchange_output(bytes) || bytes.size()!=4)return Status::Error;
        out=static_cast<std::uint16_t>((unsigned(bytes[0])<<8)|bytes[1]);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}

} // namespace dds::xtypes::detail
