#include <smartdds/xtypes/PrimitiveCollectionAccess.hpp>
#include <array>
#include <iostream>
#include <stdexcept>
namespace xt = smartdds::xtypes;
using R = xt::ReturnCode_t;
using V = xt::DynamicData::ValueVariant;
void check(bool b, const char* message) { if (!b) throw std::runtime_error(message); }
xt::DynamicDataPtr data(const xt::DynamicTypeBuilderPtr& b) {
    check(bool(b), "builder"); auto d = xt::DynamicDataFactory::get_instance().create_data(b->build());
    check(bool(d), "instance"); return d;
}
void equal_at(const xt::DynamicData& d, uint32_t i, const V& v) {
    V out; check(d.get_element(i, out) == R::RETCODE_OK && out == v, "element mismatch");
}
int main() { try {
    auto& f = xt::DynamicTypeBuilderFactory::get_instance();
    const auto u64 = f.get_primitive_type(xt::TK_UINT64);
    const auto text = f.create_string_type(3)->build();
    const uint64_t large = 0xf123456789abcdefull;
    auto seq = data(f.create_sequence_type(u64, 2));
    check(seq->append_element(std::string("bad")) == R::RETCODE_BAD_PARAMETER && seq->elements().empty(), "bad append");
    check(seq->append_element(large) == R::RETCODE_OK, "valid append");
    check(seq->set_element(0, int64_t{-1}) == R::RETCODE_BAD_PARAMETER, "wrong signedness");
    check(seq->set_element(1, uint32_t{3}) == R::RETCODE_BAD_PARAMETER && seq->elements().size() == 1, "bad extending set");
    equal_at(*seq, 0, large);
    check(seq->set_element(1, uint64_t{7}) == R::RETCODE_OK, "valid extending set");
    check(seq->append_element(large) == R::RETCODE_OUT_OF_RESOURCES, "sequence bound");
    check(seq->set_element(2, large) == R::RETCODE_OUT_OF_RESOURCES, "sequence set bound");
    equal_at(*seq, 1, uint64_t{7});
    auto arr = data(f.create_array_type(u64, {2, 2}));
    check(arr->elements().size() == 4 && arr->set_element(3, large) == R::RETCODE_OK, "array extent");
    check(arr->set_element(3, double{1}) == R::RETCODE_BAD_PARAMETER, "array tag");
    check(arr->set_element(4, large) == R::RETCODE_BAD_PARAMETER, "array range");
    equal_at(*arr, 3, large);
    auto strings = data(f.create_sequence_type(text, 2));
    check(strings->append_element(std::string("abc")) == R::RETCODE_OK, "string append");
    check(strings->append_element(std::string("abcd")) == R::RETCODE_BAD_PARAMETER, "string bound append");
    check(strings->set_element(0, std::string("abcd")) == R::RETCODE_BAD_PARAMETER, "string bound set");
    equal_at(*strings, 0, std::string("abc"));
    auto wide = data(f.create_array_type(f.create_wstring_type(2)->build(), {1}));
    check(wide->set_element(0, std::u16string(u"한글")) == R::RETCODE_OK, "wstring set");
    check(wide->set_element(0, std::u16string(u"한글A")) == R::RETCODE_BAD_PARAMETER, "wstring bound");
    equal_at(*wide, 0, std::u16string(u"한글"));
    auto map = data(f.create_map_type(text, u64, 1));
    check(map->put_map_entry(std::string("long"), large) == R::RETCODE_BAD_PARAMETER && map->map_entries().empty(), "map key bound");
    check(map->put_map_entry(uint32_t{1}, large) == R::RETCODE_BAD_PARAMETER, "map key tag");
    check(map->put_map_entry(std::string("key"), large) == R::RETCODE_OK, "map insert");
    check(map->put_map_entry(std::string("key"), std::string("bad")) == R::RETCODE_BAD_PARAMETER, "map update tag");
    V out; check(map->find_map_entry(std::string("key"), out) == R::RETCODE_OK && out == V(large), "map preserved");
    check(map->put_map_entry(std::string("new"), large) == R::RETCODE_OUT_OF_RESOURCES, "map count bound");
    check(map->put_map_entry(std::string("key"), uint64_t{8}) == R::RETCODE_OK && map->map_entries().size() == 1, "map update at capacity");
    xt::TypeDescriptor alias; alias.kind = xt::TK_ALIAS; alias.name = "Counter"; alias.base_type = u64;
    auto alias_seq = data(f.create_sequence_type(f.create_type(alias)->build(), 1));
    check(alias_seq->append_element(int64_t{1}) == R::RETCODE_BAD_PARAMETER, "alias tag");
    check(alias_seq->append_element(large) == R::RETCODE_OK, "alias value");
    equal_at(*alias_seq, 0, large);
    // Check every currently represented primitive storage alternative.
    const std::array<std::pair<xt::TypeKind,V>,15> primitives{{
        {xt::TK_BOOLEAN,true},{xt::TK_BYTE,uint8_t{1}},{xt::TK_INT8,int8_t{-1}},
        {xt::TK_UINT8,uint8_t{1}},{xt::TK_INT16,int16_t{-1}},{xt::TK_UINT16,uint16_t{1}},
        {xt::TK_INT32,int32_t{-1}},{xt::TK_UINT32,uint32_t{1}},{xt::TK_INT64,int64_t{-1}},
        {xt::TK_UINT64,large},{xt::TK_FLOAT32,float{1.5f}},{xt::TK_FLOAT64,double{1.5}},
        {xt::TK_FLOAT128,static_cast<long double>(1.5)},{xt::TK_CHAR8,'A'},{xt::TK_CHAR16,u'A'}
    }};
    for (const auto& kv : primitives) {
        auto d = data(f.create_sequence_type(f.get_primitive_type(kv.first), 2));
        check(d->append_element(kv.second) == R::RETCODE_OK, "primitive tag");
        check(d->set_element(0, std::monostate{}) == R::RETCODE_BAD_PARAMETER, "primitive wrong tag");
        equal_at(*d, 0, kv.second);
        std::visit([&](const auto& v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_arithmetic_v<T>) {
                check(xt::PrimitiveCollectionAccess::set_values(*d, std::vector<T>{v,v}) == R::RETCODE_OK, "bulk primitive");
                equal_at(*d, 1, kv.second);
            }
        }, kv.second);
    }
    using Access = xt::PrimitiveCollectionAccess;
    check(Access::set_values(*seq, std::vector<uint64_t>{large, 8}) == R::RETCODE_OK, "bulk sequence");
    check(Access::set_values(*seq, std::vector<uint32_t>{3}) == R::RETCODE_BAD_PARAMETER, "bulk wrong type");
    check(Access::set_values(*seq, std::vector<uint64_t>{1,2,3}) == R::RETCODE_OUT_OF_RESOURCES, "bulk bound");
    equal_at(*seq, 0, large); equal_at(*seq, 1, uint64_t{8});
    check(Access::set_values(*seq, std::vector<uint64_t>{}) == R::RETCODE_OK && seq->elements().empty(), "bulk empty");
    check(Access::set_values(*arr, std::vector<uint64_t>{1,2,3,large}) == R::RETCODE_OK, "bulk array");
    check(Access::set_values(*arr, std::vector<uint64_t>{1,2,3}) == R::RETCODE_BAD_PARAMETER, "bulk array length");
    equal_at(*arr, 3, large);
    check(Access::set_values(*alias_seq, std::vector<uint64_t>{large}) == R::RETCODE_OK, "bulk alias");
    check(Access::set_values(*map, std::vector<uint64_t>{1}) == R::RETCODE_PRECONDITION_NOT_MET, "bulk map");
    auto booleans = data(f.create_sequence_type(f.get_primitive_type(xt::TK_BOOLEAN), 3));
    check(Access::set_values(*booleans, std::vector<bool>{true,false,true}) == R::RETCODE_OK, "bulk bool");
    equal_at(*booleans, 1, false);
    auto large_seq = data(f.create_sequence_type(f.get_primitive_type(xt::TK_UINT32), 262144));
    std::vector<uint32_t> values(262144);
    for (size_t i=0;i<values.size();++i) values[i]=static_cast<uint32_t>(i*17);
    check(Access::set_values(*large_seq, values) == R::RETCODE_OK, "bulk 1MiB");
    for (size_t i=0;i<values.size();++i) check(std::get<uint32_t>(large_seq->elements()[i])==values[i], "bulk values");
    std::cout << "PASS collection scalar/string validation, bulk input and preserved values\n";
    return 0;
} catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; } }
