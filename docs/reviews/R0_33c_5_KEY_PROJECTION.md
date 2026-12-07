# R0.33c-5 — structural key projection diagnostic

Parent 1edb89fe66a754f846aa55dc9c4f4733c5259488, tree fdfd2608fe3415e725c1572b7a563362bad9d340. Owner directs continued module implementation before external review.

## Normative basis and local decision
Read owner-supplied XTypes1.3 formal/2020-02-04 extracted clauses §7.2.2.4.4.4.8 pp45–46, §7.2.2.4.7 p50 and §7.3.1.2.1.14 p87. No explicit/inherited key designation means the aggregate as a topic type has no key. Nested keyed aggregate projects its keys; nested keyless structure projects members, subject to existing non_serialized exclusion; a nested union contributes at least its discriminator. Sequence length contributes independently of its element projection. No blanket rejection of an explicitly designated key with no projected value leaves established. Local structural classification distinguishes NoKey, EmptyProjection, ValueProjection; no automatic rejection and no claim that EmptyProjection means zero serialized bytes, no key hash, or a finite constructible value. ValueProjection is structural contribution, not proof of distinct possible values or DDS instance uniqueness. Key serialization, representation-dependent headers, KeyHash and recursive runtime feasibility remain later gates. IDL4.2 §8.3.3.5 describes @unit on an annotated element without listing a numeric-only restriction; do not introduce unproven restriction. Full annotation source namespace/applicability remains open.

## Implementation
TypeArena::key_projection_status resolves aliases, distinguishes root struct and union designation, and reuses validated effective struct keyedness (move already computed vector<bool> into immutable arena) and existing union caches. Traverses selected struct member and base, alias, array edges with visited set and bounded work. No array element expansion, sample construction, independent type model, new validation rejection or wire dependency. Sequence length, union discriminator, primitive/string/enum/bitmask are treated as value-bearing structural contributions after existing freeze validation. Query allocates a visited bit-vector proportional to arena size and a worklist; no new wire-path claim or measured performance impact. Existing selected-key validation unchanged. Existing local restrictions (map/bitset selected key rejection) unchanged. For recursive external-only projected paths report empty structural projection, not a runtime constructibility decision.

## Evidence
Reused exact 22 prior local files, changed TypeArena and new key_projection_test, yielding 23 source files (14 headers, 9 tests). Local original header hash 844ec30f86b693358d56b8a8fe4912940f4ddd4c; new f973dceccf1fac3804960c087028a4cfc1140a9c and test 2ca12ce62192506748ea4a9d25021fa1decb37df match remote blobs. GCC14.2 Release and Clang17 ASan/UBSan/LSan direct 9/9 each. Prior 97 allocation-failure points each pass, unchanged counts. New test covers unkeyed roots, empty nested/hidden members, aliases, inherited key, huge multidimensional arrays without expansion, sequence length, keyed/unkeyed unions and inherited discriminator, recursive external references, mixed scalar keys, invalid node, insufficient budget and snapshot isolation. Strict -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror, GCC -O2; Clang -O0 -g0 -fsanitize=address,undefined -fno-omit-frame-pointer; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Logs /tmp/r033c5/logs; first sequential command timed out after 5 pairs, remaining 4 pairs rerun successfully using bounded parallel execution, no failed test claimed from timeout. CMake source registration added but not configured. 51 intended registrations, 42 not rerun; no complete model GO. ScopeArena, DeclarationMetadata integration not yet compiled; no vendor, native Windows, full fuzz, full performance or wire claims. NEXT R0.33c-6 recover exact remaining source closure and run full integration, annotation namespace/applicability, regression before expanding dependent modules. No external review request, no main/CDR/Actions/Windows delivery.

## Exact local closure
2d1ce7ffe8393fee3bca485df47d0c2bb5f7d5f8 include/dds/xtypes/detail/Annotation.hpp
f97d76ee388b7837957db2a44e885adf0b3dff50 include/dds/xtypes/detail/AnnotationAttachments.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
636cdf24a0069661ce25b5287822d70f6e87745d include/dds/xtypes/detail/MemberDefaults.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
747fb4756dad46049cb48c0a371e601c25847bb8 include/dds/xtypes/detail/NumericRanges.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
c1723f66971ccbf4bb0ac4b9b6b97da3b46270b3 include/dds/xtypes/detail/ScopeDefaults.hpp
f973dceccf1fac3804960c087028a4cfc1140a9c include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
38631bd1866ea5e4bd191acaf849f9f1f7b079b9 include/dds/xtypes/detail/TypeMetadata.hpp
52208e1e71b4a34f86eb8f8e4dfc0f3cd5357d52 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
7a73a3bfc3a861853a0fd677523b869afb6ec784 tests/annotation_attachments_test.cpp
79192735ae7af762bea5e526f79db364354be4d9 tests/annotation_test.cpp
3c1f7b5c4dfa8efe03bf398103fc70721e6bb455 tests/default_range_assessment_test.cpp
364cb72c02d77895ca94ed1f4a0a63c48af3b2b4 tests/idl_union_default_test.cpp
2ca12ce62192506748ea4a9d25021fa1decb37df tests/key_projection_test.cpp
9b4e9ca18786d9746e0488f6945e1f2985d12b20 tests/member_defaults_test.cpp
75ac8cd5772857903ae775b7eba8bc5c21f46817 tests/model_allocation_failure_test.cpp
01993e95a88bb7a0c3429d8601386652e9028e1f tests/name_validation_test.cpp
2e54998f9525c0fa0c9c04d2b0b555508d2a4bb5 tests/numeric_ranges_test.cpp
