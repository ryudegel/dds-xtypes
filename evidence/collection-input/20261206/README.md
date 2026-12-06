# Collection input validation and bulk extension
Baseline 624cd61b2c2159fcad10a49e90311748c56264b0; pinned common CDR implementation 07fe7c197abe2f221fa7be645e63e7f0f223eca3. Scope, measured costs, rejected optimization and limitations recorded in AGENTS. Tested source blobs:
dd8f386d9eb83cb254f0e5e7a54c0a5db735c1ab  include/smartdds/xtypes/DynamicData.hpp
9e089788ca5156935d77467a691d2f31b9bec57a  include/smartdds/xtypes/PrimitiveCollectionAccess.hpp
831f94e54c3093c7bdbc291b258367afb0700411  tests/standalone_runtime/CMakeLists.txt
c140c38d6001f083fe3303d5de975d97748fb7e0  tests/standalone_runtime/test_collection_input.cpp
f93f62004c4521ea202f9748fb048ca2b52fb987  tests/standalone_runtime/bench_collection_input.cpp
Replay:
```sh
cmake -G Ninja -S tests/standalone_runtime -B build-collections -DXTYPES_COLLECTION_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-collections
ctest --test-dir build-collections -V
# Full standalone smoke: same project with XTYPES_COLLECTION_ONLY=OFF,
# DDS_CDR_SOURCE=/local/dds-cdr; separate GCC Release and Clang ASan/UBSan Debug builds.
# Compare using the same candidate benchmark source against exact old/new header trees:
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Werror -I/path/to/old/include tests/standalone_runtime/bench_collection_input.cpp -o old
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Werror -Iinclude tests/standalone_runtime/bench_collection_input.cpp -o checked
g++ -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Werror -DXT_BULK=1 -Iinclude tests/standalone_runtime/bench_collection_input.cpp -o bulk
# Run three invocations in rotating order with equal affinity; CPU2 used here.
# Check all values outside timing, median of 15 run means per path.
```
Actual GCC Release 2/2, Clang sanitizer 2/2, pure collection 1/1. Raw full archive SHA256 714a5da7568625dbb136975ed4b9ae77d1f929305bfdd72095197f24449d5ff5, not stored in full here. `final-comparison.csv` contains matched collection medians, `scalar-comparison.csv` existing paths. No per-element performance acceptance, no actual DSS/UMAA comparison or collection wire proof. `sequence_clear_append` for bulk measures whole-sequence replacement of existing object, not explicit clear+append; do not claim fresh allocation speed. 
