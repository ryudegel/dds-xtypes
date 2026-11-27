#include "smartdds/xtypes/DiscoveryTypes.hpp"
#include "smartdds/xtypes/KeyHash.hpp"
#include "smartdds/xtypes/TypeLookupService.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto& df = DynamicDataFactory::get_instance();
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto i64_t = tf.get_primitive_type(TK_INT64);
    auto f32_t = tf.get_primitive_type(TK_FLOAT32);
    auto str12_t = tf.create_string_type(12)->build();
    auto str64_t = tf.create_string_type(64)->build();

    // =========================================================================
    // 1. Clause 7.6.8 KeyHash 검증 (Example 1: <=16B zero-pad, Example 2: >16B MD5)
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE;
        td.name = "SmallKeyStruct";
        td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        MemberDescriptor m; m.name = "id"; m.id = 0; m.type = i32_t; m.is_key = true;
        b->add_member(m);
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_int32_value(0, 0x12345678);

        KeyHash kh{};
        assert(KeyHashCalculator::compute(*d, kh) == ReturnCode_t::RETCODE_OK);
        const KeyHash expected = {
            0x12, 0x34, 0x56, 0x78, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0
        };
        assert(kh == expected);
    }

    {
        // Spec Example 2: @key string<12> label ("BLUE"), @key int64 id (0x123456789abcdef0)
        // max size = (4 + 12 + 1) = 17 -> align4(17)=20 + 8 = 28 > 16 => MD5
        TypeDescriptor td;
        td.kind = TK_STRUCTURE;
        td.name = "LargeKeyStruct";
        td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        MemberDescriptor m1; m1.name = "label"; m1.id = 0; m1.type = str12_t; m1.is_key = true;
        MemberDescriptor m2; m2.name = "id";    m2.id = 1; m2.type = i64_t;   m2.is_key = true;
        MemberDescriptor m3; m3.name = "x";     m3.id = 2; m3.type = i32_t;
        b->add_member(m1); b->add_member(m2); b->add_member(m3);
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_string_value(0, "BLUE");
        d->set_int64_value(1, static_cast<int64_t>(0x123456789abcdef0ULL));
        d->set_int32_value(2, 10);

        KeyHash kh{};
        assert(KeyHashCalculator::compute(*d, kh) == ReturnCode_t::RETCODE_OK);

        // Plain CDR2 BE expected bytes:
        // len=5 (00 00 00 05) + "BLUE\0" (42 4c 55 45 00) + pad3 (00 00 00) + 12 34 56 78 9a bc de f0
        const std::vector<uint8_t> expected_raw = {
            0x00, 0x00, 0x00, 0x05,
            0x42, 0x4C, 0x55, 0x45, 0x00, 0x00, 0x00, 0x00,
            0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0
        };
        assert(kh == Md5Hasher::compute(expected_raw));
    }

    // =========================================================================
    // 2. 두 Participant 간 Discovery + Built-in TypeLookupService + Matching 시뮬레이션
    // =========================================================================
    // 공통 중첩 타입 GeoPoint
    TypeDescriptor gp_desc;
    gp_desc.kind = TK_STRUCTURE;
    gp_desc.name = "GeoPoint";
    gp_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto gp_b = tf.create_type(gp_desc);
    { MemberDescriptor m; m.name = "lat"; m.id = 0; m.type = f32_t; gp_b->add_member(m); }
    { MemberDescriptor m; m.name = "lon"; m.id = 1; m.type = f32_t; gp_b->add_member(m); }
    auto geo_point_v1 = gp_b->build();

    // Node A (Writer): GeoPoint v2 (+alt) + VehicleState v2 (+status)
    auto gp_b2 = tf.create_type_copy(geo_point_v1);
    { MemberDescriptor m; m.name = "alt"; m.id = 2; m.type = f32_t; gp_b2->add_member(m); }
    auto geo_point_v2 = gp_b2->build();

    TypeDescriptor vs_v2_desc;
    vs_v2_desc.kind = TK_STRUCTURE;
    vs_v2_desc.name = "VehicleState";
    vs_v2_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto vs_v2_b = tf.create_type(vs_v2_desc);
    { MemberDescriptor m; m.name = "vehicle_id"; m.id = 0; m.type = i32_t; m.is_key = true; vs_v2_b->add_member(m); }
    { MemberDescriptor m; m.name = "pos";        m.id = 1; m.type = geo_point_v2;          vs_v2_b->add_member(m); }
    { MemberDescriptor m; m.name = "status";     m.id = 2; m.type = str64_t;               vs_v2_b->add_member(m); }
    auto vehicle_v2 = vs_v2_b->build();

    // Node B (Reader): GeoPoint v1 + VehicleState v1
    TypeDescriptor vs_v1_desc;
    vs_v1_desc.kind = TK_STRUCTURE;
    vs_v1_desc.name = "VehicleState";
    vs_v1_desc.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto vs_v1_b = tf.create_type(vs_v1_desc);
    { MemberDescriptor m; m.name = "vehicle_id"; m.id = 0; m.type = i32_t; m.is_key = true; vs_v1_b->add_member(m); }
    { MemberDescriptor m; m.name = "pos";        m.id = 1; m.type = geo_point_v1;          vs_v1_b->add_member(m); }
    auto vehicle_v1 = vs_v1_b->build();

    // Participant A & B 레지스트리 및 TypeLookup Endpoint 초기화
    const GuidPrefix_t prefix_a = {0x01, 0x0F, 0x00, 0x01, 0, 0, 0, 0, 0, 0, 0, 0x0A};
    const GuidPrefix_t prefix_b = {0x01, 0x0F, 0x00, 0x02, 0, 0, 0, 0, 0, 0, 0, 0x0B};

    TypeRegistry registry_a, registry_b;
    TypeInformation pub_type_info = registry_a.register_type(vehicle_v2);
    TypeInformation sub_type_info = registry_b.register_type(vehicle_v1);

    // TypeInformation XCDR2 직렬화/역직렬화 왕복 확인
    {
        Xcdr2Buffer ti_buf(Endianness::LITTLE);
        TypeObjectCodec::serialize_type_information(pub_type_info, ti_buf);
        Xcdr2Buffer ti_rx;
        ti_rx.load(ti_buf.bytes());
        TypeInformation decoded_ti;
        assert(TypeObjectCodec::deserialize_type_information(ti_rx, decoded_ti));
        assert(decoded_ti.minimal.typeid_with_size.type_id == pub_type_info.minimal.typeid_with_size.type_id);
        assert(decoded_ti.minimal.dependent_typeids.size() == 1);
    }

    // Node A가 Discovery에 일부 의존성만 생략해 광고했다고 가정 (getTypeDependencies 테스트)
    PublicationBuiltinTopicData pub_data;
    pub_data.topic_name = "SmartVehicleTopic";
    pub_data.type_name = "VehicleState";
    pub_data.representation.value = {XCDR2_DATA_REPRESENTATION};
    pub_data.type_information = pub_type_info;
    pub_data.type_information->minimal.dependent_typeids.clear(); // 의도적으로 의존 목록 생략

    SubscriptionBuiltinTopicData sub_data;
    sub_data.topic_name = "SmartVehicleTopic";
    sub_data.type_name = "VehicleState";
    sub_data.representation.value = {XCDR_DATA_REPRESENTATION, XCDR2_DATA_REPRESENTATION};
    sub_data.type_consistency.kind = TypeConsistencyKind::ALLOW_TYPE_COERCION;
    sub_data.type_information = sub_type_info;

    // 2-1. 초기 매칭 시도 -> 원격 타입 미보유로 TYPE_LOOKUP_REQUIRED 반환
    auto match1 = EndpointMatcher::match(pub_data, sub_data, registry_b);
    assert(match1.status == EndpointMatchStatus::TYPE_LOOKUP_REQUIRED);
    assert(match1.missing_type_ids.size() == 1);

    // 2-2. Built-in TypeLookupService: getTypeDependencies 요청 -> 응답 (페이징 max_deps=1 검증)
    TypeLookupServer server_a(prefix_a, registry_a, /*max_deps_per_reply=*/1);
    TypeLookupClient client_b(prefix_b, registry_b);

    SampleIdentity deps_req_id;
    auto deps_req_wire = client_b.create_get_dependencies_request(
        prefix_a, match1.missing_type_ids, {}, &deps_req_id);

    std::vector<uint8_t> deps_rep_wire;
    assert(server_a.handle_wire_request(deps_req_wire, deps_rep_wire));

    TypeLookup_Reply deps_rep;
    assert(client_b.handle_wire_reply(deps_rep_wire, &deps_rep));
    assert(deps_rep.header.relatedRequestId == deps_req_id);
    assert(deps_rep.return_data.getTypeDependencies.result.dependent_typeids.size() == 1);

    // 2-3. 수집된 모든 TypeIdentifier(루트 + 의존성)로 getTypes 요청 -> 응답
    std::vector<TypeIdentifier> all_needed = match1.missing_type_ids;
    for (const auto& d : deps_rep.return_data.getTypeDependencies.result.dependent_typeids) {
        all_needed.push_back(d.type_id);
    }

    auto types_req_wire = client_b.create_get_types_request(prefix_a, all_needed);
    std::vector<uint8_t> types_rep_wire;
    assert(server_a.handle_wire_request(types_req_wire, types_rep_wire));
    assert(client_b.handle_wire_reply(types_rep_wire));

    // 2-4. 재매칭 -> 원격 MinimalTypeObject 기반 DynamicType 재구성 & Assignability 통과 -> MATCHED!
    auto match2 = EndpointMatcher::match(pub_data, sub_data, registry_b);
    assert(match2.status == EndpointMatchStatus::MATCHED);

    // 2-5. 부정 테스트: DISALLOW_TYPE_COERCION 적용 시 버전 불일치로 INCOMPATIBLE_TYPE
    sub_data.type_consistency.kind = TypeConsistencyKind::DISALLOW_TYPE_COERCION;
    auto match3 = EndpointMatcher::match(pub_data, sub_data, registry_b);
    assert(match3.status == EndpointMatchStatus::INCOMPATIBLE_TYPE);

    // 2-6. 부정 테스트: DataRepresentation 불일치 (Writer=XCDR2, Reader=XCDR만 요청)
    sub_data.type_consistency.kind = TypeConsistencyKind::ALLOW_TYPE_COERCION;
    sub_data.representation.value = {XCDR_DATA_REPRESENTATION};
    auto match4 = EndpointMatcher::match(pub_data, sub_data, registry_b);
    assert(match4.status == EndpointMatchStatus::INCOMPATIBLE_REPRESENTATION);

    std::cout << "[Step 2 OK] KeyHash(<=16B & >16B MD5), TypeInformation Codec, "
                 "TypeLookupService(getTypeDependencies + getTypes), EndpointMatcher all passed!\n";
    return 0;
}
