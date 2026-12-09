# R0.34 Stage 4–6 closure ledger — 2026-12-09

## R0.34 stage 6 closure checkpoint — collection equality and annotation value access (2026-12-09)
- Owner explicitly requests continued implementation through Stage 6 Modern C++ API. This is a verified incremental implementation checkpoint, NOT stage 6 completion. Parent WIP 42da1c23c6cf2874d3ed6f47faa481807c9401a1; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Exact local parent 130/130 verified.
- XTypes1.3 original supplied formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §§7.5.2.2.1/.3/.4 (printed pp179–180, p180 physical196 rendered and inspected), 7.5.2.3 and Annex C pp294–298 checked. Ordinary array/sequence/map with equal bounds and equal element/key types now no longer forced Unavailable solely due to anonymous native collection name; nondefault collection flags and unprojected sidecars remain conservative. Recursive default collections covered via existing worklist. No claim a standard collection name is now generated or all collection descriptors are consistent.
- Shared candidate value access implements get_value/get_all_value/set_value/copy_from with output transaction, lexical validation/limits and existing shared native descriptor. Traditional pointer/status operations and Modern AnnotationDescriptorValue value/exception adapter; latter delegates equals/check_subset to existing comparator/consistency. Missing explicit map key -> NoData is a candidate policy (not specified by Annex C), omitted defaults never fabricated in lexical map. No change to contextual consistency semantics, existing reflection return types, or public DDS/ISO PSM ABI. New test covers omitted key, detached copy, invalid/null/bound input, both adapters, ordinary collections, recursion, unknown flags and allocation rollback.
- Actual final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full repository CMake/Ninja CTest 84/84 each; no sanitizer diagnostics. Initial focused compile failed due to a new test local variable name conflict, fixed without modifying production code. Corrected focused 2/2 each; 4 focused successful tasks (one object from first attempt + 3 corrected) + 11 remaining incremental tasks per compiler. Map copy/descriptor copy allocation failure recovery 2/2 sites each. Exact active closure 130/130, 126 valid OBJ, 74 executable/link records each, final Ninja no work. Manifest docs/reviews/R0_34_STAGE6_API_CLOSURE_SOURCE_GIT_BLOBS.txt (302e164106f889c0d5c085d96d4e54b2731223af).
- Stage 4–6 closure ledger: docs/reviews/R0_34_STAGE6_API_CLOSURE.md. Annex C implementation gaps remain; actual normative DDS-PSM-Cxx 1.0 sources ptc/12-10-03 and api-docs ptc/12-10-04 still inaccessible (official links rechecked; source download failed). Continue native behavioral work without inventing PSM signatures; request these official archives from owner if available for exact signature verification. Stage7/8 TypeObject/frontend dependent APIs must be separately classified, not declared working. No 1.4 beta, main/stable/CDR/Actions/paid resources/external submission. Native Windows, clean build, performance, vendor execution and final independent review not performed.

## Completion gate by API group
This is a source audit of the internal candidate against the supplied XTypes1.3 §7.5.2.2–.9 and Annex C (pp291–299), not a public-language ABI certification. Implemented/tested refers to the existing internal candidate only. The final gate is not met.

| Group | Current implementation and test evidence | Remaining before completion |
|---|---|---|
| AnnotationDescriptor | Canonical/legacy adapter distinction; lexical map, explicit access, copy, equality for supported canonical fixed projections; consistency subset | Generic contextual any/range schema and full consistency/provenance; enum-backed catalog signatures; exact public type attribute and return contracts |
| TypeDescriptor | Kind/name/bounds/links and construction options, projection/copy/equality/check subset | Missing anonymous collection naming/consistency; full property and option validation; IDL field/enum/nil and language signature checks |
| MemberDescriptor | Name/ID/index/type/label/default, construction options, copy/equality/context checks | Full enclosing type consistency, union label width/IDL mapping and unsupported properties; no-context Boolean is_consistent contract; enumeration self reference bootstrap |
| VerbatimTextDescriptor | Native retained text mapped to placement/text; copy/equals | Verify Annex C is_consistent semantics and both language mappings; do not invent definition |
| DynamicType and DynamicTypeMember | Candidate reflection, members/maps/annotations/verbatim, partial equals, immutable snapshots | Exact API names/signatures, return ownership and exceptions; remaining equality/provenance, complete member/descriptor projection |
| DynamicTypeBuilder | Candidate build, member insertion, annotation application including inherited aggregate members, queries, equality subset | First enum literal from no prior reference; independent incomplete draft comparison; full descriptor consistency, standard member and lifecycle behavior |
| DynamicTypeBuilderFactory | Primitive/type/copy/string/wstring/sequence/array/map candidates | get_instance/delete_instance/delete_type lifecycle, bound-only create_bitmask_type, nil/error rules; create_type_w_type_object and create_type_w_uri/document depend on later modules |
| Traditional C++ | Internal status/out-parameter adapter and DDS numeric status mapping | Map Annex C IDL precisely to pinned Traditional C++ mapping, ownership and reference semantics; public headers/compile-only conformance clients |
| Modern C++ | Internal RAII handles, value descriptors, exceptions and shared operations | Pinned DDS-PSM-Cxx normative source signatures, namespace, return/attribute types, nil, reference lifecycle, exceptions, public header/include/build/install contracts |

### Ordered remaining implementation work
1. Close known residual equality/consistency projections (canonical enum-backed builtin schemas, contextual forms without inventing generic ANY, count/unknown provenance and actual semantic flags), with specific positive/negative regressions.
2. Complete factory and descriptor behavioral contracts against Annex C. Resolve incomplete enum creation via documented standard interpretation; do not fabricate an immutable incomplete type. Keep frontend and TypeObject dependency work explicit rather than silently stubbing as complete.
3. Audit exact Traditional and Modern C++ normative header declarations, identify profile and versions. Bind both to the same native TypeArena and facade; no duplicate type system. Add public compile-contract clients covering every in-scope operation, nil/reference/copy/ownership behavior and error mapping. Confirm public vs internal headers and independent logical dependencies.
4. Run complete GCC/Clang tests and sanitizers, verify exact source closure, test public clients independently of detail headers. Stage 6 implementation completion requires no undisclosed unsupported in-scope operation. Windows/vendor and Gemini/Claude final independent review are release/acceptance gates, not claimed by this Linux implementation checkpoint. Stage7/8 dependencies and any formal profile exclusions require explicit traceable status.

### Normative mapping source blocker
Official catalog: https://www.omg.org/spec/DDS-PSM-Cxx/1.0/About-DDS-PSM-Cxx
- formal/13-11-01 DDS-PSM-Cxx 1.0 PDF: https://www.omg.org/spec/DDS-PSM-Cxx/1.0/PDF
- ptc/12-10-03 normative sources: https://www.omg.org/spec/DDS-PSM-Cxx/20121110/sources
- ptc/12-10-04 normative API documentation: https://www.omg.org/spec/DDS-PSM-Cxx/20121110/api-documentation

Catalog and PDF text accessible; normative archives could not be opened by web tool and direct source download failed. The PDF screenshot request for the PSM also failed; no claim of visual PSM page inspection. The original supplied XTypes1.3 PDF was inspected locally. Do not use an inferred vendor API as the exact standard or use 1.4 Beta. Request official archives only for this remaining normative source gap while continuing available work.

## Current checkpoint evidence
Five source/test blobs match locally compiled bytes. Initial test-only build failed on a local variable name conflict, fixed in test. Corrected GCC and Clang focused 2/2 each; full CTest 84/84 each, GCC Release and Clang Debug address/undefined/leak sanitizer. Active Ninja objects 126 and links 74 per compiler; exact 130 active source/build paths, no-op final Ninja. Two allocation failure positions each for map copy and descriptor copy. No fresh clean build, native Windows, vendor, benchmark or independent review run.

SHA256 logs:
- GCC initial focused build 1bd84f2d2398fbf52d0c18f5bd363ac16ab623152dc42117fc10832f0535575d; corrected focused build 56147b690762ce4b86eef356fddc62b9ab9ee9878d173c5c0d33ff6994cb291b; focused CTest 467d575ddb6656c5dca6f8831c624d49e1656224af684543b02bddbe72506409.
- GCC full build 54eadd87b47b8157b06519f11aedd73f270d196a1e2a978afd117ae45187dbe2; full CTest b9e2565ea8e0e9868ca664cedbeff85c02b8abf0b363563512a9ea7f9b7ac8a1.
- Clang initial focused build 708e6f1c9314862bb7e9a09db6236f9f19d8931401915abd34727002fba8ad83; corrected focused build eb3a813209c0b2dd1cd51d781716e364a20950b180f622cb85dcb4e533a6e4cf; focused CTest abcc88a034de13ceda5dce6ebdca37d195c29433fd83334a2424acbf7f8fadac.
- Clang full build 79a4fa077b963f26b3306b971f401dfc669f7bf820c2fa6e4f879896871b2805; full CTest 9f8f967d452b20a98d6d585573466881b90d8d35753586d3dc6b5efb7b0baf6c.

Reproduce:
```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Release
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
