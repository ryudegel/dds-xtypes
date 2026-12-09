# R0.34 descriptor mapping parity and collection-name uncertainty

## R0.34 descriptor mapping parity and collection-name uncertainty (2026-12-09)
- Parent WIP bd6db7074261088ae161b34ba74a748a4b32260b; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner-uploaded source ZIP recovered all 131 exact parent source/build blobs; remote tree ff8c1b8f8405fbb83692f94175976205d2af608f matched manifest 131/131. New independent build directories, previous caches unavailable in resumed chat.
- Added Traditional TypeDescriptorOperations and MemberDescriptorOperations pointer/status/out mapping to existing shared copy, equals and supported-subset checks. Modern annotation_descriptor(index) value access on MemberReference, TypeReference, BuilderReference and AnnotationDescriptorValue apply overloads reuse native storage/validation; original native candidate calls retained. Nil/error/unknown decisions preserve existing boundary contracts. No installed public PSM/ABI claim.
- XTypes 1.3 owner PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae: §7.2.2.4.3 Table 7 p38 visually inspected; §7.5.2.4.3/.6/.7/.10 pp188–189, §7.5.2.7.1/.4/.7 pp192–193 and Annex C pp295–298 text inspected. Collection names are implicit, not arbitrary caller names. Without canonical name projection, both empty and syntactically valid nonempty names return Unsupported rather than false confidence; locally invalid identifier and invalid shape still return Invalid. No canonical naming algorithm invented; native anonymous collection creation and equality unchanged. This is a conservative subset correction, not completion of collection name semantics.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CMake/Ninja: each 20/20 targeted build tasks, 11/11 CTest PASS (10 affected executables and dynamic_type dependency contract); final verbose rerun also 11/11, no sanitizer diagnostics. All five changed Git blobs match local compiled bytes; candidate manifest 131/131 verified after tests, blob 4230418a3ba9902bdb60e640f718e0999a79d5ac. Last full 85/85 remains bd6db70; no new full-suite or independent header-check run.
- NEXT: close canonical collection name projection policy (without fabricating normative spelling), contextual ANY and general enum/bitmask/source provenance equality and consistency, then exact Traditional/Modern PSM mapping and public allowlist. First enum bootstrap without a reference remains open. Stage 6 is not complete; normative DDS-PSM-Cxx machine-consumable headers, Windows, vendor runtime and independent review gates remain open. No stable/main/dds-cdr/Actions/paid resources changes.
- Evidence: docs/reviews/R0_34_DESCRIPTOR_MAPPING_PARITY.md.

## Change and dependency scope

Two implementation headers and three tests changed. Traditional wrappers convert shared Status values to the existing DDS return-code candidate. The second descriptor may be nil for equality; a nonnil descriptor requires its options. Copy and checks use the existing shared transaction/out semantics, not a second descriptor implementation. Modern value annotation access returns a detached descriptor through the existing reflection path; applying it uses the same native builder path. The old raw annotation access is retained for internal compatibility. The new annotation_descriptor name is an internal convenience, not an OMG public signature.

The collection change corrects only the name-related uncertainty in the local property checker. Shape checks and invalid-name rejection remain in place. It deliberately does not claim a unique canonical collection name, change the semantic graph, or block native anonymous construction. Existing equality uses ordinary collection identity semantics; no TypeObject/wire change.

Reverse include closure from DescriptorProperties.hpp and BindingMapping.hpp: DescriptorProperties, DescriptorContext, DescriptorConstruction, DescriptorComparison, BindingFacade, BindingMapping. All 10 direct/transitive executable consumers compiled and executed. No other production header transitively includes this closure outside dynamic_type. The module dependency contract passed. Separate standalone header compilation and full stage regression were not rerun.

## Reproduction

From the pinned candidate source, configure two isolated directories:
```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
targets='binding_mapping_test descriptor_context_test descriptor_properties_test descriptor_construction_test descriptor_comparison_test annotation_type_ref_test binding_facade_test builtin_occurrence_test enumerated_binding_test factory_lifecycle_test'
pattern='^(binding_mapping_test|descriptor_context_test|descriptor_properties_test|descriptor_construction_test|descriptor_comparison_test|annotation_type_ref_test|binding_facade_test|builtin_occurrence_test|enumerated_binding_test|factory_lifecycle_test|module_dynamic_type_dependencies)$'
cmake --build build-gcc --target $targets -j2
ctest --test-dir build-gcc -R "$pattern" -V
cmake --build build-clang --target $targets -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -R "$pattern" -V
```
Actual build split into first five and remaining five targets; final rerun executed all 11 tests together. Strict warnings -Wall -Wextra -Wpedantic -Wshadow -Werror and target cxx_std_17. GCC final CTest 0.12 s, Clang 4.36 s (not benchmarks). Local log SHA256:
- GCC first build 8e5b33243d42b06d0f1df159ba0b33f73cae612911ecfc6f73de8e0f97d0a177
- GCC second build 84b461a3b3959953ef15616d0f17febc423780f455e10e637d300e78c7c2c75b
- GCC final CTest 8fc319c53b9c89bc1a984cae89825d6747cd0ad931068806198d10c82aead081
- Clang first build 766e6d8b51d4bb1274f3dd1f9e9af760361e7ea17b9b4e7914f788254f35060d
- Clang second build 6929ecc42906677807d4d28badb2cba59bf60f9643e167ebbc01362be09df618
- Clang final CTest 05acfab4602f2c32fb338c7af1011e68edf795a70178ad446f424b34c6a40075

No claim of complete standard conformance or new independent review. Source manifest records all 131 candidate build inputs, not a claim every input was compiled during the impact-selected run.
