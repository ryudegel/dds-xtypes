#include "smartdds/xtypes/DynamicEndpoints.hpp"
#include "smartdds/xtypes/IdlGenerator.hpp"
#include "smartdds/xtypes/IdlTypeParser.hpp"
#include "smartdds/xtypes/JsonDataSerializer.hpp"
#include "smartdds/xtypes/TypeObject.hpp"
#include "smartdds/xtypes/XmlDataSerializer.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto& df = DynamicDataFactory::get_instance();
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto f32_t = tf.get_primitive_type(TK_FLOAT32);
    auto str_t = tf.create_string_type(64)->build();

    // Build rich schema: Point2D (nested) + StatusUnion + TelemetryReport (mutable)
    TypeDescriptor p_desc;
    p_desc.kind = TK_STRUCTURE;
    p_desc.name = "SmartNav::Point2D";
    p_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;
    p_desc.is_nested = true;
    auto pb = tf.create_type(p_desc);
    { MemberDescriptor m; m.name = "x"; m.id = 0; m.type = f32_t; pb->add_member(m); }
    { MemberDescriptor m; m.name = "y"; m.id = 1; m.type = f32_t; pb->add_member(m); }
    auto point_t = pb->build();

    TypeDescriptor u_desc;
    u_desc.kind = TK_UNION;
    u_desc.name = "SmartNav::AlertDetail";
    u_desc.discriminator_type = i32_t;
    u_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;
    u_desc.is_nested = true;
    auto ub = tf.create_type(u_desc);
    { MemberDescriptor m; m.name = "code"; m.id = 1; m.type = i32_t; m.label = {1}; ub->add_member(m); }
    { MemberDescriptor m; m.name = "msg";  m.id = 2; m.type = str_t; m.is_default_label = true; ub->add_member(m); }
    auto alert_t = ub->build();

    auto seq_p_t  = tf.create_sequence_type(point_t, 8)->build();
    auto map_sf_t = tf.create_map_type(str_t, f32_t, 8)->build();

    TypeDescriptor r_desc;
    r_desc.kind = TK_STRUCTURE;
    r_desc.name = "SmartNav::TelemetryReport";
    r_desc.extensibility_kind = ExtensibilityKind::MUTABLE;
    auto rb = tf.create_type(r_desc);
    { MemberDescriptor m; m.name = "id";     m.id = 1; m.type = i32_t;    m.is_key = true; rb->add_member(m); }
    { MemberDescriptor m; m.name = "note";   m.id = 2; m.type = str_t;    m.is_optional = true; rb->add_member(m); }
    { MemberDescriptor m; m.name = "path";   m.id = 3; m.type = seq_p_t;  rb->add_member(m); }
    { MemberDescriptor m; m.name = "alert";  m.id = 4; m.type = alert_t;  rb->add_member(m); }
    { MemberDescriptor m; m.name = "scores"; m.id = 5; m.type = map_sf_t; rb->add_member(m); }
    auto report_t = rb->build();

    // Populate sample with XML/JSON special characters
    auto tx = df.create_data(report_t);
    tx->set_int32_value(1, 505);
    tx->set_string_value(2, "A < B & \"OK\"");

    auto path_val = df.create_data(seq_p_t);
    auto p1 = df.create_data(point_t); p1->set_float32_value(0, 1.5f); p1->set_float32_value(1, 2.5f);
    path_val->append_element(p1);
    tx->set_complex_value(3, path_val);

    auto alert_val = df.create_data(alert_t);
    alert_val->set_int32_value(1, 404);
    tx->set_complex_value(4, alert_val);

    auto scores_val = df.create_data(map_sf_t);
    scores_val->put_map_entry(std::string("battery"), 0.88f);
    tx->set_complex_value(5, scores_val);

    // =========================================================================
    // 1. Clause 7.4.4 XML Data Representation (Valid & Well-formed + DynamicEndpoints)
    // =========================================================================
    std::string valid_xml;
    assert(XmlDataSerializer::serialize(*tx, valid_xml, XmlDataVariant::VALID) == ReturnCode_t::RETCODE_OK);
    assert(valid_xml.find("xmlns=\"ddstype://www.omg.org/SmartNav\"") != std::string::npos);

    auto rx_xml = df.create_data(report_t);
    assert(XmlDataSerializer::deserialize(valid_xml, *rx_xml) == ReturnCode_t::RETCODE_OK);
    assert(tx->equals(rx_xml));

    // End-to-end XML_DATA_REPRESENTATION over DynamicDataWriter -> InMemoryTopicBus -> DynamicDataReader
    TypeRegistry registry;
    InMemoryTopicBus bus(registry);

    DataWriterQos w_xml_qos;
    w_xml_qos.representation.value = {XML_DATA_REPRESENTATION};
    DynamicDataWriter xml_writer("XmlTelemetry", report_t, registry, bus, w_xml_qos);
    bus.attach_writer(xml_writer);

    DataReaderQos r_xml_qos;
    r_xml_qos.representation.value = {XCDR2_DATA_REPRESENTATION, XML_DATA_REPRESENTATION};
    DynamicDataReader xml_reader("XmlTelemetry", report_t, registry, r_xml_qos);
    bus.attach_reader(xml_reader);

    assert(xml_writer.write(*tx) == ReturnCode_t::RETCODE_OK);
    DynamicDataPtr wire_rx;
    SampleInfo wire_info;
    assert(xml_reader.take_next_sample(wire_rx, wire_info) == ReturnCode_t::RETCODE_OK);
    assert(tx->equals(wire_rx));

    // =========================================================================
    // 2. JSON Data Representation (Pretty & Compact Round-Trip)
    // =========================================================================
    for (bool pretty : {false, true}) {
        std::string json_str;
        assert(JsonDataSerializer::serialize(*tx, json_str, pretty) == ReturnCode_t::RETCODE_OK);
        auto rx_json = df.create_data(report_t);
        assert(JsonDataSerializer::deserialize(json_str, *rx_json) == ReturnCode_t::RETCODE_OK);
        assert(tx->equals(rx_json));
    }

    // =========================================================================
    // 3. IdlGenerator: DynamicType -> OMG IDL 4.2 -> IdlTypeParser -> Identical Hash!
    // =========================================================================
    const std::string generated_idl = IdlGenerator::generate(report_t);
    assert(generated_idl.find("module SmartNav") != std::string::npos);
    assert(generated_idl.find("struct TelemetryReport") != std::string::npos);

    auto parsed = IdlTypeParser::parse(generated_idl);
    assert(parsed.ok);
    auto reparsed_report = parsed.find("SmartNav::TelemetryReport");
    assert(reparsed_report != nullptr);

    const TypeIdentifier orig_min_tid = TypeObjectCodec::build_minimal_identifier(report_t);
    const TypeIdentifier gen_min_tid  = TypeObjectCodec::build_minimal_identifier(reparsed_report);
    assert(orig_min_tid == gen_min_tid);

    const TypeIdentifier orig_cmp_tid = TypeObjectCodec::build_complete_identifier(report_t);
    const TypeIdentifier gen_cmp_tid  = TypeObjectCodec::build_complete_identifier(reparsed_report);
    assert(orig_cmp_tid == gen_cmp_tid);

    std::cout << "[Step 7 OK] XML Data Rep (Valid + RTPS XML wire), JSON (compact & pretty), "
                 "and IdlGenerator round-trip (Minimal & Complete EquivalenceHash identical) all passed!\n";
    return 0;
}
