# R0.34 canonical annotation graph and editor WIP

Parent `6664f5c9935ce6ef9ab84f6592aa085e475af36a`; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner target through stage 6.

## Implementation
TypeGraphDraft canonicalizes transitional annotation declarations into real AnnotationSpec nodes for direct application and imported metadata. Transactional map keys retain declaration identity and metadata context. Parameter closure, defaults, optional IDs, lexical values and same-context schema reuse preserved. Pending annotation application owns mandatory schema slot; publication remaps to node-backed declaration. Live legacy schema lookup builds owning closure. Native TypeEquality can compare legacy and canonical storage representations without treating canonical schema-local sidecars as absent. Raw low-level legacy declaration/attachment inputs remain accepted; no public parallel model. Cold live lookup builds a schema and was not benchmarked.

TypeGraphDraft and TypeBuilderCore now own annotation member default mutation and explicit missing-ID assignment. Validate actual parameter type and resource bounds, preserve known IDs, allocate after maximum known ID, preserve previous immutable snapshots and rollback on failures. Remove obsolete internal AnnotationTypeView.hpp and standalone builder; migrate its tests to common TypeView/TypeBuilderCore, including foreign owner-bearing TypeRef, aliases, enum defaults, unknown IDs/exhaustion, duplicate/invalid names, invalid types, bounds, transactional retry, snapshot isolation. Move editor test to dynamic_type dependency module. No public ABI claim.

## Normative reference
Owner-supplied formal/2020-02-04 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae. Printed p193 (physical p209) directly inspected, §7.5.2.7.4–7: member identifier/index and descriptor property comparison/consistency. Text §§7.5.2.8–9 pp194–201 consulted for annotation and immutable build behavior. Native missing-ID assignment is explicit internal completion, not a fabricated source ID. Existing native comparisons are not normative equals/is_consistent. No new normative claim for six contextual builtin schemas or standard PSM.

## Verification
125 baseline blobs matched, 9 replacements and 1 removal; 124 candidate source/build blobs (50 headers, 71 test/fixture files, 3 build files). Manifest Git blob 8f517f832c9e27412a796d1f833d5ca8a58dc69f, SHA256 61a68f5d0faaac36221a4171a2d221646fad8ab4fb089a2b58a6e8ac19b20d0f. Both actual active Ninja object dependency closures 124/124 including build configuration, excluding stale removed-header object entries. 120 live object targets each. Changed source blobs uploaded and checked against local hashes. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan strict C++17 warnings-as-errors. Incremental builds, no fresh clean build. Initial focused test compile corrections: retain owning TypeRef lvalue before spec access and provide required scalar_type_default steps parameter. GCC graph focus 6/6; editor/graph final focus 7/7; remaining GCC build 34/34 tasks, full 80/80. Clang full incremental 49 tasks including reconfigure; 80/80. No sanitizer diagnostics; final no-op Ninja.
```sh
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
Both compilers canonical editor insertion/default/foreign import/missing-ID allocation positions 64/55/92/43; graph import/build/apply/edit/undo/topic 10/45/19/1/3/7; lexical apply 13; descriptor insertion 122; enum insertion 90; annotation insertion 133; schema-aware apply 33. Generic import and application allocation sweeps exercised; no separate imported-legacy metadata-only sweep or performance measurement. GCC full log SHA256 9b62b23a87abf47dfc9fb323b4a6524a16d026d68e3dd53f9fdfdaa3a6cce023; Clang 9a289aef5667da371552e7e5769568b493bf8e6fa62c95aad92634b8914ab886. Local evidence retained.

## Remaining
Native common annotation publication/editor migration verified. Stage 3: builtin applied occurrence, lexical and metadata provenance and standard descriptor/schema projection; six contextual forms still not concrete standard DynamicType schemas. Stage 4: normative property comparisons and consistency; stages 5–6 exact Traditional/Modern C++ PSM. Stages 7–8 public/export/lifecycle and independent gate remain. Native Windows, vendor interoperability and independent review not run. Stable unchanged. No main, dds-cdr, Actions, paid resources or external publication.
