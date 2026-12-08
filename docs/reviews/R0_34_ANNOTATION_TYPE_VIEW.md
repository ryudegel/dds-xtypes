# R0.34-AnnotationTypeView — recoverable native annotation declaration view/editor

Parent f03de90b3713c2b6268342fdb27c27e1c596e991, tree 5a7e524241fc00efb178ed236c639780d15b55df. Previous attempted annotation multi-root implementation was not committed; local runtime/source/build directories were lost. Direct git ls-remote failed DNS resolution; GitHub connector works. Re-extracted original owner-provided R0.34 baseline source ZIP without overwriting any recoverable source, restored Annotation.hpp by exact upstream delta and current CMake module inventory, and verified actual hashes of 18-file tested closure. Remaining local source is stale; do not build all modules or claim it matches upstream until synchronized. Remote candidate manifest generated from verified parent manifest plus three tested delta blobs, not full local-tree verification.

## Scope
OMG DDS-XTypes 1.3 formal/2020-02-04 §7.2.2.6, Table 51, §7.5.2.7.3/5/6, Table 55, official text https://www.omg.org/spec/DDS-XTypes/1.3/PDF inspected; screenshot index204 unavailable. AnnotationParameter already stores name, node and optional explicit typed default. Existing declaration validates permitted types and defaults. Native view/editor preserves this one source of truth; no duplicate arena, no fake structure or MemberId. Standard annotation type is an aggregated-type member case; existing declaration has no MemberId, so this is not complete normative MemberDescriptor. Cross-arena import, lexical formatting and public TypeRef/BindingFacade mapping remain open.

## Implementation
AnnotationTypeView.hpp: owning immutable declaration view and member view, kind/name/count, exact resolved-name and index query, owning arena and parameter node, explicit/implicit typed default. Member view holds old declaration even after editor changes. Same-arena AnnotationTypeBuilder validates and publishes new immutable declaration only on success; copy, insertion at clamped index, set/clear default, early explicit value validation, existing resource checks and safe clone_annotation_value. Wrong arena rejected rather than silently matching foreign NodeId. Native editor has no separate persistent parameter vector; copying per edit is correctness-first, unbenchmarked. Native name matching exact. No public C++ mappings, standard equality, ID assignment or multi-root publication. Add new independent test/header to annotations module.

## Actual evidence
GCC14.2 Release and Clang17 Debug with ASan/UBSan/LSan, exact CMake strict-warning targets annotation_test and annotation_type_view_test: 2/2 each. New standalone header object compiled both, targeted ninja -n no work. New ordinary-allocation failure sweep 15 insertion and 11 default-edit positions each, rollback/retry. Tests include nil, duplicate case-folded name, unsupported type, invalid node, foreign arena, invalid default, resource limits, implicit/explicit defaults, snapshot independence, lookup/index and lifetime. Not full module or reverse-dependent regression; full dependency contract not executed. Prior historical dynamic_type 17/17 is not current evidence. No Windows/vendor/fuzz/performance/independent review evidence.
GCC LastTest.log SHA256 87804decdc811fd125f0e25d21090ae8918403f60630b2e0e7555e6956ba27dc
Clang LastTest.log SHA256 b08a57d687c640932cddf2e523d52c990fd9350d14cbefc281dedca64dbd16f6

Verified tested closure (actual local git hash-object matched these candidate entries):
d4c9ea79324d1d01c1fc9edc6d7e6059311629a2 CMakeLists.txt
57ccdb7f97e60e7278932f2b61a836cfc9173cce cmake/CheckModuleDependencies.cmake
2f34ebcda814ec15cea4a47324fec6925e0e52fb cmake/XTypesModules.cmake
fe89043181633ba3988f5ecd57d5caf4d5c2605a include/dds/xtypes/detail/Annotation.hpp
f3f0b5901fe544177f05e5a75cebcfb72f054aa5 include/dds/xtypes/detail/AnnotationTypeView.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
3da0497897f7764eded4a21ca44d9f2c30c2e90a include/dds/xtypes/detail/ScopeDefaults.hpp
0553a64e4f7a0a6763b8f7d685a98e28536abe74 include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
0d76ba65871bad4672d9b21fb0c7e858bf0baa1d include/dds/xtypes/detail/TypeMetadata.hpp
bd059d8f5e06d33704305a551e9e5fb0193540f0 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
07bd3502a958b413974158311a8678e93a9db6d3 tests/allocation_failure_fixture.hpp
f1ebd85aac3762a2fb0e851d60f05e75c9e90af4 tests/annotation_test.cpp
eadc463a2ff092a3e2f8f10743bac31ca1c83139 tests/annotation_type_view_test.cpp

Reproduce from a complete checkout:
    cmake -S . -B build-annotation-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=annotations -DCMAKE_BUILD_TYPE=Release
    cmake --build build-annotation-gcc --target annotation_type_view_test annotation_test -j2
    ctest --test-dir build-annotation-gcc -R '^(annotation_type_view_test|annotation_test)$' --output-on-failure
    ninja -C build-annotation-gcc CMakeFiles/xtypes_header_check_annotations.dir/header_checks/AnnotationTypeView.hpp.cpp.o
Clang separate directory with -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-g0 -fsanitize=address,undefined -fno-omit-frame-pointer"; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Full module/stage regression still required.

## Next
R0.34-AnnotationTypeView: recovered a narrow exact-hash source closure after runtime reset; prior uncommitted cross-arena draft and build objects unavailable and NOT recovered. Native owning AnnotationTypeView/AnnotationMemberView and same-arena AnnotationTypeBuilder reuse immutable AnnotationDeclaration, with name/index access, explicit/implicit typed defaults, copy, transactional insertion/default edit, preserved snapshots and rejected foreign arena. No MemberId invented, no TypeRef/BindingFacade public integration or multi-root import yet. Three source/build/test deltas match actual tested bytes. Candidate remote-tree-derived manifest docs/reviews/R0_34_ANNOTATION_TYPE_VIEW_SOURCE_GIT_BLOBS.txt (089b9129017c66ff3c5ad7d9aac400567f77e6bb, 123 paths); ONLY 18-file local tested closure verified, not a fully synchronized local tree. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CMake/Ninja selected annotation_test + annotation_type_view_test 2/2 each, independent new header compile, allocation sweeps 15 insertion and 11 default edits each, target-specific no-op rebuild. Full annotations/dynamic_type module tests and dependency contract NOT rerun. See docs/reviews/R0_34_ANNOTATION_TYPE_VIEW.md. Durable WIP branch checkpoint before updating verified native development branch. NEXT restore full source incrementally (connector-only; direct git DNS unavailable); cross-arena import/publication, standard annotation MemberId semantics and TypeRef/Descriptor/BindingFacade integration, normative equals/is_consistent, exact Traditional/Modern mapping, public export and module/stage gate. Do not claim prior uncommitted test results or full API completion. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.
