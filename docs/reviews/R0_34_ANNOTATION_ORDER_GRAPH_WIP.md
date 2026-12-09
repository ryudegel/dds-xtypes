# R0.34 native graph annotation-order integration — verified focused WIP

## R0.34 native graph annotation-order integration (2026-12-09; native gate verified)
- Parent WIP 8d1299dec972152dcf70432e8b44a097b88c1ead; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Previous occurrence-order implementation now exercised at the actual native graph/view/builder boundary. This is a validation and regression-test batch, not a new public binding implementation.
- Restored exact TypeGraphDraft.hpp, TypeView.hpp, TypeBuilderCore.hpp and two existing graph test sources from parent Git blobs; reused retained lower module caches. Added annotation_order_graph_test to dynamic_type module registry. Native source mixed known/unknown order and gaps, alias member application (custom then builtin with actual key lowering), root rollback after semantic mutation, imported index shift, frozen snapshot immutability, reimport and exact native equality, independent alias type site, ordinal exhaustion, allocation failure/retry verified. Each compiler recovered 151 custom and 151 builtin allocation positions; existing graph test sweeps 10 import,45 build,22 apply,1 edit,3 undo,7 topic. No new production header changes.
- Final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan lower repository CMake/Ninja CTest 60/60 each (CMake regenerated after test registration, zero recompilation); separate focused CMake/Ninja harness over exact native graph/view/builder dependency closure 5/5 each (four existing repository executables plus new test, no sanitizer diagnostics). Combined 65 passing tests per compiler across two scopes; NOT a full dynamic_type module run. Graph harness 35 exact repository dependency paths, 5 compiled test OBJ per compiler; union with lower gate 103/103 exact. Candidate manifest docs/reviews/R0_34_ANNOTATION_ORDER_GRAPH_WIP_SOURCE_GIT_BLOBS.txt (130 entries, Git blob d655ce11c94bd008716df13be628445c2cb32e1e); tested closure docs/reviews/R0_34_ANNOTATION_ORDER_GRAPH_WIP_TESTED_CLOSURE.txt (103 entries, Git blob c001ee074359bb23370406a5536264a599922fe9).
- NEXT restore remaining 27 exact dynamic_type files: AnnotationLiteral/Binary128Literal/AnnotationStringDescriptor, BuiltinApplication, DescriptorProperties/Context/Construction/Comparison and BindingFacade/BindingMapping and their tests. Run entire module and all 84 tests (previous 83 + new graph test), especially lexical source path and mixed order facade both conventions. Native graph gate complete for tested cases, Stage 3–6 remain open. No main/stable/CDR/Actions/paid resources/external review or native Windows/vendor verification.

## Scope and rationale
No production code changed in this batch. The previous order code and invariant changes are now exercised through the actual TypeGraphDraft and TypeView, with TypeBuilderCore and TypeEquality in the tested include closure. The new regression runs source metadata publication, import, live retrieval, build, alias member application, semantic rollback, insertion remapping and reimport; the order is a native provenance policy and does not assert that XTypes 1.3 requires chronological enumeration. The original XTypes 1.3 PDF remains the normative baseline; §7.5.2.9.5–.7 require applied annotation access and immutable snapshots. No XTypes 1.4 Beta rule used. The full Traditional/Modern facade, actual lexical token integration, normative equality/consistency, generic first enum insertion and inherited member mutation are not verified here.

## Actual evidence
- All seven restored/new/registered source or test changes are identified by exact blobs in the candidate manifest; the five restored files are unchanged on GitHub. The new test blob 2735640b4ef02602cb6baba77dcb81dbfceda9d5; module registry 3bd45215c4743df36a1f23825f82e9a228dfe46f. 130/130 manifest entries verified against final remote tree prior to ref update. Local exact tested closure 103/130. Direct Git DNS remains unavailable; prior older source ZIP and changed blob transfer were used, not approximate sources.
- Lower original repository CMake/Ninja final 60/60 each: CMake regenerated only, zero compilation. Focused native graph/view/builder four existing tests baseline 4/4 each; added annotation_order_graph_test and incrementally built one extra OBJ plus executable per compiler. Final focused 5/5 each; no-op final Ninja. Allocation failure recovery positions 151 custom + 151 builtin per compiler, no diagnostics. Lower and focused tests are distinct, combined 65 per compiler, not full module gate.
- GCC lower final verbose CTest SHA256 a84a6908081c5e42718355538692a3015ef1418b61f35cbab50573c5a871b522
- Clang lower final verbose CTest SHA256 0a5912b364a38479404c4c4944317478b88fbfd1f5f2495749caeb902db718d9
- GCC focused build+verbose CTest SHA256 fb6395749faffb12e60dc040beaaf7212d1e7f4a27953ecfad750fd4fbaeacd7
- Clang focused build+verbose CTest SHA256 f321a2aa24a727469ee5e846d8e06af1ee860d490e5a64cf7445c6add801c8d1

## Reproduction
On a complete exact checkout use the normal project CMake dynamic_type or all target. New test is registered in cmake/XTypesModules.cmake. For the focused local gate (temporary CMake project in sibling directory graph-gate, source checkout in source), use:
```cmake
cmake_minimum_required(VERSION 3.15)
project(xtypes_graph_gate LANGUAGES CXX)
enable_testing()
set(src "${CMAKE_CURRENT_SOURCE_DIR}/../source")
foreach(name IN ITEMS type_graph_draft_test type_graph_draft_allocation_test type_view_test type_equality_test annotation_order_graph_test)
  add_executable(${name} "${src}/tests/${name}.cpp")
  target_compile_features(${name} PRIVATE cxx_std_17)
  target_include_directories(${name} PRIVATE "${src}/include")
  target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
  add_test(NAME ${name} COMMAND ${name})
endforeach()
```
GCC Release; Clang Debug -g0 -fsanitize=address,undefined -fno-omit-frame-pointer, ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Reuse graph-gcc/graph-clang and lower build-gcc/build-clang caches. Actual harness Git blob 0629bfb6c396f957151f6dedee20bf6e0c7191fb. No full module header inventory, Windows, vendor or independent review claimed.
