#include "smartdds/xtypes/DynamicEndpoints.hpp"
#include "smartdds/xtypes/DynamicTypeSupport.hpp"
#include <cassert>
#include <iostream>
#include <string>

// Compile-time static C++ topic type (Plain Language Binding)
struct StaticVehiclePose {
    int32_t vehicle_id = 0;
    float x = 0.0f;
    float y = 0.0f;
};

namespace smartdds::xtypes {

template <>
struct StaticTypeAdapter<StaticVehiclePose> {
    static constexpr bool is_specialized = true;

    static DynamicTypePtr get_type() {
        static DynamicTypePtr cached = [] {
            auto& tf = DynamicTypeBuilderFactory::get_instance();
            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = "VehiclePose";
            td.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto b = tf.create_type(td);
            { MemberDescriptor m; m.name = "vehicle_id"; m.id = 0; m.type = tf.get_primitive_type(TK_INT32);   m.is_key = true; b->add_member(m); }
            { MemberDescriptor m; m.name = "x";          m.id = 1; m.type = tf.get_primitive_type(TK_FLOAT32); b->add_member(m); }
            { MemberDescriptor m; m.name = "y";          m.id = 2; m.type = tf.get_primitive_type(TK_FLOAT32); b->add_member(m); }
            return b->build();
        }();
        return cached;
    }

    static bool to_dynamic(const StaticVehiclePose& src, DynamicData& dst) {
        return dst.set_int32_value(0, src.vehicle_id) == ReturnCode_t::RETCODE_OK &&
               dst.set_float32_value(1, src.x) == ReturnCode_t::RETCODE_OK &&
               dst.set_float32_value(2, src.y) == ReturnCode_t::RETCODE_OK;
    }

    static bool from_dynamic(const DynamicData& src, StaticVehiclePose& dst) {
        return src.get_int32_value(dst.vehicle_id, 0) == ReturnCode_t::RETCODE_OK &&
               src.get_float32_value(dst.x, 1) == ReturnCode_t::RETCODE_OK &&
               src.get_float32_value(dst.y, 2) == ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes

int main() {
    using namespace smartdds::xtypes;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto& df = DynamicDataFactory::get_instance();

    // =========================================================================
    // 1. FooTypeSupport<StaticVehiclePose> 정적 <-> 동적 샘플 변환 검증 (Clause 7.6.6.1.2)
    // =========================================================================
    FooTypeSupport<StaticVehiclePose> static_ts;
    auto pose_v1 = static_ts.get_type();
    assert(static_ts.get_type_name() == "VehiclePose");

    // Evolved v2 schema (appends float heading + optional string label)
    auto v2_builder = tf.create_type_copy(pose_v1);
    { MemberDescriptor m; m.name = "heading"; m.id = 3; m.type = tf.get_primitive_type(TK_FLOAT32); v2_builder->add_member(m); }
    { MemberDescriptor m; m.name = "label";   m.id = 4; m.type = tf.create_string_type(32)->build(); m.is_optional = true; v2_builder->add_member(m); }
    auto pose_v2 = v2_builder->build();

    StaticVehiclePose s_in{42, 10.5f, -3.25f};
    auto dyn_from_static = static_ts.create_dynamic_sample(s_in);
    assert(dyn_from_static != nullptr);

    auto s_roundtrip = static_ts.create_sample(dyn_from_static);
    assert(s_roundtrip.has_value());
    assert(s_roundtrip->vehicle_id == 42 && s_roundtrip->x == 10.5f && s_roundtrip->y == -3.25f);

    // Evolved v2 DynamicData -> v1 StaticVehiclePose conversion succeeds via TypeAssignability
    auto dyn_v2 = df.create_data(pose_v2);
    dyn_v2->set_int32_value(0, 77);
    dyn_v2->set_float32_value(1, 1.25f);
    dyn_v2->set_float32_value(2, 2.5f);
    dyn_v2->set_float32_value(3, 90.0f);
    dyn_v2->set_string_value(4, "AGV-77");
    auto s_from_v2 = static_ts.create_sample(dyn_v2);
    assert(s_from_v2.has_value() && s_from_v2->vehicle_id == 77 && s_from_v2->x == 1.25f);

    // Incompatible type fails create_sample (returns std::nullopt)
    TypeDescriptor bad_desc;
    bad_desc.kind = TK_STRUCTURE;
    bad_desc.name = "Unrelated";
    bad_desc.extensibility_kind = ExtensibilityKind::FINAL;
    auto bad_b = tf.create_type(bad_desc);
    { MemberDescriptor m; m.name = "z"; m.id = 99; m.type = tf.get_primitive_type(TK_INT32); bad_b->add_member(m); }
    auto bad_data = df.create_data(bad_b->build());
    assert(!static_ts.create_sample(bad_data).has_value());

    // =========================================================================
    // 2. DynamicDataWriter (v2, XCDR2) -> InMemoryTopicBus -> DynamicDataReader (v1)
    // =========================================================================
    TypeRegistry registry;
    InMemoryTopicBus bus(registry);

    DataWriterQos w_qos;
    w_qos.representation.value = {XCDR2_DATA_REPRESENTATION};
    DynamicDataWriter writer("VehiclePoseTopic", pose_v2, registry, bus, w_qos);
    bus.attach_writer(writer);

    DataReaderQos r_qos;
    r_qos.representation.value = {XCDR2_DATA_REPRESENTATION, XCDR_DATA_REPRESENTATION};
    DynamicDataReader reader("VehiclePoseTopic", pose_v1, registry, r_qos);
    bus.attach_reader(reader);

    // Register keyed instance, write sample, then dispose
    InstanceHandle_t wh = writer.register_instance(*dyn_v2);
    assert(!wh.is_nil());
    assert(writer.write(*dyn_v2, wh) == ReturnCode_t::RETCODE_OK);
    assert(writer.dispose(*dyn_v2, wh) == ReturnCode_t::RETCODE_OK);

    // Read (non-destructive) -> NOT_READ becomes READ
    std::vector<DynamicDataPtr> read_samples;
    std::vector<SampleInfo> read_infos;
    assert(reader.read(read_samples, read_infos) == ReturnCode_t::RETCODE_OK);
    assert(read_samples.size() == 2);
    assert(read_infos[0].valid_data && read_infos[0].instance_handle == wh);
    assert(read_infos[0].sample_state == SampleStateKind::NOT_READ_SAMPLE_STATE);
    assert(!read_infos[1].valid_data && read_infos[1].instance_state == InstanceStateKind::NOT_ALIVE_DISPOSED_INSTANCE_STATE);

    // Convert received v1 DynamicData back to static C++ struct
    auto rx_static = static_ts.create_sample(read_samples[0]);
    assert(rx_static.has_value() && rx_static->vehicle_id == 77 && rx_static->y == 2.5f);

    // Take (destructive) -> drains queue
    std::vector<DynamicDataPtr> taken_samples;
    std::vector<SampleInfo> taken_infos;
    assert(reader.take(taken_samples, taken_infos) == ReturnCode_t::RETCODE_OK);
    assert(taken_samples.size() == 2);
    assert(taken_infos[0].sample_state == SampleStateKind::READ_SAMPLE_STATE);
    assert(reader.take(taken_samples, taken_infos) == ReturnCode_t::RETCODE_NO_DATA);

    // =========================================================================
    // 3. XCDR1 Writer -> Dual-Representation Reader Auto-Dispatch 검증
    // =========================================================================
    DataWriterQos x1_qos;
    x1_qos.representation.value = {XCDR_DATA_REPRESENTATION};
    DynamicDataWriter x1_writer("Xcdr1Topic", pose_v1, registry, bus, x1_qos);
    bus.attach_writer(x1_writer);

    DynamicDataReader x1_reader("Xcdr1Topic", pose_v1, registry, r_qos);
    bus.attach_reader(x1_reader);

    assert(x1_writer.write(*dyn_from_static) == ReturnCode_t::RETCODE_OK);
    DynamicDataPtr next_sample;
    SampleInfo next_info;
    assert(x1_reader.take_next_sample(next_sample, next_info) == ReturnCode_t::RETCODE_OK);
    int32_t id_out = 0;
    assert(next_sample->get_int32_value(id_out, 0) == ReturnCode_t::RETCODE_OK && id_out == 42);

    std::cout << "[Step 6 OK] FooTypeSupport<Foo> static<->dynamic adapter, DynamicDataWriter/Reader "
                 "(XCDR2 schema evolution, KeyHash handle, dispose, read/take, XCDR1 auto-dispatch) all passed!\n";
    return 0;
}
