# R0.34 enumerated extensibility and contextual descriptor consistency

## R0.34 enumerated extensibility and contextual descriptor consistency (2026-12-09)
- Parent WIP 0a4a05765dbc837a3bb7e68cb8237b4b03cb26de; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified exact 131/131 source/build input blobs against parent manifest 8b6dd7a40afcc4a60f603448f45accf0638b7182; reused isolated GCC and Clang builds. Five implementation headers and two test files changed.
- Added common Enum/Bitmask extensibility edit to native draft and existing builtin application transaction; FINAL/APPENDABLE accepted, MUTABLE and repeated/conflicting retained extensibility occurrences rejected before mutation. Frozen source/member sites preserved. Explicit @final, @appendable and @extensibility(FINAL) supported in verified candidate mapping; distinct lexical annotation maps remain distinguishable in equality. No parallel model or CDR change.
- Shared contextual descriptor consistency used by both bindings and construction: Enum/Bitmask MUTABLE is Invalid rather than Unsupported; derived structure extensibility must match resolved base. Invalid and unsupported statuses remain distinct. This concerns construction options, not a claim of complete normative Table 50 is_consistent. Collection naming, member consistency, no-reference first enum bootstrap, general contextual ANY and wider equality provenance remain incomplete.
- Normative references: XTypes 1.3 formal/2020-02-04 (SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae) Table 12 p58 and 7.3.1.2.1.8 p80, IDL 4.2 formal/22-06-02 (SHA256 d19db0668db2ed8d34da27d048e47b74304c035a7e822b494f04a860a0f4b59b) 8.3.1.6-9 pp91-92, text inspected. Table 12 permits FINAL/APPENDABLE only for enumerated types and matching base/derived extensibility; XTypes 7.3.1.2.1.8 describes aggregate annotations, while IDL 4.2 allows constructed elements. The supported enumerated application combines these rules; duplicate/conflicting rejection is an explicit conservative implementation policy, not a claim that all frontend scope/default handling is implemented. Scoped lexical and omitted @extensibility projections were not added in this batch.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: complete selected dynamic_type module, 59/59 build tasks each (GCC first 4 focused then 55 remaining; Clang 59), all 13 independent dynamic_type header checks, 24/24 CTest each (23 executables + dependency contract), final Ninja no work, no sanitizer diagnostics. All seven changed blobs match compiled source and candidate manifest 131/131 after testing, Git blob ed65da484310731b7c9a65cffd85f88834da6f26. This is full dynamic_type module evidence, not a rerun of all 85 repository tests; prior full baseline bd6db70. Allocation failure paths already covered by module regression; no dedicated failure sweep for new enumerated extensibility operation.
- Preserve Stage 6 four-item ledger: (1) general Enum/Bitmask equality extended to explicit FINAL/APPENDABLE retained occurrences, wider provenance, scoped/omitted values and contextual ANY remain open; (2) TypeDescriptor/MemberDescriptor consistency partially implemented, remaining property/context checks and collection names pending; (3) Traditional public standard API incomplete; (4) Modern public standard API and final integrated gate incomplete. NEXT: close remaining equality/consistency cases before exact Traditional/Modern public API mapping and stage-level regression. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources, Windows packaging, vendor or independent-review claim. DDS-PSM-Cxx normative archive gap remains. Evidence docs/reviews/R0_34_ENUM_EXTENSIBILITY.md.

## Verification scope

The common graph draft setter updates the resolved enumerated extensibility only. Existing apply_builtin_occurrence transaction retains the lexical annotation and provides rollback on rejected edits. New tests exercise independent snapshots, both binding candidates, explicit FINAL/APPENDABLE annotations, duplicate/conflict rejection, MUTABLE rejection, unchanged prior immutable snapshot, copy equality and structure inheritance consistency. Type descriptor construction and status/out consistency now use the same contextual check. Other descriptor kinds and existing unsupported policies are retained.

The common graph header affects most dynamic_type module tests, so the entire selected module and its independent header checks were built, not just the two changed executables. No other module has a reverse dependency on dynamic_type under the current CMake contract.

```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build-gcc --target enumerated_binding_test binding_mapping_test -j2
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-gcc -n
ninja -C build-clang -n
```

Actual builds reused verified configurations; GCC focused tests 2/2 passed, followed by whole dynamic_type 24/24. Clang whole dynamic_type 24/24. Both no-op after build, strict warnings enabled. GCC CTest 0.23 s and Clang 6.08 s are test durations, not benchmarks. Local log SHA256:

- GCC focused build 3021860ca9bdf9cb935e68845f7970392608f179ad4da2ccbae825644d96f636
- GCC remaining build b9eec7704bab42d51782a424a639e702280b6b6d007aa33b3cd948d63e5a83cf
- GCC full module test 8981b0f6595904f22b9b86e50eb4c144a973e60f9d880a8d57734d97c9036d2a
- Clang module build c8d40a41434cd17eb82d02df0bcb723f050cab9a6e222a838d1bd695458b8408
- Clang module test 8032d38c64ea3113ffe53ed26b42bd23b7ba50d7d907e82049d52c22440d5698

Candidate source manifest R0_34_ENUM_EXTENSIBILITY_SOURCE_GIT_BLOBS.txt verifies all 131 input blobs; changed subset seven. No standalone normative PSM, whole repository acceptance, MSVC, interoperability or independent review claim.
