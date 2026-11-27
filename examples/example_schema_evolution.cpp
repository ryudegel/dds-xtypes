#include "smartdds/xtypes/DynamicTypeSupport.hpp"
#include "smartdds/xtypes/TypeAssignability.hpp"
#include "smartdds/xtypes/Xcdr2Serializer.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    auto& type_factory = DynamicTypeBuilderFactory::get_instance();
    auto& data_factory = DynamicDataFactory::get_instance();

    auto int32_t_type   = type_factory.get_primitive_type(TK_INT32);
    auto float32_t_type = type_factory.get_primitive_type(TK_FLOAT32);
    auto str_type       = type_factory.create_string_type(64)->build();

    // 1. Reader v1 schema (APPENDABLE: vehicle_id, latitude, longitude)
    TypeDescriptor v1_desc;
    v1_desc.kind = TK_STRUCTURE;
    v1_desc.name = "VehicleLocation";
    v1_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;

    auto v1_builder = type_factory.create_type(v1_desc);
    {
        MemberDescriptor m;
        m.name = "vehicle_id"; m.id = 0; m.type = int32_t_type; m.is_key = true;
        assert(v1_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m;
        m.name = "latitude"; m.id = 1; m.type = float32_t_type;
        assert(v1_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m;
        m.name = "longitude"; m.id = 2; m.type = float32_t_type;
        assert(v1_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    auto type_v1 = v1_builder->build();

    // 2. Writer v2 schema (altitude + optional label appended)
    auto v2_builder = type_factory.create_type_copy(type_v1);
    {
        MemberDescriptor m;
        m.name = "altitude"; m.id = 3; m.type = float32_t_type;
        assert(v2_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m;
        m.name = "label"; m.id = 4; m.type = str_type; m.is_optional = true;
        assert(v2_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    auto type_v2 = v2_builder->build();

    // 3. Standard TypeAssignability check (Reader v1 <- Writer v2)
    assert(TypeAssignability::is_assignable_from(type_v1, type_v2));

    // 4. Writer(v2) sample -> XCDR2 serialization
    auto writer_sample = data_factory.create_data(type_v2);
    assert(writer_sample->set_int32_value(0, 1001) == ReturnCode_t::RETCODE_OK);
    assert(writer_sample->set_float32_value(1, 37.5665f) == ReturnCode_t::RETCODE_OK);
    assert(writer_sample->set_float32_value(2, 126.9780f) == ReturnCode_t::RETCODE_OK);
    assert(writer_sample->set_float32_value(3, 45.2f) == ReturnCode_t::RETCODE_OK);
    assert(writer_sample->set_string_value(4, "SEOUL-BUS-01") == ReturnCode_t::RETCODE_OK);

    Xcdr2Buffer wire_buf;
    assert(Xcdr2Serializer::serialize(*writer_sample, wire_buf) == ReturnCode_t::RETCODE_OK);

    // 5. Reader(v1) deserialization (skips extra v2 fields via DHEADER)
    Xcdr2Buffer recv_buf;
    recv_buf.load(wire_buf.bytes());

    auto reader_sample = data_factory.create_data(type_v1);
    assert(Xcdr2Serializer::deserialize(recv_buf, *reader_sample) == ReturnCode_t::RETCODE_OK);

    int32_t id = 0;
    float lat = 0.0f, lon = 0.0f;
    assert(reader_sample->get_int32_value(id, 0) == ReturnCode_t::RETCODE_OK);
    assert(reader_sample->get_float32_value(lat, 1) == ReturnCode_t::RETCODE_OK);
    assert(reader_sample->get_float32_value(lon, 2) == ReturnCode_t::RETCODE_OK);
    assert(id == 1001);

    std::cout << "[Schema Evolution OK] id=" << id << ", lat=" << lat << ", lon=" << lon
              << " (wire bytes=" << wire_buf.size() << ")\n";
    return 0;
}
