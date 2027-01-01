// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/cdr/Encapsulation.h>
#include <dds/cdr/CollectionCodec.h>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <dds/xtypes/detail/ByteView.hpp>
#include <memory>
#include <atomic>
#include <cstring>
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

struct SampleProfile {
    BarePrimitiveProfile body;
    std::optional<SampleFraming> framing;
    cdr::Encoding encoding;
    std::optional<cdr::Xcdr2MapProfile> map;
};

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
    SampleProfile value() const noexcept {return {body_,frame_,encoding_,map_};}
    // Only an admitted binding can witness declaration restrictions, map
    // semantics and representation. Never mint authority from raw fields.
    static Status validate(const SampleProfile& request,const ValidatedProfile& bound,
                           ValidatedProfile& out) noexcept {
        if(!bound)return Status::Precondition;
        if(!request.body.valid())return Status::InvalidArgument;
        if(!bound.body_.matches(request.body) || bound.frame_!=request.framing ||
           bound.encoding_!=request.encoding || bound.map_!=request.map)return Status::Unsupported;
        out=bound;
        return Status::Ok;
    }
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

inline Status check_sample_frame(ByteView frame,cdr::WireContext context,const BarePrimitiveProfile& rx,
                          cdr::Encoding expected,const cdr::Encapsulation& header,ByteView& body) noexcept {
    if(!frame.data || frame.size<4)return Status::Malformed;
    if(frame.size>rx.max_bytes)return Status::LimitExceeded;
    if(header.version!=rx.version || header.endian!=rx.endian || header.encoding!=expected)
        return Status::Unsupported;
    if(context==cdr::WireContext::RTPS && frame.size%4)return Status::Malformed;
    if(header.padding>3 || header.padding>frame.size-4)return Status::Malformed;
    const auto end=frame.size-header.padding;
    for(std::size_t i=end;i<frame.size;++i)if(frame.data[i]!=0)return Status::Malformed;
    body={frame.data+4,end-4};
    return Status::Ok;
}
inline Status inspect_sample_frame(ByteView frame,cdr::WireContext context,const BarePrimitiveProfile& rx,
                            cdr::Encoding expected,OperationBudget& budget,ByteView& body) noexcept {
    if(!frame.data || frame.size<4)return Status::Malformed;
    if(frame.size>rx.max_bytes)return Status::LimitExceeded;
    const auto debit=budget.charge(1,0,4);if(debit!=Status::Ok)return debit;
    cdr::Encapsulation header;
    if(!cdr::inspect_encapsulation(frame.data,frame.size,context,header))return Status::Malformed;
    return check_sample_frame(frame,context,rx,expected,header,body);
}

struct SampleAttachmentLimits {std::size_t max_retained_bytes,max_live_snapshots;};

class CdrBufferLease final {
    friend class CdrSampleAttachment;
    struct Account {
        explicit Account(SampleAttachmentLimits cap):limits(cap){}
        SampleAttachmentLimits limits;
        std::atomic<std::size_t> bytes{0},live{0};
    };
    struct Snapshot {
        std::shared_ptr<Account> account;
        ValidatedProfile profile;
        std::unique_ptr<std::uint8_t[]> data;
        std::size_t size=0;
        ~Snapshot() noexcept {
            if(!account)return;
            data.reset();
            account->bytes.fetch_sub(size);
            account->live.fetch_sub(1);
        }
    };
    std::shared_ptr<const Snapshot> snapshot_;
public:
    CdrBufferLease() noexcept=default;
    explicit operator bool() const noexcept {return bool(snapshot_);}
    ByteView view() const & noexcept {
        return snapshot_?ByteView{snapshot_->data.get(),snapshot_->size}:ByteView{};
    }
    ByteView view() const && =delete;
    Status get_profile(ValidatedProfile& out) const noexcept {
        if(!snapshot_)return Status::Precondition;
        out=snapshot_->profile;
        return Status::Ok;
    }
};

// Mutations require external synchronization. Separate lease copies may be
// destroyed concurrently. Only this owner can increase the account counters.
class CdrSampleAttachment final {
    std::shared_ptr<CdrBufferLease::Account> account_;
    CdrBufferLease current_;
public:
    CdrSampleAttachment() noexcept=default;
    CdrSampleAttachment(CdrSampleAttachment&&) noexcept=default;
    CdrSampleAttachment& operator=(CdrSampleAttachment&&) noexcept=default;
    CdrSampleAttachment(const CdrSampleAttachment&)=delete;
    CdrSampleAttachment& operator=(const CdrSampleAttachment&)=delete;
    static Status create(SampleAttachmentLimits limits,OperationBudget& budget,CdrSampleAttachment& out) noexcept {
        if(!limits.max_live_snapshots || !limits.max_retained_bytes)return Status::InvalidArgument;
        if(out.account_)return Status::Precondition;
        const auto st=budget.charge(1,1,sizeof(CdrBufferLease::Account));
        if(st!=Status::Ok)return st;
        try{
            out.account_=std::make_shared<CdrBufferLease::Account>(limits);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    Status set_cdr_buffer(ByteView bytes,const ValidatedProfile& profile,OperationBudget& budget) noexcept {
        if(!account_)return Status::Precondition;
        if(bytes.size && !bytes.data)return Status::InvalidArgument;
        auto st=validate_core_profile_support(profile);if(st!=Status::Ok)return st;
        const auto used=account_->bytes.load();
        if(used>account_->limits.max_retained_bytes || bytes.size>profile.body().max_bytes ||
           account_->live.load()>=account_->limits.max_live_snapshots ||
           bytes.size>account_->limits.max_retained_bytes-used)return Status::LimitExceeded;
        if(profile.framing()){
            ByteView body{};
            st=inspect_sample_frame(bytes,*sample_frame_context(*profile.framing()),profile.body(),
                                    profile.encoding(),budget,body);
            if(st!=Status::Ok)return st;
        }
        st=budget.charge(1,1,sizeof(CdrBufferLease::Snapshot));if(st!=Status::Ok)return st;
        st=budget.charge(bytes.size,1,bytes.size);if(st!=Status::Ok)return st;
        try{
            auto next=std::make_shared<CdrBufferLease::Snapshot>();
            next->account=account_;
            next->size=bytes.size;
            account_->bytes.fetch_add(bytes.size);
            account_->live.fetch_add(1);
            next->profile=profile;
            if(bytes.size){
                next->data.reset(new std::uint8_t[bytes.size]);
                std::memcpy(next->data.get(),bytes.data,bytes.size);
            }
            current_.snapshot_=std::move(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    Status get_cdr_buffer(CdrBufferLease& out) const noexcept {
        if(!current_)return Status::NotFound;
        out=current_;
        return Status::Ok;
    }
    void clear() noexcept {current_=CdrBufferLease{};}
};

} // namespace dds::xtypes::detail
