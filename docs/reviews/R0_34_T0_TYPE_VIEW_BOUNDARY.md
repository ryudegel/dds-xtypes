# T0 — independent native TypeView boundary (2026-12-12)

Verified remote parent c1b00824466637d8dded40db2c5cba9cee5c7321; local equivalent parent 5a723cf, tree a8e86db73b1ed96023ac102477a68a697250ed53. No CDR dependency update. First coherent architecture r2 implementation batch; T0 OPEN.

## Changes

- `dds::xtypes_type_view` INTERFACE target owns TypeView.hpp and its existing read-only consumer test, depends only on model_ref (transitive arena/foundation/graph/annotations). DynamicTypeBuilder depends on this target, not the reverse. Preserve original `xtypes_model` aggregate membership. No extra runtime library, virtual dispatch or duplicate storage. A returned AnnotationDescriptorCore is a detached editable value; it cannot edit the published snapshot. Lower-level TypeArenaBuilder used to create test fixtures is not DynamicTypeBuilder.
- Move existing Table 53 annotation member insertion planning unchanged to `AnnotationMemberInsertion.hpp` in dynamic_type, include explicitly from its two users. No new interpretation of Table 53, no behavior or PSM signature change.
- Add `type_view_isolated_consumer` with exact copied 30-header closure, no source-root include or dependency on dynamic_type/PSM/type_object/parser/CDR. Existing TypeView tests exercise alias/inheritance, aggregate/union/collection/enum/bitmask/bitset, member ID/index, retained snapshot and typed explicit/optional defaults; no claim of storage slot mapping or exhaustive semantic contract. Standalone include and module inventory check. Adjust all existing installation header allowlists for moved ownership and new insertion header; not a new public ABI or install component.

## Actual verification

GCC 14.2 Debug -g0 and Clang 17 Debug -g0 ASan/UBSan with leak detection (halt_on_error): focused CTest each 6/6 (module_type_view_dependencies, module_dynamic_type_dependencies, type_view_test, type_view_isolated_consumer, annotation_type_view_test, descriptor_context_test). Both standalone TypeView header targets compiled. Static full module inventory passed. Isolated configure uses only selected type_view/dynamic_type, optional PSM/XML/CDR disabled. GCC existing preview/CDR cache rebuilt traditional_public_consumer, psm2012_public_consumer and complete_binding_consumer, final CTest 3/3. First combined GCC build interrupted by execution timeout after two previews built; resumed remaining consumer and passed. No full current regression, Clang public/wire rerun, installed consumer rerun, Windows, vendor, benchmark or final independent review. Existing historical 103/103 remains historical. No main/stable/CDR change or manual Actions.

Reproduction: configure `-DXTYPES_BUILD_TESTS=ON '-DXTYPES_TEST_MODULES=type_view;dynamic_type' -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS=-g0`; select `type_view_test type_view_isolated_consumer xtypes_header_check_type_view annotation_type_view_test descriptor_context_test`; CTest regex `^(module_type_view_dependencies|module_dynamic_type_dependencies|type_view_test|type_view_isolated_consumer|annotation_type_view_test|descriptor_context_test)$`. For Clang append `-fsanitize=address,undefined -fno-omit-frame-pointer` and enable ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1.

## NEXT

T0 remaining: map authority of semantic flags/default/range/custom annotation vs source provenance and unknown; compare native/import publication invariants; specify distinct MemberId/declaration index/SlotIndex plus typed defaults/ranges/key projection and ownership/budget/rollback, including missing metadata. Validate install closures and latest full regression; T0-design value/loan state and DAG; T1 supported subset only after relevant contracts pass. Do not block T1 on full SCC/PSM/frontend. No arbitrary completion percentage.
