#include "smartdds/xtypes/BuiltinTypes.hpp"
#include "smartdds/xtypes/KeyHash.hpp"
#include "smartdds/xtypes/TypeAssignability.hpp"
#include "smartdds/xtypes/TypeDocumentLoader.hpp"
#include "smartdds/xtypes/TypeObject.hpp"
#include "smartdds/xtypes/Xcdr2Serializer.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    // =========================================================================
    // 1. Annex E Built-in Types 검증 (String, KeyedString, Bytes, KeyedBytes)
    // =========================================================================
    {
        TypeRegistry reg;
        BuiltinTypes::register_all(reg);

        auto ks_tx = BuiltinTypes::create_keyed_string_sample("sensor-1", "ONLINE");
        Xcdr2Buffer buf;
        assert(Xcdr2Serializer::serialize(*ks_tx, buf) == ReturnCode_t::RETCODE_OK);

        Xcdr2Buffer rx_buf;
        rx_buf.load(buf.bytes());
        auto ks_rx = DynamicDataFactory::get_instance().create_data(BuiltinTypes::keyed_string_type());
        assert(Xcdr2Serializer::deserialize(rx_buf, *ks_rx) == ReturnCode_t::RETCODE_OK);

        std::string k, v;
        assert(ks_rx->get_string_value(k, 0) == ReturnCode_t::RETCODE_OK && k == "sensor-1");
        assert(ks_rx->get_string_value(v, 1) == ReturnCode_t::RETCODE_OK && v == "ONLINE");

        KeyHash kh{};
        assert(KeyHashCalculator::compute(*ks_tx, kh) == ReturnCode_t::RETCODE_OK);

        auto kb_tx = BuiltinTypes::create_keyed_bytes_sample("blob-7", {0xDE, 0xAD, 0xBE, 0xEF});
        Xcdr2Buffer bbuf;
        assert(Xcdr2Serializer::serialize(*kb_tx, bbuf) == ReturnCode_t::RETCODE_OK);
        Xcdr2Buffer brx_buf;
        brx_buf.load(bbuf.bytes());
        auto kb_rx = DynamicDataFactory::get_instance().create_data(BuiltinTypes::keyed_bytes_type());
        assert(Xcdr2Serializer::deserialize(brx_buf, *kb_rx) == ReturnCode_t::RETCODE_OK);
        DynamicDataPtr seq_out;
        assert(kb_rx->get_complex_value(seq_out, 1) == ReturnCode_t::RETCODE_OK);
        assert(seq_out->elements().size() == 4 && std::get<uint8_t>(seq_out->elements()[0]) == 0xDE);
    }

    // =========================================================================
    // 2. XML Type Representation 파싱 검증 (Clause 7.3.2)
    // =========================================================================
    const std::string xml_doc = R"xml(
    <?xml version="1.0" encoding="UTF-8"?>
    <dds:types xmlns:dds="http://www.omg.org/dds">
      <dds:module name="SmartNav">
        <dds:const name="MAX_WAYPOINTS" type="int32" value="16"/>
        <dds:struct name="Point2D" extensibility="appendable" nested="true">
          <dds:member name="x" type="float32"/>
          <dds:member name="y" type="float32"/>
        </dds:struct>
        <dds:struct name="RoutePlan" extensibility="mutable">
          <dds:member name="route_id" id="1" type="int32" key="true"/>
          <dds:member name="waypoints" id="2" type="nonBasic" nonBasicTypeName="Point2D" sequenceMaxLength="MAX_WAYPOINTS"/>
          <dds:member name="note" id="3" type="string" stringMaxLength="64" optional="true"/>
        </dds:struct>
      </dds:module>
    </dds:types>
    )xml";

    auto xml_builder = TypeDocumentLoader::create_type_w_document(xml_doc, "SmartNav::RoutePlan");
    assert(xml_builder != nullptr);
    auto xml_route_type = xml_builder->build();
    assert(xml_route_type->get_kind() == TK_STRUCTURE);
    assert(xml_route_type->descriptor().extensibility_kind == ExtensibilityKind::MUTABLE);
    assert(xml_route_type->get_member_count() == 3);

    // =========================================================================
    // 3. OMG IDL 4.2 파싱 검증 (Clause 7.3.1) + XML/IDL 동일 스키마 해시 일치 확인
    // =========================================================================
    const std::string idl_doc = R"idl(
    module SmartNav {
        const long MAX_WAYPOINTS = 16;

        @appendable @nested
        struct Point2D {
            float x;
            float y;
        };

        @mutable
        struct RoutePlan {
            @id(1) @key long route_id;
            @id(2) sequence<Point2D, MAX_WAYPOINTS> waypoints;
            @id(3) @optional string<64> note;
        };

        @appendable
        struct Point3D : Point2D {
            float z;
        };

        @appendable
        union AlertDetail switch (long) {
            case 1:
                float threshold;
            default:
                string<32> message;
        };
    };
    )idl";

    auto idl_builder = TypeDocumentLoader::create_type_w_document(idl_doc, "SmartNav::RoutePlan");
    assert(idl_builder != nullptr);
    auto idl_route_type = idl_builder->build();

    // XML로 파싱한 타입과 IDL로 파싱한 타입이 동일한 Minimal TypeIdentifier(MD5 EquivalenceHash) 생성!
    const TypeIdentifier xml_tid = TypeObjectCodec::build_minimal_identifier(xml_route_type);
    const TypeIdentifier idl_tid = TypeObjectCodec::build_minimal_identifier(idl_route_type);
    assert(xml_tid == idl_tid);
    assert(TypeAssignability::is_assignable_from(xml_route_type, idl_route_type));

    // 상속(Point3D : Point2D) 및 Union 파싱 확인
    auto idl_res = IdlTypeParser::parse(idl_doc);
    assert(idl_res.ok);
    auto p3d = idl_res.find("SmartNav::Point3D");
    assert(p3d != nullptr && p3d->get_all_members_flattened().size() == 3);

    auto alert_u = idl_res.find("SmartNav::AlertDetail");
    assert(alert_u != nullptr && alert_u->get_kind() == TK_UNION && alert_u->get_member_count() == 2);

    // =========================================================================
    // 4. create_type_w_uri (file://) 로딩 + XCDR2 직렬화 왕복 검증
    // =========================================================================
    const std::string tmp_idl_path = "/tmp/smartnav_test.idl";
    {
        std::ofstream ofs(tmp_idl_path);
        ofs << idl_doc;
    }
    auto uri_builder = TypeDocumentLoader::create_type_w_uri("file://" + tmp_idl_path, "SmartNav::Point3D");
    assert(uri_builder != nullptr);
    auto uri_p3d = uri_builder->build();
    std::remove(tmp_idl_path.c_str());

    auto sample_tx = DynamicDataFactory::get_instance().create_data(uri_p3d);
    assert(sample_tx->set_float32_value(0, 1.5f) == ReturnCode_t::RETCODE_OK);
    assert(sample_tx->set_float32_value(1, 2.5f) == ReturnCode_t::RETCODE_OK);
    assert(sample_tx->set_float32_value(2, 3.5f) == ReturnCode_t::RETCODE_OK);

    Xcdr2Buffer wire;
    assert(Xcdr2Serializer::serialize(*sample_tx, wire) == ReturnCode_t::RETCODE_OK);

    Xcdr2Buffer rx_wire;
    rx_wire.load(wire.bytes());
    auto sample_rx = DynamicDataFactory::get_instance().create_data(uri_p3d);
    assert(Xcdr2Serializer::deserialize(rx_wire, *sample_rx) == ReturnCode_t::RETCODE_OK);

    float rx_z = 0.0f;
    assert(sample_rx->get_float32_value(rx_z, 2) == ReturnCode_t::RETCODE_OK && rx_z == 3.5f);

    std::cout << "[Step 3 OK] BuiltinTypes(4), XmlTypeParser, IdlTypeParser, "
                 "XML==IDL EquivalenceHash match, file:// URI loader all passed!\n";
    return 0;
}
