# R0.34 general Enum and Bitmask equality — supported projection

## R0.34 general enumerated equality supported projection (2026-12-09)
- Parent WIP 9b81e8dc4732f5216dfcc2488ec0f79697963f81; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. All 131 parent source/build blobs checked against manifest 4230418a3ba9902bdb60e640f718e0999a79d5ac before edits; reused both verified local compiler build directories. Only DescriptorComparison.hpp and two test files changed.
- General independent Enum/Bitmask type/member equality now supports verified implicit values/positions and retained explicit @value, @position, @bit_bound, @default_literal, @ignore_literal_names; compare exact observable descriptor properties, retained lexical maps, annotation counts/order and owning type in the shared budgeted comparator. A Bitmask bound is a Table 50 property; an Enum bound is not. Nondefault Enum bound, value progression and explicit default markers need matching retained evidence. Known @value occurrences at verified EnumLiteral sites share the catalog builtin identity and must match the resolved Int32 literal; no generic ANY DynamicType or standalone contextual descriptor equality is fabricated. Matching noncanonical annotation schemas with a verified enum domain can now compare equal. Canonical catalog fast path remains unchanged.
- XTypes 1.3 supplied PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae: text inspected Table 12 p58, §7.3.1.2.1.5/.6/.8/.10/.11 pp79–81, Table 21 pp88–89, §7.5.2.3.2 p185, Table 50 p187, Table 51 p189, §7.5.2.6.3 p191, Table 54 p195 and §7.5.2.8.4 p198. Ignore-literal-names affects assignability, not equality of actual names. Preserve unsupported status for unexplained native nondefault values/positions, missing/contradictory retained maps, unresolved generic ANY, unsupported annotations or source-only sidecars. Retained FINAL/APPENDABLE/extensibility projection checks added but positive Final annotation application is not validated here; native Final without evidence remains unavailable. No complete public equals/PSM claim.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: each 14/14 targeted build tasks (interrupted/resumed without losing successful objects), 8/8 CTest PASS (7 affected executable consumers plus dynamic_type dependency contract), all 7 relevant Ninja object dependencies valid and final selected target no-op. No sanitizer diagnostics. Candidate manifest 131/131, blob 8b6dd7a40afcc4a60f603448f45accf0638b7182; all three changed remote blobs match local compiled bytes. Last full 85/85 remains bd6db70; no new full-suite or standalone header gate.
- Preserve existing four-item Stage 6 closure ledger: (1) general Enum/Bitmask equality improved, residual provenance/Final application/other annotation and contextual comparison cases OPEN; (2) TypeDescriptor/MemberDescriptor is_consistent incomplete; (3) Traditional public standard interfaces incomplete; (4) Modern public standard interfaces and full integration incomplete. Continue remaining enumerated evidence and consistency together in next coherent batch; then exact Traditional/Modern public PSM and integration. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources, Windows packaging or independent review. DDS-PSM-Cxx normative archives remain an unresolved external reference. Evidence docs/reviews/R0_34_ENUMERATED_EQUALITY.md.

## Scope and rationale
Prior complete equality rejected ordinary enum and bitmask positive comparisons except for special canonical builtin signatures. The new native projection verifies whether the represented declaration is adequately explained by standard implicit progression and retained explicit occurrence maps. It does not add a duplicate schema, mutate the arena, or equate equal resolved values with equal annotation properties. The explicit-versus-implicit comparison is distinguishable when both projections are known. Count and lexical mismatches can disprove equality. Unknown or malformed evidence remains unsupported. Signed enum arithmetic uses Int64, unsigned position progression uses UInt64; parsed literals are charged to the shared work budget. The new special @value handling is confined to the verified builtin EnumLiteral path. General contextual annotation descriptor comparison is unchanged. Source ingestion completeness, native explicit Final without matching source evidence, positive Final application through public builders, broader source metadata and generic ANY reflection remain open. No new public declarations.

## Actual tests
Positive: independent implicit enum/bitmask declarations, copied enum, matching retained explicit enum value, bound and default marker, sparse mask position, ignore_literal_names bare form, Int32 max, bit 63, owning member comparison, Traditional status/out and Modern exception paths.
Negative: lexical spelling mismatch at equal resolved values, explicit zero versus implicit zero, different default marker, different mask bound, ignore-literal-names bare versus explicit argument and true versus false, unknown or contradictory builtin occurrence maps. Budget exhaustion is tested. Unsupported output remains unchanged; Modern reports UnsupportedError. Existing canonical builtin, recursive, alias, metadata, construction and factory tests retained. No new external review or performance benchmark.

Exact source manifest: R0_34_ENUMERATED_EQUALITY_SOURCE_GIT_BLOBS.txt (131 entries; Git blob 8b6dd7a40afcc4a60f603448f45accf0638b7182). Compared against parent; exactly three modified source/test blobs. Reproduce in isolated existing configurations, or configure fresh as follows:
```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
targets='descriptor_comparison_test binding_facade_test binding_mapping_test enumerated_binding_test annotation_type_ref_test builtin_occurrence_test factory_lifecycle_test'
pattern='^(descriptor_comparison_test|binding_facade_test|binding_mapping_test|enumerated_binding_test|annotation_type_ref_test|builtin_occurrence_test|factory_lifecycle_test|module_dynamic_type_dependencies)$'
cmake --build build-gcc --target $targets -j2
ctest --test-dir build-gcc -R "$pattern" -V
cmake --build build-clang --target $targets -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -R "$pattern" -V
```
Actual final build split across interrupted/resumed batches: GCC 2+3+5+4 and Clang 1+3+1+3+2+2+2 tasks. Ninja -t deps confirmed 7 valid object records containing DescriptorComparison.hpp per compiler. Selected target dry run after build no work. Both final selected runs 8/8. Final test elapsed GCC 0.11 s, Clang 3.22 s (not benchmarks).
Local evidence SHA256:
- GCC interrupted build d37a5d95057cc565ec1fba5fdafc29a64a5f207fa1d5c7719797f31b7a49abea
- GCC resume e83bbdb1843b7a21e9aa98c4bb942a922e85f6ebfaddf2ed5750737deab99254
- GCC extra1 59948218dd8be5769f8efd936009869e6a3e4932911d5f4f53d0b143b684a2a2
- GCC extra2 33899a3e391b05369b8e233c91000322d4a4354b65ac875a3ae9e273201c3f6a
- GCC final test bab1ce5ac79be65a3f384157ee39af1f44448e8cd07b97f755eb5b6b07bc133a
- Clang interrupted build 0415207f2692440f19ec20759e31637dc7176fc14433e9f6d68161b863ad02de
- Clang resume 817f8a3ee5eaf089825122a1faa22cb46f42da0b8df6545dcdc91745217a0823
- Clang extra1 4444ae659d03de7e81ef7f62b8d4168d022957cb03247fde58f903e9bf57e515
- Clang extra1 resume 566ff57db80dae0d2943c1db4cb97bbbc23eb54f0ad42c2ba3579292728a525a
- Clang extra2 e9d3694c32dd20d9894b9284ab07e244ef86f7edc84d1ab04fe2f50f740faa2b
- Clang extra3 f1d8894dfbfb88641761c2f1d9f5bbbbabe74fd008c0b6e4d7c0733c61d45eaf
- Clang extra4 5fd7a1ceabe753f58d9ca06cb429b7249bc832ad63c0a1f868720b708d4a9ca9
- Clang final test f08ee4992fcba7380b04f6f685133c42389ad94dbeed3bc5c3e65ff7da30c2f0

The Stage 6 gate remains open; do not claim the full 85-test suite was rerun or Windows/vendor/independent validation.
