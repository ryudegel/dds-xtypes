# R0.33c-6 — annotation application forms and declaration composition regression

Parent c22578ca83a7f442b72f7e863b8f9ecbf6d3902b, tree 3731872ba82c6f00ee28843e5df23499bbed60a7.

## Standard disposition
Read supplied normative XTypes 1.3 §7.3.1.2.4–5 pp90–92 and IDL4.2 §7.2.3.1–2 p12 and §7.4.15.4.2 pp80–81 from extracted local PDF text. XTypes 1.3 explicitly permits case-insensitive annotation/member names, omitted values (including missing declared default), empty argument list equivalent to omission, repeated applications, and a single positional value for a one-member annotation (member name value is recommended, not forced here). IDL4.2 requires identifiers consistently spelled and required member arguments supplied; its two shortened forms are bare zero-member or one-member-with-default, and single positional argument for a one-member annotation. IDL grammar §7.4.15.3 requires parameters if parentheses are written. Resolved indexed apply behavior unchanged; named source form rejects empty argument list for IDL42, XTypes13 accepts it. The distinction of actual bare syntax is exposed by apply_bare; IDL42 multi-member all-default bare source not accepted. Already resolved member names (not raw token lexing) are required. XTypes annotation identifier namespace orthogonal to ordinary types (§7.3.1.2.4); that declaration/scope linkage, source lexical escaping, consistent redefinition, unknown-annotation handling, nested body types, any, additional annotation sites and applicability still open. No claim of complete parser or annotation namespace implementation.

## Implementation
NamedAnnotationArgument owns its normalized name and value; apply_named uses bounded ASCII case-folded member comparison, exact spelling in Idl42, duplicate and unknown argument rejection, shared remaining validation budget; no raw variant copy for selected values. apply_bare/apply_positional distinguish form and preserve previous indexed apply. All four routes converge at finish_apply. Attachment builder exposes matching add_custom_named/bare/positional, one quota/target validation and exception-safe publish path, retained metadata representation unchanged. Existing source/semantic model separation retained. Linear name lookup bounded by limits_.steps and max_name_bytes; performance unmeasured. No source grammar token validator or global names registry newly implemented. DeclarationMetadata existing composition root now directly tested on actual source, including explicit/default range diagnostic and repeated named/positional annotations. BuiltinSiteDetails header participates in composition build, not all its cases tested here.

## Verification
Exact 34 local source files (22 headers, 12 tests), verified against final remote manifest. 12/12 GCC Release and 12/12 Clang ASan/UBSan/LSan direct: previous nine tests plus annotation_source_forms_test, declaration_metadata_test and metadata_contracts_test. Allocation failure injection regression 97/97 per compiler for existing operations; new named forms tested for logical budget, duplicate/case/unknown/type errors and retry, not a new allocator failure sweep. Actual test commands g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude tests/TEST.cpp -o TEST-gcc && ./TEST-gcc; clang++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude tests/TEST.cpp -o TEST-clang && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./TEST-clang. /tmp/r033c6/logs retains 24 PASS logs. Metadata contract test initially reconstructed with one omitted clear() line; corrected to exact baseline hash and reran both compilers. Changed source hashes match tested blobs. CMake source registration only; 52 intended registrations, 40 not rerun. Remaining ScopeArena and ScopedDeclarationModel integration, annotation lexical namespace and applicability, full regression/model gate. No independent review request, no main/CDR/Actions/Windows changes. Next R0.33c-7 recover and test scope closure and integrate annotation namespace before dependent expansion.

## Exact local source closure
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
c1723f66971ccbf4bb0ac4b9b6b97da3b46270b3 include/dds/xtypes/detail/ScopeDefaults.hpp
0fe42ed383942241c0fa1fd48e50b63ba6ae9bde include/dds/xtypes/detail/SourceUsage.hpp
ae2d6eb782dfdd0c2a29c5bcbf389e271813f885 include/dds/xtypes/detail/TopicPolicy.hpp
f973dceccf1fac3804960c087028a4cfc1140a9c include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
38631bd1866ea5e4bd191acaf849f9f1f7b079b9 include/dds/xtypes/detail/TypeMetadata.hpp
9bfbe6ab7c5a26f0d001d1086f963e3e76400c38 include/dds/xtypes/detail/TypeUsage.hpp
52208e1e71b4a34f86eb8f8e4dfc0f3cd5357d52 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
7a73a3bfc3a861853a0fd677523b869afb6ec784 tests/annotation_attachments_test.cpp
68375f7fbe46823436331c39e3d1998c83902be3 tests/annotation_source_forms_test.cpp
79192735ae7af762bea5e526f79db364354be4d9 tests/annotation_test.cpp
8581b7d64518e247f798d871b517a3ce3a226b00 tests/declaration_metadata_test.cpp
3c1f7b5c4dfa8efe03bf398103fc70721e6bb455 tests/default_range_assessment_test.cpp
364cb72c02d77895ca94ed1f4a0a63c48af3b2b4 tests/idl_union_default_test.cpp
2ca12ce62192506748ea4a9d25021fa1decb37df tests/key_projection_test.cpp
9b4e9ca18786d9746e0488f6945e1f2985d12b20 tests/member_defaults_test.cpp
13b0b916cac7995176f6a0dc036e38d4ac5cc294 tests/metadata_contracts_test.cpp
75ac8cd5772857903ae775b7eba8bc5c21f46817 tests/model_allocation_failure_test.cpp
01993e95a88bb7a0c3429d8601386652e9028e1f tests/name_validation_test.cpp
2e54998f9525c0fa0c9c04d2b0b555508d2a4bb5 tests/numeric_ranges_test.cpp
