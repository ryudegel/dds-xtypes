# R0.34 AnnotationMemberId — full integration gate

Date: 2026-12-08. Tested source commit: `cde45caa114229cdf44b71fa24f91dc53fae451b`, tree `3c5c43f20860336bea87301d5b5a9ecb5ccc7bd8`. Previous stable `52081174276a9e2acaae65e645c8d47903032823`. Evidence-only checkpoint; no production or test delta.

## Reproducibility and source identity
Direct Git clone was blocked by local DNS/network restrictions. Restored missing and stale source files from the authorized GitHub connector, checked every Git blob locally, and matched the complete 124-entry manifest against the actual remote source tree. All 51 implementation headers, 70 test/fixture files and 3 build configuration files match. Existing manifest: `R0_34_ANNOTATION_MEMBER_ID_LEXICAL_GATE_SOURCE_GIT_BLOBS.txt`, Git blob `8698809e3a133ce53a1644a8c0a02488d4ef2623`, SHA256 `b7a1ea9a07c08d2251ff53c001d289988c5c3e67b3a160d3d5573ea8c9700a52`. Both actual Ninja source dependency closures, with the three build files, equal the entire manifest. Rechecked all hashes after compilation. Prior lower-module build objects were reused; no dependency invalidation was bypassed.

## Actual repository build and regression
Both existing isolated Ninja configurations: XTYPES_BUILD_TESTS=ON, XTYPES_TEST_MODULES=all, strict C++17 -Wall -Wextra -Wpedantic -Wshadow -Werror (target compile feature cxx_std_17). GCC 14.2 Release -O3 -DNDEBUG; Clang 17 Debug -g0 -fsanitize=address,undefined -fno-omit-frame-pointer with leak detection and halt on error.
```sh
cmake -S source -B build-gcc -DXTYPES_TEST_MODULES=all
cmake -S source -B build-clang -DXTYPES_TEST_MODULES=all
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
Each: 114/114 incremental build tasks, all 51 standalone header translation units covered, 79/79 CTest PASS, zero failed, final Ninja no work, exit 0. 69 executable tests, nine module dependency contracts plus inventory contract. No sanitizer diagnostics. GCC CTest 0.56 s and Clang CTest 3.79 s are local test elapsed times, not performance benchmarks.

| Module (includes its contract) | GCC | Clang |
|---|---:|---:|
| foundation | 7/7 | 7/7 |
| graph | 2/2 | 2/2 |
| scope | 6/6 | 6/6 |
| arena | 9/9 | 9/9 |
| scope_binding | 6/6 | 6/6 |
| annotations | 17/17 | 17/17 |
| model_ref | 2/2 | 2/2 |
| declaration_model | 11/11 | 11/11 |
| dynamic_type | 18/18 | 18/18 |
| global inventory | 1/1 | 1/1 |
| total | 79/79 | 79/79 |

Both configurations: annotation allocation positions insertion 19, default 14, foreign import 67, missing ID 13; graph MemberId application 14 and imported build 74; lexical application 8; descriptor insertion 109; enumerated insertion 73; other allocation-failure and rollback tests also passed. Actual verbose log SHA256: GCC `d787e7c00fcd5621dd44f9085162147b79cfaa1a7114bb176aa32ba020d49d0e`; Clang `d2e2f195e85e1e4999258d6dea6f3eb004633b7a3b09e57beef7eba72db15039`. Full logs retained in local working environment; digests recorded here, not claiming uploaded logs.

## Gate disposition
PASS for internal AnnotationMemberId integration: known ID preservation, missing ID policy, remapping, application, lexical retention, exact internal equality and failure recovery as documented in preceding focused gates. The earlier lexical test field-access fix (not production change) is included in tested tree. Eligible for non-forced stable fast-forward to this evidence checkpoint, subject to live ref checks. No independent final review approval, native MSVC execution, vendor interoperability, final public PSM/ABI or certification claimed.

## Next coherent implementation batch
Original owner-library OMG DDS-XTypes 1.3 formal/2020-02-04 PDF SHA256 `7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae`; visually inspected printed p.185 (§7.5.2.3.2–4: type reference, equal type and value-map requirements, non-nil annotation type consistency) and p.189 (Table 51: annotation members are aggregate-type members; MemberId sentinel). Current AnnotationTypeView is a native separate view, parameter NodeIds reference a data arena, TypeSpec has no annotation alternative. Integrate an actual annotation type into the common semantic TypeRef model; avoid a second authoritative declaration schema or using synthetic data aggregate as annotation identity. Preserve resolved constant validation, optional native IDs (do not fabricate Annex B wire IDs), ordered members, explicit defaults, shared arena/provenance, graph import and rollback. Audit all TypeSpec visitors, attachment/default mapping, equality and resource budgets. Test ordinary and cross-arena annotation type handles, immutable snapshots, retained metadata and rejection of invalid data uses, then integrate descriptor/builtin and standard operations. This is the next implementation direction, not a completed design or implemented public interface.

No main, dds-cdr, Actions, paid resource, external review submission or Windows packaging changes.
