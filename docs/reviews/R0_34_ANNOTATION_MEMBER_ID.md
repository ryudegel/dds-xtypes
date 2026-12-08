# R0.34-AnnotationMemberId — WIP, partially verified

Parent 52081174276a9e2acaae65e645c8d47903032823, tree 573428e6787399366f038055622eaeb1334080ec. Stable redesign branch remains parent; recovery branch is the candidate. Do not discard candidate or present it as a completed module. 40 actual local source closure hashes match the candidate manifest (below). Local workspace is still partial/stale outside the tested closure. Direct git ls-remote still DNS failure; connector works. Restored latest AnnotationAttachments.hpp by exact Git blob delta. Remote-only graph/equality/test deltas stored durably, not yet built.

## Normative basis and policy
Owner Library formal-20-02-04.pdf SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae verified; printed p193/PDF209 rendered and visually inspected. Table 51 (p189) treats ANNOTATION_TYPE as aggregated; §7.5.2.7.5–6 require actual ID distinct from index and max+1 for unspecified insertion. §7.5.2.5 refers to strict range in §7.2.2.4.4.4.4. Annex B CommonAnnotationParameter has member_flags and member_type_id but no MemberId, Complete/MinimalAnnotationParameter sequences ordered by name/name_hash. Hence dynamic identity is retained as optional native metadata, not encoded into or inferred from Annex B. Existing ID-less declarations remain ID-less. Native assign_missing_member_ids is explicit local identity allocation (not original ID recovery or normative wire projection); known IDs preserved, missing IDs assigned after current max in retained order, zero first if none. Insertion into mixed/unknown IDs rejected until assignment. Strict native range reused; no 1.4 beta. Source canonical binding compares optional IDs exactly to avoid losing known identity, a native preservation policy, not a new claim of normative source redefinition. Public MemberDescriptor sentinel mapping and annotation DynamicType integration remain open.

## Implementation
- AnnotationParameter optional member_id default absent; immutable declaration constructor validates strict range/duplicate known IDs and clones field with default. Existing source declarations without IDs unchanged.
- AnnotationMemberView get_id and AnnotationTypeView get_member(id) bounded lookup; Builder insertion assigns max+1 or requested explicit ID; preserves old IDs on insertion, foreign-arena remap, copy and default edit. Explicit assign_missing_member_ids uses temporary immutable declaration, rejects exhaustion and is no-op if all known; rollback retained.
- ScopedAnnotationDeclarationBuilder exact native canonical binding includes optional identity. Both existing TypeGraphDraft parameter clone paths patched to preserve ID and TypeEquality exact retained comparator includes optional ID. Extended annotation_lexical_attachment_test asserts known ID survives pending/imported root and member copies and differing/absent identities compare unequal. Graph/equality/test delta are remote-only and have not been compiled/run against exact candidate; cannot claim graph integration success.
- Existing annotation source policy, TypeObject projection and public PSM unchanged.

## Actual verification
GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan selected annotation_test and annotation_type_view_test 2/2 each; both independent changed header checks compiled. Each retained configuration rebuilt two test objects and two header objects, linked two executables, final targeted Ninja no work. Separate declaration_model configs compiled scoped_annotation_declarations_test 1/1 each. Total 3/3 selected tests per compiler, not full module. New tests for explicit low/high IDs, max+1 at middle insertion, strict range, duplicate, exhaustion, foreign import, old snapshot, missing provenance, explicit assignment and canonical scope ID mismatch. Allocation sweeps 19 insertion, 14 default, 67 import, 13 ID assignment =113 positions per compiler. Actual selected logs SHA256: annotation GCC adaafa4f6ade97bee1ce4bc7ed1805731c50c7e2b1fe6a5942c84a754aaf1be4; Clang 4c70a59170e12a861d3ae8bf82e3c9950589e55bba37b1ff0bf1bcf860ad2283; scoped GCC 6ececf4eade57ce036eee8165c3cbe8d3e6de5713ce4d50017bc53601175bd61; Clang 8dc84a3879bc1b432a02f76430dab6385836c1f26210ed36dbc337cfae2850f4.
No full dependency contract, graph/equality candidate compile, full module, repository regression, Windows, vendor, independent, fuzz/performance result. Last full regression c-20 historical. Retain exact source and existing builds where possible.

Actual tested 40-file closure (local git hash-object):
d4c9ea79324d1d01c1fc9edc6d7e6059311629a2 CMakeLists.txt
57ccdb7f97e60e7278932f2b61a836cfc9173cce cmake/CheckModuleDependencies.cmake
2f34ebcda814ec15cea4a47324fec6925e0e52fb cmake/XTypesModules.cmake
13ff6f935a0f288726e5459d1943cafa6b999d98 include/dds/xtypes/detail/Annotation.hpp
beb77600d03f4ae0325456bc9add91d1d0992f38 include/dds/xtypes/detail/AnnotationAttachments.hpp
c7845281e313cd1b39ec89593da72631164edf63 include/dds/xtypes/detail/AnnotationTypeView.hpp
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
628a2b90ddc24aba67c9dcb65910407c94a87bbe include/dds/xtypes/detail/ScopeArena.hpp
3da0497897f7764eded4a21ca44d9f2c30c2e90a include/dds/xtypes/detail/ScopeDefaults.hpp
252a0706ca15e7b5120b851747bbf5873366ff81 include/dds/xtypes/detail/ScopeRegistry.hpp
129cf17d8d1786637dbff0db1cec0d81761858e8 include/dds/xtypes/detail/ScopeSession.hpp
7386119d2b59a5d8299715bdd51372926fa41dfc include/dds/xtypes/detail/ScopedAnnotationDeclarations.hpp
732734f97c6ccf415cb964025736ad425702d9b2 include/dds/xtypes/detail/ScopedDeclarationModel.hpp
655f5881db4bc44e2fd649fa3b1675c7d69fbf2a include/dds/xtypes/detail/ScopedModuleAnnotations.hpp
8b425d1b78031333e94b98d74da094342a4a23b4 include/dds/xtypes/detail/ScopedTypeUsage.hpp
c5ce8ab6c13b214bfeed311d0ad58382547b97ec include/dds/xtypes/detail/SourceCompleteness.hpp
3a4a82e3981d0bc396cace55a5e6e6e6229b79db include/dds/xtypes/detail/SourceNames.hpp
0fe42ed383942241c0fa1fd48e50b63ba6ae9bde include/dds/xtypes/detail/SourceUsage.hpp
ae2d6eb782dfdd0c2a29c5bcbf389e271813f885 include/dds/xtypes/detail/TopicPolicy.hpp
0553a64e4f7a0a6763b8f7d685a98e28536abe74 include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
0d76ba65871bad4672d9b21fb0c7e858bf0baa1d include/dds/xtypes/detail/TypeMetadata.hpp
337b3e9423ce78e7fb1e6b1c2aa3c2b7c40de654 include/dds/xtypes/detail/TypeRef.hpp
e05fbe6486559ad1a34939f34995591b12a7e6bb include/dds/xtypes/detail/TypeUsage.hpp
bd059d8f5e06d33704305a551e9e5fb0193540f0 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
07bd3502a958b413974158311a8678e93a9db6d3 tests/allocation_failure_fixture.hpp
f1ebd85aac3762a2fb0e851d60f05e75c9e90af4 tests/annotation_test.cpp
de2687c4e95d6476da589cab97ec7c71dd96356c tests/annotation_type_view_test.cpp
00cddb31f9a89d114e530751dd41286f62d0fd82 tests/scoped_annotation_declarations_test.cpp

## Next
R0.34-AnnotationMemberId WIP: native optional MemberId stored in AnnotationParameter and immutable AnnotationDeclaration, strict 1.3 range and duplicate validation. Builder same/foreign-arena insertion auto max+1, explicit ID, stable identity under index shifts/default edits/copy, lookup by ID. Unknown source/TypeObject ID provenance retained; explicit assign_missing_member_ids policy creates local IDs, never claims reconstruction. Native scoped declaration consistency includes known/absent ID; tested. Patched both TypeGraphDraft declaration remap paths to retain ID and TypeEquality native exact retained comparator to include it; extended lexical attachment integration test, THESE THREE FILES REMAIN UNCOMPILED/UNTESTED on exact current graph source. Candidate 8 source/test deltas, remote-tree manifest docs/reviews/R0_34_ANNOTATION_MEMBER_ID_SOURCE_GIT_BLOBS.txt (dd59c8f6fe9489c83d0e02400975f07c3bcc815f, 123 paths). 40 actual locally hashed files in selected three-test closure match candidate, five of eight delta blobs tested, three remote-only deltas not tested. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan selected annotation_test + annotation_type_view_test 2/2 and scoped_annotation_declarations_test 1/1 each (3/3 per compiler); ordinary allocation failure sweep 19+14+67+13=113 each. Independent Annotation.hpp and AnnotationTypeView.hpp header compiles pass. Retained targeted annotation builds, new scoped-only configs. Full module/regression and graph tests not rerun. WIP branch xtypes-redesign-wip-annotation-type ONLY; xtypes-redesign remains 52081174276a9e2acaae65e645c8d47903032823 until verified integration, not complete. NEXT read WIP HEAD/RESUME and reconcile with stable HEAD; restore exact current graph/related headers and tests from remote source deltas; build/run annotation_lexical_attachment_test and full impacted modules, promote verified candidate without force if parent still matches. Then shared metadata-bearing graph import, annotation DynamicType/TypeRef/Descriptor mapping, normative equality/consistency and exact Traditional/Modern public API/export. No Actions, paid resources, main or dds-cdr changes.
