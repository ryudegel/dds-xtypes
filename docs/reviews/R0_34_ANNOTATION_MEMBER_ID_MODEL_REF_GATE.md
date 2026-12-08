# R0.34-AnnotationMemberId — model_ref gate (WIP)

Parent 3e00596f0d77daf3160518a91053eef63defa72d, tree 525c2972c9e0008599a50de3b799ac24b524314f. Stable xtypes-redesign remains 52081174276a9e2acaae65e645c8d47903032823.

R0.34-AnnotationMemberId WIP — independent model_ref gate verified on exact candidate headers. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each built 4/4 tasks and passed 2/2 CTest (standalone TypeRef/TypeEquality headers, extended type_ref_test and model_ref dependency contract). Added direct equality regression at type and struct-member sites across independent arenas (same/different/unknown/zero IDs, symmetry and budget exhaustion). This is internal exact retained equality, NOT public normative equals. No production changes in this checkpoint. TypeGraphDraft and annotation_lexical_attachment_test still not built; full affected module regression and stable promotion remain blocked. See docs/reviews/R0_34_ANNOTATION_MEMBER_ID_MODEL_REF_GATE.md. Old ZIP is 21 commits behind, direct Git DNS failure, previous OBJ absent; only selected source closure restored. Next recover exact graph and dependent headers/tests and run integration; do not promote before full gate. No Actions, paid resources, main or dds-cdr changes.

## Normative evidence
Owner Library formal-20-02-04.pdf SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae verified in current container; printed p193/PDF page 209 rendered and visually inspected, §7.5.2.7.4–7. The standard descriptor equality is all Table 53 properties; actual aggregate member ID is separate from index; auto ID max+1. Native retained comparison is not that public contract. No 1.4 use.

## Actual verification
CMake/Ninja configured only model_ref from partial mirror. All 27 unchanged source/build inputs in actual closure verified against the pinned Git tree; new test blob verified equal to local tested SHA. Closure below. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each 4/4 build tasks, 2/2 CTest. GCC log SHA256 f125224259eb7e5ebdb164fc100cd8facf3590b4d315adf00b6899b2ff28a8cc; Clang log 47ad04a77a29e43b6703f117cc58772d5eb3e671b0e1386f9fc5be5d897c4366. No claim for lexical, graph, all-module, Windows, vendor or independent review tests.

Commands:
    cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=model_ref -DCMAKE_BUILD_TYPE=Release
    cmake --build build-gcc -j2
    ctest --test-dir build-gcc --output-on-failure
    cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=model_ref -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
    cmake --build build-clang -j2
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang --output-on-failure

Actual tested 28 source/build hashes:
```
d4c9ea79324d1d01c1fc9edc6d7e6059311629a2 CMakeLists.txt
57ccdb7f97e60e7278932f2b61a836cfc9173cce cmake/CheckModuleDependencies.cmake
2f34ebcda814ec15cea4a47324fec6925e0e52fb cmake/XTypesModules.cmake
13ff6f935a0f288726e5459d1943cafa6b999d98 include/dds/xtypes/detail/Annotation.hpp
beb77600d03f4ae0325456bc9add91d1d0992f38 include/dds/xtypes/detail/AnnotationAttachments.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
a2541ea3cb892fc48a6dd959d07855e3f06de54c include/dds/xtypes/detail/BuiltinDetails.hpp
20a7f6dd8ced96f6228362505968635aa52e5df3 include/dds/xtypes/detail/BuiltinResolver.hpp
bee530fe62a1cd64dcf25bd737bc07dc3a7b11c7 include/dds/xtypes/detail/BuiltinSiteDetails.hpp
b773e9e3698567e3199c1749da4db1ef2192478c include/dds/xtypes/detail/DeclarationMetadata.hpp
bce7624d424832a5618d7bd6d8b0658c54afa4cd include/dds/xtypes/detail/MemberDefaults.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
a0225076b62078ecdbcec6664d8eae3f4f8f3ed2 include/dds/xtypes/detail/MetadataContracts.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
e74e5e146d26889edd2d7f45a585478710784c07 include/dds/xtypes/detail/NumericRanges.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
3da0497897f7764eded4a21ca44d9f2c30c2e90a include/dds/xtypes/detail/ScopeDefaults.hpp
0fe42ed383942241c0fa1fd48e50b63ba6ae9bde include/dds/xtypes/detail/SourceUsage.hpp
ae2d6eb782dfdd0c2a29c5bcbf389e271813f885 include/dds/xtypes/detail/TopicPolicy.hpp
0553a64e4f7a0a6763b8f7d685a98e28536abe74 include/dds/xtypes/detail/TypeArena.hpp
5dba232f04ba1ed13ebb06918d0ad678b99ca145 include/dds/xtypes/detail/TypeEquality.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
0d76ba65871bad4672d9b21fb0c7e858bf0baa1d include/dds/xtypes/detail/TypeMetadata.hpp
337b3e9423ce78e7fb1e6b1c2aa3c2b7c40de654 include/dds/xtypes/detail/TypeRef.hpp
e05fbe6486559ad1a34939f34995591b12a7e6bb include/dds/xtypes/detail/TypeUsage.hpp
bd059d8f5e06d33704305a551e9e5fb0193540f0 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
cc41d415ec032cacd9693121db627af7151059dd tests/type_ref_test.cpp
```
