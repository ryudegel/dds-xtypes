# 2026-12-06 checkpoint R0.1
Scope: clean redesign, initial independent internal model; phase 0/1 started, not complete. Legacy main retained; no DSS work. CDR integration not started.
Implemented: immutable TypeNode, 15 primitive kinds, narrow/wide string, bounded/unbounded sequence, multidimensional arrays, input shape checks and checked uint64 extent for storage planning. Extent overflow is a local resource issue, not rejection of type definition. No alias, map, named type, recursive type, flags or public DynamicType API yet.
Actual local Linux results: GCC 14.2 Release -Wall -Wextra -Wpedantic -Werror 1/1 CTest PASS; Clang 17 Debug same warnings with -fsanitize=address,undefined -fno-omit-frame-pointer 1/1 PASS. Test uses runtime checks even with NDEBUG; includes all octet kind tags, invalid arguments, immutable dimension copy and reference lifetime, large bound and extent overflow. No Windows/ARM/native BE, performance, CDR, parser or vendor execution.
Exact tested git blobs:
- CMakeLists.txt 2085fe191ea02fc0dba992ef8b172b7bf1026b14
- include/dds/xtypes/detail/TypeNode.hpp 2ddd383ef7c07c32711196821d05efd35ba33e83
- tests/model_test.cpp c1ee6ddf3f9b696b76bea0f342e05bf786fcbf15
Reproduce with README command and separately -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer".
Next: pin vendor reference revisions, complete detailed model requirements, design graph ownership and recursion, semantic metadata (alias, collection flags, map, enum/bitmask/bitset, member IDs, annotations, extensibility, aggregates), independent positive/negative tests. Audit model/API before DynamicData and CDR binding. Track official versions for XML/JSON/IDL/mappings.
No Actions or external publication. No full standard conformance claim.

# 2026-12-06 checkpoint R0.2
Phase 1 still partial. Alias chains, portable Map keys, Enum literals and Bitmask flag metadata implemented. Enum preserves order, explicit default marker, uniqueness and bit_bound 1..32; range of each literal relative to bound/holder width and implicit default resolution still open. Bitmask supports sparse positions 0..63 and bound 1..64, including unnamed reserved bits. FINAL/APPENDABLE explicitly stored for enumerated types only. Map accepts eight integer types and narrow/wide strings after alias resolution; retains declared key alias; other key types deliberately unsupported (7.2.2.4.3). No data values, hashing, wire codec, complete annotation/identifier validation or namespace semantics.
Local R0.2 actual GCC 14.2 Release 1/1 CTest and Clang 17 Debug ASan/UBSan 1/1 PASS; no warning errors. Includes R0.1 tests and map key classification, missing refs, enum uniqueness/order/default marker/bounds, sparse bit 63, invalid positions/duplicates/extensibility, copy isolation. Exact tested blobs:
- include/dds/xtypes/detail/TypeNode.hpp 64ce9722e95f3cb492aa464979455224ef13bbcc
- tests/model_test.cpp 8efd1c5040793ec45d024ee221dba01edc4661c4
- CMakeLists.txt unchanged 2085fe191ea02fc0dba992ef8b172b7bf1026b14
Reference source revisions documented in VENDOR_REFERENCES.md. No vendor runtime tests or source imports. PDF text consulted; page screenshot failed. Native Windows, resource-limit/deep graph tests, performance and full conformance remain open. No CDR/DSS change, Actions or external publication.
NEXT: replace provisional shared_ptr DAG storage with validated graph design (see ARCHITECTURE.md) before recursive aggregates; review enum bound/default semantics and fix metadata storage overhead, then Struct/Union/member IDs/annotations/Bitset. No public API stability guarantee.

# 2026-12-06 checkpoint R0.3
Phase 1 partial. Implemented dependency-only TypeGraph and builder, immutable snapshots, reserved forward references, explicit node/edge count budgets, iterative inline cycle detection and SCC partition. Old TypeNode payload remains unchanged until graph-backed migration; no public DynamicType API, recursive DDS type validation, Structure/Union, TypeObject identity, or CDR integration. SCC local component labels are not canonical wire identities. Graph algorithms are O(V+E); no throughput/RSS benchmark. Native Windows pending.
Actual Linux GCC 14.2 Release 2/2 CTest PASS (reported total 0.02s); Clang 17 Debug ASan/UBSan, ASAN_OPTIONS=detect_leaks=1 2/2 PASS (0.35s). Both -Wall -Wextra -Wpedantic -Werror. Existing R0.2 regression retained. New test covers builder errors (unresolved/missing reference, invalid kind, duplicate definition, node/edge limits), snapshot isolation, mixed inline/indirect cycles and self-loop, all 512 three-vertex directed graphs checked by independent Floyd-Warshall reachability oracle, and 100000-node forward chain with indirect back-edge. Times are test runtime, not benchmarks. Exact local tested Git blobs:
- include/dds/xtypes/detail/TypeGraph.hpp 969ded29578ee1a48098c6c9c6275e071915d6e1
- tests/graph_test.cpp f1e4bc297db16732de83b49ed37d9b75c55eabc1
- CMakeLists.txt 84b4040b510f317c0528300f6284dbcfa4d7aafc
- unchanged TypeNode.hpp 64ce9722e95f3cb492aa464979455224ef13bbcc, model_test.cpp 8efd1c5040793ec45d024ee221dba01edc4661c4.
NEXT: graph-backed kind-specific payload migration and semantic validation; Struct/Union/member IDs, inherited member collision checks, bitset, annotations and enum bound/default audit. Need verify exact standard recursive type legality, map/alias semantics and discriminator ID profile; vendor source comparison still partial. No new vendor runtime, CDR/DSS changes, Actions or external publication.
