# R0.33c-12 — scoped annotation allocation-failure regression and handoff

Parent 05cac99e2571ee61476d6a7613772948fcb70ee2, tree 145da4cd0bf013f412a008cd0d817bb2e8e6ea32. Verified all 84 previous local source/build files against previous manifest before edits. No production header changed. Refactored the existing single-translation-unit test-only allocation injection helpers into tests/allocation_failure_fixture.hpp (global operator new/delete definitions must remain in exactly one translation unit per test executable). Added declaration_model test scoped_annotation_allocation_test and registered CMake target. Existing annotation model allocation test uses same helper; no new production allocator or module dependency.

## Actual impact-selected evidence
CMake GCC14.2 Release and Clang17 ASan/UBSan/LSan incremental configure/build, two executable tests and two module contracts each 4/4 PASS; 56 intended registrations (48 executables, 8 contracts), 52 intentionally not rerun. Existing 103 failure positions each unchanged. New scoped test sweeps each ordinary allocation index up to first successful operation: 38 additional positions per compiler:
| Operation | Count |
|---|---:|
| First lexical annotation definition | 7 |
| Repeated definition occurrence | 4 |
| First catalog binding | 3 |
| Repeated binding | 2 |
| Catalog freeze | 3 |
| Module application (new site) | 5 |
| Module application (existing site) | 4 |
| Module freeze | 6 |
| Final scoped composition | 4 |

Checks empty/unchanged state after failure, occurrence order and quota restoration, canonical pointer, snapshot isolation, retry, no partially returned composition. No production defect discovered in tested paths. Total 141 injected positions per compiler, not 141 arbitrary memory-safety guarantees. Test-only ordinary allocation; aligned allocation, arbitrary concurrent failure, all source metadata paths not covered. Module application fault sweep uses bare form with string default; other forms share storage but are not independently swept. Production headers unchanged; broader unrelated regression not run.
Commands in /tmp/r033c9-full:
- cmake -S dds-xtypes-xtypes-redesign -B <gcc|clang>
- cmake --build <gcc|clang> -j2 --target model_allocation_failure_test scoped_annotation_allocation_test
- ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir <gcc|clang> --output-on-failure -R '^(model_allocation_failure_test|scoped_annotation_allocation_test|module_declaration_model_dependencies|module_annotations_dependencies)$'
- Both executable tests directly rerun for exact failure counts. Exit status 0. Cached strict C++17 build configurations from R0.33c-9.
Logs /tmp/r033c12-logs, SHA256 GCC CTest a83f1c1e31ad7082caa6bde0e1b0ef9235de097d5199398f3518ba552c20bd1e; Clang CTest d1f2ee73520d8c113fedb81f65f98657ae29433d96e15b37bd4ca56946b0d0aa. Final 86-file manifest ed7fe031dbd731069a3bdd8f44723632ef494c7c (34 production headers, 48 test sources, 1 test support header, 3 build files). Last full regression remains R0.33c-9 8e450cc2a70e5bd167618558d68b67e86a1134e2 (54/54 each).
## Next / boundary
R0.33c-13: consolidate current R0.32/R0.33 review findings and intended Standard Type Model requirements into a disposition/gate matrix. Separate required semantic defects from parser-only syntax, source-only remaining annotation sites, TypeObject/assignability, runtime and wire work; resolve verified required defects before dependent public binding. In particular audit applicability/default policies, source completeness, alias/topic/representation, key views and profile choices against actual clauses; no blanket GO from this test. Existing module/custom and alias metadata already implemented. Avoid repeatedly adding frontend-only sites without a semantic-model need. Run stage-level regression when internal stage gate is mature; continue development without routine independent review request per owner. Native Windows, vendor interoperability, performance, complete independent review remain gates. New-window handoff in RESUME.md and HANDOFF.md; no Actions/main/CDR changes or Windows package.
