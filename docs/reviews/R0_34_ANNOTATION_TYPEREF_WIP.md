# R0.34 Annotation TypeRef integration WIP

Parent: `664f4510a8510328a01d97d00143ac30fa4c05ea`. Stable stays at parent. Target owner request stages 2–6; current candidate implements a coherent cross-module subset, not full API or normative completion.

## Implementation
- Arena owns AnnotationSpec as actual TypeSpec alternative. AnnotationParameter and typed constant validation shared; validate parameter types, order, names, IDs, defaults, resource/edge constraints. Reject annotation as ordinary data dependency, including alias chains. Preserve optional unknown source IDs; do not invent recovered IDs. Native member insertion transactional, rejects unknown existing IDs.
- TypeRef and TypeView native common lookup/member type/default; TypeGraphDraft remaps annotation node and parameter type dependencies and keeps canonical attachment root in reachable closure on application and clone. Native comparison traverses canonical schemas and metadata; member annotation sites shift with insertion. Node-backed AnnotationDeclaration references arena-owned parameter storage, while legacy source-only declarations still own their parameters. Source declaration migration and full metadata-bearing cross-snapshot schema handling remain incomplete. ScopeArena rejects unsupported source binding rather than fabricating a data type.
- AnnotationStringDescriptor set_type_ref/type_ref native bridge; bare snapshots only, metadata-bearing inputs explicitly rejected, legacy source-only refs unavailable. Descriptor properties/construction and conservative comparison recognize annotation type and members. BuiltinCatalog materializes 22 supported signatures in same model; new sequential local IDs, not wire recovery. Other 6 signatures and complete builtin lexical/provenance coverage not implemented.
- BindingFacade candidate pointer/reference call styles exercise construction, adding annotation members, lookup and application on shared core. No claim of exact Traditional or Modern standard interface or ABI. Existing comparison result EqualSubset/Unavailable explicitly not normative equals; standard is_consistent not implemented in full.

## Normative evidence
Owner supplied OMG DDS-XTypes 1.3 formal/2020-02-04 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae. Clauses 7.2.2.6 pp53–54, 7.5.2.3 pp185–186, 7.5.2.7 pp191–194, 7.5.2.8–9 pp194–201 consulted; printed p189 Table 51 visually inspected. Annotation member type domain and distinct member index/ID, typed defaults, common DynamicType model motivate changes. Native missing-ID preservation and bare-schema-only descriptor restriction are explicit partial implementation choices, not normative limitations. Exact Annex C and separate Traditional/Modern PSM audit and operation mapping remain open. No 1.4 rules adopted.

## Actual verification
124 parent source/build blobs exact; 18 changed entries (17 replacements, 1 added test); 125 candidate source/build blobs exact locally and both Ninja source dependency closures plus build files equal manifest. Manifest file SHA256 eb9346b8c637a00681c35ad7b3dad5488a695d06d488b84ad2b684b52efe1ac1. All changed remote blob SHAs matched local bytes before commit. Initial build interrupted for corrective source edits; final incremental builds reused valid objects (GCC 116 tasks, Clang 121 tasks); not clean builds. CMake all modules, strict C++17 warnings-as-errors.
```sh
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
GCC14.2 Release 80/80, Clang17 Debug ASan/UBSan/LSan 80/80, zero failed, no sanitizer diagnostics, both final dry-run no work. New annotation_type_ref_test exercises canonical arena ownership, 17/0/absent IDs, typed defaults, cross-arena and attachment remapping, snapshots, invalid types/duplicates, candidate binding parity, comparison subset, shifted member annotations, 133 allocation failure and retry positions each. builtin_resolver_test checks canonical signatures. Full dependency contracts and inventory pass. Log SHA256 GCC 223c5c9732e8b917a8305c97cd590a32c95d0d09bb34f32372770f22cf991fc8, Clang fbecca44862086582d1529d7e8c39b60b63e7f5bebe51406e8f3c30d2791da2e. Logs local, not uploaded. Source delta retained in owner private Library for recovery. Direct clone unavailable; connector exact blob reconstruction used.

## Remaining gate
Stage 1 already complete. Stage 2 native core integration implemented, legacy scoped source and schema sidecar migration still open. Stage 3 partial canonical builtin and descriptor integration. Stage 4 conservative subset only, normative equals/is_consistent open. Stages 5–6 partial candidate call-path integration only; no final standard PSM or lifecycle. Do not promote stable yet. Next coherent batch: migrate source declarations to canonical arena and preserve metadata across schema references, then complete builtin/descriptor applicability and normative comparisons before public PSMs. Native Windows/vendor/independent final review and stages 7–8 remain. No Actions, paid resources, external review submissions, main or dds-cdr changes.
