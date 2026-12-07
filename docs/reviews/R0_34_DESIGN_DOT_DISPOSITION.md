# R0.34-Design-r1 — Dot architecture review disposition

Owner pasted Dot's review of file/module names and boundaries, referencing 23137c38909841c66c26449ff629d8e9772e7409. This is a targeted design review, not proof of full source inspection, complete normative operation inventory or independent execution. No new OMG clause audit in this checkpoint. Header/CMake names are design decisions, not standardized API by themselves. The 7 production model targets and source are unchanged; the uncommitted DynamicType candidate is not promoted by this design review.

| Review recommendation | Disposition |
|---|---|
| TypeMetadata -> TypePrimitives/TypeKindsAndFlags | Defer to coherent internal naming cleanup; current role includes enum/bitmask policies. |
| Representation -> DataRepresentation | Accept naming direction during representation/serialization implementation; distinguish scope masks from negotiated DDS QoS. |
| ScopeDefaults/SourceUsage | Keep, document lexical source policy. |
| TypeGraph/TypeArena/TopicPolicy | Keep; arena NodeId is not TypeIdentifier. |
| RelatedKeyView | Keep for now; move to assignability internals only after checking real consumers, no semantic alteration. |
| ScopeRegistry/ScopeSession/SourceCompleteness/SourceNames | Keep. |
| ScopeArena -> SourceScopeBinding | Accept naming direction, defer until cohesive internal cleanup. |
| Annotation, AnnotationAttachments, MemberDefaults, NumericRanges, TypeUsage, DeclarationMetadata, AggregateResolver, EnumeratedResolver | Keep. |
| BuiltinResolver -> BuiltinAnnotationResolver; BuiltinDetails/BuiltinSiteDetails more precise; MetadataContracts -> MetadataConsistency | Track for relevant internal-module cleanup, no isolated churn. |
| Scoped declaration model family | Keep. |
| ModelAccess/ModelDocument not exposing internal model contract | Applied: internal::ModelAccess in dedicated header; opaque ModelDocument private snapshot and roots, read-only roots accessor. TypeRef remains single arena-backed handle. |
| Common byte buffers | Applied Buffer.hpp, no new CDR engine. |
| Serialization -> SerializationPlan | Applied header rename; IR and wire plan remain separate contracts; StaticCodec does not depend on DynamicData. |
| WireOptions | Added explicit NotApplicable map profile and validate_wire_options draft contract; applicability/representation/framing validation mandatory at actual lowering/codec entry, no silent fallback. No runtime implementation or new normative map claim. |
| TypeObject / Assignability | Keep. |
| Frontend -> TypeFrontend, TextData -> TextDataCodec, shared diagnostics | Applied renames and TextSource.hpp (source text + diagnostics); TextDataCodec has no TypeFrontend dependency. |
| Codegen | Keep, no runtime parser/codec dependency on generator. |
| DdsIntegration split | Replaced with TypeRegistration.hpp, TypeLookupStore.hpp, KeyHash.hpp. Registration and local lookup depend only on TypeObject; key hash dynamic boundary separate; static key path and real DDS TypeSupport/RTPS service remain future work. |
| Public/private boundaries | Accept public API allowlist and explicit install/export target at implementation/release; exclude draft/detail from supported API. No installation or ABI claim now; private headers may still be required transitively by future supported headers, must design packaging accordingly. |
| Stale HANDOFF | Updated initial checkpoint and historical marker. |

## Actual work and verification
19 draft header compilation units (not 19 product libraries), one compile-only example, standalone CMake, 21 source/build entries in design/interfaces/SOURCE_GIT_BLOBS.txt (fc3e4bc1a58ace04606792440f44d53470a438e6). 17 modified/new source/build files, four obsolete draft headers removed; four unchanged draft headers retained. Exact local Git blob hashes checked on upload. GCC14.2 Release and Clang17 Debug clean builds 20/20 each, strict C++17 -Wall -Wextra -Wpedantic -Wshadow -Werror. Disposable TextDataCodec -> TypeFrontend illegal include rejected at configure. Logs /tmp/dot-review, SHA256 GCC 93aa1d5b401766f57d91c51fedc9b3db5e0052ad99f4ebc7f7bef936fa2986dd, Clang e32f5f0ead0c6224e1961d280cc1e0bb8cc2fb88bfdae87170051f1b1d8b7881, negative 782ba69552c411b808ee57969f7f007077ff21846ea80f9cc527523abe76dd43. No root production source/build changes, no new runtime tests, no full regression rerun. Last full model regression c-20 57/57 each. No native Windows/vendor/benchmark or independent delta approval. No Actions, legacy main or dds-cdr changes.

## Next
Continue actual DynamicType/Builder implementation candidate: preserve prior tested blobs b4320693946e1f956c8c397545630280e4f0c5c0 and 9e698baa38edcadca7bc4642ec0cfa2217d3dd65, previous 7/7 selected per compiler and 26 import allocation positions per compiler (not newly rerun), not yet committed. Recover from the owner's R0.34 architecture review ZIP candidate_overlay and earlier actual test sources; verify full dependency closure and do not assume all 88 baseline sources available. Metadata graph import and complete Annex C operations/mappings still pending. Assess further user-transferred Gemini architecture findings when provided, without blocking nondependent implementation. Do not call this complete architectural or standard conformance approval. Keep existing review issues and final gates.
