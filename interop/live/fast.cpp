// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// B31 transport fixture. The reference and SMART type definitions never
// coexist in one process. Both sides use real DDS discovery and reliable RTPS.
#ifdef SMART_CODEC
#include "SmartReading.hpp"
#include <dds/cdr/Encapsulation.h>
#else
#include "ReadingPubSubTypes.hpp"
#endif
#include <fastdds/dds/domain/DomainParticipant.hpp>
#include <fastdds/dds/domain/DomainParticipantFactory.hpp>
#include <fastdds/dds/publisher/Publisher.hpp>
#include <fastdds/dds/publisher/DataWriter.hpp>
#include <fastdds/dds/subscriber/Subscriber.hpp>
#include <fastdds/dds/subscriber/DataReader.hpp>
#include <fastdds/dds/subscriber/qos/DataReaderQos.hpp>
#include <fastdds/dds/topic/TypeSupport.hpp>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {
namespace f = eprosima::fastdds::dds;
namespace rtps = eprosima::fastdds::rtps;
using Payload = rtps::SerializedPayload_t;
using Rep = f::DataRepresentationId_t;
using Sample = R23Interop::Reading;
using namespace std::chrono_literals;

const bool diagnostic = std::getenv("B31_TRACE") != nullptr;
const char* label() {
    const char* value = std::getenv("B31_LABEL");
    return diagnostic && value ? value : "DDS-XTypes";
}
void event(const char* phase) {
    if (diagnostic) {
        const auto t = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        std::fprintf(stderr,"ns=%lld event=%s\n",static_cast<long long>(t),phase);
    }
}
// Trace only the synthetic Reading samples. Never edit the callback buffer.
void trace_payload(const char* direction,const Payload& p) {
    if (!diagnostic || !p.data || p.length > 64 || p.length > p.max_size) return;
    std::ostringstream out;
    out << direction << " length=" << p.length << " hex=" << std::hex << std::setfill('0');
    for (std::size_t i=0; i<p.length; ++i)
        out << std::setw(2) << static_cast<unsigned>(p.data[i]);
    std::cerr << out.str() << std::endl;
}

#ifdef SMART_CODEC
constexpr auto peer = "smart";
namespace c = ::dds::cdr;
class Codec : public f::TopicDataType {
    static auto version(Rep rep) {
        return rep == f::XCDR_DATA_REPRESENTATION ? c::CdrVersion::XCDR1 : c::CdrVersion::XCDR2;
    }
    static uint32_t framed_size(std::size_t body) {
        return static_cast<uint32_t>(4 + ((body + 3) & ~std::size_t{3}));
    }
public:
    Codec() {
        set_name(Sample::xt_name);
        const auto x1 = Sample::TypeSupport::maximum_size(c::CdrVersion::XCDR1).value();
        const auto x2 = Sample::TypeSupport::maximum_size(c::CdrVersion::XCDR2).value();
        max_serialized_type_size = framed_size((std::max)(x1,x2));
    }
    bool serialize(const void* data, Payload& p, Rep rep) override {
        const auto v = version(rep);
        constexpr auto order = c::Endianness::LITTLE;
        xtypes_gen::Bytes body;
        c::CdrBuffer frame(v, order, max_serialized_type_size);
        if (!Sample::TypeSupport::serialize(*static_cast<const Sample*>(data), v, order, body) ||
            !c::write_encapsulation(frame, c::Encoding::PLAIN, c::WireContext::RTPS) ||
            !frame.write_bytes(body.data(), body.size()) || !c::finish_rtps_encapsulation(frame) ||
            !p.data || frame.bytes().size() > p.max_size) return false;
        p.encapsulation = CDR_LE;
        p.length = static_cast<uint32_t>(frame.bytes().size());
        std::memcpy(p.data, frame.bytes().data(), p.length);
        return true;
    }
    bool deserialize(Payload& p, void* data) override {
        if (p.length > max_serialized_type_size || p.length < 4 || !p.data) return false;
        // Check the original, complete RTPS frame. A missing pad or extra
        // body byte must fail rather than change the generated input size.
        c::Encapsulation header;
        const bool valid = c::inspect_encapsulation(p.data,p.length,c::WireContext::RTPS,header);
        if (diagnostic) {
            // Separate, throw-away decode. The real admission check below is unchanged.
            const unsigned id = p.data[1];
            const auto order = id & 1u ? c::Endianness::LITTLE : c::Endianness::BIG;
            const auto v = id < 2u ? c::CdrVersion::XCDR1 : c::CdrVersion::XCDR2;
            const unsigned pad = p.data[3] & 3u;
            Sample candidate{};
            const xtypes_gen::Bytes full(p.data+4,p.data+p.length);
            const bool exact = Sample::TypeSupport::deserialize(full,v,order,candidate);
            xtypes_gen::Bytes again;
            const bool same = exact && candidate.serial_no()==-73 && candidate.flags()==0x12345678u &&
                candidate.label()==label() && Sample::TypeSupport::serialize(candidate,v,order,again) && again==full;
            std::fprintf(stderr,"header_ok=%d pad=%u full_exact=%d reencoded_equal=%d\n",
                int(valid),pad,int(exact),int(same));
        }
        if (!valid || header.encoding != c::Encoding::PLAIN) return false;
        p.encapsulation = header.endian == c::Endianness::LITTLE ? CDR_LE : CDR_BE;
        const xtypes_gen::Bytes body(p.data + 4, p.data + p.length - header.padding);
        return Sample::TypeSupport::deserialize(body, header.version, header.endian, *static_cast<Sample*>(data));
    }
    uint32_t calculate_serialized_size(const void* data, Rep rep) override {
        const auto n = Sample::TypeSupport::serialized_size(*static_cast<const Sample*>(data), version(rep));
        return n ? framed_size(*n) : 0;
    }
    void* create_data() override { return new Sample{}; }
    void delete_data(void* data) override { delete static_cast<Sample*>(data); }
    bool compute_key(Payload&, rtps::InstanceHandle_t&, bool) override { return false; }
    bool compute_key(const void*, rtps::InstanceHandle_t&, bool) override { return false; }
};
#else
constexpr auto peer = "fast";
using Codec = R23Interop::ReadingPubSubType;
#endif

// Compare the actual framing to the requested representation. QoS alone
// cannot prove that the corresponding serialization code ran.
class Observed final : public Codec {
    const Rep expected;
    bool matches(const Payload& p) const {
        const unsigned id = expected == f::XCDR_DATA_REPRESENTATION ? 0u : 6u;
        return p.data && p.length >= 4 && p.data[0] == 0 && (p.data[1] & 0xfeu) == id;
    }
public:
    explicit Observed(Rep rep) : expected(rep) {}
    std::atomic<bool> wrote{false}, read{false}, failed{false};
    bool serialize(const void* data, Payload& p, Rep rep) override {
        if (rep != expected || !Codec::serialize(data,p,rep) || !matches(p)) {
            failed = true;
            return false;
        }
        trace_payload("tx",p);
        wrote = true;
        return true;
    }
    bool deserialize(Payload& p, void* data) override {
        trace_payload("rx",p);
        if (diagnostic) event(matches(p) ? "identifier_ok" : "identifier_mismatch");
        if (!matches(p) || !Codec::deserialize(p,data)) {
            failed = true;
            return false;
        }
        read = true;
        return true;
    }
};

void require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}
template<class Predicate>
void wait_until(Predicate condition, std::chrono::seconds timeout, const char* message) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!condition()) {
        require(std::chrono::steady_clock::now() < deadline, message);
        std::this_thread::sleep_for(20ms);
    }
}
template<class Qos>
void configure(Qos& qos, Rep rep) {
    qos.reliability().kind = f::RELIABLE_RELIABILITY_QOS;
    qos.durability().kind = f::VOLATILE_DURABILITY_QOS;
    qos.representation().m_value = {rep};
    qos.data_sharing().off();
}

void exchange(f::DomainParticipant& participant, f::Topic* topic, const Observed& codec, Rep rep, bool writer) {
    Sample value{};
    if (writer) {
        auto* pub = participant.create_publisher(f::PUBLISHER_QOS_DEFAULT);
        require(pub, "create_publisher");
        f::DataWriterQos qos = f::DATAWRITER_QOS_DEFAULT;
        configure(qos,rep);
        auto* endpoint = pub->create_datawriter(topic,qos);
        require(endpoint, "create_datawriter");
        wait_until([&] {
            f::PublicationMatchedStatus s{};
            require(endpoint->get_publication_matched_status(s) == f::RETCODE_OK, "publication status");
            return s.current_count > 0;
        }, 15s, "writer did not match");
        event("writer_matched");
        if (diagnostic) {
            if (const char* ready = std::getenv("B31_READER_READY")) {
                wait_until([&] { return std::ifstream(ready).good(); }, 8s, "reader marker timeout");
                event("reader_marker_seen");
            }
            // Timing contrast for diagnosis only. Never enabled in the release matrix.
            if (std::getenv("B31_LATE_SEND")) std::this_thread::sleep_for(1200ms);
        }
        value.serial_no(-73);
        value.flags(0x12345678u);
        value.label(label());
        event("write_begin");
        require(endpoint->write(&value) == f::RETCODE_OK, "write");
        event("write_return");
        require(endpoint->wait_for_acknowledgments(f::Duration_t(10,0)) == f::RETCODE_OK, "acknowledgment");
        event("wait_for_acks_return");
        require(codec.wrote && !codec.failed, "writer codec or representation");
    } else {
        auto* sub = participant.create_subscriber(f::SUBSCRIBER_QOS_DEFAULT);
        require(sub, "create_subscriber");
        f::DataReaderQos qos = f::DATAREADER_QOS_DEFAULT;
        configure(qos,rep);
        auto* endpoint = sub->create_datareader(topic,qos);
        require(endpoint, "create_datareader");
        wait_until([&] {
            f::SubscriptionMatchedStatus s{};
            require(endpoint->get_subscription_matched_status(s) == f::RETCODE_OK, "subscription status");
            return s.current_count > 0;
        }, 15s, "reader did not match");
        event("reader_matched");
        wait_until([&] {
            f::SampleInfo info{};
            const auto result = endpoint->take_next_sample(&value,&info);
            require(!codec.failed, "reader codec or representation");
            if (result == f::RETCODE_NO_DATA) return false;
            require(result == f::RETCODE_OK && info.valid_data, "take_next_sample");
            return true;
        }, 10s, "reader received no sample");
        require(codec.read && !codec.failed, "reader codec not invoked");
    }
    require(value.serial_no() == -73 && value.flags() == 0x12345678u &&
            std::string(value.label().c_str()) == label(), "sample mismatch");
    // Keep matched endpoints alive for peer status observation and reliable ACKs.
    std::this_thread::sleep_for(500ms);
}
} // namespace

int main(int argc,char** argv) {
    try {
        require(argc == 5, "expected writer|reader 1|2 domain topic");
        const std::string role = argv[1], version = argv[2];
        require(role == "writer" || role == "reader", "role");
        require(version == "1" || version == "2", "XCDR version");
        const auto rep = version == "1" ? f::XCDR_DATA_REPRESENTATION : f::XCDR2_DATA_REPRESENTATION;
        auto* codec = new Observed(rep);
        f::TypeSupport type(codec);
        auto* factory = f::DomainParticipantFactory::get_instance();
        auto* participant = factory->create_participant(std::stoul(argv[3]), f::PARTICIPANT_QOS_DEFAULT);
        require(participant, "create_participant");
        try {
            require(type.register_type(participant) == f::RETCODE_OK, "register_type");
            auto* topic = participant->create_topic(argv[4], codec->get_name(), f::TOPIC_QOS_DEFAULT);
            require(topic, "create_topic");
            exchange(*participant,topic,*codec,rep,role == "writer");
        } catch (...) {
            participant->delete_contained_entities();
            factory->delete_participant(participant);
            throw;
        }
        require(participant->delete_contained_entities() == f::RETCODE_OK, "delete_contained_entities");
        require(factory->delete_participant(participant) == f::RETCODE_OK, "delete_participant");
        std::cout << "peer=" << peer << " role=" << role << " xcdr=" << version
                  << " matched=1 serial_no=-73 flags=0x12345678 label=" << label() << " verified=1\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << peer << ": " << ex.what() << '\n';
        return 1;
    }
}
