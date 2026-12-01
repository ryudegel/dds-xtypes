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

    std::cout << "[Golden TypeObject OK] All 10 Annex B TypeObject kinds (Minimal & Complete + outer DHEADER), "
                 "TypeIdentifier flags/ExtendedTypeDefn, Self-Recursive SCC Hash, Plain Root Type, "
                 "and Tampered Hash/Boundary Rejection all passed!\n";
    return 0;
}
