# R0.34 Stage 6 — implicit collection descriptor names (2026-12-10)

Base: 9b3c1842800da40bfcb9cbbb2f64ef6974723c28, tree 9280e42d28048fccf008a22969c74e66858b31c5.
Recovered the user's final recovery ZIP, not the older collection WIP. All eight candidate files matched its SHA-256 and Git blob IDs. Reconstructed the 157 source/build/test inputs from the older archive and intervening Git changes. Baseline source manifest blob 5966bf931b017c7fcf2bcc9719c51232fa2a71ec; final source manifest blob 9352bea5095ce74f7c9e6e0fcfe7c3ad3374429e (see R0_34_COLLECTION_NAMES_SOURCE_GIT_BLOBS.txt). All 157 inputs verified again after testing. Historical documentation was not completely mirrored locally; the remote tree is retained as the base. Old build cache unavailable.

## Scope
- Shared bounded implicit collection name generation and descriptor consistency for sequence, array and map; nested collections, bounds, scoped nominal names and distinct shapes. Name reflection agrees between Annex C descriptor and get_name for the covered cases; detached descriptor/factory roundtrip covered. Native TypeArena and TypeRef unchanged; Modern 2012 public name contract unchanged.
- XTypes 1.3 formal/2020-02-04 section 7.2.2.4.3 Table 7 (pp. 38–39), section 7.5.2.4.10 and Table 50 (pp. 187–189), section 7.5.2.8.13 (p. 199). The collection spelling is an implementation policy, not a normative type fingerprint or the equivalent-IDL map encoding name of section 7.4.1.1.4. The 256-byte limit and work budget are enforced; names exceeding the policy's representable limit have empty reflection and Unsupported consistency, not claimed complete conformance. Empty factory input remains a construction extension; reflected representable names must match.
- Three implementation headers (BindingFacade, DescriptorConstruction, DescriptorProperties), five tests.

## Reproduction
Configure clean Ninja builds with XTYPES_BUILD_TESTS=ON, XTYPES_TEST_MODULES=dynamic_type, XTYPES_ENABLE_TRADITIONAL_PREVIEW=ON, XTYPES_ENABLE_PSM2012_PREVIEW=ON. GCC 14.2 Release; Clang 17 Debug with CMAKE_CXX_FLAGS="-g0 -fsanitize=address,undefined -fno-omit-frame-pointer". Build -j2; run ctest --test-dir BUILD --output-on-failure with ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1. Strict warning flags enabled.
Install each configuration with cmake --install BUILD --prefix PREFIX. Configure traditional_api_tests separately with the matching compiler/build flags, CMAKE_PREFIX_PATH=PREFIX and XTYPES_TEST_BINDING_INTEROP=ON; build and run CTest under the same sanitizer environment.

## Observed results
- GCC Release: build successful (16 completed initial tasks, 73 remaining after resource scheduling restart); selected CTest 32/32 PASS, installed consumer 2/2 PASS.
- Clang ASan/UBSan/LSan: build successful (89 tasks), selected CTest 32/32 PASS, installed consumer 2/2 PASS.
- Both: 56 installed headers byte-identical to source, module and installed consumer Ninja no-op confirmed. All six build/test/install exit codes zero.
- No whole-repository regression, Windows native build, vendor interop, independent review or Stage 6 closure claimed. No GitHub Actions, paid resources, main/stable/CDR changes.

## Next
Continue Annex C enum bootstrap normative discrepancy (Table 4, Table 55, 7.5.2.7.10), generic ANY and unresolved equality/provenance, remaining Traditional contract; then Modern transactional member/annotation removal and TypeProvider. All four Stage 6 goals remain open. Do not promote DynamicData. Keep original review gate and development rules.
