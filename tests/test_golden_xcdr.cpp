#include "smartdds/xtypes/Xcdr1Serializer.hpp"
#include "smartdds/xtypes/Xcdr2Serializer.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using namespace smartdds::xtypes;
    using Bytes = std::vector<uint8_t>;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto& df = DynamicDataFactory::get_instance();

    auto u8_t  = tf.get_primitive_type(TK_UINT8);
    auto u16_t = tf.get_primitive_type(TK_UINT16);
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto i64_t = tf.get_primitive_type(TK_INT64);
    auto str_t = tf.create_string_type(BOUND_UNLIMITED)->build();

    // =========================================================================
    // 1. Golden Wire: FINAL Struct - XCDR2 (4B max align) vs XCDR1 (8B max align)
    //    struct { uint8 a = 0xAA; int64 b = 0x0102030405060708; }
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE;
        td.name = "FinalAlign";
        td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "a"; m.id = 0; m.type = u8_t;  b->add_member(m); }
        { MemberDescriptor m; m.name = "b"; m.id = 1; m.type = i64_t; b->add_member(m); }
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_uint8_value(0, 0xAA);
        d->set_int64_value(1, 0x0102030405060708LL);

        // XCDR2 LE (CDR2_LE = {0x00, 0x07}, options = {0x00, 0x00}, 3B pad to 4B align)
        Xcdr2Buffer x2;
        assert(Xcdr2Serializer::serialize_top_level(*d, x2, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        const Bytes expected_x2_le = {
            0x00, 0x07, 0x00, 0x00,
            0xAA, 0x00, 0x00, 0x00,
            0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01
        };
        assert(x2.bytes() == expected_x2_le);

        // XCDR2 BE (CDR2_BE = {0x00, 0x06})
        Xcdr2Buffer x2_be;
        assert(Xcdr2Serializer::serialize_top_level(*d, x2_be, Endianness::BIG) == ReturnCode_t::RETCODE_OK);
        const Bytes expected_x2_be = {
            0x00, 0x06, 0x00, 0x00,
            0xAA, 0x00, 0x00, 0x00,
            0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08
        };
        assert(x2_be.bytes() == expected_x2_be);

        // XCDR1 LE (CDR_LE = {0x00, 0x01}, 7B pad to 8B align)
        Xcdr1Buffer x1;
        assert(Xcdr1Serializer::serialize_top_level(*d, x1, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        const Bytes expected_x1_le = {
            0x00, 0x01, 0x00, 0x00,
            0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01
        };
        assert(x1.bytes() == expected_x1_le);
    }

    // =========================================================================
    // 2. Golden Wire: XCDR2 Map (Rule 14 PMAP vs Rule 15 Non-primitive MAP)
    // =========================================================================
    {
        // 2-1. Primitive Map: map<int32, uint16> = { (1, 0x0203) }
        // Rule 14: NO DHEADER, O.length(4B) + key(4B) + val(2B)
        auto pmap_t = tf.create_map_type(i32_t, u16_t)->build();
        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "PMapHolder"; td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "m"; m.id = 0; m.type = pmap_t; b->add_member(m); }
        auto t = b->build();

        auto m_val = df.create_data(pmap_t);
        m_val->put_map_entry(int32_t{1}, uint16_t{0x0203});
        auto d = df.create_data(t);
        d->set_complex_value(0, m_val);

        Xcdr2Buffer buf;
        assert(Xcdr2Serializer::serialize_top_level(*d, buf, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        const Bytes expected_pmap = {
            0x00, 0x07, 0x00, 0x00, // CDR2_LE
            0x01, 0x00, 0x00, 0x00, // O.length = 1
            0x01, 0x00, 0x00, 0x00, // key = 1
            0x03, 0x02              // val = 0x0203
        };
        assert(buf.bytes() == expected_pmap);
    }

    {
        // 2-2. Non-primitive Map (OMG DDS-XTypes 1.3 Rule 15):
        //      map<string, int32> = { ("hi", 7), ("ok", 9) }
        //      DHEADER(UInt32) ONLY (NO O.length!), followed directly by (key, value)*
        //      Entry 1: str("hi") = [03 00 00 00 'h' 'i' '\0'] (7B) + pad1(00) + int32(7) (4B) = 12B
        //      Entry 2: str("ok") = [03 00 00 00 'o' 'k' '\0'] (7B) + pad1(00) + int32(9) (4B) = 12B
        //      Total DHEADER = 24 (0x18)
        auto map_t = tf.create_map_type(str_t, i32_t)->build();
        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "MapHolder"; td.extensibility_kind = ExtensibilityKind::FINAL;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "m"; m.id = 0; m.type = map_t; b->add_member(m); }
        auto t = b->build();

        auto m_val = df.create_data(map_t);
        m_val->put_map_entry(std::string("hi"), int32_t{7});
        m_val->put_map_entry(std::string("ok"), int32_t{9});
        auto d = df.create_data(t);
        d->set_complex_value(0, m_val);

        Xcdr2Buffer buf;
        assert(Xcdr2Serializer::serialize_top_level(*d, buf, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        const Bytes expected_map = {
            0x00, 0x07, 0x00, 0x00, // CDR2_LE
            0x18, 0x00, 0x00, 0x00, // DHEADER = 24 bytes (NO O.length!)
            0x03, 0x00, 0x00, 0x00, 'h', 'i', 0x00, 0x00, // "hi\0" + 1B pad
            0x07, 0x00, 0x00, 0x00,                       // 7
            0x03, 0x00, 0x00, 0x00, 'o', 'k', 0x00, 0x00, // "ok\0" + 1B pad
            0x09, 0x00, 0x00, 0x00                        // 9
        };
        assert(buf.bytes() == expected_map);

        // Independent deserialization directly from Golden Wire Bytes
        Xcdr2Buffer rx_buf;
        rx_buf.load(expected_map);
        auto rx = df.create_data(t);
        assert(Xcdr2Serializer::deserialize_top_level(rx_buf, *rx) == ReturnCode_t::RETCODE_OK);
        DynamicDataPtr rx_m;
        assert(rx->get_complex_value(rx_m, 0) == ReturnCode_t::RETCODE_OK);
        assert(rx_m->map_entries().size() == 2);
        DynamicData::ValueVariant v;
        assert(rx_m->find_map_entry(std::string("ok"), v) == ReturnCode_t::RETCODE_OK && std::get<int32_t>(v) == 9);
    }

    // =========================================================================
    // 3. Golden Wire: APPENDABLE Struct + Optional Member (XCDR2 DELIMITED_CDR)
    //    @appendable struct { int32 a = 5; @optional uint8 b = absent; @optional uint8 c = 0x7F; }
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "AppOpt"; td.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "a"; m.id = 0; m.type = i32_t; b->add_member(m); }
        { MemberDescriptor m; m.name = "b"; m.id = 1; m.type = u8_t;  m.is_optional = true; b->add_member(m); }
        { MemberDescriptor m; m.name = "c"; m.id = 2; m.type = u8_t;  m.is_optional = true; b->add_member(m); }
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_int32_value(0, 5);
        // b left unset (optional absent)
        d->set_uint8_value(2, 0x7F);

        Xcdr2Buffer buf;
        assert(Xcdr2Serializer::serialize_top_level(*d, buf, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        const Bytes expected = {
            0x00, 0x09, 0x00, 0x00, // D_CDR2_LE
            0x07, 0x00, 0x00, 0x00, // DHEADER = 7 bytes
            0x05, 0x00, 0x00, 0x00, // a = 5
            0x00,                   // b is_present = false
            0x01, 0x7F              // c is_present = true, val = 0x7F
        };
        assert(buf.bytes() == expected);
    }

    // =========================================================================
    // 4. Golden Wire: MUTABLE Struct (PL_CDR2: LC=0, LC=2, LC=5 + Unknown MustUnderstand)
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "MutGolden"; td.extensibility_kind = ExtensibilityKind::MUTABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "flag"; m.id = 1; m.type = u8_t;  m.is_must_understand = true; b->add_member(m); }
        { MemberDescriptor m; m.name = "num";  m.id = 2; m.type = i32_t; b->add_member(m); }
        { MemberDescriptor m; m.name = "str";  m.id = 3; m.type = str_t; b->add_member(m); }
        auto t = b->build();

        auto d = df.create_data(t);
        d->set_uint8_value(1, 0x01);
        d->set_int32_value(2, 0x11223344);
        d->set_string_value(3, "AB");

        Xcdr2Buffer buf;
        assert(Xcdr2Serializer::serialize_top_level(*d, buf, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        // Member 1: M=1, LC=0 (1B), id=1 -> EMHEADER1 = 0x80000001 + [0x01] (5B)
        // Member 2: align4 -> 3B pad (00 00 00) + M=0, LC=2 (4B), id=2 -> 0x20000002 + [44 33 22 11] (8B)
        // Member 3: M=0, LC=5 (NEXTINT=3), id=3 -> 0x50000003 + [03 00 00 00] + ['A','B',0x00] (11B)
        // Total DHEADER = 5 + 3 + 8 + 11 = 27 (0x1B)
        const Bytes expected = {
            0x00, 0x0B, 0x00, 0x00,             // PL_CDR2_LE
            0x1B, 0x00, 0x00, 0x00,             // DHEADER = 27
            0x01, 0x00, 0x00, 0x80, 0x01,       // id=1, M=1, LC=0, val=1
            0x00, 0x00, 0x00,                   // 3B align pad to 4B
            0x02, 0x00, 0x00, 0x20,             // id=2, M=0, LC=2
            0x44, 0x33, 0x22, 0x11,             // val=0x11223344
            0x03, 0x00, 0x00, 0x50,             // id=3, M=0, LC=5 (NEXTINT reused)
            0x03, 0x00, 0x00, 0x00, 'A', 'B', 0x00
        };
        assert(buf.bytes() == expected);

        // Unknown MustUnderstand member (id=99, M=1, LC=2) -> RETCODE_INCONSISTENT_POLICY
        const Bytes unknown_mu_wire = {
            0x00, 0x0B, 0x00, 0x00,
            0x08, 0x00, 0x00, 0x00,
            0x63, 0x00, 0x00, 0xA0, // id=99(0x63), M=1(0x80), LC=2(0x20) -> 0xA0000063
            0x01, 0x02, 0x03, 0x04
        };
        Xcdr2Buffer mu_buf;
        mu_buf.load(unknown_mu_wire);
        auto rx_mu = df.create_data(t);
        assert(Xcdr2Serializer::deserialize_top_level(mu_buf, *rx_mu) == ReturnCode_t::RETCODE_INCONSISTENT_POLICY);
    }

    // =========================================================================
    // 5. DHEADER Boundary Violation & Truncation Negative Tests (2.3 [P1])
    // =========================================================================
    {
        // Nested APPENDABLE struct whose inner string claims length=100, exceeding inner DHEADER=8
        TypeDescriptor td;
        td.kind = TK_STRUCTURE; td.name = "InnerStr"; td.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "s"; m.id = 0; m.type = str_t; b->add_member(m); }
        auto inner_t = b->build();

        TypeDescriptor o_td;
        o_td.kind = TK_STRUCTURE; o_td.name = "OuterBox"; o_td.extensibility_kind = ExtensibilityKind::APPENDABLE;
        auto ob = tf.create_type(o_td);
        { MemberDescriptor m; m.name = "in";   m.id = 0; m.type = inner_t; b->add_member(m); ob->add_member(m); }
        { MemberDescriptor m; m.name = "tail"; m.id = 1; m.type = i32_t;   ob->add_member(m); }
        auto outer_t = ob->build();

        // Outer DHEADER = 16, Inner DHEADER = 8, but Inner string length = 10 (> inner remaining 4!)
        const Bytes malicious_wire = {
            0x00, 0x09, 0x00, 0x00, // D_CDR2_LE
            0x10, 0x00, 0x00, 0x00, // Outer DHEADER = 16
            0x08, 0x00, 0x00, 0x00, // Inner DHEADER = 8
            0x0A, 0x00, 0x00, 0x00, // Corrupted string len = 10 (exceeds inner DHEADER!)
            'A', 'B', 'C', 'D',
            0x01, 0x02, 0x03, 0x04  // Outer tail bytes that MUST NOT be read by inner!
        };
        Xcdr2Buffer rx_buf;
        rx_buf.load(malicious_wire);
        auto rx = df.create_data(outer_t);
        assert(Xcdr2Serializer::deserialize_top_level(rx_buf, *rx) == ReturnCode_t::RETCODE_ERROR);

        // DHEADER larger than remaining buffer -> RETCODE_ERROR
        const Bytes truncated_dheader = {
            0x00, 0x09, 0x00, 0x00,
            0xFF, 0x00, 0x00, 0x00, // claims 255 bytes, only 4 follow
            0x01, 0x02, 0x03, 0x04
        };
        Xcdr2Buffer trunc_buf;
        trunc_buf.load(truncated_dheader);
        assert(Xcdr2Serializer::deserialize_top_level(trunc_buf, *rx) == ReturnCode_t::RETCODE_ERROR);
    }

    // =========================================================================
    // 6. TryConstruct (DISCARD / TRIM / USE_DEFAULT) on bounded string
    // =========================================================================
    {
        auto str4_t = tf.create_string_type(4)->build();

        auto make_type = [&](TryConstructKind tc) {
            TypeDescriptor td;
            td.kind = TK_STRUCTURE; td.name = "TcStruct"; td.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto b = tf.create_type(td);
            MemberDescriptor m; m.name = "s"; m.id = 0; m.type = str4_t; m.try_construct_kind = tc;
            b->add_member(m);
            return b->build();
        };

        // Wire sample with string "ABCDEF" (len=6 > bound=4)
        const Bytes long_str_wire = {
            0x00, 0x09, 0x00, 0x00, // D_CDR2_LE
            0x0B, 0x00, 0x00, 0x00, // DHEADER = 11
            0x07, 0x00, 0x00, 0x00, // len = 7 ("ABCDEF\0")
            'A', 'B', 'C', 'D', 'E', 'F', 0x00
        };

        // DISCARD -> fails with RETCODE_OUT_OF_RESOURCES
        {
            Xcdr2Buffer b; b.load(long_str_wire);
            auto d = df.create_data(make_type(TryConstructKind::DISCARD));
            assert(Xcdr2Serializer::deserialize_top_level(b, *d) == ReturnCode_t::RETCODE_OUT_OF_RESOURCES);
        }
        // TRIM -> succeeds with "ABCD"
        {
            Xcdr2Buffer b; b.load(long_str_wire);
            auto d = df.create_data(make_type(TryConstructKind::TRIM));
            assert(Xcdr2Serializer::deserialize_top_level(b, *d) == ReturnCode_t::RETCODE_OK);
            std::string s;
            assert(d->get_string_value(s, 0) == ReturnCode_t::RETCODE_OK && s == "ABCD");
        }
        // USE_DEFAULT -> succeeds with ""
        {
            Xcdr2Buffer b; b.load(long_str_wire);
            auto d = df.create_data(make_type(TryConstructKind::USE_DEFAULT));
            assert(Xcdr2Serializer::deserialize_top_level(b, *d) == ReturnCode_t::RETCODE_OK);
            std::string s;
            assert(d->get_string_value(s, 0) == ReturnCode_t::RETCODE_OK && s.empty());
        }
    }

    std::cout << "[Golden XCDR OK] FINAL(XCDR2 4B / XCDR1 8B), Map(PMAP vs XTypes 1.3 Rule 15), "
                 "APPENDABLE+Optional, PL_CDR2(LC 0/2/5 + Unknown MU), DHEADER ScopedReadLimit, "
                 "and TryConstruct(DISCARD/TRIM/USE_DEFAULT) all passed!\n";
    return 0;
}
