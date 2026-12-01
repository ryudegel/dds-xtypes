#pragma once

#include "DynamicData.hpp"
#include "DynamicType.hpp"
#include "TypeRegistry.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.6.5 & Annex E: Built-in Types
//   - DDS::String      (@appendable struct _String { string value; };)
//   - DDS::KeyedString (@appendable struct KeyedString { @key string key; string value; };)
//   - DDS::Bytes       (@appendable struct Bytes { sequence<octet> value; };)
//   - DDS::KeyedBytes  (@appendable struct KeyedBytes { @key string key; sequence<octet> value; };)
// -----------------------------------------------------------------------------
class BuiltinTypes {
public:
    static DynamicTypePtr string_type() {
        static DynamicTypePtr cached = [] {
            auto& f = DynamicTypeBuilderFactory::get_instance();
            auto str_t = f.create_string_type(BOUND_UNLIMITED)->build();

            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = "DDS::String";
            td.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto b = f.create_type(td);

            MemberDescriptor m;
            m.name = "value";
            m.id = 0;
            m.type = str_t;
            b->add_member(m);
            return b->build();
        }();
        return cached;
    }

    static DynamicTypePtr keyed_string_type() {
        static DynamicTypePtr cached = [] {
            auto& f = DynamicTypeBuilderFactory::get_instance();
            auto str_t = f.create_string_type(BOUND_UNLIMITED)->build();

            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = "DDS::KeyedString";
            td.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto b = f.create_type(td);

            MemberDescriptor mk;
            mk.name = "key";
            mk.id = 0;
            mk.type = str_t;
            mk.is_key = true;
            b->add_member(mk);

            MemberDescriptor mv;
            mv.name = "value";
            mv.id = 1;
            mv.type = str_t;
            b->add_member(mv);
            return b->build();
        }();
        return cached;
    }

    static DynamicTypePtr bytes_type() {
        static DynamicTypePtr cached = [] {
            auto& f = DynamicTypeBuilderFactory::get_instance();
            auto byte_t = f.get_primitive_type(TK_BYTE);
            auto seq_t = f.create_sequence_type(byte_t, BOUND_UNLIMITED)->build();

            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = "DDS::Bytes";
            td.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto b = f.create_type(td);

            MemberDescriptor m;
            m.name = "value";
            m.id = 0;
            m.type = seq_t;
            b->add_member(m);
            return b->build();
        }();
        return cached;
    }

    static DynamicTypePtr keyed_bytes_type() {
        static DynamicTypePtr cached = [] {
            auto& f = DynamicTypeBuilderFactory::get_instance();
            auto str_t = f.create_string_type(BOUND_UNLIMITED)->build();
            auto byte_t = f.get_primitive_type(TK_BYTE);
            auto seq_t = f.create_sequence_type(byte_t, BOUND_UNLIMITED)->build();

            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = "DDS::KeyedBytes";
            td.extensibility_kind = ExtensibilityKind::APPENDABLE;
            auto b = f.create_type(td);

            MemberDescriptor mk;
            mk.name = "key";
            mk.id = 0;
            mk.type = str_t;
            mk.is_key = true;
            b->add_member(mk);

            MemberDescriptor mv;
            mv.name = "value";
            mv.id = 1;
            mv.type = seq_t;
            b->add_member(mv);
            return b->build();
        }();
        return cached;
    }

    // Clause 7.6.5: Automatically register all 4 built-in types on participant enable
    static void register_all(TypeRegistry& registry) {
        registry.register_type(string_type());
        registry.register_type(keyed_string_type());
        registry.register_type(bytes_type());
        registry.register_type(keyed_bytes_type());
    }

    // Convenience sample constructors
    static DynamicDataPtr create_string_sample(const std::string& value) {
        auto d = DynamicDataFactory::get_instance().create_data(string_type());
        d->set_string_value(0, value);
        return d;
    }

    static DynamicDataPtr create_keyed_string_sample(const std::string& key,
                                                     const std::string& value) {
        auto d = DynamicDataFactory::get_instance().create_data(keyed_string_type());
        d->set_string_value(0, key);
        d->set_string_value(1, value);
        return d;
    }

    static DynamicDataPtr create_bytes_sample(const std::vector<uint8_t>& payload) {
        auto d = DynamicDataFactory::get_instance().create_data(bytes_type());
        DynamicTypeMemberPtr m;
        bytes_type()->get_member(m, 0);
        auto seq = DynamicDataFactory::get_instance().create_data(m->descriptor().type);
        for (uint8_t b : payload) seq->append_element(b);
        d->set_complex_value(0, seq);
        return d;
    }

    static DynamicDataPtr create_keyed_bytes_sample(const std::string& key,
                                                    const std::vector<uint8_t>& payload) {
        auto d = DynamicDataFactory::get_instance().create_data(keyed_bytes_type());
        d->set_string_value(0, key);
        DynamicTypeMemberPtr m;
        keyed_bytes_type()->get_member(m, 1);
        auto seq = DynamicDataFactory::get_instance().create_data(m->descriptor().type);
        for (uint8_t b : payload) seq->append_element(b);
        d->set_complex_value(1, seq);
        return d;
    }
};

} // namespace smartdds::xtypes
