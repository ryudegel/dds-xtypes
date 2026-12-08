# R0.34 AnnotationMemberId — lower-module regression gate (WIP)
 
Date: 2026-12-08. Tested source commit: fb48b0c06603337f573b29f4ceb2353d22425e35.
 
## Scope and commands
 
Recovered exact remaining lower-module headers/tests from candidate Git blobs (AnnotationTypeView, BuiltinCatalog, ScopedAnnotationDeclarations and their tests). No additional production or test changes in this checkpoint. Existing CMake/Ninja caches reused; selected actual repository CMake modules, not the external targeted harness:
 
- `cmake -S source -B build-gcc '-DXTYPES_TEST_MODULES=annotations;model_ref;declaration_model'`
- `cmake -S source -B build-clang '-DXTYPES_TEST_MODULES=annotations;model_ref;declaration_model'`
- `cmake --build build-gcc -j2 && ctest --test-dir build-gcc --output-on-failure`
- `cmake --build build-clang -j1 && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang --output-on-failure`
 
Existing GCC 14.2 Release / Clang 17 Debug ASan+UBSan+LSan configuration preserved. Each 71/71 build tasks, 30/30 CTest PASS, exit 0. Per configuration: annotations 17, model_ref 2, declaration_model 11; 3 module dependency contracts included in those counts. Ninja final dry run: no work to do, both configurations. Local log SHA256:
 
- GCC: 2c32834f42591e9767189166a087c9a1c03daf9105ae78182d54284607334a20
- Clang: 7a31147b4c26c04a1903208525b24bf8469507dc4e10e615a639dacfff454a53
- Both actual dependency closures equal; 69 paths including build configuration. Local closure SHA256: ec2929cba3dd7cde9fb3d0207fcfdbb7b60582bfe7b506ecf989b1f198860b76. All 69 Git blob hashes verified against tested remote tree. See companion TESTED_CLOSURE file.
 
## Remaining gate
 
Prior exact lexical/graph targeted checks PASS; they do not substitute for complete dynamic_type CMake module verification. Direct Git DNS/network access unavailable in local sandbox; connector recovery of exact remaining six headers, nine absent tests and three stale tests required. Next: restore BuiltinApplication, DescriptorProperties, DescriptorContext, DescriptorConstruction, BindingFacade, DescriptorComparison and dynamic_type test sources from current candidate manifest, verify hashes, run full affected dynamic_type and integration gates; promote stable only after required gates pass. Then continue unified Annotation TypeRef/descriptor and normative public API. Full repository regression, PSM, Windows, and interoperability not asserted here. No Actions, paid resources, main or dds-cdr changes.
