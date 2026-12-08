# R0.34 contextual builtin argument resolution WIP

Parent `2b7bb53ffb10b66d89fe24556d74a567a5efe44e`, stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner target stages 2–6. This is a native stage-3 subset, not completion of builtin descriptor projection or public PSM.

## Implementation
- BuiltinCatalog exposes required attribute names/count of the special forms: any value, range min/max, representation mask allowed_kinds. These rules are not ordinary user-defined annotation type nodes; make_builtin_declaration still returns no concrete signature for the six special forms. No generic ANY or substituted uint32 type identity.
- TypeGraphDraft::annotation_constant_type uses checked owner and local annotation site, builds the referenced alias base or member type closure only, retaining its metadata. TypeBuilderCore delegates. Existing typed application checks actual constant domain and numeric range before staging. Draft-level cross-sidecar/inherited restrictions remain validated on final build; not full transaction on whole-root consistency. Target dependency must itself be buildable. Cold staging path may build the dependency again on lexical application; no performance claim.
- Native resolve_builtin_arguments accepts evaluated unquoted literal strings. Required attribute names/count, exact signed integer for enum value, actual target constant type for default/min/max/range, unsigned 32-bit mask or single XCDR1/XML/XCDR2 flag for representation bits; unknown future bits retained, invalid names/missing values/overflow rejected. Source expressions including bitwise OR are not parsed here. Source grammar and bitmask standard DynamicType schema remain open. Ordinary 22 catalog forms reuse AnnotationLiteral and IDL42 required/default argument policy. apply_builtin_lexical_annotation resolves all arguments before shared typed application. Native lexical adapter is not standard AnnotationDescriptor; it does not retain original applied lexical map or annotation presence/provenance. No new public PSM names.
- Existing NumericRanges numeric subset retained, not generalized ordering for all IDL constant kinds. Existing target applicability rules still partial; module scope application through other source paths. Bounds, member-local index, invalid typed values and no partial change on the tested invalid input cases covered.

## Normative reference
Supplied DDS-XTypes 1.3 formal/2020-02-04 printed p87 §7.3.1.2.1.15 inspected visually: DataRepresentationMask bit_bound(32), named bits XCDR1/XML/XCDR2, allowed_kinds. Example uses XCDR instead of XCDR1; do not silently treat that spelling discrepancy as an additional canonical flag. IDL4.2 formal/22-06-02 printed pp93–94 §§8.3.3.1–4 visually inspected, §8.3.1.5 p91 text checked: any values must be compliant with annotated element type; range max >= min. XTypes §7.5.2.3.5 p186 text checked for fully evaluated unquoted literal rules; this native adapter is not a claim of full standard descriptor representation for bitmask or any. No 1.4 adoption.

## Actual verification
125/125 baseline local Git blob identities verified before edits. Six modified files; all 125 candidate source/build hashes and each of both Ninja source closures plus CMake configuration match manifest. Every changed remote blob hash matched locally tested source. Source manifest SHA256 be6bf8466d995d7d152f6ed28678736dadab426a6fec9140bfc8f730428ae946. GCC14.2 Release, Clang17 Debug ASan/UBSan/LSan, strict C++17 warnings-as-errors, actual existing CMake all modules incremental builds, not clean builds. GCC targeted builtin_application_test and builtin_resolver_test 2/2; remaining build 43/43, full 80/80. Clang 47/47 tasks and full 80/80. No failures, no sanitizer diagnostics, final Ninja no work.
```sh
cmake --build build-gcc -j2 --target builtin_application_test builtin_resolver_test
ctest --test-dir build-gcc -R '^(builtin_application_test|builtin_resolver_test)$' --output-on-failure
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
Extended builtin_application_test: all six special forms through native lexical path; ordinary unit; range ordering/key names/required attributes; signed/hex integer boundaries and wrong types, string alias bound, representation named flags and unknown bits, invalid masks/expression and budget, same-resolved snapshot unchanged on failures. No new allocation sweep or benchmark in this checkpoint. GCC log SHA256 fb1a68863a457ba5e22ce120d2184c3df55d96bfc00f667b32584cd14ee359b4, Clang c531d62b30019e779439e923d5b3a36029c270eb7ee671ee8bb65440e8e5ba5f. Logs retained locally. No MSVC/vendor/independent verification. WIP only.
