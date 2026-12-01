#include "smartdds/xtypes/TypeLookupService.hpp"
#include "smartdds/xtypes/TypeRegistry.hpp"
#include <cassert>
#include <iomanip>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto f32_t = tf.get_primitive_type(TK_FLOAT32);
    auto str_t = tf.create_string_type(32)->build();

    // =========================================================================
    // 1. CompleteTypeObject 직렬화/역직렬화 & TypeLookup(EK_COMPLETE) 복원 검증
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE;
        td.name = "SmartNav::RobotPose";
        td.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "robot_id"; m.id = 0; m.type = i32_t; m.is_key = true; b->add_member(m); }
        { MemberDescriptor m; m.name = "heading";  m.id = 1; m.type = f32_t; b->add_member(m); }
        { MemberDescriptor m; m.name = "frame_id"; m.id = 2; m.type = str_t; m.is_optional = true; b->add_member(m); }
        auto pose_type = b->build();

        TypeRegistry reg_server, reg_client;
        TypeInformation info = reg_server.register_type(pose_type);
        assert(info.minimal.typeid_with_size.type_id.discriminator == EK_MINIMAL);
        assert(info.complete.typeid_with_size.type_id.discriminator == EK_COMPLETE);
        assert(info.complete.typeid_with_size.typeobject_serialized_size >
               info.minimal.typeid_with_size.typeobject_serialized_size);

        // Server <-> Client EK_COMPLETE TypeLookup
        const GuidPrefix_t p_srv = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
        const GuidPrefix_t p_cli = {12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
        TypeLookupServer srv(p_srv, reg_server);
        TypeLookupClient cli(p_cli, reg_client);

        auto req_wire = cli.create_get_types_request(p_srv, {info.complete.typeid_with_size.type_id});
        std::vector<uint8_t> rep_wire;
        assert(srv.handle_wire_request(req_wire, rep_wire));

        TypeLookup_Reply rep;
        assert(cli.handle_wire_reply(rep_wire, &rep));
        assert(rep.return_data.getType.result.types.size() == 1);
        assert(rep.return_data.getType.result.types[0].type_object.kind == EK_COMPLETE);
        assert(rep.return_data.getType.result.complete_to_minimal.size() == 1);
        assert(rep.return_data.getType.result.complete_to_minimal[0].type_identifier2 ==
               info.minimal.typeid_with_size.type_id);

        // CompleteTypeObject에서 복원한 DynamicType은 원본 타입명·멤버명을 정확히 유지!
        auto reconstructed = reg_client.resolve_dynamic_type(info.complete.typeid_with_size.type_id);
        assert(reconstructed != nullptr);
        assert(reconstructed->get_name() == "SmartNav::RobotPose");
        DynamicTypeMemberPtr m;
        assert(reconstructed->get_member_by_name(m, "heading") == ReturnCode_t::RETCODE_OK);
        assert(reconstructed->get_member_by_name(m, "frame_id") == ReturnCode_t::RETCODE_OK);
        assert(m->descriptor().is_optional);
    }

    // =========================================================================
    // 2. Clause 7.3.4.8~7.3.4.9: 순환 참조(SCC) TypeIdentifier & Atomic TypeLookup 검증
    //    NodeA <-> NodeB (상호 참조, scc_length = 2, lexicographical index: NodeA=1, NodeB=2)
    // =========================================================================
    {
        TypeDescriptor da;
        da.kind = TK_STRUCTURE;
        da.name = "Graph::NodeA";
        da.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto ba = tf.create_type(da);
        { MemberDescriptor m; m.name = "id";   m.id = 0; m.type = i32_t; ba->add_member(m); }
        { MemberDescriptor m; m.name = "next"; m.id = 1; m.type = i32_t; m.is_shared = true; ba->add_member(m); }
        auto node_a = ba->build();

        TypeDescriptor db;
        db.kind = TK_STRUCTURE;
        db.name = "Graph::NodeB";
        db.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto bb = tf.create_type(db);
        { MemberDescriptor m; m.name = "label"; m.id = 0; m.type = str_t;  bb->add_member(m); }
        { MemberDescriptor m; m.name = "back";  m.id = 1; m.type = node_a; m.is_shared = true; bb->add_member(m); }
        auto node_b = bb->build();

        // 순환 간선 연결: NodeA.next -> NodeB (NodeA <-> NodeB)
        assert(node_a->bind_recursive_member_type(1, node_b) == ReturnCode_t::RETCODE_OK);

        TypeRegistry reg_srv, reg_cli;
        TypeInformation info_a = reg_srv.register_type(node_a);

        // NodeA와 NodeB는 동일한 SCC(scc_length=2)에 속하며, 이름순으로 NodeA=1, NodeB=2
        const auto& min_tid_a = info_a.minimal.typeid_with_size.type_id;
        assert(min_tid_a.is_scc());
        assert(min_tid_a.sc_component_id.sc_component_id.discriminator == EK_MINIMAL);
        assert(min_tid_a.sc_component_id.scc_length == 2);
        assert(min_tid_a.sc_component_id.scc_index == 1);

        const auto& cmp_tid_a = info_a.complete.typeid_with_size.type_id;
        assert(cmp_tid_a.is_scc());
        assert(cmp_tid_a.sc_component_id.sc_component_id.discriminator == EK_COMPLETE);
        assert(cmp_tid_a.sc_component_id.scc_length == 2);
        assert(cmp_tid_a.sc_component_id.scc_index == 1);

        // Whole-SCC Identifier (scc_index = 0) XCDR2 직렬화/역직렬화 왕복 검증
        const TypeIdentifier whole_scc_id = min_tid_a.as_whole_scc_identifier();
        assert(whole_scc_id.sc_component_id.scc_index == 0);
        {
            Xcdr2Buffer buf(Endianness::LITTLE);
            TypeObjectCodec::serialize_type_identifier(whole_scc_id, buf);
            Xcdr2Buffer rx;
            rx.load(buf.bytes());
            TypeIdentifier decoded;
            assert(TypeObjectCodec::deserialize_type_identifier(rx, decoded));
            assert(decoded == whole_scc_id);
        }

        // Clause 7.6.3.3.4.2: Whole-SCC Identifier로 getTypes 요청 시 SCC 전체(2개)가 원자적으로 반환!
        const GuidPrefix_t p_srv = {0xAA, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x01};
        const GuidPrefix_t p_cli = {0xBB, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x02};
        TypeLookupServer srv(p_srv, reg_srv);
        TypeLookupClient cli(p_cli, reg_cli);

        auto req_wire = cli.create_get_types_request(p_srv, {whole_scc_id});
        std::vector<uint8_t> rep_wire;
        assert(srv.handle_wire_request(req_wire, rep_wire));

        TypeLookup_Reply rep;
        assert(cli.handle_wire_reply(rep_wire, &rep));
        assert(rep.return_data.getType.result.types.size() == 2);
        assert(rep.return_data.getType.result.types[0].type_identifier.sc_component_id.scc_index == 1);
        assert(rep.return_data.getType.result.types[1].type_identifier.sc_component_id.scc_index == 2);

        // shared_ptr 순환 해제
        node_a->break_cycles();
        node_b->break_cycles();
    }

    std::cout << "[Step 5 OK] CompleteTypeObject Codec & Reconstruction, Kosaraju SCC(length=2, index 1..2), "
                 "and Atomic Whole-SCC TypeLookup all passed!\n";
    return 0;
}
