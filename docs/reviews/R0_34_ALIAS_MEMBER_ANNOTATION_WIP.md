# R0.34 alias member annotation delegation WIP

Parent `f61dcdd0c684a8eed19ee56f325ae27ce242eb0f`; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner target through Modern C++ stage 6 remains open.

## Implementation
- TypeGraphDraft::annotation_owner resolves the member's editable declaration through an alias chain. Type and AliasBase sites intentionally retain the original alias node. Constant-type materialization, custom annotation application and builtin occurrence publication share this site resolution. When delegated, the whole original alias root is validated before returning success; a failure restores old State, including imported schema, semantic changes and lexical occurrence. No independent validation root supplied by caller.
- TypeBuilderCore member-edit ID lookup searches only the resolved local declaration, while original declared-member lookup remains local to its actual root. Native member setters, contextual constant queries, builtin text/occurrence queries, range and default operations now resolve the appropriate member owner. Direct raw native setters still stage edits, with final consistency at build. The transactional descriptor/builtin application paths validate the original alias root. Lowered member range uses local member count, not alias declaration count. No additional type model or serialization engine.
- BindingFacade standard-shaped member-ID application and custom-only candidate apply forward through alias to struct/union/annotation member site; native enumerated extension forwards enum/bitmask local index. Inheritance prefix/nonlocal member application remains Unsupported, unknown ID BadParameter. Type-level custom application remains on the alias. Native AliasBase application remains on the alias declaration. Snapshot, live name-based handle, ID change, existing metadata, typed and evaluated lexical application, invalid collision, contextual default/range and original type immutability covered. Not a final public PSM or exact all-kind normative operation claim.

## Normative basis
Owner original XTypes 1.3 formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, printed p201 physical217 directly inspected (§7.5.2.9.5–7 apply_annotation, apply_annotation_to_member, immutable build; §7.5.2.9.4 Table55 reference). §7.5.2.8.3 Table55 text confirms alias member behavior follows base type. Alias-site delegation is the internal interpretation of those member and annotation contracts, not a claim that the standard prescribes storage design. Previous limitations on exact Traditional/Modern PSM, contextual generic any schemas and source provenance remain. No new beta or vendor rule adopted.

## Verification
127 parent blobs exact, 5 replacements (4 headers and one test), same 127 inventory, all changed remote blobs match final local tested bytes. Manifest Git blob 4007b5806fb11344e4c1d9adcc5a7bb4a583c979, SHA256 95e6d3c5730950e386f06d2b2bdaa16ef145ddb240ee68b369f48bf2707849ac. Actual CMake all-module incremental GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan strict warning-as-error. Initial focused compile rejected test rvalue references and incorrect test accessor; corrected test, focused 1/1 passed. Full GCC 42/42 remaining tasks, full CTest 82/82. Clang 16/44 tasks then intentional SIGINT after GCC completion to increase from -j1 to -j3, resumed 28/28 tasks, full CTest 82/82. Final test-only custom allocation sweep expansion: each 2/2 tasks, full CTest 82/82. Both active Ninja closures exactly 127 source/build paths and 123 valid objects (72 executables, 51 header checks); final Ninja no work; no sanitizer diagnostics. No clean build.
```sh
cmake --build build-gcc -j2 --target binding_mapping_test
ctest --test-dir build-gcc -V -R '^binding_mapping_test$'
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake --build build-clang -j1 # intentional parallelism restart
cmake --build build-clang -j3
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
# Additional test-only expansion compiled binding_mapping_test on each and repeated both full CTest and dry-run.
```
New tests verify nested alias struct, union and native enum/bitmask applications, ID change live handle, typed custom and builtin, contextual default/range, original alias Type/AliasBase annotation distinction, missing/duplicate ID rollback, original snapshot unaffected; builtin application allocation sweep 149 positions, custom import/publication 106 positions per compiler, all rollback/retry assertions pass. GCC initial full log SHA256 d23433457bb876b2859c56718cde0c8cd15e906a39c29367193829aa82e1f8f4; Clang resumed 6ffdfaf6f53049a270a7793a4d4725f01f8e727fe705273a74c09a6ba48da49b; interrupted 41d8a3b16b69a77654defeaa430f84ef17f036f1b1f30ecd740cdad13a1d4512. Final expanded-test GCC 420c9e03403c9ac1909692111ff8be0f7f0977fbff576e44d0fc90351830d138, Clang 736432b03c80b634fe5183f85a26d577e81ca8dc4b073d9a2c2706265b4c4ff5. Local evidence retained. No benchmark, native Windows/vendor or independent review.

## Remaining
Stages 1–2 native complete; stage3 all 28 native operation forms but generic contextual identity, original provenance/cross-category order and direct source occurrence completeness open. Stage4 all-kind normative equals/is_consistent and incomplete provenance policy remain. Stage5/6 inherited member annotation mutation, first generic enum insertion, exact public signatures and complete supported operation coverage remain. Modern normative source archive previously unavailable. Stage7/8 not entered. Stable unchanged, no main/CDR/Actions/paid resources/external publication.
