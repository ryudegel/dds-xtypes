#include <dds/xtypes/detail/TypeNode.hpp>
#include <cstdlib>
#include <iostream>
#include <type_traits>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "model check failed\n"; std::exit(1); } }
template<class E, class F> void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    check(false);
}
int main() {
    static_assert(!std::is_copy_assignable_v<TypeNode>);
    static_assert(std::is_const_v<TypeNode::Ref::element_type>);
    static_assert(static_cast<unsigned>(Kind::Int8) == 0x0C);
    static_assert(static_cast<unsigned>(Kind::UInt8) == 0x0D);
    for (unsigned i=0; i<256; ++i) {
        const auto k = static_cast<Kind>(i);
        if ((i>=1 && i<=13) || i==16 || i==17) {
            auto p=TypeNode::primitive(k);
            check(p->kind()==k && p->bounds().empty() && !p->element());
        } else rejects<std::invalid_argument>([&]{ TypeNode::primitive(k); });
    }
    auto narrow=TypeNode::string(Kind::String8);
    auto wide=TypeNode::string(Kind::String16, 256);
    check(narrow->bounds().at(0)==0 && narrow->element()->kind()==Kind::Char8);
    check(wide->bounds().at(0)==256 && wide->element()->kind()==Kind::Char16);
    rejects<std::invalid_argument>([]{ TypeNode::string(Kind::Byte); });
    auto seq=TypeNode::sequence(wide, 65536);
    check(seq->element()==wide && seq->bounds().at(0)==65536);
    check(TypeNode::sequence(wide)->bounds().at(0)==0);
    rejects<std::invalid_argument>([]{ TypeNode::sequence({}); });
    std::vector<std::uint32_t> dims{3,4,5};
    auto arr=TypeNode::array(seq, dims);
    dims[0]=0;
    check(arr->element()==seq && arr->array_extent()==60 && arr->bounds()[0]==3);
    rejects<std::invalid_argument>([&]{ TypeNode::array({}, {1}); });
    rejects<std::invalid_argument>([&]{ TypeNode::array(seq, {}); });
    rejects<std::invalid_argument>([&]{ TypeNode::array(seq, {1,0}); });
    rejects<std::overflow_error>([&]{ TypeNode::array(seq, {0xffffffffu,0xffffffffu,2})->array_extent(); });
    rejects<std::logic_error>([&]{ seq->array_extent(); });
    auto integer = TypeNode::primitive(Kind::UInt64);
    auto a = TypeNode::alias("A", integer);
    auto b = TypeNode::alias("B", a);
    check(b->base() == a && TypeNode::resolve_alias(b) == integer && b->name() == "B");
    check(!TypeNode::resolve_alias({}));
    rejects<std::invalid_argument>([&]{ TypeNode::alias("", a); });
    rejects<std::invalid_argument>([]{ TypeNode::alias("A", {}); });
    auto map = TypeNode::map(b, seq, 32);
    check(map->key() == b && map->element() == seq && map->bounds().at(0) == 32);
    check(TypeNode::map(wide, seq)->bounds().at(0) == 0);
    for (unsigned i = 1; i <= 17; ++i) {
        const auto k = static_cast<Kind>(i);
        if (!is_primitive(k)) continue;
        const bool allowed = (i >= 3 && i <= 8) || i == 12 || i == 13;
        const auto key = TypeNode::primitive(k);
        if (allowed) check(TypeNode::map(key, seq)->key() == key);
        else rejects<std::invalid_argument>([&]{ TypeNode::map(key, seq); });
    }
    rejects<std::invalid_argument>([&]{ TypeNode::map({}, seq); });
    rejects<std::invalid_argument>([&]{ TypeNode::map(b, {}); });
    rejects<std::invalid_argument>([&]{ TypeNode::map(TypeNode::alias("Bad", seq), seq); });
    constexpr auto fin = Extensibility::Final;
    constexpr auto app = Extensibility::Appendable;
    std::vector<EnumLiteral> literals{{"ONE", 1}, {"NEG", -2, true}, {"ZERO", 0}};
    auto en = TypeNode::enumeration("E", 32, app, literals);
    literals[0].value = 9;
    check(en->name() == "E" && en->bit_bound() == 32 && en->extensibility() == app);
    check(en->literals()[0].value == 1 && en->literals()[1].is_default);
    check(TypeNode::enumeration("E", 1, fin, {{"A", 0}})->bit_bound() == 1);
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 0, fin, literals); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 33, fin, literals); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("", 32, fin, literals); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 32, fin, {}); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 32, fin, {{"A", 1}, {"A", 2}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 32, fin, {{"A", 1}, {"B", 1}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 32, fin, {{"A", 1, true}, {"B", 2, true}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::enumeration("E", 32, fin, {{"", 1}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::map(en, seq); });
    std::vector<BitFlag> flags{{"HIGH", 63}, {"LOW", 0}, {"MID", 17}};
    auto mask = TypeNode::bitmask("M", 64, fin, flags);
    flags[0].position = 1;
    check(mask->bit_bound() == 64 && mask->flags()[0].position == 63);
    check(TypeNode::bitmask("Empty", 1, app, {})->flags().empty());
    rejects<std::invalid_argument>([&]{ TypeNode::bitmask("M", 0, fin, {}); });
    rejects<std::invalid_argument>([&]{ TypeNode::bitmask("M", 65, fin, {}); });
    rejects<std::invalid_argument>([&]{ TypeNode::bitmask("M", 64, fin, {{"X", 64}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::bitmask("M", 64, fin, {{"X", 1}, {"Y", 1}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::bitmask("M", 64, fin, {{"X", 1}, {"X", 2}}); });
    rejects<std::invalid_argument>([&]{ TypeNode::bitmask("M", 64, static_cast<Extensibility>(9), {}); });
    wide.reset(); seq.reset();
    check(arr->element()->element()->kind()==Kind::String16);
}
