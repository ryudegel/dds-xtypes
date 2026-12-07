# Standard Type Model — first independent review candidate (R0.32)

## Status and exact scope

- Candidate source commit: `68a1851bba8826d67dad3a85ab2e1b9619650bcd` (source tree `8ce5c51a7f27bf96606ebb2e7c27e13b808681ce`).
- Pre-retirement oracle: `edd663275bcc3b9921dfa5c5cd4c9d60d1f804a1`.
- Review purpose: semantic model and declaration-layer correctness before public bindings, TypeObject, assignability, parser and serialization integration. Review entry is not a claim that all normative requirements are implemented, nor acceptance or certification. Known limitations are inputs to the review, not waived defects.
- Primary baseline: OMG DDS-XTypes 1.3 formal/2020-02-04; IDL 4.2 formal/22-06-02. The supplied XTypes 1.4 ptc/26-02-06 is a separate version, not silently adopted. The original owner-supplied 1.3 PDF is not mounted in this run; official 1.3 PDF text is accessible. This audit consolidates the earlier clause-by-clause trace in CONFORMANCE_XTYPES_1_3.md and selectively rereads the clauses below. It is not an independent, exhaustive re-audit of every line of the standard.

## Evidence

All 74 original source/build files (33 headers, 38 test sources, 3 build files) acquired and checked against Git blob IDs. Retired TypeNode.hpp, model_test.cpp and arena_legacy_parity_test.cpp only after full pre-retirement regression. Permanent arena_model_test retains independent literal expected values and negative cases, and all other production headers and retained test sources remain unchanged. The two build files were edited; no remaining source/target references to retired types. Post-retirement inventory is 71 files (32 headers, 36 executable tests, 3 build files).

| Clean local CMake/Ninja run | Pre-retirement | Post-retirement |
|---|---:|---:|
| GCC 14.2.0 Release, C++17, -Wall -Wextra -Wpedantic -Wshadow -Werror | 46/46 | 44/44 |
| Clang 17.0.0 Debug, C++17, same warnings, ASan+UBSan+leak checks | 46/46 | 44/44 |
| Module contracts included per run | 8/8 | 8/8 |

No skipped/unrun registered tests in these four runs. They are not four distinct sets of semantics. No native MSVC, vendor, throughput, fault-injected allocator or fuzzing claim for this candidate. Owner reported earlier R0.29b-2 Windows build succeeds, final counts not provided. No Actions or paid service used. Reproduce with:

```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-Wshadow
cmake --build build-gcc -j4
ctest --test-dir build-gcc -j4 --output-on-failure
CC=clang CXX=clang++ cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-Wshadow -g0 -fsanitize=address,undefined -fno-omit-frame-pointer' '-DCMAKE_CXX_FLAGS_DEBUG=-O0 -g0'
cmake --build build-clang -j4
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -j4 --output-on-failure
```

## Model coverage and open-clause register

Status terminology: implemented subset = a tested internal rule, not full normative compliance; profile = explicit conservative behavior; open = unresolved or absent implementation; later = dependency phase not started. Priorities below are proposed review priorities, not confirmed bug severity.

| Clause / reference | Actual implementation / tests | Remaining scope or question | Priority |
|---|---|---|---|
| XTypes 7.2.2 / Fig.4, 7.2.2.1; IDL 7.5.2–3 | TypeArena, TypeGraph, ScopeRegistry, ScopeArena; scope, names, ordered member tests | Raw arena lacks lexical name uniqueness across nodes; unnamed collection/primitive nodes are intentional. Scoped path validates bindings. Full source namespace grammar, inherited nested names and annotation namespace not complete. | P1 |
| 7.2.2.2–3, Annex B | TypeMetadata, StringSpec, arena_model_test: primitive tags, string kinds/bounds, implicit character kind | Runtime encoding, Char16 scalar validity and UTF-16 policy, string alias-to-character element identity, primitive value semantics. | P1 |
| 7.2.2.4.1; 7.3.1.2.1.5–6, .10–11; Table32 | EnumSpec, BitmaskSpec, EnumeratedResolver, BuiltinSiteDetails; ordered values, bit positions, explicit default, both-side name-ignore | Exact enum sub-holder interpretation, unknown received enum values, literal-name rule only (not full assignability); raw empty bitmask vs source restriction. | P1 |
| 7.2.2.4.2 / Fig.14, 7.2.3 Table12 | AliasSpec, bounded resolve_alias, actual declaration references | Effective alias properties, nested/topic interpretation, related-type annotations beyond resolved metadata, alias default propagation. | P1 |
| 7.2.2.4.3 / Table7 | SequenceSpec, ArraySpec, MapSpec, flags and validation; arena_model_test | Portable map key policy is intentional; verify Byte distinction. Collection runtime uniqueness, external value semantics, exact site applicability, wire encoding later. | P1 |
| 7.2.2.4.4.1–.4, .5; 7.3.1.2.1.1–.4 | StructSpec, UnionSpec, MemberId, AggregateResolver; ID, duplicate, flag and inheritance tests | StrictV13 vs Full28Bit; explicit UnionIdPolicy, discriminator ID and full 64-bit labels not decided for wire; source syntax normalizes annotations. | P1 |
| 7.2.2.4.4.4.6–.9; 7.2.2.4.6–.7 | Key flags, projected key shape validation, MemberDefaults; inherited key and discriminator cases | Related KeyHolder/KeyErased semantic views and canonical key serialization not implemented; review implicit nested optional/non_serialized fields and bitset restrictions; actual value initialization later. | P1 |
| 7.2.2.4.5; IDL 7.4.1.4 | Iterative inheritance and recursive shape checks; union/arena/source_completeness tests | Review all permitted recursion, indirect storage versus source legal types, forward definitions, discriminators and inherited defaults. | P1 |
| IDL 7.4.13.4.3.2–3; Annex B bitset | BitsetLayout, effective extent/position, explicit bit member lookup | Local profile: reserved gaps, base-prefix layout, 16-bit wire position, no assertion of complete bitset wire or assignability semantics; bit-name lexical qualification unresolved. | P1 |
| 7.2.2.5, 7.3.1.2.1.7/.15/.16; 7.6.2 | ScopeDefaults, TopicPolicy, SourceUsage, ScopedTypeUsage; scoped usage and final metadata consistency | Direct aggregate topic eligibility, inherited lexical mask intersection is local profile; alias topic semantics, zero effective mask, transitive serialized dependency constraints, unknown bits and QoS integration. | P1 |
| 7.2.2.6; 7.3.1.2.4–.5 | AnnotationDeclaration, AnnotationAttachments: typed resolved parameters, defaults, repeated applications, local sites | Annotation identifiers are a separate namespace (p90); current lexical registry does not register these declarations independently. Module/annotation declaration sites and complete parser are open. | P1 |
| 7.2.2.7; 7.3.1.2.1.12 | TryConstruct enum and source lowering | Runtime constructibility and trim/default/discard operations belong to subsequent value/serialization phases; distinguish type-level policy from site applicability. | P1 |
| IDL 8.3.3 and 8.3.5; XTypes 7.3.1.2.1.13–14 | NumericRanges, MemberDefaults, BuiltinDetails/Site; metadata contract tests | Exact default/range applicability and alias inheritance, all annotation declaration/attachment targets, verbatim placement/emission and wire projection remain incomplete. | P1 |
| 7.2.3 / Table12 | AggregateExt, Extensibility, same base-kind checks | Review effective alias/nested attributes. Collection/primitive/string extensibility is not an independent semantic policy. | P1 |
| 7.2.4; 7.3.4; 7.4; 7.5; 7.6 | Foundations only | Assignability, TypeIdentifier/TypeObject/SCC hash, static/dynamic bindings, CDR, XML/JSON, code generation, discovery and QoS not implemented in this stage. | Later |

## Fresh evidence and discrepancies to verify

Official reference: https://www.omg.org/spec/DDS-XTypes/1.3/PDF . Reopened p23 Fig.4 and p58 Table12 (page images viewed); pp29–39, 43–51, 53–54, 87–91 and 210 relevant text inspected. Requested page images p46, p88 and p90 were inaccessible; do not represent those as visually verified. Supplied IDL PDF Relevant text from §7.5.2–3 pp84–87 and §8.3.3 pp93–94 extracted and reread. Earlier specific clause checks and errata references remain in the historical trace; review must independently check those references against the original standard. This candidate deliberately avoids inferring wire interoperability from local model tests.

1. The key-shape prose in §7.2.2.4.4.8 and the Aircraft string-key example in §7.2.2.4.6/.7 should be reconciled explicitly; existing string-key acceptance follows the example. Review recursive projection and presence rules rather than merely test acceptance.
2. Figure 14 constrains alias nested status to base status, while §7.6.2 names structure/union topic types. Check whether and how an alias participates in topic typing, without treating local alias IDs as wire equivalence.
3. §7.3.1.2.4 has a distinct annotation namespace. Resolved annotations are supported but source registration of annotation declarations is absent. This is a known source-level gap, not evidence that the scope registry implements the entire IDL grammar.
4. Data representation restriction composition, module reopening, StrictV13/Full28Bit IDs, union discriminator policies and bitset layout are deliberate local choices pending definitive standard/errata/vendor verification. Do not change profiles solely to imitate a vendor.
5. Inspect actual failure paths, quotas, deep graph traversal, repeated union ancestor caches, snapshot copies and string/name bytes; current limits are logical counts, not guaranteed memory or CPU caps. Validate allocation failure safety independently.

## Independent review gate

Ready to request the first independent review of the implemented Standard Type Model profile because legacy migration and complete local regression evidence now exist. This is a review candidate only, not a GO decision for public APIs/serialization. The consolidated trace is not an exhaustive independent clause proof. Require both reviewers to classify known limitations versus new reproducible defects; verified P0/P1 defects in the intended model must be fixed before dependent development. Some broader parser and wire clauses are explicitly deferred to their own phases. Request a concrete verdict on whether any currently deferred rule is indispensable to the model before proceeding. Keep Windows acceptance and performance evidence open; no automatic transfer to reviewers or external service.
