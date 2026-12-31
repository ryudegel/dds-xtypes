#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    if (argc != 2) return 2;
    const auto root = fs::absolute(argv[1]);
    if (!fs::create_directory(root)) return 2; // Never reuse a caller's files.
    fs::create_directory(root / "sub");
    const auto a = root / "sub/one.idl", b = root / "two.idl";
    std::ofstream(a) << R"IDL(
#ifndef ONE
#define ONE
#include "two.idl"
// struct Hidden {};
module A {
    struct Node;
    typedef map<long,sequence<short,4> > Map, Matrix[2];
    const string S = "struct Fake {};";
    /* enum Other { X }; */
    @nested struct Leaf { long value; };
};
#endif
)IDL";
    std::ofstream(b) << "module A { struct Node { long x; }; }; module B { struct Leaf {}; };";
    dds::xtypes::frontend::IdlTypeIndex index;
    if (!index.set_root_directory(root) || index.find_file("A::Node") != b ||
        index.find_file("::A::Leaf") != a || index.find_file("B::Leaf") != b ||
        index.find_file("A::Map") != a || index.find_file("A::Matrix") != a ||
        index.find_file("A::Fake") || index.find_file("A::Other") ||
        index.find_file("Hidden") || index.find_file("Leaf")) return 3;
    std::ofstream(b) << "module A { struct Leaf {}; };";
    if (index.set_root_directory(root) || index.find_file("A::Node") != b) return 4;
    std::ofstream(b) << "module A { /*";
    if (index.set_root_directory(root) || index.find_file("A::Leaf") != a) return 5;
    fs::remove(b);
    if (!index.set_root_directory(root) || index.find_file("A::Node")) return 6;
    fs::remove(a);
    fs::remove(root / "sub");
    fs::remove(root);
    if (index.set_root_directory(root) || index.find_file("A::Leaf") != a) return 7;
    std::cout << "PASS\n";
}
