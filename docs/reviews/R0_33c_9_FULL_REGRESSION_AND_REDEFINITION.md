# R0.33c-9 — full source recovery, regression and annotation definition occurrences

Parent a24be1572809bd3a5ab66a07f5ec5f11ed3ed7ce, tree fe9eac3edbb989689ad98be0b9162896a9f31fa0. Owner supplied branch ZIP (SHA256 a0712997dcd4b3ec828486a46781494b00c0ed350e9bb422272f478a9b7cc0ad). All 82 source/build entries (33 headers, 46 executable test sources, 3 build files) match the prior source manifest and actual remote tree. No missing local source/test files. No legacy main, CDR, Actions or Windows package change.

## Standards and implementation
IDL4.2 formal/22-06-02 §7.4.15.4.1 pp79–80 recommends accepting multiple consistent annotation definitions; §7.4.15.4.2 p81 permits annotation application to any IDL construct or sub-construct and discusses any and unknown annotations. Read owner-supplied normative extracted text. Existing XTypes13 orthogonal annotation namespace and IDL exact definition spelling remain; ordinary lookup unchanged.
- Explicit declare_annotation_definition entry point in ScopeRegistry, ScopeSession, ScopeArenaBuilder records each lexical occurrence in the exact local scope, while existing strict declare_annotation rejects duplicate names. Each occurrence has an ordinal; one distinct canonical annotation symbol, no duplicate data node. Repeated occurrence debits shared scope entry quota but not duplicate retained name bytes. ScopeSymbol gains a counter (storage impact not benchmarked); snapshots retain occurrence count.
- SourceAnnotationDefinitionRef is owner-bound via canonical SourceAnnotationRef plus private occurrence ordinal, no wire identity.
- ScopedAnnotationDeclarationBuilder::bind_definition verifies same owner/snapshot/arena/name, ordinal bounds, source order within the canonical symbol and existing resolved schema consistency. First object remains canonical. Prior bind remains compatible as ordinal zero; replaying an already checked ordinal does not increment checked count. Failed validation leaves checked count unchanged. Freeze rejects missing declarations or unchecked occurrences; snapshot retains only canonical pointers. Builder now stores pointer and checked count, copies canonical map on freeze. Existing resolved profile for primitive/string/enum, explicit default and exact name/order comparison retained.
- This is source registration and resolved semantic verification, not a complete parser or complete IDL annotation definition equivalence. Parser must register every occurrence and lower its actual body accurately. No global application-order proof, body-local const/enum/typedef scope, any, unknown annotation syntax or extra annotation site support implied. Local strict spelling and per-symbol binding order are decisions; no claim of a normative C++ API. Remaining applicability and profile audit still required, including alias default and wire issues. No independent review request or full model GO.

## Actual full regression
Baseline owner ZIP clean full CMake configure/build/test: GCC14.2 Release 54/54 and Clang17 ASan/UBSan/LSan 54/54. After changing four headers and two existing regression tests, incremental CMake builds of all targets and full CTest again 54/54 each. Includes 46 executable tests + 8 module contracts/inventory. No source or test exclusions; 0 unexecuted registrations. Existing model allocation failure test reports 97 positions per compiler (2 reserve, 9 define, 57 arena freeze, 8 annotation declaration, 5 new attachment, 4 existing attachment, 6 attachment freeze, 2 default add, 4 default freeze). New occurrence tests cover spelling, lexical shadowing, entry quota, snapshot isolation, occurrence bounds, first/repeat consistency, rejection of skipped/out-of-order definitions, replay not counting as a later definition, retry after inconsistent value and successful final composition. No new allocator-failure sweep for occurrence metadata/catalog yet.
Baseline graph/union targeted libFuzzer 20,000 executions (seed 3309, max_len=256) PASS under ASan/UBSan/LSan. Its source and dependency headers unchanged by this patch; not whole-model fuzzing.
Commands from exact extracted source:
- cmake -S . -B ../gcc -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-Wshadow
- cmake -S . -B ../clang -DXTYPES_BUILD_TESTS=ON -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-Wshadow -O0 -g0 -fsanitize=address,undefined -fno-omit-frame-pointer' '-DCMAKE_CXX_FLAGS_DEBUG=-g0'
- cmake --build ../gcc -j2; ctest --test-dir ../gcc --output-on-failure -j2
- cmake --build ../clang -j2; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir ../clang --output-on-failure -j2
- clang++ -std=c++17 -O1 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -DXTYPES_LIBFUZZER -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer -Iinclude tests/model_property_test.cpp -o ../model-fuzz
- ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ../model-fuzz -runs=20000 -seed=3309 -max_len=256
CMake C++17 target features, strict warnings -Wall -Wextra -Wpedantic -Werror plus -Wshadow. Exit statuses 0.
Actual logs local /tmp/r033c9-full (SHA256):
- gcc-baseline-test.log 4e9a3ca1a353374f1e58c17489b137edc95ca048b853007941715b75cd0d64a3
- clang-baseline-test.log f4da317743bdffa84abcae1dab40d5bc1fbe2f727821a2437766bc1d158597f5
- gcc-test.log 746548b75703d90bcce0ccefcf98db1bce74c64e2ec1d957168bca633c03215c
- clang-test.log a598bbdd3af7a24863f1c1b309ed37687908033d75a6f9a326362efbec518637
- gcc-build.log 15207533262d72945809c22c8abd7ab2faf45df76f21726593686ac591310102
- clang-build.log 262a8ffcb1c076b8c95d4ce1634badc586054ea3741cfea033c80ccf0b63ff70
- fuzz.log 3f57d9aab0f061e44b3e1beaac8b018f92e5eaa927e905838e8f15300f581a59
Final source manifest 82/82 local hashes checked; 76 unchanged and 6 changed. Next R0.33c-10 remaining source application site/alias applicability, complete intended-model gap audit and robustness, then dependent module expansion with actual internal gate. Native MSVC, vendor/wire and independent review not performed. Legacy retirement/parity regression already exercised in full suite; no new differential against frozen main claimed.
