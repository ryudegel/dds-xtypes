# R0.33c-13 — Standard Type Model gate / Char16 scalar validation (2026-12-07)

## Exact baseline and scope
Remote xtypes-redesign HEAD 5c4ec290643d9e44d1f52eef2dd29c237d0b386a; owner source snapshot tree ce10ace247d83669a4e538a6fcb1b37565915a9c; 86/86 source/build blobs verified against R0.33c-12 manifest ed7fe031dbd731069a3bdd8f44723632ef494c7c. Four changed files, 86 total. New manifest docs/reviews/R0_33c_13_SOURCE_GIT_BLOBS.txt, Git blob 1fa1f658286e64ec8e69ce213311c26d81481358. No main, dds-cdr, runtime layout, dependency graph or Windows package changes.

## Implemented defect and standards boundary
Original standalone probe for DiscriminatorDomain::primitive(Char16).normalize(0xD800) accepted the value (probe output surrogate accepted, exit 1). Char16 and UInt16 previously shared the unsigned 16-bit numeric domain. Foundation now rejects isolated surrogate code units U+D800..U+DFFF in Char16 normalization and uses 63488 valid values for full-domain reachability. Annotation constant validation reuses this path. UInt16 remains 65536 values; String16 paired surrogate behavior unchanged. Positive/negative boundary values, signed/unsigned input, default-selection rejection, full valid label set, annotation application/default and retry tested. This is an explicit strict Unicode scalar interpretation of XTypes1.3 §7.2.2.2.1.5/.6 (printed p29, UTF-16/BMP single code unit); text also describes the 0..FFFF BMP range, so do not claim the isolated-surrogate exclusion is separately explicit normative wording. Vendor and wire behavior must be verified later. Official public 1.3 text consulted; owner 1.3 PDF unavailable in this session and screenshot retrieval failed. No adoption of 1.4 beta.
Derived aggregate keys were checked against XTypes1.3 §7.2.2.4.5 pp47–48. Existing arena and declaration lowering already reject new key members in derived structures; no duplicate fix.

## R0.32 / R0.33 disposition and dependency gate
Historical reviewer items retain the original evidence in R0.33a/b and subsequent checkpoints; this table is internal consolidation, not new independent approval.
| Item | Disposition | Remaining work / owner |
|---|---|---|
| R032-01 | Case-insensitive verbatim language resolved | Parser/source lexical checks later |
| R032-02 | Union inheritance retained, not blanket rejected | Annex B representation, identity, wire and ancestor cache complexity |
| R032-03 | Projected optional-key restriction and empty projection diagnostic implemented | KeyHolder/KeyErased semantic views, recursive keys, hashing/wire |
| R032-04 | External incomplete aggregate supported in resolved profile | Optional/map/collection recursion and full source grammar audit |
| R032-05 | topic/default_nested precedence and DDS/* profile retained; bounded base query exists | Alias effective properties, topic registration and QoS contracts |
| R032-06 | Union must-understand and discriminator TRIM rejected by strict profile | Runtime try-construct / wire |
| R032-07 | octet default bitfield holder retained | Vendor/wire representation |
| R032-08 | Implicit range conflict reported; alias default and explicit range consistency implemented | Runtime value creation / validation; no automatic clamp |
| R032-09 | Annotation omission/forms/namespace/redefinition/module sites implemented within resolved profile | Parser body, any, unknown and extra sites; no blanket source conformance |
| R032-10 | Forward/potential checks retained; type-local bitmember lookup | Full parser lexical scope/grammar |
| R032-11 | Discriminator reservation before symbol; bounded base-topic query | Alias registration semantics |
| R032-12 | require_available distinguishes empty and unsupported mask | Transitive applicability and QoS negotiation |
| R032-13 | Last-declared member ID plus one retained, hash-parent/sequential-child covered | Vendor differential testing |
| R032-14 | Quota/rollback work and 141 ordinary allocation-failure positions | Transient memory, bounded work, other allocation sites |
| R0.33c-13 | Char16 standalone surrogate accepted before fix; strict scalar profile implemented | Independent normative review and wire/interop confirmation |

Internal gate remains NOT GO: complete audit of required model semantics before dependent binding expansion. Next R0.33c-14: inspect key projection semantic views (XTypes1.3 §7.2.2.4.7), alias effective metadata and representation requirements; implement verified required model gaps with same arena and bounded work, no speculative parallel value graph. Distinguish model readiness from parser/runtime/TypeObject/wire/QoS requirements. Do not re-open resolved defects without contrary evidence. No claim of exhaustive clause audit or implementation completion.

## Actual verification
Clean full CMake/Ninja GCC 14.2 Release and Clang 17 Debug ASan/UBSan/LSan; common Foundation header transitively reaches scope, arena, scope_binding, annotations and declaration_model. Full regression chosen at internal model-gate checkpoint due to shared semantic validation. Both builds 96/96 build steps; CTest 56/56 each (48 executables, 8 contracts), no failed or skipped registered tests. Existing allocation executables rerun directly; 103 + 38 = 141 ordinary allocation failure positions each. git diff --check clean.
Commands (from exact source root):
    cmake -S . -B /tmp/xt-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-Wshadow
    cmake --build /tmp/xt-gcc -j3
    ctest --test-dir /tmp/xt-gcc -j3 --output-on-failure
    CC=clang CXX=clang++ cmake -S . -B /tmp/xt-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-Wshadow -g0 -fsanitize=address,undefined -fno-omit-frame-pointer' '-DCMAKE_CXX_FLAGS_DEBUG=-O0 -g0'
    cmake --build /tmp/xt-clang -j3
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir /tmp/xt-clang -j3 --output-on-failure
CMake test targets enable Wall/Wextra/Wpedantic/Werror. Logs in /tmp/r033c13-logs (session-local, may not persist): ctest-gcc.log SHA256 98c34ebe9683413ef315fd96d6aa4a16f83c4a228a9cb34177f20b071bd32a87; ctest-clang.log SHA256 7bc529a2d5438b662e359162dfe64b10cf553f3172159d120d37c4de8f3f550d. No fresh fuzz campaign, native Windows, vendor, wire or performance measurements. Do not count test registrations as independent review.

## Bounded independent review ledger (planned packets, not sent)
| Packet | Scope | Current external coverage |
|---|---|---|
| A | foundation: metadata, IDs, Unicode/discriminator, bitset/union | Historical findings partial; c-13 delta pending |
| B | graph: graph algorithms and quotas | No fresh independent review claim |
| C | scope: registry/session, lexical symbol identity | Historical findings partial; current delta pending |
| D | arena: invariants, inheritance, keys, allocation rollback | Historical findings partial; current delta pending |
| E | scope_binding: source completeness/names and arena binding | Historical findings partial; current delta pending |
| F | annotations: defaults, ranges, application, metadata contracts | Historical findings partial; current delta pending |
| G | declaration_model: catalog, occurrence/module attachments and composition | Current delta pending |
| H | Cross-module dependency/integration contracts and freeze/rollback risks | Separate integration review pending |

At owner-requested gate freeze one exact commit for reviewers; subdivide a packet by risk/size where necessary; record reviewer, commit, exact included/excluded paths, findings, dispositions and retest evidence. Gemini historical R0.32 findings are not proof of all-source module coverage; Claude pending. Do not send source externally or request routine review now. Windows environment only upon owner request. No Actions.
