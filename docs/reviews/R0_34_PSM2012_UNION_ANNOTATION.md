# R0.34 ISO C++ PSM union and annotation candidate

## R0.34 ISO C++ PSM union and annotation candidate (2026-12-09)
- Parent WIP 980a227a8e6da38708a8dabd373bfb0dfb44a832; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. All 135 parent input blobs locally verified against manifest 67ad0a653ea6ecea436d34ca5e841c1de01d1b50. New Psm2012UnionAnnotation.hpp, psm2012_union_annotation_test.cpp and module registration.
- Owner normative PSM source archive SHA256 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c and API archive d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01 verified. Read UnionType.hpp, UnionCase.hpp, TAnnotation.hpp, Annotations.hpp in src/hpp/dds/core/xtypes. Historical UnionCase<T> has one discriminator and MemberType; not a lossless mapping for default/multiple labels in 1.3. Implemented internal single-label typed UnionReference, construction, discriminator and member lookup, owning case views preserving IDs and annotation metadata, functional add_member via native graph copy. Direct fixed-width integer and boolean primitive discriminators; char, enum, alias and unsupported historical kinds are not silently mapped. Full uint64 label retained in native domain, not a claim of wire Annex B representability. Default/multi-label branches remain accessible by native member lookup but typed cases() rejects their projection. Restricted add_member to sequential ordinal IDs, separate-discriminator policy, no base. No removal, forward declaration or final public PSM signature.
- Internal typed annotation inputs for Id, Key, Nested, MustUnderstand, Final, Mutable, BitBound route through existing builtin lexical application and immutable graph copy. Root and local struct/union member edits supported where native applicability allows; inherited member edits unsupported in this layer. No mapping of Shared, historical Extensible, Verbatim or Bitset guessed, no public AnnotationKind or annotation removal/list API claim. This is supported-subset construction, not full standard annotations or generic ANY.
- Actual GCC Release and Clang Debug ASan/UBSan/LSan selected dynamic_type module 27/27 each; new independent header compiled, final incremental three build tasks per compiler and Ninja no work. Initial GCC compile exposed use of temporary TypeRef::spec() (deleted rvalue accessor); fixed by owning lvalue handles before final build. Test covers signed/bool/uint64 max union labels, wrong discriminator, duplicate cases/names, default/multiple label projection rejection, member lifetime, annotation ID/metadata retention, invalid targets/IDs/bound, snapshot isolation and Annex C candidate reflection/status access. Candidate manifest 137/137, blob 41993f0bcee0823f07ea1d7a8c825a2b9802b52b. All three changed/added build blobs match compiled bytes. No sanitizer diagnostics; no full repository regression or public consumer acceptance.
- Four-item Stage 6 ledger remains OPEN: general equality/ANY/provenance and descriptor consistency residuals, exact Traditional public mapping, exact Modern public headers/remaining semantics and installed consumers. NEXT: address remaining Annex C semantics and public API closure, including explicit PSM discrepancy decisions rather than accumulating unbounded internal wrappers. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources, Windows/vendor or independent review. Evidence docs/reviews/R0_34_PSM2012_UNION_ANNOTATION.md.

## Scope and rationale
The supplied UnionType.hpp and UnionCase.hpp declare a typed primitive discriminator and one discriminator value per case. Preserve this historical subset without silently discarding XTypes 1.3 default/multiple labels. A reflected case owns MemberView rather than copying a name/type pair; this preserves effective IDs, source annotations and snapshot lifetime. Existing common graph validates duplicate labels, names and IDs. The candidate uses explicit local limits and native exception classes; exact public PSM reference/delegate types, removal, enum/char/alias discriminators and all Annex C union cases remain open. Numeric label tests are model-level only, not wire serialization tests.

TAnnotation.hpp and Annotations.hpp define historical typed annotation classes and factory functions. The supported input maps only named unambiguous forms to existing 1.3 builtin applications, retaining metadata and immutable snapshots. The historical declaration discrepancies (including Annotation kind and BitBound return type) remain documented in R0_34_PSM2012_REFERENCE.md. No source headers copied into the repository; no new semantic model. Unsupported old annotation forms and exact public reference semantics are not guessed.

## Actual verification
Both existing isolated CMake/Ninja configurations use XTYPES_BUILD_TESTS=ON and XTYPES_TEST_MODULES=dynamic_type. Reused exact parent inputs and incremental build state. New independent header compiled in both. Full selected module 27/27 per compiler, no sanitizer diagnostics, final dry run no work. GCC CTest 0.20 s and Clang 6.29 s are test durations, not performance benchmarks.
```sh
cmake --build build-gcc --target psm2012_union_annotation_test xtypes_header_check_dynamic_type -j2
ctest --test-dir build-gcc --output-on-failure
cmake --build build-clang --target psm2012_union_annotation_test xtypes_header_check_dynamic_type -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang --output-on-failure
ninja -C build-gcc -n
ninja -C build-clang -n
```
Final local log SHA256:
- GCC build 0db5ad1179a4dd58dee06385a945c5a1fd9a44fbd5f17189c46d64e08f8b9148
- GCC test b7771009697375a1ab8e43ac0393070a8d4e862d3de0a71253a4571694c712e2
- Clang build ebd96933bf881c087f73b2cd3310fd4c6d5fce1d75f95fc05f5b15da7522760a
- Clang test 39ac4711bdde1c83b4fb0ab44498abd040861125831d05e0600fd9aef223dae0

Exact source manifest R0_34_PSM2012_UNION_ANNOTATION_SOURCE_GIT_BLOBS.txt, 137 paths. No full stage, Windows, wire, external review, or installed public consumer gate.
