#include "smartdds/xtypes/DiscoveryTypes.hpp"
#include "smartdds/xtypes/TypeLookupService.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using namespace smartdds::xtypes;
    using Bytes = std::vector<uint8_t>;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto f32_t = tf.get_primitive_type(TK_FLOAT32);

    const GuidPrefix_t p_srv = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C};
    const GuidPrefix_t p_cli = {0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C};

    // Build test schema: Leaf1, Leaf2 -> Root, plus Recursive SCC (RecA <-> RecB)
    TypeDescriptor l1d; l1d.kind = TK_STRUCTURE; l1d.name = "Dep::Leaf1"; l1d.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto l1b = tf.create_type(l1d);
    { MemberDescriptor m; m.name = "a"; m.id = 0; m.type = i32_t; l1b->add_member(m); }
    auto leaf1_t = l1b->build();

    TypeDescriptor l2d; l2d.kind = TK_STRUCTURE; l2d.name = "Dep::Leaf2"; l2d.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto l2b = tf.create_type(l2d);
    { MemberDescriptor m; m.name = "b"; m.id = 0; m.type = f32_t; l2b->add_member(m); }
    auto leaf2_t = l2b->build();

    TypeDescriptor rd; rd.kind = TK_STRUCTURE; rd.name = "Dep::Root"; rd.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto rb = tf.create_type(rd);
    { MemberDescriptor m; m.name = "l1"; m.id = 0; m.type = leaf1_t; rb->add_member(m); }
    { MemberDescriptor m; m.name = "l2"; m.id = 1; m.type = leaf2_t; rb->add_member(m); }
    { MemberDescriptor m; m.name = "l1_dup"; m.id = 2; m.type = leaf1_t; rb->add_member(m); } // duplicate dep test
    auto root_t = rb->build();

    // Mutually-recursive SCC
    TypeDescriptor sad; sad.kind = TK_STRUCTURE; sad.name = "Dep::RecA"; sad.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto sab = tf.create_type(sad);
    { MemberDescriptor m; m.name = "x"; m.id = 0; m.type = i32_t; sab->add_member(m); }
    { MemberDescriptor m; m.name = "b"; m.id = 1; m.type = i32_t; m.is_shared = true; sab->add_member(m); }
    auto rec_a = sab->build();

    TypeDescriptor sbd; sbd.kind = TK_STRUCTURE; sbd.name = "Dep::RecB"; sbd.extensibility_kind = ExtensibilityKind::APPENDABLE;
    auto sbb = tf.create_type(sbd);
    { MemberDescriptor m; m.name = "y"; m.id = 0; m.type = f32_t; sbb->add_member(m); }
    { MemberDescriptor m; m.name = "a"; m.id = 1; m.type = rec_a; m.is_shared = true; sbb->add_member(m); }
    auto rec_b = sbb->build();
    assert(rec_a->bind_recursive_member_type(1, rec_b) == ReturnCode_t::RETCODE_OK);

    TypeRegistry srv_reg;
    TypeInformation root_ti = srv_reg.register_type(root_t);
    TypeInformation rec_ti  = srv_reg.register_type(rec_a);

    const TypeIdentifier root_min_id = root_ti.minimal.typeid_with_size.type_id;
    const TypeIdentifier root_cmp_id = root_ti.complete.typeid_with_size.type_id;
    const TypeIdentifier leaf1_min_id = TypeObjectCodec::build_minimal_identifier(leaf1_t);
    const TypeIdentifier rec_indiv_id = rec_ti.minimal.typeid_with_size.type_id; // scc_index = 1
    const TypeIdentifier rec_whole_id = rec_indiv_id.as_whole_scc_identifier();  // scc_index = 0

    // =========================================================================
    // 1. TypeLookupCodec (3.1): Golden Wire, Unknown MU/non-MU, Bounds, Overflow, Truncation
    // =========================================================================
    {
        // 1-1. Independent Golden Wire Bytes for minimal getTypes Request
        TypeLookup_Request req;
        req.header.requestId.writer_guid.guidPrefix = p_cli;
        req.header.requestId.writer_guid.entityId = BuiltinTypeLookupEndpoints::ENTITYID_TL_SVC_REQ_WRITER;
        req.header.requestId.sequence_number = {0, 1};
        req.header.instanceName = "T";
        req.data.discriminator = TypeLookup_getTypes_HashId;
        req.data.getTypes.type_ids = {root_min_id};

        auto wire = TypeLookupCodec::serialize_request(req);
        // Header: 00 09 00 00 (D_CDR2_LE)
        assert(wire.size() >= 4 && wire[0] == 0x00 && wire[1] == 0x09);

        // Truncated wire MUST fail
        Bytes trunc(wire.begin(), wire.end() - 3);
        TypeLookup_Request dec;
        assert(!TypeLookupCodec::deserialize_request(trunc, dec));

        // Invalid encapsulation header (0xFF) MUST fail
        Bytes bad_enc = wire;
        bad_enc[1] = 0xFF;
        assert(!TypeLookupCodec::deserialize_request(bad_enc, dec));

        // 1-2. Unknown Member ID in TypeLookup_getTypes_In:
        //      Build raw wire with unknown member (id=0x00001234, LC=2, 4B payload)
        auto build_req_with_unknown = [&](bool must_understand) {
            Xcdr2Buffer b(Endianness::LITTLE);
            b.write_byte(0x00); b.write_byte(0x09); b.write_byte(0x00); b.write_byte(0x00);
            b.reset_origin();
            // RequestHeader: guidPrefix(12) + entityId(4) + seqNum(8) + instanceName "T"(4+2=6) + pad2
            for (uint8_t x : p_cli) b.write_byte(x);
            b.write_byte(0); b.write_byte(3); b.write_byte(0); b.write_byte(0xC3);
            b.write_scalar<int32_t>(0); b.write_scalar<uint32_t>(1);
            b.write_scalar<uint32_t>(2); b.write_byte('T'); b.write_byte(0);
            // Call discriminator = getTypes
            b.write_scalar<uint32_t>(TypeLookup_getTypes_HashId);
            // MUTABLE struct DHEADER = 8 (4B EMHEADER1 + 4B payload)
            b.write_scalar<uint32_t>(8u);
            const uint32_t em1 = (must_understand ? 0x80000000u : 0u) | (2u << 28) | 0x00001234u;
            b.write_scalar<uint32_t>(em1);
            b.write_scalar<uint32_t>(0xDEADBEEFu);
            return b.bytes();
        };

        TypeLookup_Request r_ok, r_fail;
        assert(TypeLookupCodec::deserialize_request(build_req_with_unknown(false), r_ok));  // non-MU skipped!
        assert(!TypeLookupCodec::deserialize_request(build_req_with_unknown(true), r_fail)); // MU rejected!

        // 1-3. Overflow EMHEADER (LC=7, NEXTINT=0x3FFFFFFF) MUST fail cleanly without crash
        {
            Xcdr2Buffer b(Endianness::LITTLE);
            b.write_byte(0x00); b.write_byte(0x09); b.write_byte(0x00); b.write_byte(0x00);
            b.reset_origin();
            for (uint8_t x : p_cli) b.write_byte(x);
            b.write_byte(0); b.write_byte(3); b.write_byte(0); b.write_byte(0xC3);
            b.write_scalar<int32_t>(0); b.write_scalar<uint32_t>(1);
            b.write_scalar<uint32_t>(2); b.write_byte('T'); b.write_byte(0);
            b.write_scalar<uint32_t>(TypeLookup_getTypes_HashId);
            b.write_scalar<uint32_t>(8u); // DHEADER = 8
            b.write_scalar<uint32_t>((7u << 28) | 0x00001234u); // LC=7 (8 * NEXTINT)
            b.write_scalar<uint32_t>(0x3FFFFFFFu);              // overflow / exceeds DHEADER
            TypeLookup_Request ov_req;
            assert(!TypeLookupCodec::deserialize_request(b.bytes(), ov_req));
        }

        // 1-4. continuation_point > 32 bytes MUST be rejected by deserialize_request
        {
            Xcdr2Buffer b(Endianness::LITTLE);
            b.write_byte(0x00); b.write_byte(0x09); b.write_byte(0x00); b.write_byte(0x00);
            b.reset_origin();
            for (uint8_t x : p_cli) b.write_byte(x);
            b.write_byte(0); b.write_byte(3); b.write_byte(0); b.write_byte(0xC3);
            b.write_scalar<int32_t>(0); b.write_scalar<uint32_t>(1);
            b.write_scalar<uint32_t>(2); b.write_byte('T'); b.write_byte(0);
            b.write_scalar<uint32_t>(TypeLookup_getDependencies_HashId);
            b.write_scalar<uint32_t>(8u + 4u + 33u); // DHEADER
            b.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::CONTINUATION_POINT);
            b.write_scalar<uint32_t>(4u + 33u);
            b.write_scalar<uint32_t>(33u); // > 32!
            for (int i = 0; i < 33; ++i) b.write_byte(0x01);
            TypeLookup_Request cp_req;
            assert(!TypeLookupCodec::deserialize_request(b.bytes(), cp_req));
        }
    }

    // =========================================================================
    // 2. getTypeDependencies (3.2): Validation & Pagination & Deduplication
    // =========================================================================
    {
        TypeLookupServer srv(p_srv, srv_reg, /*max_deps_per_reply=*/1);
        TypeRegistry cli_reg;
        TypeLookupClient cli(p_cli, cli_reg);

        // 2-1. Reject Plain TypeIdentifier (TK_INT32)
        {
            TypeIdentifier plain_id; plain_id.discriminator = TK_INT32;
            auto req_w = cli.create_get_dependencies_request(p_srv, {plain_id});
            Bytes rep_w;
            assert(srv.handle_wire_request(req_w, rep_w));
            TypeLookup_Reply rep;
            assert(!cli.handle_wire_reply(rep_w, &rep));
            assert(rep.return_data.getTypeDependencies.discriminator ==
                   static_cast<int32_t>(ReturnCode_t::RETCODE_BAD_PARAMETER));
        }

        // 2-2. Reject Mixed EK_MINIMAL + EK_COMPLETE in same request
        {
            auto req_w = cli.create_get_dependencies_request(p_srv, {root_min_id, root_cmp_id});
            Bytes rep_w;
            assert(srv.handle_wire_request(req_w, rep_w));
            TypeLookup_Reply rep;
            assert(!cli.handle_wire_reply(rep_w, &rep));
            assert(rep.return_data.getTypeDependencies.discriminator ==
                   static_cast<int32_t>(ReturnCode_t::RETCODE_BAD_PARAMETER));
        }

        // 2-3. Reject Individual SCC ID (scc_index = 1 != 0)
        {
            auto req_w = cli.create_get_dependencies_request(p_srv, {rec_indiv_id});
            Bytes rep_w;
            assert(srv.handle_wire_request(req_w, rep_w));
            TypeLookup_Reply rep;
            assert(!cli.handle_wire_reply(rep_w, &rep));
            assert(rep.return_data.getTypeDependencies.discriminator ==
                   static_cast<int32_t>(ReturnCode_t::RETCODE_BAD_PARAMETER));
        }

        // 2-4. Valid Direct HASH request with multi-page continuation_point (<= 32B) & deduplication
        //      Root has l1, l2, l1_dup -> exactly 2 unique Direct HASH dependencies (Leaf1, Leaf2)
        {
            auto req1 = cli.create_get_dependencies_request(p_srv, {root_min_id});
            Bytes rep1_w;
            assert(srv.handle_wire_request(req1, rep1_w));
            TypeLookup_Reply rep1;
            assert(cli.handle_wire_reply(rep1_w, &rep1));
            const auto& out1 = rep1.return_data.getTypeDependencies.result;
            assert(out1.dependent_typeids.size() == 1);
            assert(!out1.continuation_point.empty() && out1.continuation_point.size() <= 32);

            auto req2 = cli.create_get_dependencies_request(p_srv, {root_min_id}, out1.continuation_point);
            Bytes rep2_w;
            assert(srv.handle_wire_request(req2, rep2_w));
            TypeLookup_Reply rep2;
            assert(cli.handle_wire_reply(rep2_w, &rep2));
            const auto& out2 = rep2.return_data.getTypeDependencies.result;
            assert(out2.dependent_typeids.size() == 1);
            assert(out2.continuation_point.empty()); // Done!
            assert(out1.dependent_typeids[0].type_id != out2.dependent_typeids[0].type_id);
        }
    }

    // =========================================================================
    // 3. getTypes (3.3): Correlation, Complete-for-Minimal Mapping, Whole-SCC Atomic,
    //    and Zero Partial Registry Mutation on Error
    // =========================================================================
    {
        TypeLookupServer srv(p_srv, srv_reg);
        TypeRegistry cli_reg;
        TypeLookupClient cli(p_cli, cli_reg);

        // 3-1. Minimal request answered with Complete TypeObject + complete_to_minimal -> ACCEPTED
        {
            SampleIdentity req_id;
            (void)cli.create_get_types_request(p_srv, {root_min_id}, &req_id);

            TypeObject root_cmp_obj;
            assert(srv_reg.lookup_type_object(root_cmp_id, root_cmp_obj));

            // Without complete_to_minimal -> REJECTED!
            TypeLookup_Reply bad_rep;
            bad_rep.header.relatedRequestId = req_id;
            bad_rep.return_data.discriminator = TypeLookup_getTypes_HashId;
            bad_rep.return_data.getType.result.types.push_back({root_cmp_id, root_cmp_obj});
            assert(!cli.handle_wire_reply(TypeLookupCodec::serialize_reply(bad_rep)));
            assert(!cli_reg.contains(root_cmp_id)); // Zero partial mutation!

            // With valid complete_to_minimal -> ACCEPTED!
            bad_rep.return_data.getType.result.complete_to_minimal.push_back({root_cmp_id, root_min_id});
            assert(cli.handle_wire_reply(TypeLookupCodec::serialize_reply(bad_rep)));
            assert(cli_reg.contains(root_cmp_id));
            TypeIdentifier mapped_min;
            assert(cli_reg.lookup_complete_to_minimal(root_cmp_id, mapped_min) && mapped_min == root_min_id);
        }

        // 3-2. Atomic failure: batch with 1 valid object (Leaf1) + 1 tampered object (Root) -> BOTH rejected!
        {
            TypeRegistry atomic_reg;
            TypeLookupClient a_cli(p_cli, atomic_reg);
            SampleIdentity req_id;
            (void)a_cli.create_get_types_request(p_srv, {leaf1_min_id, root_min_id}, &req_id);

            TypeObject leaf1_obj, root_obj;
            assert(srv_reg.lookup_type_object(leaf1_min_id, leaf1_obj));
            assert(srv_reg.lookup_type_object(root_min_id, root_obj));
            root_obj.minimal.struct_type.struct_flags ^= 0x0001u; // Tamper body so MD5 mismatches root_min_id!

            TypeLookup_Reply rep;
            rep.header.relatedRequestId = req_id;
            rep.return_data.discriminator = TypeLookup_getTypes_HashId;
            rep.return_data.getType.result.types.push_back({leaf1_min_id, leaf1_obj});
            rep.return_data.getType.result.types.push_back({root_min_id, root_obj});
            assert(!a_cli.handle_wire_reply(TypeLookupCodec::serialize_reply(rep)));
            // Atomicity check: Leaf1 MUST NOT have been registered!
            assert(!atomic_reg.contains(leaf1_min_id));
            assert(!atomic_reg.contains(root_min_id));
        }

        // 3-3. Whole-SCC getTypes request returns ALL 2 members atomically; individual SCC index rejected
        {
            auto bad_req = cli.create_get_types_request(p_srv, {rec_indiv_id});
            Bytes bad_rep_w;
            assert(srv.handle_wire_request(bad_req, bad_rep_w));
            TypeLookup_Reply bad_rep;
            assert(!cli.handle_wire_reply(bad_rep_w, &bad_rep));
            assert(bad_rep.return_data.getType.discriminator ==
                   static_cast<int32_t>(ReturnCode_t::RETCODE_BAD_PARAMETER));

            auto good_req = cli.create_get_types_request(p_srv, {rec_whole_id});
            Bytes good_rep_w;
            assert(srv.handle_wire_request(good_req, good_rep_w));
            TypeLookup_Reply good_rep;
            assert(cli.handle_wire_reply(good_rep_w, &good_rep));
            assert(good_rep.return_data.getType.result.types.size() == 2);
            assert(cli_reg.contains(rec_whole_id));
        }
    }

    // =========================================================================
    // 4. EndpointMatcher (3.4, Clause 7.6.3.4.2):
    //    ALLOW_TYPE_COERCION, DISALLOW_TYPE_COERCION, Missing TypeInfo + force_type_validation,
    //    and Remote Omitted TypeConsistency -> DISALLOW_TYPE_COERCION default!
    // =========================================================================
    {
        TypeRegistry match_reg;
        auto v1_t = leaf1_t; // { a: int32 }
        auto v2_b = tf.create_type_copy(v1_t);
        { MemberDescriptor m; m.name = "extra"; m.id = 1; m.type = f32_t; v2_b->add_member(m); }
        auto v2_t = v2_b->build();

        TypeInformation ti_v1 = match_reg.register_type(v1_t);
        TypeInformation ti_v2 = match_reg.register_type(v2_t);

        PublicationBuiltinTopicData pub_v2;
        pub_v2.topic_name = "T"; pub_v2.type_name = "Dep::Leaf1";
        pub_v2.representation.value = {XCDR2_DATA_REPRESENTATION};
        pub_v2.type_information = ti_v2;

        SubscriptionBuiltinTopicData sub_v1;
        sub_v1.topic_name = "T"; sub_v1.type_name = "Dep::Leaf1";
        sub_v1.representation.value = {XCDR2_DATA_REPRESENTATION};
        sub_v1.type_information = ti_v1;

        // 4-1. ALLOW_TYPE_COERCION: v1 assignable from v2 -> MATCHED
        sub_v1.has_type_consistency = true;
        sub_v1.type_consistency.kind = TypeConsistencyKind::ALLOW_TYPE_COERCION;
        assert(EndpointMatcher::match(pub_v2, sub_v1, match_reg).status == EndpointMatchStatus::MATCHED);

        // 4-2. DISALLOW_TYPE_COERCION: v1 != v2 -> INCOMPATIBLE_TYPE; v1 == v1 -> MATCHED
        sub_v1.type_consistency.kind = TypeConsistencyKind::DISALLOW_TYPE_COERCION;
        assert(EndpointMatcher::match(pub_v2, sub_v1, match_reg).status == EndpointMatchStatus::INCOMPATIBLE_TYPE);
        PublicationBuiltinTopicData pub_v1 = pub_v2;
        pub_v1.type_information = ti_v1;
        assert(EndpointMatcher::match(pub_v1, sub_v1, match_reg).status == EndpointMatchStatus::MATCHED);

        // 4-3. Remote Subscription omits TypeConsistencyEnforcementQosPolicy (has_type_consistency=false)
        //      -> MUST default to DISALLOW_TYPE_COERCION even if struct field held ALLOW!
        sub_v1.type_consistency.kind = TypeConsistencyKind::ALLOW_TYPE_COERCION;
        sub_v1.has_type_consistency = false;
        assert(EndpointMatcher::match(pub_v2, sub_v1, match_reg).status == EndpointMatchStatus::INCOMPATIBLE_TYPE);
        assert(EndpointMatcher::match(pub_v1, sub_v1, match_reg).status == EndpointMatchStatus::MATCHED);

        // 4-4. Missing TypeInformation: force_type_validation=false -> exact type_name; true -> FAIL
        PublicationBuiltinTopicData pub_no_ti = pub_v1;
        pub_no_ti.type_information.reset();
        sub_v1.has_type_consistency = true;
        sub_v1.type_consistency.force_type_validation = false;
        assert(EndpointMatcher::match(pub_no_ti, sub_v1, match_reg).status == EndpointMatchStatus::MATCHED);
        pub_no_ti.type_name = "DifferentName";
        assert(EndpointMatcher::match(pub_no_ti, sub_v1, match_reg).status == EndpointMatchStatus::INCOMPATIBLE_TYPE);
        pub_no_ti.type_name = "Dep::Leaf1";
        sub_v1.type_consistency.force_type_validation = true;
        assert(EndpointMatcher::match(pub_no_ti, sub_v1, match_reg).status == EndpointMatchStatus::INCOMPATIBLE_TYPE);
    }

    rec_a->break_cycles();
    rec_b->break_cycles();

    std::cout << "[Golden TypeLookup & Discovery OK] TypeLookupCodec(bounds/overflow/MU/cp<=32), "
                 "getTypeDependencies(Direct-HASH/no-mix/Whole-SCC/paging), getTypes(correlation/c2m/atomic), "
                 "and EndpointMatcher(Clause 7.6.3.4.2) all passed!\n";
    return 0;
}
