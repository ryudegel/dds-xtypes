# R0.33c-7 — orthogonal annotation namespace and scoped composition regression

Parent 4760c0e38d64421695dd3020d7f3d3b551c3ff04, tree 2fe7cab7f707188f6606e2de0e4413e6635af55c.

## Standards and scope
Read supplied XTypes1.3 formal/2020-02-04 §7.3.1.2.4 p90 and §7.3.1.2.5 pp91–92: annotation identifiers are orthogonal to ordinary type identifiers and case-insensitive. IDL4.2 formal/22-06-02 §7.4.15.4.1–2 pp80–81: scoped annotation names, consistent repeated definitions should be accepted, malformed definitions are errors; ordinary identifier spelling rules §7.2.3.1–2. This checkpoint provides resolved lexical annotation identity only, not semantic declaration publication. Separate terminal namespace, optional exact spelling for IDL42 callers; qualifying ordinary scopes retain existing spelling checks, no annotation-use introduction into ordinary lookup. The latter is a local source policy, not a claim about every IDL grammar profile. Duplicate name registration is rejected at the low-level registry; accepting consistent semantic redefinitions remains a higher-layer task. Built-in keyword annotations, annotation bodies, unknown-annotation policy and additional sites not claimed.

## Changes
ScopeRegistry adds Annotation symbol kind and separate terminal map keyed by the same actual scope identity and folded identifier, using existing symbol array, scope hierarchy, input/entry/byte/work budgets. Existing lookup_path handles ordinary and annotation terminal lookup; ordinary introduction and potential guards unchanged. New registration has rollback on map insertion failure; no separate data NodeId, no graph mutation. ScopeSession exposes active-scope methods. ScopeArenaBuilder/ScopedTypeModel use SourceAnnotationRef with private owner and scope symbol identity; verify foreign owner and older snapshot bounds. No semantic AnnotationDeclaration binding yet, no reverse module dependency. Annotation refs identify a name, not a fully defined annotation or TypeObject. Current name registration permits existing available scope kinds; grammar-specific declaration site restrictions belong to frontend. New allocator-failure sweep for annotation registry itself remains open.

## Actual validation
Recovered seven more exact headers (ScopeRegistry, ScopeSession, ScopeArena, SourceCompleteness, SourceNames, ScopedTypeUsage, ScopedDeclarationModel) and seven test files including new annotation_namespace_test, plus three build files. Prior 34 source files byte-verified unchanged. Exact local closure 51 source/build files (29 headers, 19 test sources, 3 build files). Fresh GCC14.2 Release and Clang17 ASan/UBSan/LSan: annotation_namespace_test, scope_registry_test, scope_potential_test, scope_session_test, module_defaults_test, scope_arena_test, scoped_declaration_model_test each PASS. Prior 12 executables per compiler rerun from R0.33c-6 binaries after confirming unchanged 34-file dependency closure; all passed, including 97 allocator failure positions each. Thus 19/19 executable tests per compiler (7 fresh, 12 unchanged binary reruns), not a complete rebuild. Original scope_arena_test and scoped_declaration_model_test now actually compiled and run, including R0.33c-2 source publication default check. New scope_arena_test adds same-name type/annotation, foreign owner, later snapshot rejection. New namespace test covers lexical lookup/shadowing/qualified/escaped names, independent ordinary lookup, invalid spelling, quotas and incomplete scope rejection. Initial test used reserved IDL keyword Long for a quota case; corrected to Larger and rerun.

GCC direct: g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude tests/TEST.cpp -o TEST-gcc && ./TEST-gcc. Clang direct: clang++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude tests/TEST.cpp -o TEST-clang && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./TEST-clang.
Actual selected CMake configure/build: cmake -S . -B build-scope -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=scope -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-Wshadow; cmake --build build-scope -j2; ctest --test-dir build-scope --output-on-failure => 6/6 (5 executable tests + module_scope_dependencies, overlapping direct tests). Also cmake -DXTYPES_HEADER_ROOT=$PWD/include/dds/xtypes/detail -DXTYPES_MODULE=scope_binding -P cmake/CheckModuleDependencies.cmake PASS. Local logs /tmp/r033c7/logs. Full inventory 53 intended registrations (45 executable, 8 contracts), 19 executable + 2 contract tests executed, 32 not rerun. Full all-module configure/build not executed. No whole-model GO, independent review, native Windows, vendor, full fuzz, performance or wire claims. No main/CDR/Actions/Windows changes. NEXT R0.33c-8: bind resolved source AnnotationDeclaration objects to namespace handles at composition boundary, semantic consistent redefinition and applicable source sites, recover remaining 29 files and full regression. Preserve user request to continue without routine independent review interruption.

## Exact local source/build closure
9b1dbe9eb3fc5c7aaa586e75fa2d7610802e4773 include/dds/xtypes/detail/Annotation.hpp
d53faa357735972d8a671251b684a9f1bae606b8 include/dds/xtypes/detail/AnnotationAttachments.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
a2541ea3cb892fc48a6dd959d07855e3f06de54c include/dds/xtypes/detail/BuiltinDetails.hpp
f97a24a230daecb46354bb532c67bc8af7c5697a include/dds/xtypes/detail/BuiltinResolver.hpp
9dfd739fa0af4fe22db5b41d851ed6684e26ad37 include/dds/xtypes/detail/BuiltinSiteDetails.hpp
a5e5f5519fe07c736598f9829a15c43a0eb44e7b include/dds/xtypes/detail/DeclarationMetadata.hpp
636cdf24a0069661ce25b5287822d70f6e87745d include/dds/xtypes/detail/MemberDefaults.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
a0225076b62078ecdbcec6664d8eae3f4f8f3ed2 include/dds/xtypes/detail/MetadataContracts.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
747fb4756dad46049cb48c0a371e601c25847bb8 include/dds/xtypes/detail/NumericRanges.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
6740844950f801690668a9f0b96cb79f9ca6f11b include/dds/xtypes/detail/ScopeArena.hpp
c1723f66971ccbf4bb0ac4b9b6b97da3b46270b3 include/dds/xtypes/detail/ScopeDefaults.hpp
858be8e513b60d1848a4b277015ac173d2695aee include/dds/xtypes/detail/ScopeRegistry.hpp
867aff8bcb0e42b145184002462fe11f929e397d include/dds/xtypes/detail/ScopeSession.hpp
6bc6f86346f2c4eb8f518dd5e4316ed0d706c47a include/dds/xtypes/detail/ScopedDeclarationModel.hpp
e2abe32a7641f39cb349a9ad6d9fcd27b716dd8f include/dds/xtypes/detail/ScopedTypeUsage.hpp
9580c9e771b203b515a16f9a428d428dfdbbac59 include/dds/xtypes/detail/SourceCompleteness.hpp
e1a9d2e56396025b0c389e55b3bbf7652e8ed4e3 include/dds/xtypes/detail/SourceNames.hpp
0fe42ed383942241c0fa1fd48e50b63ba6ae9bde include/dds/xtypes/detail/SourceUsage.hpp
ae2d6eb782dfdd0c2a29c5bcbf389e271813f885 include/dds/xtypes/detail/TopicPolicy.hpp
f973dceccf1fac3804960c087028a4cfc1140a9c include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
38631bd1866ea5e4bd191acaf849f9f1f7b079b9 include/dds/xtypes/detail/TypeMetadata.hpp
9bfbe6ab7c5a26f0d001d1086f963e3e76400c38 include/dds/xtypes/detail/TypeUsage.hpp
52208e1e71b4a34f86eb8f8e4dfc0f3cd5357d52 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
7a73a3bfc3a861853a0fd677523b869afb6ec784 tests/annotation_attachments_test.cpp
2c2bbfb4a1298a48b23deb4050f9618975e2a5a0 tests/annotation_namespace_test.cpp
68375f7fbe46823436331c39e3d1998c83902be3 tests/annotation_source_forms_test.cpp
79192735ae7af762bea5e526f79db364354be4d9 tests/annotation_test.cpp
8581b7d64518e247f798d871b517a3ce3a226b00 tests/declaration_metadata_test.cpp
3c1f7b5c4dfa8efe03bf398103fc70721e6bb455 tests/default_range_assessment_test.cpp
364cb72c02d77895ca94ed1f4a0a63c48af3b2b4 tests/idl_union_default_test.cpp
2ca12ce62192506748ea4a9d25021fa1decb37df tests/key_projection_test.cpp
9b4e9ca18786d9746e0488f6945e1f2985d12b20 tests/member_defaults_test.cpp
13b0b916cac7995176f6a0dc036e38d4ac5cc294 tests/metadata_contracts_test.cpp
75ac8cd5772857903ae775b7eba8bc5c21f46817 tests/model_allocation_failure_test.cpp
89462a3065a37a7212be3eb727cfedafdb286215 tests/module_defaults_test.cpp
01993e95a88bb7a0c3429d8601386652e9028e1f tests/name_validation_test.cpp
2e54998f9525c0fa0c9c04d2b0b555508d2a4bb5 tests/numeric_ranges_test.cpp
f3ced67d12d86c7e54a6986fdb6d10eda3acf814 tests/scope_arena_test.cpp
d904878aa2f2faaee594116a21b88f730bbcaab6 tests/scope_potential_test.cpp
239b36887eb106c10368e00af376e440731003e3 tests/scope_registry_test.cpp
f28f2dad8c8da2ded7edc2ea7bd3e7dcaf125a5c tests/scope_session_test.cpp
908eb86f59efc8e80cecd5012a3bdbfe8c37eb58 tests/scoped_declaration_model_test.cpp
b60b00c8562a43564e2c9afb331fa1d987e20c05 CMakeLists.txt
449b9513b27c7b0367d7795c99ec9f929761817c cmake/CheckModuleDependencies.cmake
46eb2ca5b259993da785f5d41d6133b96859b86c cmake/XTypesModules.cmake
