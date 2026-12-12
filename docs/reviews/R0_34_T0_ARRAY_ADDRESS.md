# T0 fixed-array address contract / T3 range cap regression

Parent 8f07192bfd4f39b03d1094c6cb0f80402804ba8b, code/test candidate tree 914ef858cd2bb4dfe8ce36163f7c294df3a11002. Owner clarified accidental T4 completion criteria request: no new T4 scope, gate or priority change. Continue existing SOLID contract-first multi-module plan.

## Implementation and boundaries
- TypeView owns ArrayIndexLayout, independent of DynamicData/Builder/PSM/CDR. It retains original TypeRef and resolved array snapshot, reuses ArraySpec::array_extent for checked uint64 product, bounds rank traversal and caller-supplied element cap. FlatIndex is distinct from MemberId/SlotIndex. IDL order (first dimension slowest, last fastest) maps coordinates to flat address and back. No allocation proportional to element count, no new model, and no published API change. Coordinates allocates only rank-sized output after budget check. A 64-bit internal extent does not imply support for allocating or exposing that number of elements through public PSM or wire. Runtime sample indices, sequence/string/map addressing, actual value storage and loan still open.
- Owner DDS-XTypes 1.3 formal/2020-02-04, printed p.139 array object serialization order and §7.5.2.11.1 p.205–206 distinguish flattened array order, runtime collection/index mapping and sample indices from declared member order. Existing local text extracted from owner PDF used; no new wire or profile claim.
- T3 independently extends previous sidecar cap tests with map key/value numeric ranges only: cap 1 rejects two sites, cap 2 accepts and both typed values match, no custom or builtin text sidecar. No import implementation change this batch.
- Integration: Complete array {2,3,4} and TypeGraphDraft copy both consume same new layout; extent 24, rank 3, Int32 element, last index 23, flat 17 -> {1,1,1}. This is TypeObject semantic import integration, not actual wire encode/decode.

## Actual verification
- Reused local source workspace from preceding checkpoint; all 4 edited files' baseline hashes match remote parent, and final changed blobs match remote candidate exactly. Full latest local tree including documents not reconstructed/rehashed this session.
- GCC 14.2 and Clang 17 each fresh direct compile/run tests/type_view_test.cpp, -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude: PASS 1/1 each. 2x3 all coordinates, alias identity/foreign snapshot, type mismatch, bad rank/coordinate/flat, cap/steps, 2^32 extent and uint64 overflow.
- GCC 14.2 fresh direct compile/run tests/type_object_import_test.cpp same flags: PASS 1/1, including previous GCC import verification that timed out and new range-only cap fixture. This is strict direct compilation, not Release CMake target.
- Clang 17 fresh binding_internal_tests/type_object_metadata_copy_test.cpp with same flags plus -fsanitize=address,undefined -fno-omit-frame-pointer; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1: PASS 1/1, no sanitizer diagnostics.
- CMake incremental build type_view_isolated_consumer and fresh CTest 1/1 PASS; 13/13 dependency/inventory CTest scripts PASS.
- Changed blobs: 0cf0e34c02fefad8b1654e09d0fb77312d16899a TypeView.hpp; 2755cbbae9a21da9949fd37de44a1578260ff2a4 tests/type_view_test.cpp; 9d646b7a56de7c69a96996a63469126f715afb39 binding_internal_tests/type_object_metadata_copy_test.cpp; ec9b6602d2cdc896b7151c531270ff7463ab6de0 tests/type_object_import_test.cpp.
- Whole current 107-test regression, all downstream consumers, install, native Windows, vendor, performance and independent reviews not rerun. No CDR, public PSM, main/stable changes or manual Actions. No parallel agent execution. T0 remains OPEN; T1 not started.

## NEXT
Continue existing T0/T1 entry contracts: sequence/string/map sample addresses and value/loan state, Unknown initialization policy, native/import common publication/failure evidence and draft DAG; relevant subset then T1 scalar/structure. Independently progress T2/T3/T4 only where existing stable contracts allow; no new T4 criteria or priority. Preserve full stage/release gates.
