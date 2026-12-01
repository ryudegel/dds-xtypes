#include "smartdds/xtypes/DiscoveryTypes.hpp"
#include "smartdds/xtypes/KeyHash.hpp"
#include "smartdds/xtypes/TypeAssignability.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto& df = DynamicDataFactory::get_instance();

    auto u8_t  = tf.get_primitive_type(TK_UINT8);
    auto u16_t = tf.get_primitive_type(TK_UINT16);
    auto u32_t = tf.get_primitive_type(TK_UINT32);
    auto u64_t = tf.get_primitive_type(TK_UINT64);
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto i64_t = tf.get_primitive_type(TK_INT64);
    auto f32_t = tf.get_primitive_type(TK_FLOAT32);
    auto str12_t = tf.create_string_type(12)->build();
    auto str16_t = tf.create_string_type(16)->build();

    // =========================================================================
    // 1. KeyHash Golden Test — Declaration Order != MemberId Order (GPT 2.2)
    //    struct Example { @id(20) @key int32_t member_a; @id(10) @key int32_t member_b; };
    //    Clause 7.6.8 Step 1: member_b (id=10) MUST be serialized before member_a (id=20)!
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE;
        td.name = "Example";
        td.extensibility_kind = ExtensibilityKind::MUTABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "member_a"; m.id = 20; m.type = i32_t; m.is_key = true; b->add_member(m); }
        { MemberDescriptor m; m.name = "member_b"; m.id = 10; m.type = i32_t; m.is_key = true; b->add_member(m); }
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_int32_value(20, 0x11223344);
        d->set_int32_value(10, 0x55667788);

        KeyHash kh{};
        assert(KeyHashCalculator::compute(*d, kh) == ReturnCode_t::RETCODE_OK);
        // Max size = 8 <= 16 -> Big Endian member_b(id=10) then member_a(id=20), zero-padded to 16B
        const KeyHash expected = {
            0x55, 0x66, 0x77, 0x88,
            0x11, 0x22, 0x33, 0x44,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00
        };
        assert(kh == expected);
    }

    // =========================================================================
    // 2. KeyHash Golden Test — OMG DDS-XTypes 1.3 Clause 7.6.8 Example 2 (Exact MD5)
    //    @final struct Foo { @key string<12> label; @key long long id; long x; long y; };
    //    label = "BLUE", id = 0x123456789abcdef0
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "Example2Foo"; td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "label"; m.id = 0; m.type = str12_t; m.is_key = true; b->add_member(m); }
        { MemberDescriptor m; m.name = "id";    m.id = 1; m.type = i64_t;   m.is_key = true; b->add_member(m); }
        { MemberDescriptor m; m.name = "x";     m.id = 2; m.type = i32_t;   b->add_member(m); }
        { MemberDescriptor m; m.name = "y";     m.id = 3; m.type = i32_t;   b->add_member(m); }
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_string_value(0, "BLUE");
        d->set_int64_value(1, static_cast<int64_t>(0x123456789abcdef0ULL));
        d->set_int32_value(2, 10);
        d->set_int32_value(3, 20);

        KeyHash kh{};
        assert(KeyHashCalculator::compute(*d, kh) == ReturnCode_t::RETCODE_OK);
        // Exact normative MD5 from OMG DDS-XTypes 1.3 Clause 7.6.8 Example 2
        const KeyHash expected_ex2 = {
            0xf9, 0x1a, 0x59, 0xe3,
            0x2e, 0x45, 0x35, 0xd9,
            0xa6, 0x9c, 0xd5, 0xd9,
            0xf5, 0xb6, 0xe3, 0x6e
        };
        assert(kh == expected_ex2);
    }

    // =========================================================================
    // 3. KeyHash Golden Test — OMG DDS-XTypes 1.3 Clause 7.6.8 Example 3 (Exact MD5!)
    //    @mutable struct Nested { @key long m_long; long u; long w; };
    //    @mutable struct Foo { @id(40) @key string<16> label; @id(30) @key Nested m_nested; @id(20) long x; @id(10) long y; };
    //    label = "BLUE", m_nested.m_long = 0x12345678
    // =========================================================================
    {
        TypeDescriptor nd;
        nd.kind = TK_STRUCTURE; nd.name = "Nested"; nd.extensibility_kind = ExtensibilityKind::MUTABLE;
        auto nb = tf.create_type(nd);
        { MemberDescriptor m; m.name = "m_long"; m.id = 0; m.type = i32_t; m.is_key = true; nb->add_member(m); }
        { MemberDescriptor m; m.name = "u";      m.id = 1; m.type = i32_t; nb->add_member(m); }
        { MemberDescriptor m; m.name = "w";      m.id = 2; m.type = i32_t; nb->add_member(m); }
        auto nested_t = nb->build();

        TypeDescriptor fd;
        fd.kind = TK_STRUCTURE; fd.name = "Example3Foo"; fd.extensibility_kind = ExtensibilityKind::MUTABLE;
        auto fb = tf.create_type(fd);
        { MemberDescriptor m; m.name = "label";    m.id = 40; m.type = str16_t;  m.is_key = true; fb->add_member(m); }
        { MemberDescriptor m; m.name = "m_nested"; m.id = 30; m.type = nested_t; m.is_key = true; fb->add_member(m); }
        { MemberDescriptor m; m.name = "x";        m.id = 20; m.type = i32_t;    fb->add_member(m); }
        { MemberDescriptor m; m.name = "y";        m.id = 10; m.type = i32_t;    fb->add_member(m); }
        auto foo_t = fb->build();

        auto nested_d = df.create_data(nested_t);
        nested_d->set_int32_value(0, 0x12345678);
        nested_d->set_int32_value(1, 10);
        nested_d->set_int32_value(2, 20);

        auto foo_d = df.create_data(foo_t);
        foo_d->set_string_value(40, "BLUE");
        foo_d->set_complex_value(30, nested_d);
        foo_d->set_int32_value(20, 100);
        foo_d->set_int32_value(10, 200);

        KeyHash kh{};
        assert(KeyHashCalculator::compute(*foo_d, kh) == ReturnCode_t::RETCODE_OK);
        // Exact normative MD5 from OMG DDS-XTypes 1.3 Clause 7.6.8 Example 3!
        const KeyHash expected_ex3 = {
            0x37, 0x4b, 0x96, 0xe2,
            0xe7, 0x27, 0x23, 0x7f,
            0x01, 0x6c, 0xc4, 0xce,
            0xbb, 0x6e, 0xb7, 0x1e
        };
        assert(kh == expected_ex3);
    }

    // =========================================================================
    // 4. KeyHash — @bit_bound(8) Enum & Bitmask Key Support
    // =========================================================================
    {
        TypeDescriptor ed;
        ed.kind = TK_ENUM; ed.name = "SmallEnum"; ed.bound = {8};
        auto eb = tf.create_type(ed);
        { MemberDescriptor m; m.name = "E0"; m.id = 0; m.type = i32_t; eb->add_member(m); }
        { MemberDescriptor m; m.name = "E7"; m.id = 7; m.type = i32_t; eb->add_member(m); }
        auto e8_t = eb->build();

        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "EnumKeyStruct"; td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "e"; m.id = 0; m.type = e8_t; m.is_key = true; b->add_member(m); }
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_int32_value(0, 7);
        KeyHash kh{};
        assert(KeyHashCalculator::compute(*d, kh) == ReturnCode_t::RETCODE_OK);
        // 1-byte enum value 0x07 at byte 0, rest 0x00
        assert(kh[0] == 0x07 && kh[1] == 0x00 && kh[15] == 0x00);
    }

    // =========================================================================
    // 5. TypeAssignability — Table 15 & Table 18: Primitive <-> Bitmask
    // =========================================================================
    {
        auto bm8  = tf.create_bitmask_type(8)->build();
        auto bm16 = tf.create_bitmask_type(12)->build();
        auto bm32 = tf.create_bitmask_type(24)->build();
        auto bm64 = tf.create_bitmask_type(48)->build();

        assert(TypeAssignability::is_assignable_from(u8_t, bm8));
        assert(TypeAssignability::is_assignable_from(bm8, u8_t));
        assert(!TypeAssignability::is_assignable_from(u16_t, bm8)); // bound 8 not in [9..16]

        assert(TypeAssignability::is_assignable_from(u16_t, bm16));
        assert(TypeAssignability::is_assignable_from(u32_t, bm32));
        assert(TypeAssignability::is_assignable_from(u64_t, bm64));
        assert(!TypeAssignability::is_assignable_from(bm8, bm16));
        assert(TypeAssignability::is_assignable_from(bm32, bm32));
    }

    // =========================================================================
    // 6. TypeAssignability — Table 18: Enum (FINAL vs APPENDABLE, ignore_member_names)
    // =========================================================================
    {
        auto make_enum = [&](const std::string& name, ExtensibilityKind ext,
                             const std::vector<std::pair<std::string, MemberId>>& lits) {
            TypeDescriptor td;
            td.kind = TK_ENUM; td.name = name; td.extensibility_kind = ext;
            auto b = tf.create_type(td);
            for (const auto& [ln, lv] : lits) {
                MemberDescriptor m; m.name = ln; m.id = lv; m.type = i32_t;
                b->add_member(m);
            }
            return b->build();
        };

        auto e_app1 = make_enum("E1", ExtensibilityKind::APPENDABLE, {{"A", 0}, {"B", 1}});
        auto e_app2 = make_enum("E2", ExtensibilityKind::APPENDABLE, {{"A", 0}, {"B", 1}, {"C", 2}});
        auto e_app_ren = make_enum("E3", ExtensibilityKind::APPENDABLE, {{"A", 0}, {"B_REN", 1}});
        auto e_fin1 = make_enum("EF1", ExtensibilityKind::FINAL, {{"A", 0}, {"B", 1}});
        auto e_fin2 = make_enum("EF2", ExtensibilityKind::FINAL, {{"A", 0}, {"B", 1}, {"C", 2}});

        assert(TypeAssignability::is_assignable_from(e_app1, e_app2));
        assert(!TypeAssignability::is_assignable_from(e_app1, e_app_ren)); // name mismatch

        TypeConsistencyEnforcementQosPolicy ignore_names_qos;
        ignore_names_qos.ignore_member_names = true;
        assert(TypeAssignability::is_assignable_from(e_app1, e_app_ren, ignore_names_qos));

        assert(!TypeAssignability::is_assignable_from(e_fin1, e_fin2)); // FINAL must have identical literals
        assert(!TypeAssignability::is_assignable_from(e_fin1, e_app1)); // extensibility mismatch
    }

    // =========================================================================
    // 7. TypeAssignability — Table 19: Union
    // =========================================================================
    {
        auto make_union = [&](const std::string& name, ExtensibilityKind ext, bool add_third) {
            TypeDescriptor td;
            td.kind = TK_UNION; td.name = name; td.extensibility_kind = ext;
            td.discriminator_type = i32_t;
            auto b = tf.create_type(td);
            { MemberDescriptor m; m.name = "a"; m.id = 1; m.type = i32_t; m.label = {1}; b->add_member(m); }
            { MemberDescriptor m; m.name = "b"; m.id = 2; m.type = f32_t; m.label = {2}; b->add_member(m); }
            if (add_third) {
                MemberDescriptor m; m.name = "c"; m.id = 3; m.type = str16_t; m.label = {3}; b->add_member(m);
            }
            return b->build();
        };

        auto u_app1 = make_union("U1", ExtensibilityKind::APPENDABLE, false);
        auto u_app2 = make_union("U2", ExtensibilityKind::APPENDABLE, true);
        auto u_fin1 = make_union("UF1", ExtensibilityKind::FINAL, false);
        auto u_fin2 = make_union("UF2", ExtensibilityKind::FINAL, true);

        assert(TypeAssignability::is_assignable_from(u_app1, u_app2));
        assert(!TypeAssignability::is_assignable_from(u_fin1, u_fin2)); // FINAL label set differs
    }

    // =========================================================================
    // 8. TypeAssignability — Clause 7.6.3.4.1 prevent_type_widening & Table 19 Struct rules
    // =========================================================================
    {
        // Base struct: { id=0 a: int32 }
        TypeDescriptor td1; td1.kind = TK_STRUCTURE; td1.name = "S1"; td1.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto b1 = tf.create_type(td1);
        { MemberDescriptor m; m.name = "a"; m.id = 0; m.type = i32_t; b1->add_member(m); }
        auto s1 = b1->build();

        // Extended with NON-OPTIONAL member b: widens S1!
        auto b2 = tf.create_type_copy(s1);
        { MemberDescriptor m; m.name = "b"; m.id = 1; m.type = i32_t; m.is_optional = false; b2->add_member(m); }
        auto s2_nonopt = b2->build();

        // Extended with OPTIONAL member b: does NOT widen S1!
        auto b3 = tf.create_type_copy(s1);
        { MemberDescriptor m; m.name = "b"; m.id = 1; m.type = i32_t; m.is_optional = true; b3->add_member(m); }
        auto s3_opt = b3->build();

        TypeConsistencyEnforcementQosPolicy no_widen_qos;
        no_widen_qos.prevent_type_widening = true;

        // Reader=s2_nonopt, Writer=s1: s2_nonopt widens s1 -> MUST BE REJECTED when prevent_type_widening=true
        assert(TypeAssignability::is_assignable_from(s2_nonopt, s1));
        assert(!TypeAssignability::is_assignable_from(s2_nonopt, s1, no_widen_qos));

        // Reader=s3_opt, Writer=s1: optional member does NOT widen -> MUST BE ALLOWED
        assert(TypeAssignability::is_assignable_from(s3_opt, s1, no_widen_qos));

        // APPENDABLE member_index optional mismatch: s2_nonopt vs s3_opt (index 1 has different is_optional) -> REJECTED
        assert(!TypeAssignability::is_assignable_from(s2_nonopt, s3_opt));
    }


    // =========================================================================
    // 9. KeyHash: Union @key Discriminator (Clause 7.2.2.4.7) & Nested Non-keyed Union
    // =========================================================================
    {
        // 9-1. Keyed Union: union Cmd switch (@key int32) { case 1: string<32> s; default: int32 x; };
        // KeyHolder(Cmd) removes ALL branches -> only discriminator(4B) -> <=16B zero-padded!
        TypeDescriptor ud;
        ud.kind = TK_UNION; ud.name = "KeyedCmd"; ud.extensibility_kind = ExtensibilityKind::APPENDABLE;
        ud.discriminator_type = i32_t; ud.is_discriminator_key = true;
        auto ub = tf.create_type(ud);
        { MemberDescriptor m; m.name = "s"; m.id = 1; m.type = tf.create_string_type(32)->build(); m.label = {1}; ub->add_member(m); }
        { MemberDescriptor m; m.name = "x"; m.id = 2; m.type = i32_t; m.is_default_label = true; ub->add_member(m); }
        auto keyed_u = ub->build();

        assert(KeyHashCalculator::has_key(keyed_u));
        auto u_data = df.create_data(keyed_u);
        assert(u_data->set_string_value(1, "IGNORED_IN_KEYHASH") == ReturnCode_t::RETCODE_OK);
        KeyHash kh{};
        assert(KeyHashCalculator::compute(*u_data, kh) == ReturnCode_t::RETCODE_OK);
        const KeyHash expected_u_kh = {
            0x00, 0x00, 0x00, 0x01, // disc = 1 (Big Endian)
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        };
        assert(kh == expected_u_kh);

        // 9-2. Nested Non-keyed Union inside @key Struct member:
        // KeyHolder(NonKeyedUnion) == NonKeyedUnion (disc + active branch BOTH serialized!)
        TypeDescriptor nud;
        nud.kind = TK_UNION; nud.name = "PlainUnion"; nud.extensibility_kind = ExtensibilityKind::FINAL;
        nud.discriminator_type = i32_t; nud.is_discriminator_key = false;
        auto nub = tf.create_type(nud);
        { MemberDescriptor m; m.name = "val"; m.id = 1; m.type = i32_t; m.label = {2}; nub->add_member(m); }
        auto plain_u = nub->build();
        assert(!KeyHashCalculator::has_key(plain_u));

        TypeDescriptor sd; sd.kind = TK_STRUCTURE; sd.name = "StructWithUnionKey"; sd.extensibility_kind = ExtensibilityKind::FINAL;
        auto sb = tf.create_type(sd);
        { MemberDescriptor m; m.name = "u"; m.id = 0; m.type = plain_u; m.is_key = true; sb->add_member(m); }
        auto s_u = sb->build();

        auto pu_data = df.create_data(plain_u);
        pu_data->set_int32_value(1, 0x0A0B0C0D);
        auto su_data = df.create_data(s_u);
        su_data->set_complex_value(0, pu_data);
        KeyHash su_kh{};
        assert(KeyHashCalculator::compute(*su_data, su_kh) == ReturnCode_t::RETCODE_OK);
        const KeyHash expected_su_kh = {
            0x00, 0x00, 0x00, 0x02, // disc = 2
            0x0A, 0x0B, 0x0C, 0x0D, // active branch val = 0x0A0B0C0D
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        };
        assert(su_kh == expected_su_kh);

        // 9-3. Exact 16B boundary vs 17B boundary (string<11> = 4+12=16B direct vs string<12> = 4+13=17B MD5)
        {
            auto str11_t = tf.create_string_type(11)->build();
            TypeDescriptor d16; d16.kind = TK_STRUCTURE; d16.name = "Key16"; d16.extensibility_kind = ExtensibilityKind::FINAL;
            auto b16 = tf.create_type(d16);
            { MemberDescriptor m; m.name = "s"; m.id = 0; m.type = str11_t; m.is_key = true; b16->add_member(m); }
            auto t16 = b16->build();
            auto v16 = df.create_data(t16); v16->set_string_value(0, "HI");
            KeyHash kh16{};
            assert(KeyHashCalculator::compute(*v16, kh16) == ReturnCode_t::RETCODE_OK);
            // Direct PLAIN_CDR2 BE (NOT MD5!): len=3 (00 00 00 03), 'H', 'I', 0x00, rest 0x00
            const KeyHash exp16 = {0x00, 0x00, 0x00, 0x03, 'H', 'I', 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0};
            assert(kh16 == exp16);

            TypeDescriptor d17; d17.kind = TK_STRUCTURE; d17.name = "Key17"; d17.extensibility_kind = ExtensibilityKind::FINAL;
            auto b17 = tf.create_type(d17);
            { MemberDescriptor m; m.name = "s"; m.id = 0; m.type = str12_t; m.is_key = true; b17->add_member(m); }
            auto t17 = b17->build();
            auto v17 = df.create_data(t17); v17->set_string_value(0, "HI");
            KeyHash kh17{};
            assert(KeyHashCalculator::compute(*v17, kh17) == ReturnCode_t::RETCODE_OK);
            // Max size = 17 > 16 -> MD5 of {00 00 00 03 'H' 'I' 00}
            const std::vector<uint8_t> raw17 = {0x00, 0x00, 0x00, 0x03, 'H', 'I', 0x00};
            assert(kh17 == Md5Hasher::compute(raw17));
        }

        // 9-4. Clause 7.2.2.4.4.4.8: Map member CANNOT be marked @key
        {
            auto map_t = tf.create_map_type(i32_t, i32_t)->build();
            TypeDescriptor md; md.kind = TK_STRUCTURE; md.name = "BadMapKey"; md.extensibility_kind = ExtensibilityKind::FINAL;
            auto mb = tf.create_type(md);
            MemberDescriptor m; m.name = "bad"; m.id = 0; m.type = map_t; m.is_key = true;
            assert(mb->add_member(m) == ReturnCode_t::RETCODE_BAD_PARAMETER);
        }
    }

    // =========================================================================
    // 10. TypeAssignability: Recursive Type Cycle Safety, is_delimited(XCDR1 vs XCDR2),
    //     Union @key mismatch, Key string bound constraint, force_type_validation
    // =========================================================================
    {
        // 10-1. Recursive Types (NodeA <-> NodeB): must terminate without stack overflow!
        auto make_recursive_pair = [&](bool add_extra_field) {
            TypeDescriptor da; da.kind = TK_STRUCTURE; da.name = "RecA"; da.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto ba = tf.create_type(da);
            { MemberDescriptor m; m.name = "id"; m.id = 0; m.type = i32_t; ba->add_member(m); }
            { MemberDescriptor m; m.name = "next"; m.id = 1; m.type = i32_t; m.is_shared = true; ba->add_member(m); }
            if (add_extra_field) {
                MemberDescriptor m; m.name = "extra"; m.id = 2; m.type = i32_t; ba->add_member(m);
            }
            auto a = ba->build();

            TypeDescriptor db; db.kind = TK_STRUCTURE; db.name = "RecB"; db.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto bb = tf.create_type(db);
            { MemberDescriptor m; m.name = "back"; m.id = 0; m.type = a; m.is_shared = true; bb->add_member(m); }
            auto b = bb->build();

            a->bind_recursive_member_type(1, b);
            return std::make_pair(a, b);
        };

        auto [ra1, rb1] = make_recursive_pair(false);
        auto [ra2, rb2] = make_recursive_pair(true);

        assert(ra1->equals(ra1));
        assert(!ra1->equals(ra2));
        assert(TypeAssignability::is_assignable_from(ra1, ra2));
        assert(TypeAssignability::is_strongly_assignable_from(ra1, ra2));
        assert(TypeAssignability::is_delimited(ra1, /*xcdr2=*/true));
        assert(!TypeAssignability::is_delimited(ra1, /*xcdr2=*/false)); // APPENDABLE is NOT delimited in XCDR1!

        ra1->break_cycles(); rb1->break_cycles();
        ra2->break_cycles(); rb2->break_cycles();

        // 10-2. Table 19: Union discriminator @key mismatch -> NOT assignable
        TypeDescriptor u1d; u1d.kind = TK_UNION; u1d.name = "UK1"; u1d.discriminator_type = i32_t; u1d.is_discriminator_key = true;
        auto u1b = tf.create_type(u1d);
        { MemberDescriptor m; m.name = "a"; m.id = 1; m.type = i32_t; m.label = {1}; u1b->add_member(m); }
        auto uk1 = u1b->build();

        TypeDescriptor u2d = u1d; u2d.is_discriminator_key = false;
        auto u2b = tf.create_type(u2d);
        { MemberDescriptor m; m.name = "a"; m.id = 1; m.type = i32_t; m.label = {1}; u2b->add_member(m); }
        auto uk2 = u2b->build();
        assert(!TypeAssignability::is_assignable_from(uk1, uk2));

        // 10-3. Table 19: String @key member bound shrinking is forbidden even if ignore_string_bounds=true
        TypeDescriptor sk1d; sk1d.kind = TK_STRUCTURE; sk1d.name = "SK1"; sk1d.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto sk1b = tf.create_type(sk1d);
        { MemberDescriptor m; m.name = "k"; m.id = 0; m.type = str12_t; m.is_key = true; sk1b->add_member(m); }
        auto sk1 = sk1b->build();

        TypeDescriptor sk2d; sk2d.kind = TK_STRUCTURE; sk2d.name = "SK2"; sk2d.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto sk2b = tf.create_type(sk2d);
        { MemberDescriptor m; m.name = "k"; m.id = 0; m.type = str16_t; m.is_key = true; sk2b->add_member(m); }
        auto sk2 = sk2b->build();

        assert(!TypeAssignability::is_assignable_from(sk1, sk2)); // key bound 12 < 16 -> REJECTED!
        assert(TypeAssignability::is_assignable_from(sk2, sk1));  // key bound 16 >= 12 -> ALLOWED!

        // 10-4. Clause 7.6.3.4.2: force_type_validation in Discovery EndpointMatcher
        TypeRegistry reg;
        PublicationBuiltinTopicData pub;
        pub.topic_name = "T"; pub.type_name = "SameName";
        pub.representation.value = {XCDR2_DATA_REPRESENTATION};
        // type_information intentionally omitted

        SubscriptionBuiltinTopicData sub;
        sub.topic_name = "T"; sub.type_name = "SameName";
        sub.representation.value = {XCDR2_DATA_REPRESENTATION};
        sub.type_consistency.force_type_validation = false;
        assert(EndpointMatcher::match(pub, sub, reg).status == EndpointMatchStatus::MATCHED);

        sub.type_consistency.force_type_validation = true;
        assert(EndpointMatcher::match(pub, sub, reg).status == EndpointMatchStatus::INCOMPATIBLE_TYPE);
    }

    std::cout << "[Golden KeyHash & Assignability OK] Clause 7.6.8 Example 2 & 3 exact MD5, "
                 "@id(20)/@id(10) ascending sort, Enum/Bitmask/Union/Struct assignability, "
                 "and prevent_type_widening all passed!\n";
    return 0;
}
