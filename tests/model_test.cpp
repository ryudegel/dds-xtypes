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
    wide.reset(); seq.reset();
    check(arr->element()->element()->kind()==Kind::String16);
}
