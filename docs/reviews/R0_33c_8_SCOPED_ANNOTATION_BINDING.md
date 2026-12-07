# R0.33c-8 — bind resolved annotation declarations into scoped composition

Parent 772aadd9b76ec0b32cd94b40f13f6a82be31b79e, tree a81a0ae8b40117de7020793d0d9595090dd8e9a4.

## Standards and policy
Read owner-supplied XTypes 1.3 §7.3.1.2.4 pp90–91 and IDL4.2 §7.4.15.4.1 pp79–80 (extracted normative text). IDL recommends accepting consistent repeated annotation definitions. This checkpoint implements only a resolved parameter-schema consistency rule on repeated binding of an existing lexical handle: same name/order, explicit-default presence and value, resolved primitive kind/string kind+bound or exact enum node identity. Alias chains resolve in the same arena. This is a conservative local resolved-profile rule, not a full IDL equivalence algorithm (body-local const/enum/typedef declarations, any, repeated lexical declaration syntax, unknown annotations, NaN/signed-zero equivalence, additional application sites remain open). Existing registry duplicate-declaration behavior stays unchanged; the frontend must reuse the same local lexical handle for a repeated resolved definition. No normative wire identity or type equivalence asserted.

## Implementation
ScopedAnnotationDeclarations/Builder in declaration_model owns immutable shared pointers to existing AnnotationDeclaration objects keyed by source symbol; checks ownership, exact frozen arena, canonical source name and complete coverage of lexical annotation declarations. Repeated consistent bind retains first pointer, inconsistent bind changes nothing. Existing TypeArena and metadata remain sole authorities; no new data nodes. AnnotationDeclaration exposes its immutable arena reference, AnnotationAttachments exposes sparse const application visitation, ScopeRegistry exposes annotation_count. ScopedDeclarationModel optional catalog parameter preserves previous API defaults, rejects missing catalog when lexical annotation declarations exist, checks exact scoped snapshot and canonical declaration membership of attached custom annotations. If explicit catalog supplied, even a structurally equal different declaration object is not a valid application; callers use canonical pointer returned by bind/lookup. Raw DeclarationMetadata and old scoped composition without lexical annotation declarations remain compatible with foreign parameter arenas and raw metadata. This is an explicit local source publication contract, not a standard API. No full source-order parser linkage: resolved catalog cannot prove when each attachment became visible; caller owns parser ordering. Budgeted checks count entries/parameters/alias visits, not exact time/bytes; default comparisons are bounded by declaration-local existing value limits. No new allocation fault sweep of the catalog yet; existing 97 sites retested.

## Actual verification
Recovered previous interrupted R0.33c-7, confirmed remote HEAD was already committed. Fresh R0.33c-8 GCC14.2 Release and Clang17 ASan/UBSan/LSan 20/20 executable tests each, 40 fresh compile+execute PASS logs. Strict C++17 -Wall -Wextra -Wpedantic -Wshadow -Werror; GCC -O2, Clang -O0 -g0 -fsanitize=address,undefined -fno-omit-frame-pointer, ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. New test covers ordinary/annotation names coexist, same-arena identity, exact scope snapshot, missing bindings, repeated consistent alias type vs primitive, changed default, missing default, entry/work quotas, canonical attachments, wrong arena and immutable publication. Existing allocation failure 97/97 per compiler. Restored all three previously missing headers (two manual reconstruction mismatches corrected to exact hashes before final module check). All 7 module dependency contracts plus complete header inventory executed with cmake -DXTYPES_HEADER_ROOT=... -DXTYPES_MODULE=MODULE -P cmake/CheckModuleDependencies.cmake; 8/8 pass on final exact header set. All 33 headers and 20 tests plus 3 build files (56/82 source/build files) restored and verified. Remaining 26 test sources not restored/run. 54 intended registrations (46 executable tests + 8 contracts); 28 tested per compiler-equivalent suite (20 executable tests fresh each; 8 CMake checks compiler-independent). No complete CMake build/CTest, full model GO, full fuzz, vendor or native MSVC claim. Logs /tmp/r033c8/logs8. NEXT R0.33c-9 restore remaining test sources, actual full CMake regression, verify source applicability and consistent redefinition outstanding limitations, audit legacy parity before dependent modules. No independent review request, main/CDR/Actions/Windows delivery.

## Exact local closure
449b9513b27c7b0367d7795c99ec9f929761817c cmake/CheckModuleDependencies.cmake
c744799f1e3900791badf6cce869a913abe6962d cmake/XTypesModules.cmake
5792819e51caf233abf1fe48d2866d2634354538 include/dds/xtypes/detail/AggregateResolver.hpp
be46368d09b3741d38b2ee1466cb45949919542e include/dds/xtypes/detail/Annotation.hpp
a89ee229600343295c9139f356d778f3a5b03b4a include/dds/xtypes/detail/AnnotationAttachments.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
a2541ea3cb892fc48a6dd959d07855e3f06de54c include/dds/xtypes/detail/BuiltinDetails.hpp
f97a24a230daecb46354bb532c67bc8af7c5697a include/dds/xtypes/detail/BuiltinResolver.hpp
9dfd739fa0af4fe22db5b41d851ed6684e26ad37 include/dds/xtypes/detail/BuiltinSiteDetails.hpp
a5e5f5519fe07c736598f9829a15c43a0eb44e7b include/dds/xtypes/detail/DeclarationMetadata.hpp
6a5f5dcb753295f5a33239407e2c176e2606448a include/dds/xtypes/detail/EnumeratedResolver.hpp
636cdf24a0069661ce25b5287822d70f6e87745d include/dds/xtypes/detail/MemberDefaults.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
a0225076b62078ecdbcec6664d8eae3f4f8f3ed2 include/dds/xtypes/detail/MetadataContracts.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
747fb4756dad46049cb48c0a371e601c25847bb8 include/dds/xtypes/detail/NumericRanges.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
6740844950f801690668a9f0b96cb79f9ca6f11b include/dds/xtypes/detail/ScopeArena.hpp
c1723f66971ccbf4bb0ac4b9b6b97da3b46270b3 include/dds/xtypes/detail/ScopeDefaults.hpp
5a88200c7c07128d4f1337953c461660d6ed90a6 include/dds/xtypes/detail/ScopeRegistry.hpp
867aff8bcb0e42b145184002462fe11f929e397d include/dds/xtypes/detail/ScopeSession.hpp
1e5827f64ac898557748771d5cda1d12111ee460 include/dds/xtypes/detail/ScopedAggregateResolver.hpp
482f967fdc76712137d2bdbafcf73c9c930a297b include/dds/xtypes/detail/ScopedAnnotationDeclarations.hpp
3daa31a25eb62352c8a99c472ceca147f78cc363 include/dds/xtypes/detail/ScopedDeclarationModel.hpp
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
1ae35e06aa42ad253c0b24cabbbe5a116b0d3332 tests/scoped_annotation_declarations_test.cpp
908eb86f59efc8e80cecd5012a3bdbfe8c37eb58 tests/scoped_declaration_model_test.cpp
2ead9ec77cd5af7c120d0da2ff6b9dc835d407cc CMakeLists.txt
