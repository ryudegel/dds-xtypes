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
