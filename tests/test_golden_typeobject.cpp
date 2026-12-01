#include "smartdds/xtypes/TypeLookupService.hpp"
#include "smartdds/xtypes/TypeObject.hpp"
#include "smartdds/xtypes/TypeRegistry.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using namespace smartdds::xtypes;
    using Bytes = std::vector<uint8_t>;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto u32_t = tf.get_primitive_type(TK_UINT32);
    auto f32_t = tf.get_primitive_type(TK_FLOAT32);
    auto bool_t = tf.get_primitive_type(TK_BOOLEAN);

    // =========================================================================
    // 1. Golden Wire: TypeIdentifier (Primitive, String S/L, Plain Coll S/L + flags,
    //    EK_MINIMAL/COMPLETE, SCC, default: ExtendedTypeDefn)
    // =========================================================================
    {
        // 1-1. Primitive TK_INT32 -> single byte {0x04}
        {
            TypeIdentifier tid = TypeObjectCodec::build_minimal_identifier(i32_t);
            Xcdr2Buffer b(Endianness::LITTLE);
            TypeObjectCodec::serialize_type_identifier(tid, b);
            assert((b.bytes() == Bytes{0x04}));
        }

        // 1-2. String Small (bound=64 < 256) -> {0x70, 0x40}
        //      String Large (bound=300 >= 256) -> {0x71, 0x00, 0x00, 0x00, 0x2C, 0x01, 0x00, 0x00}
        {
            auto s64 = tf.create_string_type(64)->build();
            TypeIdentifier tid_s = TypeObjectCodec::build_minimal_identifier(s64);
            Xcdr2Buffer bs(Endianness::LITTLE);
            TypeObjectCodec::serialize_type_identifier(tid_s, bs);
            assert((bs.bytes() == Bytes{0x70, 0x40}));

            auto s300 = tf.create_string_type(300)->build();
            TypeIdentifier tid_l = TypeObjectCodec::build_minimal_identifier(s300);
            Xcdr2Buffer bl(Endianness::LITTLE);
            TypeObjectCodec::serialize_type_identifier(tid_l, bl);
            assert((bl.bytes() == Bytes{0x71, 0x00, 0x00, 0x00, 0x2C, 0x01, 0x00, 0x00}));
        }

        // 1-3. Plain Map Small with element_flags & key_flags:
        //      map<int32, float32, 10> with element_flags=IS_EXTERNAL(0x04), key_flags=TRY_CONSTRUCT1(0x01)
        {
            TypeDescriptor td;
            td.kind = TK_MAP; td.name = "map<int32,float32>";
            td.key_element_type = i32_t; td.element_type = f32_t; td.bound = {10};
            td.element_flags = MemberFlagBits::IS_EXTERNAL;
            td.key_flags = MemberFlagBits::TRY_CONSTRUCT1;
            auto mp = tf.create_type(td)->build();

            TypeIdentifier tid = TypeObjectCodec::build_minimal_identifier(mp);
            assert(tid.discriminator == TI_PLAIN_MAP_SMALL);
            assert(tid.collection_header.equiv_kind == EK_BOTH);
            assert(tid.collection_header.element_flags == MemberFlagBits::IS_EXTERNAL);
            assert(tid.map_key_flags == MemberFlagBits::TRY_CONSTRUCT1);

            Xcdr2Buffer b(Endianness::LITTLE);
            TypeObjectCodec::serialize_type_identifier(tid, b);
            // disc(0xA0) + equiv_kind(0xF3) + element_flags(u16 LE: 0x04,0x00) + bound(0x0A)
            // + elem_id(0x09) + key_flags(u16 LE: 0x01,0x00) + key_id(0x04)
            const Bytes expected = {
                0xA0, 0xF3, 0x04, 0x00, 0x0A, 0x09, 0x01, 0x00, 0x04
            };
            assert(b.bytes() == expected);

            Xcdr2Buffer rx(Endianness::LITTLE); rx.load(expected);
            TypeIdentifier dec;
            assert(TypeObjectCodec::deserialize_type_identifier(rx, dec));
            assert(dec == tid);
        }

        // 1-4. default: ExtendedTypeDefn (unknown discriminator 0xFE + mutable DHEADER=0)
        {
            const Bytes ext_wire = {0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
            Xcdr2Buffer rx(Endianness::LITTLE); rx.load(ext_wire);
            TypeIdentifier dec;
            assert(TypeObjectCodec::deserialize_type_identifier(rx, dec));
            assert(dec.discriminator == 0xFE && dec.is_extended);
        }
    }

    // =========================================================================
    // 2. Golden Wire: All 10 Annex B TypeObject Kinds (Minimal & Complete)
    //    Explicitly verifies outer 4-byte DHEADER of @appendable union TypeObject!
    // =========================================================================
    {
        // 2-1. TK_ALIAS: typedef long MyInt;
        TypeDescriptor ad; ad.kind = TK_ALIAS; ad.name = "M::MyInt"; ad.base_type = i32_t;
        auto alias_t = tf.create_type(ad)->build();

        std::vector<uint8_t> alias_min_bytes;
        TypeIdentifier alias_min_id = TypeObjectCodec::build_minimal_identifier(alias_t, &alias_min_bytes);
        // Outer APPENDABLE union TypeObject DHEADER:
        //   EK_MINIMAL(1) + TK_ALIAS(1) + alias_flags(u16: 2)
        //   + MinimalAliasHeader DHEADER=0 (4)
        //   + MinimalAliasBody DHEADER=3 (4) + related_flags(u16: 2) + TK_INT32(1)
        // Total body = 1 + 1 + 2 + 4 + 4 + 3 = 15 (0x0F)
        const Bytes expected_alias_min = {
            0x0F, 0x00, 0x00, 0x00, // Outer union TypeObject DHEADER = 15
            0xF1,                   // EK_MINIMAL
            0x30,                   // TK_ALIAS
            0x00, 0x00,             // alias_flags = 0
            0x00, 0x00, 0x00, 0x00, // MinimalAliasHeader DHEADER = 0
            0x03, 0x00, 0x00, 0x00, // MinimalAliasBody DHEADER = 3
            0x00, 0x00,             // related_flags = 0
            0x04                    // related_type = TK_INT32
        };
        assert(alias_min_bytes == expected_alias_min);
        assert(alias_min_id.equivalence_hash == Md5Hasher::compute_equivalence_hash(expected_alias_min));

        // 2-2. TK_ENUM: @bit_bound(8) enum Color { RED=0, GREEN=1 };
        TypeDescriptor ed; ed.kind = TK_ENUM; ed.name = "M::Color"; ed.bound = {8};
        auto eb = tf.create_type(ed);
        { MemberDescriptor m; m.name = "RED";   m.id = 0; m.type = i32_t; eb->add_member(m); }
        { MemberDescriptor m; m.name = "GREEN"; m.id = 1; m.type = i32_t; eb->add_member(m); }
        auto enum_t = eb->build();

        // 2-3. TK_BITMASK: @bit_bound(16) bitmask Flags { @position(0) F0, @position(3) F3 };
        TypeDescriptor bmd; bmd.kind = TK_BITMASK; bmd.name = "M::Flags"; bmd.bound = {16};
        auto bmb = tf.create_type(bmd);
        { MemberDescriptor m; m.name = "F0"; m.id = 0; m.type = bool_t; bmb->add_member(m); }
        { MemberDescriptor m; m.name = "F3"; m.id = 3; m.type = bool_t; bmb->add_member(m); }
        auto bitmask_t = bmb->build();

        // 2-4. TK_BITSET: bitset StatusBits { bitfield<4> a; bitfield<8> b; };
        TypeDescriptor bsd; bsd.kind = TK_BITSET; bsd.name = "M::StatusBits";
        auto bsb = tf.create_type(bsd);
        { MemberDescriptor m; m.name = "a"; m.id = 0; m.type = u32_t; m.bitfield_bits = 4; bsb->add_member(m); }
        { MemberDescriptor m; m.name = "b"; m.id = 4; m.type = u32_t; m.bitfield_bits = 8; bsb->add_member(m); }
        auto bitset_t = bsb->build();

        // 2-5. TK_ANNOTATION: @annotation Unit { long scale; };
        TypeDescriptor andesc; andesc.kind = TK_ANNOTATION; andesc.name = "M::Unit";
        auto anb = tf.create_type(andesc);
        { MemberDescriptor m; m.name = "scale"; m.id = 0; m.type = i32_t; anb->add_member(m); }
        auto ann_t = anb->build();

        // 2-6. TK_STRUCTURE referencing Alias, Enum, Bitmask, Bitset
        TypeDescriptor sd; sd.kind = TK_STRUCTURE; sd.name = "M::Holder"; sd.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto sb = tf.create_type(sd);
        { MemberDescriptor m; m.name = "al"; m.id = 0; m.type = alias_t;   sb->add_member(m); }
        { MemberDescriptor m; m.name = "en"; m.id = 1; m.type = enum_t;    sb->add_member(m); }
        { MemberDescriptor m; m.name = "bm"; m.id = 2; m.type = bitmask_t; sb->add_member(m); }
        { MemberDescriptor m; m.name = "bs"; m.id = 3; m.type = bitset_t;  sb->add_member(m); }
        auto struct_t = sb->build();

        // 2-7. TK_UNION
        TypeDescriptor ud; ud.kind = TK_UNION; ud.name = "M::Choice"; ud.discriminator_type = i32_t;
        auto ub = tf.create_type(ud);
        { MemberDescriptor m; m.name = "v"; m.id = 1; m.type = f32_t; m.label = {1}; ub->add_member(m); }
        auto union_t = ub->build();

        // 2-8, 2-9, 2-10. Non-Plain TK_SEQUENCE, TK_ARRAY, TK_MAP (annotated with @Unit)
        AnnotationDescriptor applied_unit;
        applied_unit.type = ann_t;

        auto sq_b = tf.create_sequence_type(i32_t, 8);
        assert(sq_b->apply_annotation(applied_unit) == ReturnCode_t::RETCODE_OK);
        auto np_seq_t = sq_b->build();

        auto ar_b = tf.create_array_type(i32_t, {2, 3});
        assert(ar_b->apply_annotation(applied_unit) == ReturnCode_t::RETCODE_OK);
        auto np_arr_t = ar_b->build();

        auto mp_b = tf.create_map_type(i32_t, f32_t, 4);
        assert(mp_b->apply_annotation(applied_unit) == ReturnCode_t::RETCODE_OK);
        auto np_map_t = mp_b->build();

        // Verify Minimal & Complete TypeObject serialization/deserialization + Hash + Remote Reconstruction for ALL 10 kinds!
        const std::vector<DynamicTypePtr> all_10 = {
            alias_t, ann_t, struct_t, union_t, bitset_t,
            np_seq_t, np_arr_t, np_map_t, enum_t, bitmask_t
        };

        TypeRegistry srv_reg, cli_reg;
        for (const auto& t : all_10) {
            TypeInformation ti = srv_reg.register_type(t);
            const auto& min_id = ti.minimal.typeid_with_size.type_id;
            const auto& cmp_id = ti.complete.typeid_with_size.type_id;
            assert(min_id.discriminator == EK_MINIMAL);
            assert(cmp_id.discriminator == EK_COMPLETE);
            assert(min_id.equivalence_hash != cmp_id.equivalence_hash);

            // Verify both Minimal and Complete round-trip through wire and pass MD5 hash verification in cli_reg
            for (const auto& tid : {min_id, cmp_id}) {
                TypeObject obj;
                assert(srv_reg.lookup_type_object(tid, obj));
                auto wire = TypeObjectCodec::serialize_type_object(obj);
                assert(Md5Hasher::compute_equivalence_hash(wire) == tid.equivalence_hash);

                Xcdr2Buffer rx(Endianness::LITTLE); rx.load(wire);
                TypeObject decoded;
                assert(TypeObjectCodec::deserialize_type_object(rx, decoded));
                assert(rx.remaining() == 0);
                assert(cli_reg.register_remote_type_object(tid, decoded));
            }
        }

        // Reconstruct all 10 from remote CompleteTypeObject and verify exact names & kinds
        for (const auto& t : all_10) {
            TypeIdentifier cmp_id = TypeObjectCodec::build_complete_identifier(t);
            auto rec = cli_reg.resolve_dynamic_type(cmp_id);
            assert(rec != nullptr);
            assert(rec->get_kind() == t->get_kind());
            assert(rec->get_name() == t->get_name());
        }
    }

    // =========================================================================
    // 3. Self-Recursive SCC (TreeNode: scc_length=1, scc_index=1) & Mutually-Recursive SCC
    // =========================================================================
    {
        TypeDescriptor td; td.kind = TK_STRUCTURE; td.name = "Tree::Node"; td.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "val";  m.id = 0; m.type = i32_t; b->add_member(m); }
        { MemberDescriptor m; m.name = "next"; m.id = 1; m.type = i32_t; m.is_shared = true; b->add_member(m); }
        auto tree_t = b->build();
        assert(tree_t->bind_recursive_member_type(1, tree_t) == ReturnCode_t::RETCODE_OK);

        TypeRegistry reg_srv, reg_cli;
        TypeInformation info = reg_srv.register_type(tree_t);
        const auto& min_tid = info.minimal.typeid_with_size.type_id;
        const auto& cmp_tid = info.complete.typeid_with_size.type_id;

        assert(min_tid.is_scc() && min_tid.sc_component_id.scc_length == 1 && min_tid.sc_component_id.scc_index == 1);
        assert(cmp_tid.is_scc() && cmp_tid.sc_component_id.scc_length == 1 && cmp_tid.sc_component_id.scc_index == 1);
        assert(min_tid.sc_component_id.sc_component_id.hash != cmp_tid.sc_component_id.sc_component_id.hash);

        // Independently verify Clause 7.3.4.9.2 Step 4.2.4-4.2.5: MD5(XCDR2_LE(TypeObjectSeq))
        TypeObject min_obj;
        assert(reg_srv.lookup_type_object(min_tid, min_obj));
        Xcdr2Buffer seq_buf(Endianness::LITTLE);
        const size_t dh = seq_buf.reserve_u32();
        const size_t st = seq_buf.position();
        seq_buf.write_scalar<uint32_t>(1u);
        TypeObjectCodec::serialize_type_object(min_obj, seq_buf);
        seq_buf.patch_u32(dh, static_cast<uint32_t>(seq_buf.position() - st));
        assert(Md5Hasher::compute_equivalence_hash(seq_buf.bytes()) ==
               min_tid.sc_component_id.sc_component_id.hash);

        // Atomic SCC registration succeeds for valid SCC, rejects tampered hash!
        assert(reg_cli.register_remote_scc({{min_tid, min_obj}}));
        TypeIdentifier bad_scc_id = min_tid;
        bad_scc_id.sc_component_id.sc_component_id.hash[0] ^= 0xFFu;
        assert(!reg_cli.register_remote_scc({{bad_scc_id, min_obj}}));

        tree_t->break_cycles();
    }

    // =========================================================================
    // 4. Plain Root Type Registration & Negative Integrity/Boundary Tests
    // =========================================================================
    {
        TypeRegistry reg;
        // Plain Root Type: sequence<int32, 16>
        auto plain_seq = tf.create_sequence_type(i32_t, 16)->build();
        TypeInformation pti = reg.register_type(plain_seq);
        assert(pti.minimal.typeid_with_size.type_id.discriminator == TI_PLAIN_SEQUENCE_SMALL);
        assert(pti.minimal.typeid_with_size.typeobject_serialized_size == 0);

        // Tampered remote Direct Hash TypeObject MUST be rejected!
        TypeDescriptor td; td.kind = TK_ALIAS; td.name = "A"; td.base_type = i32_t;
        auto at = tf.create_type(td)->build();
        TypeIdentifier good_id = TypeObjectCodec::build_minimal_identifier(at);
        TypeObject obj; obj.kind = EK_MINIMAL; obj.minimal = TypeObjectCodec::build_minimal_object(at);
        TypeIdentifier tampered_id = good_id;
        tampered_id.equivalence_hash[0] ^= 0x01u;
        assert(!reg.register_remote_type_object(tampered_id, obj));
        assert(reg.register_remote_type_object(good_id, obj));

        // Invalid outer TypeObject discriminator (0x99) -> deserialize fails
        const Bytes bad_ek = {0x02, 0x00, 0x00, 0x00, 0x99, 0x00};
        Xcdr2Buffer b1(Endianness::LITTLE); b1.load(bad_ek);
        TypeObject out_obj;
        assert(!TypeObjectCodec::deserialize_type_object(b1, out_obj));

        // Corrupted outer DHEADER (claims 100 bytes, only 2 follow) -> deserialize fails
        const Bytes bad_dh = {0x64, 0x00, 0x00, 0x00, 0xF1, 0x30};
        Xcdr2Buffer b2(Endianness::LITTLE); b2.load(bad_dh);
        assert(!TypeObjectCodec::deserialize_type_object(b2, out_obj));

        // Invalid inner TypeKind (TK_NONE = 0x00) -> deserialize fails
        const Bytes bad_tk = {0x02, 0x00, 0x00, 0x00, 0xF1, 0x00};
        Xcdr2Buffer b3(Endianness::LITTLE); b3.load(bad_tk);
        assert(!TypeObjectCodec::deserialize_type_object(b3, out_obj));
    }


    // =========================================================================
    // 5. Golden Wire (2.1): MinimalAnnotationType & CompleteAnnotationType
    //    Verifies Annex B CommonAnnotationParameter field order:
    //      1. member_flags (u16), 2. member_type_id, 3. name_hash / name, 4. default_value
    // =========================================================================
    {
        TypeDescriptor ad; ad.kind = TK_ANNOTATION; ad.name = "A::Tag";
        auto ab = tf.create_type(ad);
        { MemberDescriptor m; m.name = "x"; m.id = 0; m.type = i32_t; ab->add_member(m); }
        auto tag_t = ab->build();

        const NameHash nh_x = Md5Hasher::compute_name_hash("x");

        // 5-1. MinimalAnnotationType Golden Wire Bytes:
        //   Outer TypeObject DHEADER (4B): body = 30B (0x1E)
        //   EK_MINIMAL(0xF1) + TK_ANNOTATION(0x50) + annotation_flag(u16: 00 00) [4B]
        //   MinimalAnnotationHeader DHEADER=0 (00 00 00 00) [4B]
        //   MinimalAnnotationParameterSeq DHEADER=18 (12 00 00 00) [4B]:
        //     count=1 (01 00 00 00) [4B]
        //     MinimalAnnotationParameter DHEADER=10 (0A 00 00 00) [4B]:
        //       1. member_flags (u16: 00 00) [2B]
        //       2. member_type_id (TK_INT32: 04) [1B]
        //       3. name_hash (nh_x[0..3]) [4B]
        //       4. default_value: TK_NONE(00) + pad3(00 00 00) + ExtendedAnnotationParameterValue DHEADER=0(00 00 00 00) -> wait:
        //          offset inside stream: outer DHEADER(4) + 4 + 4 + 4 + 4 + 4 = 24;
        //          + flags(2)=26 + tid(1)=27 + nh(4)=31 + dv.kind(1)=32 -> ALREADY 4B aligned! + DHEADER=0(4)=36!
        //          So param body = 2 + 1 + 4 + 1 + 4 = 12B (0x0C)!
        //          Seq body = 4 + 4 + 12 = 20B (0x14)!
        //          Outer body = 4 + 4 + 4 + 20 = 32B (0x20)!
        std::vector<uint8_t> min_ann_wire;
        TypeIdentifier min_ann_id = TypeObjectCodec::build_minimal_identifier(tag_t, &min_ann_wire);
        const Bytes expected_min_ann = {
            0x20, 0x00, 0x00, 0x00, // Outer union TypeObject DHEADER = 32
            0xF1, 0x50, 0x00, 0x00, // EK_MINIMAL, TK_ANNOTATION, flag=0
            0x00, 0x00, 0x00, 0x00, // MinimalAnnotationHeader DHEADER = 0
            0x14, 0x00, 0x00, 0x00, // Seq DHEADER = 20
            0x01, 0x00, 0x00, 0x00, // Seq count = 1
            0x0C, 0x00, 0x00, 0x00, // Param DHEADER = 12
            0x00, 0x00,             // 1. member_flags = 0 (BEFORE member_type_id!)
            0x04,                   // 2. member_type_id = TK_INT32
            nh_x[0], nh_x[1], nh_x[2], nh_x[3], // 3. name_hash("x")
            0x00,                   // 4. default_value.kind = TK_NONE (default branch)
            0x00, 0x00, 0x00, 0x00  //    ExtendedAnnotationParameterValue DHEADER = 0
        };
        assert(min_ann_wire == expected_min_ann);
        assert(min_ann_id.equivalence_hash == Md5Hasher::compute_equivalence_hash(expected_min_ann));

        // 5-2. CompleteAnnotationType Golden Wire Bytes:
        std::vector<uint8_t> cmp_ann_wire;
        TypeIdentifier cmp_ann_id = TypeObjectCodec::build_complete_identifier(tag_t, &cmp_ann_wire);
        //   Outer body:
        //   [0..3]  EK_COMPLETE(F2), TK_ANNOTATION(50), flag=0(00 00) -> pos 8
        //   [4..18] CompleteAnnotationHeader DHEADER=11(0B 00 00 00): str("A::Tag") = [07 00 00 00 'A' ':' ':' 'T' 'a' 'g' 00] -> pos 23, pad1 -> 24
        //   [20..47] Seq DHEADER=24(18 00 00 00) -> pos 28:
        //     count=1 (01 00 00 00) -> pos 32
        //     Param DHEADER=16(10 00 00 00) -> pos 36:
        //       1. member_flags(00 00) -> 38
        //       2. member_type_id(04) -> 39
        //       pad1(00) -> 40 (align4 for MemberName string uint32 length!)
        //       3. name "x": [02 00 00 00 'x' 00] -> 46
        //       4. default_value.kind(00) -> 47, pad1(00) -> 48, Extended DHEADER=0(00 00 00 00) -> 52
        //     Param body = 52 - 36 = 16 (0x10)
        //     Seq body = 52 - 28 = 24 (0x18)
        //     Outer body = 52 - 4 = 48 (0x30)
        const Bytes expected_cmp_ann = {
            0x30, 0x00, 0x00, 0x00, // Outer DHEADER = 48
            0xF2, 0x50, 0x00, 0x00, // EK_COMPLETE, TK_ANNOTATION, flag=0
            0x0B, 0x00, 0x00, 0x00, // CompleteAnnotationHeader DHEADER = 11
            0x07, 0x00, 0x00, 0x00, 'A', ':', ':', 'T', 'a', 'g', 0x00,
            0x00,                   // 1B align4 pad before Seq DHEADER
            0x18, 0x00, 0x00, 0x00, // Seq DHEADER = 24
            0x01, 0x00, 0x00, 0x00, // count = 1
            0x10, 0x00, 0x00, 0x00, // Param DHEADER = 16
            0x00, 0x00,             // 1. member_flags = 0
            0x04,                   // 2. member_type_id = TK_INT32
            0x00,                   // 1B align4 pad for MemberName length
            0x02, 0x00, 0x00, 0x00, 'x', 0x00, // 3. name = "x"
            0x00, 0x00,             // 4. default_value.kind = 0x00 + 1B align4 pad
            0x00, 0x00, 0x00, 0x00  //    ExtendedAnnotationParameterValue DHEADER = 0
        };
        assert(cmp_ann_wire == expected_cmp_ann);
        assert(cmp_ann_id.equivalence_hash == Md5Hasher::compute_equivalence_hash(expected_cmp_ann));
    }

    // =========================================================================
    // 6. Plain Collection Classification (2.2, Clause 7.3.4.1)
    //    @external and @try_construct MUST remain Plain; custom @Unit becomes Non-Plain
    // =========================================================================
    {
        TypeDescriptor ext_ad; ext_ad.kind = TK_ANNOTATION; ext_ad.name = "external";
        auto ext_ann_t = tf.create_type(ext_ad)->build();
        TypeDescriptor tc_ad; tc_ad.kind = TK_ANNOTATION; tc_ad.name = "try_construct";
        auto tc_ann_t = tf.create_type(tc_ad)->build();
        TypeDescriptor cust_ad; cust_ad.kind = TK_ANNOTATION; cust_ad.name = "Custom::Unit";
        auto cust_ann_t = tf.create_type(cust_ad)->build();

        auto seq_plain_b = tf.create_sequence_type(i32_t, 16);
        AnnotationDescriptor ad_ext; ad_ext.type = ext_ann_t;
        AnnotationDescriptor ad_tc;  ad_tc.type = tc_ann_t;
        assert(seq_plain_b->apply_annotation(ad_ext) == ReturnCode_t::RETCODE_OK);
        assert(seq_plain_b->apply_annotation(ad_tc) == ReturnCode_t::RETCODE_OK);
        auto seq_still_plain = seq_plain_b->build();

        assert(!TypeObjectCodec::is_non_plain_type(seq_still_plain));
        assert(TypeObjectCodec::build_minimal_identifier(seq_still_plain).discriminator == TI_PLAIN_SEQUENCE_SMALL);

        auto seq_nonplain_b = tf.create_sequence_type(i32_t, 16);
        AnnotationDescriptor ad_cust; ad_cust.type = cust_ann_t;
        assert(seq_nonplain_b->apply_annotation(ad_cust) == ReturnCode_t::RETCODE_OK);
        auto seq_nonplain = seq_nonplain_b->build();

        assert(TypeObjectCodec::is_non_plain_type(seq_nonplain));
        assert(TypeObjectCodec::build_minimal_identifier(seq_nonplain).discriminator == EK_MINIMAL);
    }

    // =========================================================================
    // 7. Mutually-Recursive SCC (2.3): SCC::NodeA <-> SCC::NodeB
    //    SCC Length = 2, Index 1 (NodeA) & Index 2 (NodeB), Minimal & Complete MD5,
    //    Tampered Hash Rejection & Incomplete SCC Rejection (Atomic, Zero Partial Mutation)
    // =========================================================================
    {
        TypeDescriptor da; da.kind = TK_STRUCTURE; da.name = "SCC::NodeA"; da.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto ba = tf.create_type(da);
        { MemberDescriptor m; m.name = "id"; m.id = 0; m.type = i32_t; ba->add_member(m); }
        { MemberDescriptor m; m.name = "b";  m.id = 1; m.type = i32_t; m.is_shared = true; ba->add_member(m); }
        auto node_a = ba->build();

        TypeDescriptor db; db.kind = TK_STRUCTURE; db.name = "SCC::NodeB"; db.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto bb = tf.create_type(db);
        { MemberDescriptor m; m.name = "val"; m.id = 0; m.type = f32_t;  bb->add_member(m); }
        { MemberDescriptor m; m.name = "a";   m.id = 1; m.type = node_a; m.is_shared = true; bb->add_member(m); }
        auto node_b = bb->build();

        assert(node_a->bind_recursive_member_type(1, node_b) == ReturnCode_t::RETCODE_OK);

        TypeRegistry srv_reg, cli_reg;
        TypeInformation info_a = srv_reg.register_type(node_a);
        TypeInformation info_b = srv_reg.register_type(node_b);

        const auto& min_a = info_a.minimal.typeid_with_size.type_id;
        const auto& min_b = info_b.minimal.typeid_with_size.type_id;
        const auto& cmp_a = info_a.complete.typeid_with_size.type_id;
        const auto& cmp_b = info_b.complete.typeid_with_size.type_id;

        assert(min_a.is_scc() && min_a.sc_component_id.scc_length == 2 && min_a.sc_component_id.scc_index == 1);
        assert(min_b.is_scc() && min_b.sc_component_id.scc_length == 2 && min_b.sc_component_id.scc_index == 2);
        assert(min_a.sc_component_id.sc_component_id == min_b.sc_component_id.sc_component_id);

        assert(cmp_a.is_scc() && cmp_a.sc_component_id.scc_length == 2 && cmp_a.sc_component_id.scc_index == 1);
        assert(cmp_b.is_scc() && cmp_b.sc_component_id.scc_length == 2 && cmp_b.sc_component_id.scc_index == 2);
        assert(cmp_a.sc_component_id.sc_component_id == cmp_b.sc_component_id.sc_component_id);
        assert(min_a.sc_component_id.sc_component_id.hash != cmp_a.sc_component_id.sc_component_id.hash);

        // Independently verify Minimal & Complete SCC MD5 hashes
        for (const auto& [ta, tb] : std::vector<std::pair<TypeIdentifier, TypeIdentifier>>{{min_a, min_b}, {cmp_a, cmp_b}}) {
            TypeObject oa, ob;
            assert(srv_reg.lookup_type_object(ta, oa));
            assert(srv_reg.lookup_type_object(tb, ob));

            Xcdr2Buffer seq_buf(Endianness::LITTLE);
            const size_t dh = seq_buf.reserve_u32();
            const size_t st = seq_buf.position();
            seq_buf.write_scalar<uint32_t>(2u);
            TypeObjectCodec::serialize_type_object(oa, seq_buf);
            TypeObjectCodec::serialize_type_object(ob, seq_buf);
            seq_buf.patch_u32(dh, static_cast<uint32_t>(seq_buf.position() - st));
            assert(Md5Hasher::compute_equivalence_hash(seq_buf.bytes()) ==
                   ta.sc_component_id.sc_component_id.hash);

            // Missing member (only 1 of 2) MUST be rejected with zero registry mutation
            assert(!cli_reg.register_remote_scc({{ta, oa}}));
            assert(!cli_reg.contains(ta));

            // Tampered hash MUST be rejected with zero registry mutation
            TypeIdentifier bad_a = ta, bad_b = tb;
            bad_a.sc_component_id.sc_component_id.hash[0] ^= 0xAAu;
            bad_b.sc_component_id.sc_component_id.hash[0] ^= 0xAAu;
            assert(!cli_reg.register_remote_scc({{bad_a, oa}, {bad_b, ob}}));
            assert(!cli_reg.contains(bad_a));

            // Valid complete SCC succeeds atomically
            assert(cli_reg.register_remote_scc({{ta, oa}, {tb, ob}}));
            assert(cli_reg.contains(ta) && cli_reg.contains(tb));
        }

        node_a->break_cycles();
        node_b->break_cycles();
    }

    // =========================================================================
    // 8. Complete Annotation (2.4): ann_custom Serialization/Deserialization &
    //    Explicit Error on Unsupported ann_builtin
    // =========================================================================
    {
        TypeDescriptor ann_d; ann_d.kind = TK_ANNOTATION; ann_d.name = "Meta::Tag";
        auto ann_b = tf.create_type(ann_d);
        { MemberDescriptor m; m.name = "code"; m.id = 0; m.type = i32_t; ann_b->add_member(m); }
        auto meta_tag_t = ann_b->build();

        AnnotationDescriptor applied;
        applied.type = meta_tag_t;
        applied.set_value("code", "42");

        TypeDescriptor sd; sd.kind = TK_STRUCTURE; sd.name = "Meta::AnnotatedStruct";
        sd.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto sb = tf.create_type(sd);
        assert(sb->apply_annotation(applied) == ReturnCode_t::RETCODE_OK);
        { MemberDescriptor m; m.name = "v"; m.id = 0; m.type = i32_t; sb->add_member(m); }
        assert(sb->apply_annotation_to_member(0, applied) == ReturnCode_t::RETCODE_OK);
        auto ann_struct_t = sb->build();

        std::vector<uint8_t> cmp_wire;
        TypeIdentifier cmp_id = TypeObjectCodec::build_complete_identifier(ann_struct_t, &cmp_wire);
        Xcdr2Buffer rx(Endianness::LITTLE); rx.load(cmp_wire);
        TypeObject decoded;
        assert(TypeObjectCodec::deserialize_type_object(rx, decoded));
        assert(decoded.kind == EK_COMPLETE && decoded.complete.kind == TK_STRUCTURE);
        // Custom annotations on both type and member MUST be preserved (NOT silently dropped!)
        assert(decoded.complete.struct_type.ann_custom.size() == 1);
        assert(decoded.complete.struct_type.ann_custom[0].param_seq.size() == 1);
        assert(decoded.complete.struct_type.ann_custom[0].param_seq[0].value.i32_val == 42);
        assert(decoded.complete.struct_type.members[0].ann_custom.size() == 1);
        assert(Md5Hasher::compute_equivalence_hash(cmp_wire) == cmp_id.equivalence_hash);

        // Unsupported ann_builtin flag (0x01) in incoming wire MUST fail explicitly!
        TypeObject alias_obj;
        alias_obj.kind = EK_COMPLETE;
        alias_obj.complete.kind = TK_ALIAS;
        alias_obj.complete.alias_type.type_name = "X";
        alias_obj.complete.alias_type.related_type.discriminator = TK_INT32;
        auto alias_wire = TypeObjectCodec::serialize_type_object(alias_obj);
        // Flip has_builtin byte inside CompleteAliasHeader -> CompleteTypeDetail (offset 12)
        alias_wire[12] = 0x01;
        Xcdr2Buffer bad_rx(Endianness::LITTLE); bad_rx.load(alias_wire);
        TypeObject bad_dec;
        assert(!TypeObjectCodec::deserialize_type_object(bad_rx, bad_dec));
    }

    std::cout << "[Golden TypeObject OK] All 10 Annex B TypeObject kinds (Minimal & Complete + outer DHEADER), "
                 "TypeIdentifier flags/ExtendedTypeDefn, Self-Recursive SCC Hash, Plain Root Type, "
                 "and Tampered Hash/Boundary Rejection all passed!\n";
    return 0;
}
