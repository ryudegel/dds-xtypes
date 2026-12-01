#pragma once

#include "DiscoveryTypes.hpp"
#include "DynamicData.hpp"
#include "DynamicTypeSupport.hpp"
#include "KeyHash.hpp"
#include "Xcdr1Serializer.hpp"
#include "Xcdr2Serializer.hpp"
#include "XmlDataSerializer.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// DDS InstanceHandle_t & SampleInfo (DCPS + XTypes Clause 7.6.6.2)
// -----------------------------------------------------------------------------
struct InstanceHandle_t {
    KeyHash value{};

    bool is_nil() const {
        for (uint8_t b : value) {
            if (b != 0) return false;
        }
        return true;
    }

    bool operator==(const InstanceHandle_t& rhs) const { return value == rhs.value; }
    bool operator!=(const InstanceHandle_t& rhs) const { return value != rhs.value; }

    static InstanceHandle_t nil() { return InstanceHandle_t{}; }
};

struct InstanceHandleHash {
    size_t operator()(const InstanceHandle_t& h) const noexcept {
        size_t res = 1469598103934665603ULL;
        for (uint8_t b : h.value) {
            res ^= b;
            res *= 1099511628211ULL;
        }
        return res;
    }
};

enum class SampleStateKind : uint8_t {
    READ_SAMPLE_STATE = 1,
    NOT_READ_SAMPLE_STATE = 2
};

enum class InstanceStateKind : uint8_t {
    ALIVE_INSTANCE_STATE = 1,
    NOT_ALIVE_DISPOSED_INSTANCE_STATE = 2,
    NOT_ALIVE_NO_WRITERS_INSTANCE_STATE = 4
};

struct SampleInfo {
    SampleStateKind sample_state = SampleStateKind::NOT_READ_SAMPLE_STATE;
    InstanceStateKind instance_state = InstanceStateKind::ALIVE_INSTANCE_STATE;
    InstanceHandle_t instance_handle = InstanceHandle_t::nil();
    int64_t source_timestamp_ns = 0;
    bool valid_data = true;
};

// -----------------------------------------------------------------------------
// XTypes-Extended DataWriterQos / DataReaderQos (Annex D)
// -----------------------------------------------------------------------------
struct DataWriterQos {
    DataRepresentationQosPolicy representation{{XCDR2_DATA_REPRESENTATION}};
    Endianness endianness = Endianness::LITTLE;
};

struct DataReaderQos {
    DataRepresentationQosPolicy representation{{XCDR2_DATA_REPRESENTATION, XCDR_DATA_REPRESENTATION}};
    TypeConsistencyEnforcementQosPolicy type_consistency{};
    size_t max_samples = 1024;
};

// -----------------------------------------------------------------------------
// Wire Transport Bridge Interface (Connects to SmartDDS RTPS Layer)
// -----------------------------------------------------------------------------
struct EncodedSample {
    ObjectName topic_name;
    std::vector<uint8_t> serialized_payload; // Includes 4-byte RTPS encapsulation header
    InstanceHandle_t instance_handle = InstanceHandle_t::nil();
    InstanceStateKind instance_state = InstanceStateKind::ALIVE_INSTANCE_STATE;
    int64_t source_timestamp_ns = 0;
    bool valid_data = true;
};

class IWireTransport {
public:
    virtual ~IWireTransport() = default;
    virtual ReturnCode_t send_sample(const EncodedSample& sample) = 0;
};

// -----------------------------------------------------------------------------
// DynamicDataWriter (Clause 7.6.6.2)
// -----------------------------------------------------------------------------
class DynamicDataWriter {
public:
    DynamicDataWriter(ObjectName topic_name,
                      DynamicTypePtr type,
                      TypeRegistry& registry,
                      IWireTransport& transport,
                      DataWriterQos qos = {})
        : topic_name_(std::move(topic_name)),
          type_(std::move(type)),
          transport_(transport),
          qos_(std::move(qos)) {
        if (type_) {
            type_info_ = registry.register_type(type_);
        }
    }

    const ObjectName& topic_name() const { return topic_name_; }
    DynamicTypePtr type() const { return type_; }
    const DataWriterQos& qos() const { return qos_; }

    PublicationBuiltinTopicData publication_builtin_topic_data() const {
        PublicationBuiltinTopicData pub;
        pub.topic_name = topic_name_;
        pub.type_name = type_ ? type_->get_name() : "";
        pub.representation = qos_.representation;
        pub.type_information = type_info_;
        return pub;
    }

    InstanceHandle_t register_instance(const DynamicData& instance_data) {
        InstanceHandle_t h;
        if (!compute_handle(instance_data, h)) return InstanceHandle_t::nil();
        std::lock_guard<std::mutex> lock(mutex_);
        registered_keys_[h] = instance_data.clone();
        return h;
    }

    InstanceHandle_t lookup_instance(const DynamicData& instance_data) const {
        InstanceHandle_t h;
        if (!compute_handle(instance_data, h)) return InstanceHandle_t::nil();
        std::lock_guard<std::mutex> lock(mutex_);
        return registered_keys_.count(h) ? h : InstanceHandle_t::nil();
    }

    ReturnCode_t get_key_value(DynamicData& key_holder, const InstanceHandle_t& handle) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = registered_keys_.find(handle);
        if (it == registered_keys_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        key_holder = *(it->second->clone());
        key_holder.clear_nonkey_values();
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t write(const DynamicData& instance_data,
                       const InstanceHandle_t& explicit_handle = InstanceHandle_t::nil()) {
        if (!type_ || !instance_data.type() || !type_->equals(instance_data.type())) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        InstanceHandle_t handle = explicit_handle;
        if (handle.is_nil() && KeyHashCalculator::has_key(type_)) {
            if (!compute_handle(instance_data, handle)) return ReturnCode_t::RETCODE_ERROR;
            std::lock_guard<std::mutex> lock(mutex_);
            if (registered_keys_.count(handle) == 0) {
                registered_keys_[handle] = instance_data.clone();
            }
        }

        EncodedSample encoded;
        encoded.topic_name = topic_name_;
        encoded.instance_handle = handle;
        encoded.instance_state = InstanceStateKind::ALIVE_INSTANCE_STATE;
        encoded.source_timestamp_ns = now_ns();
        encoded.valid_data = true;

        const DataRepresentationId_t rep = qos_.representation.offered_representation();
        if (rep == XCDR2_DATA_REPRESENTATION) {
            Xcdr2Buffer buf(qos_.endianness);
            auto rc = Xcdr2Serializer::serialize_top_level(instance_data, buf, qos_.endianness);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            encoded.serialized_payload = buf.bytes();
        } else if (rep == XCDR_DATA_REPRESENTATION) {
            Xcdr1Buffer buf(qos_.endianness);
            auto rc = Xcdr1Serializer::serialize_top_level(instance_data, buf, qos_.endianness);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            encoded.serialized_payload = buf.bytes();
        } else if (rep == XML_DATA_REPRESENTATION) {
            auto rc = XmlDataSerializer::serialize_wire(instance_data, encoded.serialized_payload);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        } else {
            return ReturnCode_t::RETCODE_UNSUPPORTED;
        }

        return transport_.send_sample(encoded);
    }

    ReturnCode_t dispose(const DynamicData& instance_data,
                         const InstanceHandle_t& explicit_handle = InstanceHandle_t::nil()) {
        return send_lifecycle_change(instance_data, explicit_handle,
                                     InstanceStateKind::NOT_ALIVE_DISPOSED_INSTANCE_STATE);
    }

    ReturnCode_t unregister_instance(const DynamicData& instance_data,
                                     const InstanceHandle_t& explicit_handle = InstanceHandle_t::nil()) {
        return send_lifecycle_change(instance_data, explicit_handle,
                                     InstanceStateKind::NOT_ALIVE_NO_WRITERS_INSTANCE_STATE);
    }

private:
    bool compute_handle(const DynamicData& data, InstanceHandle_t& out) const {
        if (!type_ || !KeyHashCalculator::has_key(type_)) {
            out = InstanceHandle_t::nil();
            return true;
        }
        return KeyHashCalculator::compute(data, out.value) == ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t send_lifecycle_change(const DynamicData& instance_data,
                                       const InstanceHandle_t& explicit_handle,
                                       InstanceStateKind state) {
        InstanceHandle_t handle = explicit_handle;
        if (handle.is_nil()) {
            if (!compute_handle(instance_data, handle)) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            registered_keys_.erase(handle);
        }

        EncodedSample encoded;
        encoded.topic_name = topic_name_;
        encoded.instance_handle = handle;
        encoded.instance_state = state;
        encoded.source_timestamp_ns = now_ns();
        encoded.valid_data = false;
        return transport_.send_sample(encoded);
    }

    static int64_t now_ns() {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
                   std::chrono::steady_clock::now().time_since_epoch())
            .count();
    }

    ObjectName topic_name_;
    DynamicTypePtr type_;
    TypeInformation type_info_;
    IWireTransport& transport_;
    DataWriterQos qos_;
    mutable std::mutex mutex_;
    std::unordered_map<InstanceHandle_t, DynamicDataPtr, InstanceHandleHash> registered_keys_;
};

// -----------------------------------------------------------------------------
// DynamicDataReader (Clause 7.6.6.2)
// -----------------------------------------------------------------------------
class DynamicDataReader {
public:
    DynamicDataReader(ObjectName topic_name,
                      DynamicTypePtr type,
                      TypeRegistry& registry,
                      DataReaderQos qos = {})
        : topic_name_(std::move(topic_name)),
          type_(std::move(type)),
          qos_(std::move(qos)) {
        if (type_) {
            type_info_ = registry.register_type(type_);
        }
    }

    const ObjectName& topic_name() const { return topic_name_; }
    DynamicTypePtr type() const { return type_; }
    const DataReaderQos& qos() const { return qos_; }

    SubscriptionBuiltinTopicData subscription_builtin_topic_data() const {
        SubscriptionBuiltinTopicData sub;
        sub.topic_name = topic_name_;
        sub.type_name = type_ ? type_->get_name() : "";
        sub.representation = qos_.representation;
        sub.type_consistency = qos_.type_consistency;
        sub.type_information = type_info_;
        return sub;
    }

    // Transport receive callback: auto-detects XCDR1 (0x0000~0x0003) vs XCDR2 (0x0006~0x000B)
    ReturnCode_t on_wire_sample(const EncodedSample& encoded) {
        if (!type_ || encoded.topic_name != topic_name_) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        auto sample = DynamicDataFactory::get_instance().create_data(type_);
        SampleInfo info;
        info.sample_state = SampleStateKind::NOT_READ_SAMPLE_STATE;
        info.instance_state = encoded.instance_state;
        info.instance_handle = encoded.instance_handle;
        info.source_timestamp_ns = encoded.source_timestamp_ns;
        info.valid_data = encoded.valid_data;

        if (encoded.valid_data) {
            if (encoded.serialized_payload.size() < 4) return ReturnCode_t::RETCODE_ERROR;
            const uint8_t h0 = encoded.serialized_payload[0];
            const uint8_t h1 = encoded.serialized_payload[1];
            if (h0 != 0x00) return ReturnCode_t::RETCODE_UNSUPPORTED;

            ReturnCode_t rc = ReturnCode_t::RETCODE_UNSUPPORTED;
            if (h1 >= 0x06 && h1 <= 0x0B) {
                Xcdr2Buffer buf;
                buf.load(encoded.serialized_payload);
                rc = Xcdr2Serializer::deserialize_top_level(buf, *sample);
            } else if (h1 <= 0x03) {
                Xcdr1Buffer buf;
                buf.load(encoded.serialized_payload);
                rc = Xcdr1Serializer::deserialize_top_level(buf, *sample);
            } else if (h1 == EncapsulationId::XML[1]) {
                rc = XmlDataSerializer::deserialize_wire(encoded.serialized_payload, *sample);
            }
            if (rc != ReturnCode_t::RETCODE_OK) return rc;

            // Recompute key hash locally if not provided by wire transport
            if (info.instance_handle.is_nil() && KeyHashCalculator::has_key(type_)) {
                KeyHashCalculator::compute(*sample, info.instance_handle.value);
            }
        }

        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.size() >= qos_.max_samples) {
            queue_.pop_front();
        }
        if (!info.instance_handle.is_nil() && info.valid_data) {
            instance_keys_[info.instance_handle] = sample->clone();
        }
        queue_.push_back({std::move(sample), info});
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t read(std::vector<DynamicDataPtr>& received_data,
                      std::vector<SampleInfo>& info_seq,
                      size_t max_samples = 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        received_data.clear();
        info_seq.clear();
        if (queue_.empty()) return ReturnCode_t::RETCODE_NO_DATA;

        const size_t limit = (max_samples == 0) ? queue_.size() : std::min(max_samples, queue_.size());
        for (size_t i = 0; i < limit; ++i) {
            received_data.push_back(queue_[i].data->clone());
            info_seq.push_back(queue_[i].info);
            queue_[i].info.sample_state = SampleStateKind::READ_SAMPLE_STATE;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t take(std::vector<DynamicDataPtr>& received_data,
                      std::vector<SampleInfo>& info_seq,
                      size_t max_samples = 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        received_data.clear();
        info_seq.clear();
        if (queue_.empty()) return ReturnCode_t::RETCODE_NO_DATA;

        const size_t limit = (max_samples == 0) ? queue_.size() : std::min(max_samples, queue_.size());
        for (size_t i = 0; i < limit; ++i) {
            received_data.push_back(std::move(queue_.front().data));
            info_seq.push_back(queue_.front().info);
            queue_.pop_front();
        }
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t read_next_sample(DynamicDataPtr& data_value, SampleInfo& sample_info) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& item : queue_) {
            if (item.info.sample_state == SampleStateKind::NOT_READ_SAMPLE_STATE) {
                data_value = item.data->clone();
                sample_info = item.info;
                item.info.sample_state = SampleStateKind::READ_SAMPLE_STATE;
                return ReturnCode_t::RETCODE_OK;
            }
        }
        return ReturnCode_t::RETCODE_NO_DATA;
    }

    ReturnCode_t take_next_sample(DynamicDataPtr& data_value, SampleInfo& sample_info) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) return ReturnCode_t::RETCODE_NO_DATA;
        data_value = std::move(queue_.front().data);
        sample_info = queue_.front().info;
        queue_.pop_front();
        return ReturnCode_t::RETCODE_OK;
    }

    InstanceHandle_t lookup_instance(const DynamicData& instance_data) const {
        if (!type_ || !KeyHashCalculator::has_key(type_)) return InstanceHandle_t::nil();
        InstanceHandle_t h;
        if (KeyHashCalculator::compute(instance_data, h.value) != ReturnCode_t::RETCODE_OK) {
            return InstanceHandle_t::nil();
        }
        std::lock_guard<std::mutex> lock(mutex_);
        return instance_keys_.count(h) ? h : InstanceHandle_t::nil();
    }

    ReturnCode_t get_key_value(DynamicData& key_holder, const InstanceHandle_t& handle) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = instance_keys_.find(handle);
        if (it == instance_keys_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        key_holder = *(it->second->clone());
        key_holder.clear_nonkey_values();
        return ReturnCode_t::RETCODE_OK;
    }

private:
    struct QueuedSample {
        DynamicDataPtr data;
        SampleInfo info;
    };

    ObjectName topic_name_;
    DynamicTypePtr type_;
    TypeInformation type_info_;
    DataReaderQos qos_;
    mutable std::mutex mutex_;
    std::deque<QueuedSample> queue_;
    std::unordered_map<InstanceHandle_t, DynamicDataPtr, InstanceHandleHash> instance_keys_;
};

// -----------------------------------------------------------------------------
// InMemoryTopicBus: EndpointMatcher-Gated Loopback Transport for Integration/Tests
// -----------------------------------------------------------------------------
class InMemoryTopicBus : public IWireTransport {
public:
    explicit InMemoryTopicBus(TypeRegistry& shared_registry) : registry_(shared_registry) {}

    void attach_writer(const DynamicDataWriter& writer) {
        std::lock_guard<std::mutex> lock(mutex_);
        pubs_[writer.topic_name()] = writer.publication_builtin_topic_data();
    }

    void attach_reader(DynamicDataReader& reader) {
        std::lock_guard<std::mutex> lock(mutex_);
        readers_[reader.topic_name()].push_back(&reader);
    }

    ReturnCode_t send_sample(const EncodedSample& sample) override {
        std::lock_guard<std::mutex> lock(mutex_);
        auto pit = pubs_.find(sample.topic_name);
        auto rit = readers_.find(sample.topic_name);
        if (pit == pubs_.end() || rit == readers_.end()) {
            return ReturnCode_t::RETCODE_OK;
        }
        for (DynamicDataReader* reader : rit->second) {
            auto match = EndpointMatcher::match(
                pit->second, reader->subscription_builtin_topic_data(), registry_);
            if (match.status == EndpointMatchStatus::MATCHED) {
                reader->on_wire_sample(sample);
            }
        }
        return ReturnCode_t::RETCODE_OK;
    }

private:
    TypeRegistry& registry_;
    std::mutex mutex_;
    std::unordered_map<ObjectName, PublicationBuiltinTopicData> pubs_;
    std::unordered_map<ObjectName, std::vector<DynamicDataReader*>> readers_;
};

} // namespace smartdds::xtypes
