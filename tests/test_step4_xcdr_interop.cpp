#include "smartdds/xtypes/Xcdr1Serializer.hpp"
#include "smartdds/xtypes/Xcdr2Serializer.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace smartdds::xtypes;

    auto& tf = DynamicTypeBuilderFactory::get_instance();
    auto& df = DynamicDataFactory::get_instance();
    auto u8_t  = tf.get_primitive_type(TK_UINT8);
    auto u16_t = tf.get_primitive_type(TK_UINT16);
    auto i32_t = tf.get_primitive_type(TK_INT32);
    auto i64_t = tf.get_primitive_type(TK_INT64);
    auto str_t = tf.create_string_type(64)->build();
    auto seq_i32_t = tf.create_sequence_type(i32_t, 16)->build();
    auto seq_i64_t = tf.create_sequence_type(i64_t, 16)->build();

    // =========================================================================
    // 1. PL_CDR2 Compact LC 0..3 & LC 5/6/7 (NEXTINT reuse) 검증
    // =========================================================================
    {
        TypeDescriptor td;
        td.kind = TK_STRUCTURE;
        td.name = "CompactMutable";
        td.extensibility_kind = ExtensibilityKind::MUTABLE;
        auto b = tf.create_type(td);
        { MemberDescriptor m; m.name = "b1";   m.id = 1; m.type = u8_t;      b->add_member(m); } // LC=0 (1B)
        { MemberDescriptor m; m.name = "b2";   m.id = 2; m.type = u16_t;     b->add_member(m); } // LC=1 (2B)
        { MemberDescriptor m; m.name = "b4";   m.id = 3; m.type = i32_t;     b->add_member(m); } // LC=2 (4B)
        { MemberDescriptor m; m.name = "b8";   m.id = 4; m.type = i64_t;     b->add_member(m); } // LC=3 (8B)
        { MemberDescriptor m; m.name = "text"; m.id = 5; m.type = str_t;     b->add_member(m); } // LC=5 (NEXTINT reused)
        { MemberDescriptor m; m.name = "s32";  m.id = 6; m.type = seq_i32_t; b->add_member(m); } // LC=6 (NEXTINT * 4)
        { MemberDescriptor m; m.name = "s64";  m.id = 7; m.type = seq_i64_t; b->add_member(m); } // LC=7 (NEXTINT * 8)
        auto t = b->build();

        auto tx = df.create_data(t);
        tx->set_uint8_value(1, 0xAB);
        tx->set_uint16_value(2, 0x1234);
        tx->set_int32_value(3, -42);
        tx->set_int64_value(4, 0x0102030405060708LL);
        tx->set_string_value(5, "XCDR2-LC5");

        auto s32 = df.create_data(seq_i32_t);
        s32->append_element(int32_t{10});
        s32->append_element(int32_t{20});
        tx->set_complex_value(6, s32);

        auto s64 = df.create_data(seq_i64_t);
        s64->append_element(int64_t{10000000000LL});
        s64->append_element(int64_t{20000000000LL});
        tx->set_complex_value(7, s64);

        for (Endianness e : {Endianness::LITTLE, Endianness::BIG}) {
            for (WireContext ctx : {WireContext::RTPS_SERIALIZED_PAYLOAD, WireContext::XTYPES_ENC_HEADER}) {
                Xcdr2Buffer wire;
                assert(Xcdr2Serializer::serialize_top_level(*tx, wire, e, ctx) == ReturnCode_t::RETCODE_OK);

                Xcdr2Buffer rx_buf;
                rx_buf.load(wire.bytes());
                auto rx = df.create_data(t);
                assert(Xcdr2Serializer::deserialize_top_level(rx_buf, *rx, ctx) == ReturnCode_t::RETCODE_OK);

                uint8_t v1 = 0; uint16_t v2 = 0; int32_t v3 = 0; int64_t v4 = 0; std::string v5;
                DynamicDataPtr r6, r7;
                assert(rx->get_uint8_value(v1, 1) == ReturnCode_t::RETCODE_OK && v1 == 0xAB);
                assert(rx->get_uint16_value(v2, 2) == ReturnCode_t::RETCODE_OK && v2 == 0x1234);
                assert(rx->get_int32_value(v3, 3) == ReturnCode_t::RETCODE_OK && v3 == -42);
                assert(rx->get_int64_value(v4, 4) == ReturnCode_t::RETCODE_OK && v4 == 0x0102030405060708LL);
                assert(rx->get_string_value(v5, 5) == ReturnCode_t::RETCODE_OK && v5 == "XCDR2-LC5");
                assert(rx->get_complex_value(r6, 6) == ReturnCode_t::RETCODE_OK && r6->elements().size() == 2);
                assert(std::get<int32_t>(r6->elements()[1]) == 20);
                assert(rx->get_complex_value(r7, 7) == ReturnCode_t::RETCODE_OK && r7->elements().size() == 2);
                assert(std::get<int64_t>(r7->elements()[1]) == 20000000000LL);
            }
        }

        // max_size 제한 초과 시 RETCODE_OUT_OF_RESOURCES 반환 확인
        Xcdr2Buffer tiny_buf(Endianness::LITTLE, 16);
        assert(Xcdr2Serializer::serialize_top_level(*tx, tiny_buf) == ReturnCode_t::RETCODE_OUT_OF_RESOURCES);
    }

    // =========================================================================
    // 2. XCDR1 PLAIN_CDR (8-byte alignment) & PL_CDR (Unpadded length + PID_EXTENDED)
    // =========================================================================
    {
        // 2-1. PLAIN_CDR: uint8 + int64 -> XCDR1 aligns int64 to 8 bytes (7 bytes padding)
        TypeDescriptor f_desc;
        f_desc.kind = TK_STRUCTURE;
        f_desc.name = "Align8Struct";
        f_desc.extensibility_kind = ExtensibilityKind::FINAL;
        auto fb = tf.create_type(f_desc);
        { MemberDescriptor m; m.name = "flag"; m.id = 0; m.type = u8_t;  fb->add_member(m); }
        { MemberDescriptor m; m.name = "ts";   m.id = 1; m.type = i64_t; fb->add_member(m); }
        auto f_type = fb->build();

        auto f_tx = df.create_data(f_type);
        f_tx->set_uint8_value(0, 1);
        f_tx->set_int64_value(1, 0x1122334455667788LL);

        Xcdr1Buffer x1_buf;
        assert(Xcdr1Serializer::serialize_top_level(*f_tx, x1_buf, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);
        // 4B encap + 1B u8 + 7B pad + 8B i64 = 20 bytes (XCDR2 would be 4 + 1 + 3 + 8 = 16 bytes)
        assert(x1_buf.size() == 20);

        Xcdr1Buffer x1_rx_buf;
        x1_rx_buf.load(x1_buf.bytes());
        auto f_rx = df.create_data(f_type);
        assert(Xcdr1Serializer::deserialize_top_level(x1_rx_buf, *f_rx) == ReturnCode_t::RETCODE_OK);
        int64_t ts_out = 0;
        assert(f_rx->get_int64_value(ts_out, 1) == ReturnCode_t::RETCODE_OK && ts_out == 0x1122334455667788LL);
    }

    {
        // 2-2. PL_CDR: Short PID (10) + Extended PID (0x00010005 > 0x3F00) + Unpadded string length
        TypeDescriptor m_v2_desc;
        m_v2_desc.kind = TK_STRUCTURE;
        m_v2_desc.name = "PlCdrMutable";
        m_v2_desc.extensibility_kind = ExtensibilityKind::MUTABLE;
        auto b2 = tf.create_type(m_v2_desc);
        { MemberDescriptor m; m.name = "name";   m.id = 10;          m.type = str_t; b2->add_member(m); }
        { MemberDescriptor m; m.name = "big_id"; m.id = 0x00010005u; m.type = i32_t; b2->add_member(m); }
        { MemberDescriptor m; m.name = "extra";  m.id = 99;          m.type = i32_t; b2->add_member(m); }
        auto t_v2 = b2->build();

        TypeDescriptor m_v1_desc = m_v2_desc;
        auto b1 = tf.create_type(m_v1_desc);
        { MemberDescriptor m; m.name = "name";   m.id = 10;          m.type = str_t; b1->add_member(m); }
        { MemberDescriptor m; m.name = "big_id"; m.id = 0x00010005u; m.type = i32_t; b1->add_member(m); }
        auto t_v1 = b1->build();

        auto tx = df.create_data(t_v2);
        tx->set_string_value(10, "A"); // 4B len + 2B "A\0" = 6B exact_len (+ 2B alignment pad to 4B)
        tx->set_int32_value(0x00010005u, 777);
        tx->set_int32_value(99, 12345);

        Xcdr1Buffer wire;
        assert(Xcdr1Serializer::serialize_top_level(*tx, wire, Endianness::LITTLE) == ReturnCode_t::RETCODE_OK);

        // Check exact unpadded length=6 in first short parameter header (offset 6..7)
        const uint16_t first_len = static_cast<uint16_t>(wire.bytes()[6] | (wire.bytes()[7] << 8));
        assert(first_len == 6);

        // Deserialize v2 wire into v1 reader (skips unknown member 99)
        Xcdr1Buffer rx_buf;
        rx_buf.load(wire.bytes());
        auto rx = df.create_data(t_v1);
        assert(Xcdr1Serializer::deserialize_top_level(rx_buf, *rx) == ReturnCode_t::RETCODE_OK);

        std::string s_out;
        int32_t big_out = 0;
        assert(rx->get_string_value(s_out, 10) == ReturnCode_t::RETCODE_OK && s_out == "A");
        assert(rx->get_int32_value(big_out, 0x00010005u) == ReturnCode_t::RETCODE_OK && big_out == 777);
    }

    std::cout << "[Step 4 OK] PL_CDR2 LC 0..7, WireContext, max_size guard, XCDR1 PLAIN_CDR(8B align) & PL_CDR(exact len + PID_EXTENDED) all passed!\n";
    return 0;
}
