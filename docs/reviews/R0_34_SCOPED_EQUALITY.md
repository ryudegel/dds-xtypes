# R0.34 declaration-scoped equality and consistency

## R0.34 declaration-scoped equality and consistency (2026-12-09)
- Parent WIP 693dd7cbcc4abaa44dc8a719df9cbbe43a4118c2; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Reused exact 130/130 local parent source/build paths and existing GCC/Clang CMake/Ninja caches. Original owner Library XTypes1.3 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; inspected clauses 7.5.2.4.6/.7, 7.5.2.6.3, 7.5.2.7.4/.7, 7.5.2.8.4 and 7.5.2.9.9; printed pp188,201 visually checked. No 1.4 Beta rules.
- DescriptorComparison no longer treats arena-wide metadata ownership as declaration-local provenance. Inspect relevant type, member, alias-base, collection-element/map-key, discriminator, enum settings, default/range and usage sidecars in compared graph closure; retain conservative Unavailable when relevant unprojected facts exist. Implicit primitive link vs explicit plain primitive with unrelated metadata can compare equal; explicit custom attachment is a definite mismatch. Reuse existing cycle and work-budget engine, no duplicate schema or CDR. General full annotation provenance, contextual schema equality, anonymous collection names, enum/bitmask and other unprojected properties remain open.
- Shared BindingFacade compares known empty enum/non-inheriting empty union builder to any valid frozen type as false (arena publication requires nonempty enum and union). No invalid DynamicType published. Native builder-to-builder extension returns false for different kind/current member count/name, Unsupported for unresolved distinct empty drafts, preserves same-reference identity. Consistency overloads no longer let unsupported construction options mask definite invalid descriptor properties. Unsupported/out-of-resource results preserve output. Both candidate mappings use these same paths. No claim final normative PSM or complete is_consistent.
- Final actual full GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CTest 84/84 each, 15 incremental build tasks each (GCC focused 4, full 2 before tool timeout, resumed 9; Clang full 15); 130/130 exact active source/build closure, 126 valid OBJ and 74 valid link records each, final Ninja no work; no sanitizer diagnostics. Added regression cases to descriptor_comparison_test and binding_mapping_test, no new executable. Manifest docs/reviews/R0_34_SCOPED_EQUALITY_SOURCE_GIT_BLOBS.txt (Git blob 4a1d018dd676ea2086d400cb9235d6ae8307a6a3); report docs/reviews/R0_34_SCOPED_EQUALITY.md.
- NEXT Stage 4–6 remain open: full annotation-aware normative equality/consistency, first generic enum insertion, inherited nonlocal member annotation application, exact Traditional/Modern PSM. Stage 3 source parser/module chronology also partial. No stable/main/CDR/Actions/paid resources/external review/Windows/vendor approval.

## Design and limits
Previous comparator marked any non-null DeclarationMetadata as unavailable even when the relevant type and all its reachable declarations had no retained sidecar facts. Sparse maps are now queried only at relevant declaration sites, with the existing comparison work budget. This removes an unrelated-metadata false Unsupported without treating local source-only facts as known equal. Member-local projection compares only that member and its type; normative member equality additionally compares declaring types. Tests cover independent arenas, same arena/different composition, implicit primitive links, actual custom mismatch, type/member text, alias/sequence/map/union sites, member range and usage. Full annotation-aware equality remains conservative. No change to existing wire/native equality implementation or public ABI. Empty builder comparison to frozen types uses the existing arena invariant: enum and union publication reject missing members. Empty draft vs empty draft native extension remains unsupported except same reference or definite differences. Invalid properties dominate unsupported construction options, while resource and unsupported outcomes retain output; no final standard Boolean API is asserted.

## Evidence
Exact four changed production/test blobs and complete 130-entry candidate manifest verified. Both final repository CMake/Ninja dependency closures contain the same 130 source/build paths; 126 active valid object records, 74 valid link records; no-op dry-runs. GCC focused tests 2/2 then full 84/84, initial full-build invocation stopped by execution time limit after two compile tasks; resumed nine remaining tasks preserving completed OBJ files. Clang ASan/UBSan/LSan full 84/84, no diagnostics. Existing order graph allocation sweeps 151 custom/151 builtin, alias annotation sweeps 151 builtin/108 custom per compiler. No fresh clean build, native Windows, independent reviewer, benchmark or vendor run in this checkpoint.

- GCC focused build SHA256 4f4b36eae78be117cd615eeb8e7f9130e9cabb8c2586822e9bfcd8368a433a28
- GCC interrupted build SHA256 418f19e187722d056ad7431449a169d4b0f6e0ac21f88c8d3f729b2650129452
- GCC resumed build SHA256 04377476277bc2d647680e39eaf8a9c4d8052998d9f008537fc390c50b74da83
- GCC full CTest SHA256 eea2651b6ce6160e0b8634610f8f8dc61b20f9128a2a61d9ab81ac6df0caf529
- Clang build SHA256 d762f013714d0bc1d30e0102c9b44f50aa17845f98e39632f08d70740400d757
- Clang full CTest SHA256 73cf794a4727f3aa9f65d284cbad92e92e9517d1fd0d996ff66453bebc52d1cb

Reproduce on exact checkout using retained isolated build directories:
```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Release
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
