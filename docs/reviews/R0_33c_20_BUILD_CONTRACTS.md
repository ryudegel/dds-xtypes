# R0.33c-20 — compile and module contract hardening

Parent da9dd1d94746d726b0f0f16018133ede27320803, tree 167cf2042de49b0cda781b4e46c5f2e7cab86710. Final 88 source/build files independently rehashed against parent inventory with exactly seven changed entries; all seven uploaded blobs matched tested bytes. Manifest docs/reviews/R0_33c_20_SOURCE_GIT_BLOBS.txt, blob 3888b74ae96de9da6665e21e8a13bb412b59560e. No new production module or source grammar change.

## Changes and review dispositions
- R33C16-13: shared test inventory in XTypesModules.cmake used by build and audit. Existing direct header-layer checks retained; executable test includes may use the owning module and its transitive dependency closure. Shared allocation fixture must not include production headers. Full inventory catches unregistered/missing test sources, duplicate test ownership. Explicit canonical include scanner is not a complete C++ preprocessor or hostile-source security boundary.
- R33C16-13: strict warnings are shared between tests and new per-module object-library header checks, including -Wshadow in non-MSVC targets. One generated translation unit with only the owned header include per production header; UNITY_BUILD OFF. Default selected-module build checks these headers independently; no new CTest runtime registrations or generated source in tracked manifest. Explicit build of a single executable target is not a standalone header check. Windows/MSVC compile evidence remains pending.
- F08: make NumericRangeBuilder and ScopedAnnotationDeclarationBuilder noncopyable, consistent with other mutable builders; static assertions for copy construct/assign. No claim that copying was a proven global quota bypass; contract decision is intentional and internal. No consumer copy found in existing source/test inventory.
- F09 partial: NumericRanges directly includes algorithm. Other API/scope/exception/visitor/language questions not closed by this change.

## Actual tests
Full GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan builds, 133/133 build steps per compiler including all 35 generated single-header translation units; fresh complete CTest 57/57 per compiler (49 executables +8 contracts), no failures. Full rebuild of test targets justified by build contracts/flags and broad header impact. Direct existing allocation campaigns 103+38=141 ordinary failure positions per compiler, all exit0. No new clean-build directory claim for full configurations (incremental build directories reconfigured; all 133 tasks rebuilt). Separate fresh GCC foundation-only configure/build passed 21/21 steps (9 header checks plus six executable compile/link pairs) and 7/7 CTest, no user-supplied -Wshadow flag; generated Ninja flags confirm default -Wshadow. All source hashes final, git diff --check clean.

Three negative contract probes in disposable copies (not production tests): injecting a declaration_model include into foundation member_id_test.cpp rejected; adding arena include to shared allocation fixture rejected; unregistered tests/unregistered.cpp rejected. The original source was not modified by these probes. Scope-selection and tests remain offline.

Commands:
    cmake -S . -B /tmp/xt-gcc
    cmake --build /tmp/xt-gcc -j3
    ctest --test-dir /tmp/xt-gcc -j3 --output-on-failure
    cmake -S . -B /tmp/xt-clang
    cmake --build /tmp/xt-clang -j2
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir /tmp/xt-clang -j2 --output-on-failure
    cmake -S . -B /tmp/xt-c20-foundation -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=foundation -DCMAKE_BUILD_TYPE=Release
    cmake --build /tmp/xt-c20-foundation -j1
    ctest --test-dir /tmp/xt-c20-foundation --output-on-failure
Logs /tmp/r033c20-logs (session-local). Combined configure/build/CTest SHA256 GCC 597289998b4dcc55a1bc707eec72cbf5fd1d08dda354151aebc9c2cc9482ee4d, Clang 1fa986cde0f0d02ce979c3a9f8e1f623a6cc054ab84573d9e6104415ac0a5906, foundation 75a19fc66bbe2082e207b9a561343963af30d390b0d7dbf0e2fb86daed80b876. Allocation log fc4fe297350ad70fe5f6f9ad0832bc5c765b96dd96f7bb710cf1d502ebcc17c9. Negative probe logs SHA256 test a52ae82876b7fb85ea8ba4bbc4b2fb0c613e0968c3ec36079355022a6fb92d45, fixture a43664197b64607338d0cfce9a87526297aca3159a5f2c9ecfc38dcac6296a01, inventory 7dde2c4674f7d7cbceea6f30dc61eb4abba6f0a9ab6084cde70e291382e85800.

## Remaining gate
R0.33c-21: consolidate F03/R33C16-01 related-type normative interaction, remaining F09 scope/exception/metadata contracts, R33C16-07/08/10/11/14. Prioritize confirmed semantic blockers, then union ancestor cache scaling with measured work/memory evidence and profile boundaries; do not make speculative standard changes. Original c-16 production 35/35 review reported, build 3/3 reported; 50 test files and modified-source delta independent review pending. Full internal regression now c-20, model conformance and independent approval remain PENDING. Native Windows, vendor, fresh fuzz, wire and performance benchmarks not performed. No changes to legacy main, dds-cdr, Actions or Windows packages.
