# R0.34 known custom annotation equality

## R0.34 known custom annotation equality (2026-12-09)
- Parent WIP 32b572b86708871167cc7e39c75868b380950bfd; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified original supplied XTypes1.3 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; §7.5.2.3.2/.3 (printed p185, physical p201 visually checked), §7.5.2.6.3, §7.5.2.8.4 and Table 54, §7.5.2.9.9. No 1.4 rules used.
- Complete canonical custom annotation schemas plus retained lexical maps can now establish equality across independent arenas for otherwise supported type/member projections. Prior site-sidecar presence marked even already-compared custom facts as Unavailable; only explicitly compared type/member custom sites are excluded from that fallback. Other sites, builtins, source-only text/range/default/usage facts, unresolved MemberIds and missing lexical maps remain conservative. Legacy adapter pointer equality does not establish a standard DynamicType reference; distinct snapshots with noncanonical attachment schemas remain Unavailable. Same-snapshot identity unchanged. No new schema, data model, ABI or PSM implementation.
- Added comparator regression cases for independent declarations, reimport, type/member equality, lexical hex vs decimal, omitted vs explicit default, absent lexical provenance, absent schema MemberId and same legacy adapter across distinct metadata snapshots. Existing shared binding tests run unchanged. No separate new binding-level regression in this batch; no is_consistent behavior change. Remaining builtin/contextual and mixed-order equality, unprojected properties, general annotation consistency and exact language PSM still open.
- Actual final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full repository CMake/Ninja 84/84 each, no sanitizer diagnostics. GCC focused 2 + remaining 13 incremental tasks; Clang 15 tasks. 130/130 exact active source/build paths, 126 valid OBJ and 74 executable/link records each, no-op Ninja. Manifest docs/reviews/R0_34_KNOWN_CUSTOM_EQUALITY_SOURCE_GIT_BLOBS.txt (Git blob c6305f88e67f6f6bf644bc512567007df4b95995); report docs/reviews/R0_34_KNOWN_CUSTOM_EQUALITY.md.
- NEXT improve remaining builtin/contextual annotation equality and consistency without fabricating provenance; audit Annex C and pinned Traditional/Modern PSM signatures; retain unresolved standard-only empty enum bootstrap. Stage 3 parser/module provenance, Stage 4–6 and release gates remain open. No main/stable/CDR/Actions/paid resources/external review/native Windows/vendor approval.

## Implementation and limits
XTypes 1.3 §7.5.2.3.2 defines AnnotationDescriptor equality by equal type references, identical mapping keys and identical string values. Equality is not a comparison of only the resolved constant. Previously DescriptorComparison::annotation_maps compared the lexical mapping and enqueued canonical schema references, but site_sidecars unconditionally marked custom annotations as unavailable, even if all their projected properties had been compared. Treat compared type/member custom attachments as projected facts. Preserve unknown status for unprojected sites and any builtin/source-only sidecar, absent lexical information and noncanonical declaration adapters. The worklist, cycle detection and budgets are unchanged. No inference of unknown lexical spellings; no new claims about annotation chronology. Hex 0xA and decimal 10 remain unequal lexical mappings despite equal resolved value. Same-reference shortcut unchanged. Annotation schema MemberId uncertainty, anonymous collections, enum/bitmask provenance, builtin/contextual schemas and cross-category order still require additional work. This is a narrow improvement to the existing candidate comparator, not complete standard equality/consistency or PSM. Both candidate mappings reuse the existing comparator; new regression cases are at the comparator boundary.

## Evidence
- Parent manifest verified against the actual parent Git tree and local source. Two changed production/test paths; exact locally compiled blob hashes ca7eee8e8769fd2dbe7c736b0037222d3d7727f5 and 4d4aa0029c33b7c3b5c45d7b14b5bdeb6d265587. The candidate manifest covers all 130 active paths.
- Full GCC Release and Clang Debug ASan/UBSan/LSan actual 84/84 CTest each, 126 valid active objects and 74 executable/link records; exact active Ninja source/build dependency path sets, final no-op dry runs. No sanitizer diagnostic. GCC focused 2 tasks followed by 13 remaining; Clang full incremental 15 tasks. No fresh clean build, independent reviewer, Windows/vendor or performance run.
- GCC focused build SHA256 a91be51676eb51275c449930bcb4a71b801a69a098f999cb7975f142413ca97d; focused CTest 9944b0469c87b863c07d7a46ecf83e8239b52efeed677d7fc3007d8c7baa3a14.
- GCC full build SHA256 72b3f17b86a90e19f2786ed564568db973e3677b56a9076e431023e6fabc12ac; full CTest aacf17f02c437f1a08e0fda62a24f768362b5d44072c1f0ef0f72f91e49c00fd.
- Clang full build SHA256 d762f013714d0bc1d30e0102c9b44f50aa17845f98e39632f08d70740400d757; full CTest 7dc819ae2db0adaa319beb96168b5d497bdbbec6ed9e51851a2e048bdb854121.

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
