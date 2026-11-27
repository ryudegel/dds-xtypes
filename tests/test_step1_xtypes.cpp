#include "smartdds/xtypes/DynamicTypeSupport.hpp"
#include "smartdds/xtypes/TypeObject.hpp"
#include "smartdds/xtypes/Xcdr2Serializer.hpp"
#include <cassert>
#include <iomanip>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    // 1. OMG DDS-XTypes 1.3 NameHash & @hashid test vectors
    const auto color_hash = Md5Hasher::compute_name_hash("color");
    assert((color_hash == NameHash{0x70, 0xDD, 0xA5, 0xDF}));
    assert(Md5Hasher::compute_hash_member_id("color") == 0x0FA5DD70u);
    assert(Md5Hasher::compute_hash_member_id("shapesize") == 0x047790DAu);

    auto& factory = DynamicTypeBuilderFactory::get_instance();
    auto i32_t = factory.get_primitive_type(TK_INT32);
    auto f32_t = factory.get_primitive_type(TK_FLOAT32);
    auto str_t = factory.create_string_type(64)->build();

    // 2. Complex schema: Union + Sequence<string> + Array<int32>[2][2] + Map<string, float>
    TypeDescriptor u_desc;
    u_desc.kind = TK_UNION;
    u_desc.name = "SensorPayload";
    u_desc.discriminator_type = i32_t;
    u_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto u_builder = factory.create_type(u_desc);
    {
        MemberDescriptor m;
        m.name = "temperature"; m.id = 1; m.type = f32_t; m.label = {1};
        assert(u_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m;
        m.name = "status_msg"; m.id = 2; m.type = str_t; m.label = {2}; m.is_default_label = true;
        assert(u_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    auto union_type = u_builder->build();

    auto seq_str_t = factory.create_sequence_type(str_t, 16)->build();
    auto arr_2x2_t = factory.create_array_type(i32_t, {2, 2})->build();
    auto map_sf_t  = factory.create_map_type(str_t, f32_t, 16)->build();

    TypeDescriptor pkt_desc;
    pkt_desc.kind = TK_STRUCTURE;
    pkt_desc.name = "TelemetryPacket";
    pkt_desc.extensibility_kind = ExtensibilityKind::MUTABLE;
    auto pkt_builder = factory.create_type(pkt_desc);
    {
        MemberDescriptor m; m.name = "payload"; m.id = 10; m.type = union_type;
        assert(pkt_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m; m.name = "tags"; m.id = 20; m.type = seq_str_t;
        assert(pkt_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m; m.name = "matrix"; m.id = 30; m.type = arr_2x2_t;
        assert(pkt_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    {
        MemberDescriptor m; m.name = "metrics"; m.id = 40; m.type = map_sf_t;
        assert(pkt_builder->add_member(m) == ReturnCode_t::RETCODE_OK);
    }
    auto packet_type = pkt_builder->build();

    // 3. Populate sample
    auto tx = DynamicDataFactory::get_instance().create_data(packet_type);

    auto u_val = std::make_shared<DynamicData>(union_type);
    assert(u_val->set_float32_value(1, 36.5f) == ReturnCode_t::RETCODE_OK);
    assert(tx->set_complex_value(10, u_val) == ReturnCode_t::RETCODE_OK);

    auto seq_val = std::make_shared<DynamicData>(seq_str_t);
    assert(seq_val->append_element(std::string("lidar")) == ReturnCode_t::RETCODE_OK);
    assert(seq_val->append_element(std::string("radar")) == ReturnCode_t::RETCODE_OK);
    assert(tx->set_complex_value(20, seq_val) == ReturnCode_t::RETCODE_OK);

    auto arr_val = std::make_shared<DynamicData>(arr_2x2_t);
    assert(arr_val->set_element(0, int32_t{1}) == ReturnCode_t::RETCODE_OK);
    assert(arr_val->set_element(1, int32_t{2}) == ReturnCode_t::RETCODE_OK);
    assert(arr_val->set_element(2, int32_t{3}) == ReturnCode_t::RETCODE_OK);
    assert(arr_val->set_element(3, int32_t{4}) == ReturnCode_t::RETCODE_OK);
    assert(tx->set_complex_value(30, arr_val) == ReturnCode_t::RETCODE_OK);

    auto map_val = std::make_shared<DynamicData>(map_sf_t);
    assert(map_val->put_map_entry(std::string("cpu"), 0.42f) == ReturnCode_t::RETCODE_OK);
    assert(map_val->put_map_entry(std::string("mem"), 0.78f) == ReturnCode_t::RETCODE_OK);
    assert(tx->set_complex_value(40, map_val) == ReturnCode_t::RETCODE_OK);

    // 4. XCDR2 round-trip (Little Endian & Big Endian)
    for (Endianness endian : {Endianness::LITTLE, Endianness::BIG}) {
        Xcdr2Buffer tx_buf;
        assert(Xcdr2Serializer::serialize_top_level(*tx, tx_buf, endian) == ReturnCode_t::RETCODE_OK);

        Xcdr2Buffer rx_buf;
        rx_buf.load(tx_buf.bytes());
        auto rx = std::make_shared<DynamicData>(packet_type);
        assert(Xcdr2Serializer::deserialize_top_level(rx_buf, *rx) == ReturnCode_t::RETCODE_OK);

        DynamicDataPtr rx_union, rx_seq, rx_arr, rx_map;
        assert(rx->get_complex_value(rx_union, 10) == ReturnCode_t::RETCODE_OK);
        assert(rx->get_complex_value(rx_seq, 20) == ReturnCode_t::RETCODE_OK);
        assert(rx->get_complex_value(rx_arr, 30) == ReturnCode_t::RETCODE_OK);
        assert(rx->get_complex_value(rx_map, 40) == ReturnCode_t::RETCODE_OK);

        float temp = 0.0f;
        assert(rx_union->get_union_discriminator_as_int64() == 1);
        assert(rx_union->get_float32_value(temp, 1) == ReturnCode_t::RETCODE_OK && temp == 36.5f);
        assert(rx_seq->elements().size() == 2 && std::get<std::string>(rx_seq->elements()[1]) == "radar");
        assert(std::get<int32_t>(rx_arr->elements()[3]) == 4);

        DynamicData::ValueVariant mem_val;
        assert(rx_map->find_map_entry(std::string("mem"), mem_val) == ReturnCode_t::RETCODE_OK);
        assert(std::get<float>(mem_val) == 0.78f);
    }

    // 5. Minimal TypeObject XCDR2 serialization & MD5 EquivalenceHash
    std::vector<uint8_t> serialized_to;
    const TypeIdentifier pkt_tid = TypeObjectCodec::build_minimal_identifier(packet_type, &serialized_to);
    assert(pkt_tid.discriminator == EK_MINIMAL);

    std::cout << "[Step 1 OK] MinimalTypeObject=" << serialized_to.size() << "B, EquivalenceHash=";
    for (uint8_t b : pkt_tid.equivalence_hash) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
    }
    std::cout << std::dec << "\n";
    return 0;
}
